#include "LlmProxyServer.hpp"

#include <QDateTime>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QSqlQuery>
#include <QTcpSocket>
#include <QUrl>
#include <memory>

LlmProxyServer::LlmProxyServer(QObject* parent) : QObject(parent) {
    connect(&server_, &QTcpServer::newConnection, this, &LlmProxyServer::onNewConnection);
}

LlmProxyServer::~LlmProxyServer() {
    if (db_.isOpen()) db_.close();
}

void LlmProxyServer::clearBackends() {
    backends_.clear();
}

void LlmProxyServer::addBackend(const QString& name, const QString& baseUrl, const QString& apiKey) {
    QString cleanUrl = baseUrl.trimmed();
    while (cleanUrl.endsWith('/')) cleanUrl.chop(1);
    if (!name.trimmed().isEmpty() && !cleanUrl.isEmpty()) {
        backends_.insert(name.trimmed().toLower(), BackendConfig{cleanUrl, apiKey});
    }
}

void LlmProxyServer::setDefaultBackend(const QString& name) {
    defaultBackend_ = name.trimmed().toLower();
}

QStringList LlmProxyServer::backendNames() const {
    QStringList names = backends_.keys();
    names.sort();
    return names;
}

void LlmProxyServer::configureSecurity(bool redactSecrets, int loopThreshold, int loopWindowSec, bool blockLoops) {
    guard_.configure(redactSecrets, loopThreshold, loopWindowSec, blockLoops);
}

bool LlmProxyServer::initDatabase(const QString& dbPath) {
    const QString connName = "llm_proxy_db";
    if (QSqlDatabase::contains(connName)) {
        db_ = QSqlDatabase::database(connName);
    } else {
        db_ = QSqlDatabase::addDatabase("QSQLITE", connName);
        db_.setDatabaseName(dbPath);
    }
    if (!db_.open()) return false;

    QSqlQuery q(db_);
    q.exec("PRAGMA auto_vacuum = INCREMENTAL;");
    q.exec("PRAGMA journal_mode = WAL;");
    q.exec("PRAGMA synchronous = NORMAL;");
    q.exec("PRAGMA wal_autocheckpoint = 100;");
    q.exec("PRAGMA busy_timeout = 5000;");

    const bool ok = q.exec(R"sql(
        CREATE TABLE IF NOT EXISTS llm_traces (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            ts TEXT NOT NULL,
            agent_id TEXT NOT NULL,
            backend TEXT NOT NULL,
            model TEXT,
            path TEXT,
            status_code INTEGER,
            elapsed_ms INTEGER,
            prompt_tokens INTEGER DEFAULT 0,
            completion_tokens INTEGER DEFAULT 0,
            tool_calls TEXT,
            request_json TEXT,
            response_text TEXT,
            raw_response TEXT
        )
    )sql");
    q.exec("CREATE INDEX IF NOT EXISTS idx_traces_agent_ts ON llm_traces(agent_id, ts DESC);");
    return ok;
}

bool LlmProxyServer::start(quint16 listenPort, const QString& dbPath) {
    if (backends_.isEmpty()) {
        addBackend("ollama", "http://127.0.0.1:11434");
    }
    if (!initDatabase(dbPath)) return false;
    return server_.listen(QHostAddress::LocalHost, listenPort);
}

LlmProxyServer::RouteInfo LlmProxyServer::parseRoute(const QString& rawPath) const {
    RouteInfo info;
    QString p = rawPath;

    if (p.startsWith("/agent/")) {
        const int nextSlash = p.indexOf('/', 7);
        if (nextSlash != -1) {
            info.agentId = p.mid(7, nextSlash - 7);
            p = p.mid(nextSlash);
        } else {
            info.agentId = p.mid(7);
            p = "/";
        }
    }

    if (p.startsWith('/')) {
        const int nextSlash = p.indexOf('/', 1);
        const QString firstSeg = (nextSlash == -1) ? p.mid(1) : p.mid(1, nextSlash - 1);
        const QString lowerSeg = firstSeg.toLower();

        if (backends_.contains(lowerSeg)) {
            info.backendName = lowerSeg;
            info.upstreamPath = (nextSlash == -1) ? "/" : p.mid(nextSlash);
            return info;
        }
    }

    info.backendName = defaultBackend_;
    info.upstreamPath = p;
    return info;
}

void LlmProxyServer::onNewConnection() {
    while (auto* socket = server_.nextPendingConnection()) {
        auto buffer = std::make_shared<QByteArray>();
        auto forwarded = std::make_shared<bool>(false);

        connect(socket, &QTcpSocket::readyRead, this, [this, socket, buffer, forwarded]() {
            if (*forwarded) return;
            buffer->append(socket->readAll());

            const int headerEnd = buffer->indexOf("\r\n\r\n");
            if (headerEnd == -1) return;

            int contentLen = 0;
            const QByteArray headersLower = buffer->left(headerEnd).toLower();
            const int clPos = headersLower.indexOf("content-length:");
            if (clPos != -1) {
                const int lineEnd = headersLower.indexOf("\r\n", clPos);
                const QByteArray val = (lineEnd == -1)
                                           ? headersLower.mid(clPos + 15).trimmed()
                                           : headersLower.mid(clPos + 15, lineEnd - (clPos + 15)).trimmed();
                contentLen = val.toInt();
            }

            if (buffer->size() >= headerEnd + 4 + contentLen) {
                *forwarded = true;
                forwardRequest(socket, *buffer);
            }
        });

        connect(socket, &QTcpSocket::disconnected, socket, &QTcpSocket::deleteLater);
    }
}

void LlmProxyServer::forwardRequest(QTcpSocket* clientSocket, const QByteArray& rawRequest) {
    const int headerEnd = rawRequest.indexOf("\r\n\r\n");
    const QList<QByteArray> headerLines = rawRequest.left(headerEnd).split('\n');
    if (headerLines.isEmpty()) {
        clientSocket->disconnectFromHost();
        return;
    }

    const QList<QByteArray> reqLine = headerLines[0].trimmed().split(' ');
    if (reqLine.size() < 2) {
        clientSocket->disconnectFromHost();
        return;
    }

    const QByteArray method = reqLine[0].toUpper();
    const QString rawPath = QString::fromUtf8(reqLine[1]);
    const QByteArray reqBody = rawRequest.mid(headerEnd + 4);

    RouteInfo route = parseRoute(rawPath);
    if (!backends_.contains(route.backendName)) {
        clientSocket->write("HTTP/1.1 404 Not Found\r\nContent-Length: 15\r\n\r\nUnknown backend");
        clientSocket->disconnectFromHost();
        return;
    }

    const BackendConfig& cfg = backends_[route.backendName];
    QNetworkRequest upstreamReq(QUrl(cfg.baseUrl + route.upstreamPath));

    bool hasAuthHeader = false;
    for (int i = 1; i < headerLines.size(); ++i) {
        const QByteArray line = headerLines[i].trimmed();
        const int colon = line.indexOf(':');
        if (colon == -1) continue;

        const QByteArray key = line.left(colon).trimmed();
        const QByteArray val = line.mid(colon + 1).trimmed();
        const QByteArray keyLower = key.toLower();

        if (keyLower == "x-agent-id") {
            route.agentId = QString::fromUtf8(val);
            continue;
        }
        if (keyLower == "authorization") hasAuthHeader = true;
        if (keyLower == "host" || keyLower == "content-length" ||
            keyLower == "connection" || keyLower == "accept-encoding") {
            continue;
        }
        upstreamReq.setRawHeader(key, val);
    }

    if (!hasAuthHeader && !cfg.apiKey.isEmpty()) {
        upstreamReq.setRawHeader("Authorization", ("Bearer " + cfg.apiKey).toUtf8());
    }

    const QString model = extractModel(reqBody);

    if (method == "POST" && !reqBody.isEmpty()) {
        const LoopCheckResult lc = guard_.recordAndCheckLoop(route.agentId, model, reqBody);
        if (lc.loopDetected) {
            const bool blocked = guard_.shouldBlockLoops();
            emit loopDetected(route.agentId, lc.repeatCount, blocked);
            if (blocked) {
                const QByteArray errJson = R"json({"error":{"message":"AgentMonitor Loop Guard blocked repeated request","type":"loop_detected"}})json";
                clientSocket->write("HTTP/1.1 429 Too Many Requests\r\n"
                                    "Content-Type: application/json\r\n"
                                    "Content-Length: " + QByteArray::number(errJson.size()) + "\r\n"
                                    "Connection: close\r\n\r\n" + errJson);
                clientSocket->flush();
                clientSocket->disconnectFromHost();
                return;
            }
        }
    }

    const QByteArray safeReqForLog = guard_.redactBytes(reqBody);
    if (!safeReqForLog.isEmpty()) {
        const QString uiTs = QDateTime::currentDateTime().toString("HH:mm:ss");
        emit traceCaptured(uiTs, route.agentId, "req:" + route.backendName,
                           summarizeRequest(route.backendName, route.upstreamPath, safeReqForLog));
    }

    auto timer = std::make_shared<QElapsedTimer>();
    timer->start();

    QNetworkReply* reply = nullptr;
    if (method == "POST") reply = nam_.post(upstreamReq, reqBody);
    else if (method == "GET") reply = nam_.get(upstreamReq);
    else reply = nam_.sendCustomRequest(upstreamReq, method, reqBody);

    QPointer<QTcpSocket> safeClient(clientSocket);
    auto headersSent = std::make_shared<bool>(false);
    auto capturedResp = std::make_shared<QByteArray>();

    connect(clientSocket, &QTcpSocket::disconnected, reply, [reply]() {
        if (reply->isRunning()) reply->abort();
    });

    auto sendHeadersIfNeeded = [reply, safeClient, headersSent]() {
        if (*headersSent || !safeClient) return;
        *headersSent = true;

        int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (statusCode == 0) statusCode = (reply->error() == QNetworkReply::NoError) ? 200 : 502;

        QByteArray contentType = reply->header(QNetworkRequest::ContentTypeHeader).toByteArray();
        if (contentType.isEmpty()) contentType = "application/json";

        const QByteArray respHead = "HTTP/1.1 " + QByteArray::number(statusCode) + " OK\r\n"
                                    "Content-Type: " + contentType + "\r\n"
                                    "Transfer-Encoding: chunked\r\n"
                                    "Connection: close\r\n\r\n";
        safeClient->write(respHead);
    };

    connect(reply, &QNetworkReply::readyRead, this,
            [reply, safeClient, sendHeadersIfNeeded, capturedResp]() {
        if (!safeClient) return;
        sendHeadersIfNeeded();

        const QByteArray chunk = reply->readAll();
        if (chunk.isEmpty()) return;

        capturedResp->append(chunk);
        safeClient->write(QByteArray::number(chunk.size(), 16) + "\r\n" + chunk + "\r\n");
        safeClient->flush();
    });

    connect(reply, &QNetworkReply::finished, this,
            [this, reply, safeClient, sendHeadersIfNeeded, capturedResp, timer, route, model, safeReqForLog]() {
        if (safeClient) {
            sendHeadersIfNeeded();
            safeClient->write("0\r\n\r\n");
            safeClient->flush();
            safeClient->disconnectFromHost();
        }

        const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const qint64 elapsedMs = timer->elapsed();
        const QDateTime now = QDateTime::currentDateTime();

        ParsedResponse parsed = parseResponseBody(*capturedResp);
        parsed.fullText = guard_.redactText(parsed.fullText);
        const QByteArray safeRawResp = guard_.redactBytes(*capturedResp);

        const qint64 savedId = saveTraceToDb(
            now.toString(Qt::ISODate), route.agentId, route.backendName, model,
            route.upstreamPath, statusCode, elapsedMs, parsed, safeReqForLog, safeRawResp
        );

        if (savedId > 0) {
            emit traceSaved(savedId, route.agentId, route.backendName);
        }

        if (reply->error() == QNetworkReply::NoError || !capturedResp->isEmpty()) {
            const double tokPerSec = (parsed.completionTokens > 0 && elapsedMs > 0)
                                         ? (static_cast<double>(parsed.completionTokens) * 1000.0 / static_cast<double>(elapsedMs))
                                         : 0.0;

            QString summary = QString("#%1 | %2ms | in:%3 out:%4")
                                  .arg(savedId).arg(elapsedMs)
                                  .arg(parsed.promptTokens).arg(parsed.completionTokens);
            if (tokPerSec > 0.0) summary += QString(" | %1 tok/s").arg(tokPerSec, 0, 'f', 1);
            if (!parsed.toolCalls.isEmpty()) summary += " | tools=[" + parsed.toolCalls.join(", ") + "]";
            if (!parsed.fullText.isEmpty()) summary += " | \"" + parsed.fullText.left(150).replace('\n', ' ') + "\"";

            emit traceCaptured(now.toString("HH:mm:ss"), route.agentId, "res:" + route.backendName, summary);
        } else {
            emit traceCaptured(now.toString("HH:mm:ss"), route.agentId, "err:" + route.backendName, reply->errorString());
        }
        reply->deleteLater();
    });
}

QString LlmProxyServer::extractModel(const QByteArray& reqBody) {
    const QJsonDocument doc = QJsonDocument::fromJson(reqBody);
    return doc.isObject() ? doc.object().value("model").toString("unknown") : "unknown";
}

QString LlmProxyServer::summarizeRequest(const QString& backend, const QString& path, const QByteArray& body) {
    const QJsonDocument doc = QJsonDocument::fromJson(body);
    if (!doc.isObject()) return QString("[%1] %2 (%3 bytes)").arg(backend, path).arg(body.size());

    const QJsonObject obj = doc.object();
    const QString model = obj.value("model").toString("unknown");
    QString preview;

    if (obj.contains("messages") && obj["messages"].isArray()) {
        const QJsonArray msgs = obj["messages"].toArray();
        if (!msgs.isEmpty()) {
            preview = msgs.last().toObject().value("content").toString().left(140).replace('\n', ' ');
        }
    } else if (obj.contains("prompt")) {
        preview = obj.value("prompt").toString().left(140).replace('\n', ' ');
    }

    return QString("[%1] model=%2 | prompt=\"%3\"").arg(backend, model, preview);
}

LlmProxyServer::ParsedResponse LlmProxyServer::parseResponseBody(const QByteArray& body) {
    ParsedResponse res;

    auto extractObj = [&](const QJsonObject& obj) {
        if (obj.contains("choices") && obj["choices"].isArray()) {
            for (const auto& cVal : obj["choices"].toArray()) {
                const QJsonObject c = cVal.toObject();
                const QJsonObject msg = c.contains("delta") ? c["delta"].toObject() : c["message"].toObject();
                res.fullText += msg.value("content").toString();

                for (const auto& tcVal : msg.value("tool_calls").toArray()) {
                    const QString fn = tcVal.toObject().value("function").toObject().value("name").toString();
                    if (!fn.isEmpty()) res.toolCalls << fn;
                }
            }
            if (obj.contains("usage") && obj["usage"].isObject()) {
                const QJsonObject u = obj["usage"].toObject();
                res.promptTokens = u.value("prompt_tokens").toInt(res.promptTokens);
                res.completionTokens = u.value("completion_tokens").toInt(res.completionTokens);
            }
        }
        if (obj.contains("message") && obj["message"].isObject()) {
            const QJsonObject msg = obj["message"].toObject();
            res.fullText += msg.value("content").toString();
            for (const auto& tcVal : msg.value("tool_calls").toArray()) {
                const QString fn = tcVal.toObject().value("function").toObject().value("name").toString();
                if (!fn.isEmpty()) res.toolCalls << fn;
            }
        } else if (obj.contains("response")) {
            res.fullText += obj.value("response").toString();
        }
        if (obj.contains("prompt_eval_count")) res.promptTokens = obj["prompt_eval_count"].toInt();
        if (obj.contains("eval_count")) res.completionTokens = obj["eval_count"].toInt();
    };

    for (QByteArray line : body.split('\n')) {
        line = line.trimmed();
        if (line.isEmpty() || line == "data: [DONE]") continue;
        if (line.startsWith("data: ")) line = line.mid(6);

        const QJsonDocument d = QJsonDocument::fromJson(line);
        if (d.isObject()) extractObj(d.object());
    }

    res.toolCalls.removeDuplicates();
    return res;
}

qint64 LlmProxyServer::saveTraceToDb(const QString& isoTs, const QString& agentId,
                                     const QString& backend, const QString& model,
                                     const QString& path, int statusCode, qint64 elapsedMs,
                                     const ParsedResponse& parsed, const QByteArray& reqBody,
                                     const QByteArray& rawResp) {
    if (!db_.isOpen()) return -1;

    QSqlQuery q(db_);
    q.prepare(R"sql(
        INSERT INTO llm_traces (
            ts, agent_id, backend, model, path, status_code, elapsed_ms,
            prompt_tokens, completion_tokens, tool_calls,
            request_json, response_text, raw_response
        ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
    )sql");
    q.addBindValue(isoTs);
    q.addBindValue(agentId);
    q.addBindValue(backend);
    q.addBindValue(model);
    q.addBindValue(path);
    q.addBindValue(statusCode);
    q.addBindValue(elapsedMs);
    q.addBindValue(parsed.promptTokens);
    q.addBindValue(parsed.completionTokens);
    q.addBindValue(parsed.toolCalls.join(", "));
    q.addBindValue(QString::fromUtf8(reqBody));
    q.addBindValue(parsed.fullText);
    q.addBindValue(QString::fromUtf8(rawResp));

    if (!q.exec()) return -1;
    return q.lastInsertId().toLongLong();
}
