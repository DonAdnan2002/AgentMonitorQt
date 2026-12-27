#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <atomic>

struct RetentionPolicy {
    int pruneRawAfterDays = 7;
    int deleteRowsAfterDays = 90;
    int intervalHours = 6;
    int batchSize = 500;
};

class DbRetentionManager : public QObject {
    Q_OBJECT
public:
    explicit DbRetentionManager(QString dbPath, RetentionPolicy policy = {}, QObject* parent = nullptr);
    void updatePolicy(RetentionPolicy policy);
    void start();
    void runNow();

signals:
    void cleanupFinished(int prunedRows, int deletedRows, qint64 dbSizeKb);

private:
    QString dbPath_;
    RetentionPolicy policy_;
    QTimer timer_;
    std::atomic<bool> running_{false};
};
