#include "EventServer.hpp"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSqlQuery>
#include <QTcpSocket>
#include <memory>

EventServer::EventServer(QObject* parent) : QObject(parent) {
    connect(&server_, &QTcpServer::newConnection, this, &EventServer::onNewConnection);
}

EventServer::~EventServer() {
    if (db_.isOpen()) db_.close();
}

void EventServer::setAuthToken(const QString& token) {
    authToken_ = token.trimmed();
}

bool EventServer::initDatabase(const QString& dbPath) {
    const QString connName = "event_server_db";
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

    return q.exec(R"sql(
        CREATE TABLE IF NOT EXISTS events (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            ts TEXT,
            agent_id TEXT,
            event_type TEXT,
            payload TEXT
        )
    )sql");
}

bool EventServer::start(quint16 port, const QString& dbPath) {
    if (!initDatabase(dbPath)) return false;
    return server_.listen(QHostAddress::LocalHost, port);
}

bool EventServer::isAuthorized(const QByteArray& rawHeaders) const {
    if (authToken_.isEmpty()) return true;

    const QList<QByteArray> lines = rawHeaders.split('\n');
    for (int i = 1; i < lines.size(); ++i) {
        const QByteArray line = lines[i].trimmed();
        const int colon = line.indexOf(':');
        if (colon == -1) continue;
        const QByteArray key = line.left(colon).trimmed().toLower();
        const QByteArray val = line.mid(colon + 1).trimmed();

        if (key == "x-monitor-token" && QString::fromUtf8(val) == authToken_) return true;
        if (key == "authorization" && val.startsWith("Bearer ") &&
            QString::fromUtf8(val.mid(7).trimmed()) == authToken_) {
            return true;
        }
    }
    return false;
}

void EventServer::onNewConnection() {
    while (auto* socket = server_.nextPendingConnection()) {
        auto buffer = std::make_shared<QByteArray>();
        auto handled = std::make_shared<bool>(false);

        connect(socket, &QTcpSocket::readyRead, this, [this, socket, buffer, handled]() {
            if (*handled) return;
            buffer->append(socket->readAll());
            const int headerEnd = buffer->indexOf("\r\n\r\n");
            if (headerEnd == -1) return;

            int contentLen = 0;
            const QByteArray headers = buffer->left(headerEnd).toLower();
            const int clPos = headers.indexOf("content-length:");
            if (clPos != -1) {
                const int lineEnd = headers.indexOf("\r\n", clPos);
                const QByteArray val = (lineEnd == -1)
                                           ? headers.mid(clPos + 15).trimmed()
                                           : headers.mid(clPos + 15, lineEnd - (clPos + 15)).trimmed();
                contentLen = val.toInt();
            }

            if (buffer->size() >= headerEnd + 4 + contentLen) {
                *handled = true;
                handleHttpRequest(socket, *buffer);
                socket->disconnectFromHost();
            }
        });
        connect(socket, &QTcpSocket::disconnected, socket, &QTcpSocket::deleteLater);
    }
}

void EventServer::handleHttpRequest(QTcpSocket* socket, const QByteArray& rawRequest) {
    const int headerEnd = rawRequest.indexOf("\r\n\r\n");
    const QByteArray rawHeaders = rawRequest.left(headerEnd);
    const QByteArray body = rawRequest.mid(headerEnd + 4);

    const QList<QByteArray> headerLines = rawHeaders.split('\n');
    if (headerLines.isEmpty()) return;

    const QList<QByteArray> reqLine = headerLines[0].trimmed().split(' ');
    if (reqLine.size() < 2) return;

    const QByteArray method = reqLine[0].toUpper();
    const QString path = QString::fromUtf8(reqLine[1]);

    if (method == "GET" && path == "/health") {
        const QByteArray resp = R"json({"status":"ok","version":"1.0.0"})json";
        socket->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: " +
                      QByteArray::number(resp.size()) + "\r\n\r\n" + resp);
        return;
    }

    if (!isAuthorized(rawHeaders)) {
        socket->write("HTTP/1.1 401 Unauthorized\r\nContent-Length: 12\r\n\r\nUnauthorized");
        return;
    }

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(body, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        socket->write("HTTP/1.1 400 Bad Request\r\nContent-Length: 12\r\n\r\nInvalid JSON");
        return;
    }

    const QJsonObject obj = doc.object();

    if (path == "/heartbeat") {
        RemoteAgentInfo info;
        info.agentId = obj.value("agent_id").toString("cloud-agent");
        info.platform = obj.value("platform").toString("Cloud");
        info.host = obj.value("host").toString("");
        info.cpuPercent = obj.value("cpu_percent").toDouble(0.0);
        info.ramMb = obj.value("ram_mb").toDouble(0.0);
        info.gpuVramMb = obj.value("gpu_vram_mb").toDouble(0.0);
        info.status = obj.value("status").toString("running");
        info.task = obj.value("task").toString("");
        info.lastSeenEpoch = QDateTime::currentSecsSinceEpoch();

        emit heartbeatReceived(info);
        socket->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 15\r\n\r\n{\"status\":\"ok\"}");
        return;
    }

    if (path == "/event") {
        const QString ts = QDateTime::currentDateTime().toString("HH:mm:ss");
        const QString agentId = obj.value("agent_id").toString("unknown");
        const QString type = obj.value("type").toString("info");
        const QString content = obj.value("content").toString("");

        QSqlQuery q(db_);
        q.prepare("INSERT INTO events (ts, agent_id, event_type, payload) VALUES (?, ?, ?, ?)");
        q.addBindValue(ts);
        q.addBindValue(agentId);
        q.addBindValue(type);
        q.addBindValue(content);
        q.exec();

        emit eventReceived(ts, agentId, type, content);
        socket->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 15\r\n\r\n{\"status\":\"ok\"}");
        return;
    }

    socket->write("HTTP/1.1 404 Not Found\r\nContent-Length: 9\r\n\r\nNot Found");
}
