#include "StatsExporter.hpp"

#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringConverter>
#include <QTextStream>

ExportResult StatsExporter::exportToFile(const QString& dbPath,
                                         const QString& outputPath,
                                         Format format,
                                         int daysBack) {
    ExportResult res;
    QVector<AgentStatsRow> rows;

    if (!fetchStats(dbPath, daysBack, rows, res.errorMessage)) return res;

    bool written = false;
    if (format == Format::Csv) written = writeCsv(outputPath, rows, res.errorMessage);
    else if (format == Format::Json) written = writeJson(outputPath, rows, daysBack, res.errorMessage);
    else written = writeMarkdown(outputPath, rows, daysBack, res.errorMessage);

    res.ok = written;
    res.rowCount = rows.size();
    return res;
}

bool StatsExporter::fetchStats(const QString& dbPath, int daysBack,
                               QVector<AgentStatsRow>& outRows, QString& outError) {
    const QString connName = "stats_export_ro_db";
    bool success = false;

    {
        QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connName);
        db.setDatabaseName(dbPath);
        db.setConnectOptions("QSQLITE_OPEN_READONLY");

        if (!db.open()) {
            outError = "Failed to open SQLite database: " + db.lastError().text();
        } else {
            QSqlQuery q(db);
            q.exec("PRAGMA busy_timeout = 3000;");

            QString sql = R"sql(
                SELECT
                    agent_id,
                    backend,
                    COALESCE(model, 'unknown') AS model,
                    COUNT(*) AS req_count,
                    SUM(CASE WHEN status_code >= 400 OR status_code = 0 THEN 1 ELSE 0 END) AS err_count,
                    COALESCE(SUM(prompt_tokens), 0) AS sum_prompt,
                    COALESCE(SUM(completion_tokens), 0) AS sum_completion,
                    COALESCE(SUM(prompt_tokens + completion_tokens), 0) AS sum_total,
                    ROUND(AVG(elapsed_ms), 1) AS avg_ms,
                    ROUND(AVG(CASE WHEN completion_tokens > 0 AND elapsed_ms > 0
                                   THEN (completion_tokens * 1000.0 / elapsed_ms) END), 1) AS avg_tps,
                    COALESCE(MIN(elapsed_ms), 0) AS min_ms,
                    COALESCE(MAX(elapsed_ms), 0) AS max_ms,
                    MAX(ts) AS last_ts
                FROM llm_traces
            )sql";

            if (daysBack > 0) sql += " WHERE ts >= ? ";
            sql += " GROUP BY agent_id, backend, model ORDER BY sum_total DESC;";

            q.prepare(sql);
            if (daysBack > 0) {
                q.addBindValue(QDateTime::currentDateTime().addDays(-daysBack).toString(Qt::ISODate));
            }

            if (!q.exec()) {
                outError = "Query failed: " + q.lastError().text();
            } else {
                while (q.next()) {
                    AgentStatsRow r;
                    r.agentId = q.value(0).toString();
                    r.backend = q.value(1).toString();
                    r.model = q.value(2).toString();
                    r.requestCount = q.value(3).toLongLong();
                    r.errorCount = q.value(4).toLongLong();
                    r.promptTokens = q.value(5).toLongLong();
                    r.completionTokens = q.value(6).toLongLong();
                    r.totalTokens = q.value(7).toLongLong();
                    r.avgElapsedMs = q.value(8).toDouble();
                    r.avgTokPerSec = q.value(9).toDouble();
                    r.minElapsedMs = q.value(10).toLongLong();
                    r.maxElapsedMs = q.value(11).toLongLong();
                    r.lastActivity = q.value(12).toString();
                    outRows.push_back(std::move(r));
                }
                success = true;
            }
            db.close();
        }
    }

    QSqlDatabase::removeDatabase(connName);
    return success;
}

QString StatsExporter::escapeCsv(const QString& field) {
    if (!field.contains(',') && !field.contains('"') && !field.contains('\n')) return field;
    QString escaped = field;
    escaped.replace('"', "\"\"");
    return '"' + escaped + '"';
}

bool StatsExporter::writeCsv(const QString& outputPath, const QVector<AgentStatsRow>& rows, QString& outError) {
    QFile file(outputPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        outError = "Cannot create file: " + file.errorString();
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out.setGenerateByteOrderMark(true);

    out << "agent_id,backend,model,requests,errors,prompt_tokens,completion_tokens,"
           "total_tokens,avg_elapsed_ms,avg_tok_per_sec,min_elapsed_ms,max_elapsed_ms,last_activity\n";

    for (const auto& r : rows) {
        out << escapeCsv(r.agentId) << ','
            << escapeCsv(r.backend) << ','
            << escapeCsv(r.model) << ','
            << r.requestCount << ','
            << r.errorCount << ','
            << r.promptTokens << ','
            << r.completionTokens << ','
            << r.totalTokens << ','
            << QString::number(r.avgElapsedMs, 'f', 1) << ','
            << QString::number(r.avgTokPerSec, 'f', 1) << ','
            << r.minElapsedMs << ','
            << r.maxElapsedMs << ','
            << escapeCsv(r.lastActivity) << '\n';
    }
    return true;
}

bool StatsExporter::writeJson(const QString& outputPath, const QVector<AgentStatsRow>& rows,
                              int daysBack, QString& outError) {
    QFile file(outputPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        outError = "Cannot create file: " + file.errorString();
        return false;
    }

    qint64 grandRequests = 0, grandTokens = 0;
    QJsonArray agentsArr;

    for (const auto& r : rows) {
        grandRequests += r.requestCount;
        grandTokens += r.totalTokens;

        QJsonObject obj;
        obj["agent_id"] = r.agentId;
        obj["backend"] = r.backend;
        obj["model"] = r.model;
        obj["requests"] = r.requestCount;
        obj["errors"] = r.errorCount;
        obj["prompt_tokens"] = r.promptTokens;
        obj["completion_tokens"] = r.completionTokens;
        obj["total_tokens"] = r.totalTokens;
        obj["avg_elapsed_ms"] = r.avgElapsedMs;
        obj["avg_tok_per_sec"] = r.avgTokPerSec;
        obj["min_elapsed_ms"] = r.minElapsedMs;
        obj["max_elapsed_ms"] = r.maxElapsedMs;
        obj["last_activity"] = r.lastActivity;
        agentsArr.append(obj);
    }

    QJsonObject root;
    root["generated_at"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    root["scope_days"] = (daysBack > 0) ? QJsonValue(daysBack) : QJsonValue("all_time");
    root["total_requests"] = grandRequests;
    root["total_tokens"] = grandTokens;
    root["author"] = "The Hackers | Ali Al-Kazaly (علي عاصف) – aLi GeNiUs";
    root["channel"] = "https://www.youtube.com/@aLiGeNiUs.TheHackers";
    root["agents"] = agentsArr;

    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return true;
}

bool StatsExporter::writeMarkdown(const QString& outputPath, const QVector<AgentStatsRow>& rows,
                                  int daysBack, QString& outError) {
    QFile file(outputPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        outError = "Cannot create file: " + file.errorString();
        return false;
    }

    qint64 grandReqs = 0, grandErrs = 0, grandTokens = 0;
    for (const auto& r : rows) {
        grandReqs += r.requestCount;
        grandErrs += r.errorCount;
        grandTokens += r.totalTokens;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    out << "# AI Agents Telemetry & Performance Report\n\n";
    out << "- **Generated At:** `" << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss") << "`\n";
    out << "- **Scope:** " << (daysBack > 0 ? QString("Last %1 days").arg(daysBack) : "All Time") << "\n";
    out << "- **Total Requests:** **" << grandReqs << "** (Errors: " << grandErrs << ")\n";
    out << "- **Total Tokens:** **" << grandTokens << "**\n\n";

    out << "| Agent | Backend | Model | Requests | Errors | Total Tokens | Avg Latency (ms) | Speed (tok/s) | Last Activity |\n";
    out << "| :--- | :--- | :--- | ---: | ---: | ---: | ---: | ---: | :--- |\n";

    for (const auto& r : rows) {
        out << "| `" << r.agentId << "` | " << r.backend << " | `" << r.model << "` | "
            << r.requestCount << " | " << r.errorCount << " | " << r.totalTokens << " | "
            << QString::number(r.avgElapsedMs, 'f', 1) << " | "
            << QString::number(r.avgTokPerSec, 'f', 1) << " | "
            << r.lastActivity << " |\n";
    }

    out << "\n---\n\n";
    out << "© 2027 The Hackers | Ali Al-Kazaly (علي عاصف) – aLi GeNiUs  \n";
    out << "🔗 https://www.youtube.com/@aLiGeNiUs.TheHackers\n";
    return true;
}
