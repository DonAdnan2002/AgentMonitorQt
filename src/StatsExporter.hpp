#pragma once

#include <QString>
#include <QVector>

struct AgentStatsRow {
    QString agentId;
    QString backend;
    QString model;
    qint64 requestCount = 0;
    qint64 errorCount = 0;
    qint64 promptTokens = 0;
    qint64 completionTokens = 0;
    qint64 totalTokens = 0;
    double avgElapsedMs = 0.0;
    double avgTokPerSec = 0.0;
    qint64 minElapsedMs = 0;
    qint64 maxElapsedMs = 0;
    QString lastActivity;
};

struct ExportResult {
    bool ok = false;
    int rowCount = 0;
    QString errorMessage;
};

class StatsExporter {
public:
    enum class Format { Csv, Json, Markdown };

    static ExportResult exportToFile(const QString& dbPath,
                                     const QString& outputPath,
                                     Format format,
                                     int daysBack = 0);

private:
    static bool fetchStats(const QString& dbPath, int daysBack,
                           QVector<AgentStatsRow>& outRows, QString& outError);
    static bool writeCsv(const QString& outputPath, const QVector<AgentStatsRow>& rows, QString& outError);
    static bool writeJson(const QString& outputPath, const QVector<AgentStatsRow>& rows,
                          int daysBack, QString& outError);
    static bool writeMarkdown(const QString& outputPath, const QVector<AgentStatsRow>& rows,
                              int daysBack, QString& outError);
    static QString escapeCsv(const QString& field);
};
