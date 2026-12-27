#include "DbRetentionManager.hpp"

#include <QDateTime>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QThread>

DbRetentionManager::DbRetentionManager(QString dbPath, RetentionPolicy policy, QObject* parent)
    : QObject(parent), dbPath_(std::move(dbPath)), policy_(policy) {
    connect(&timer_, &QTimer::timeout, this, &DbRetentionManager::runNow);
}

void DbRetentionManager::updatePolicy(RetentionPolicy policy) {
    policy_ = policy;
}

void DbRetentionManager::start() {
    timer_.start(policy_.intervalHours * 60 * 60 * 1000);
    QTimer::singleShot(10000, this, &DbRetentionManager::runNow);
}

void DbRetentionManager::runNow() {
    if (running_.exchange(true)) return;

    const QString dbPath = dbPath_;
    const RetentionPolicy policy = policy_;

    auto* worker = QThread::create([this, dbPath, policy]() {
        int totalPruned = 0;
        int totalDeleted = 0;
        const QString connName = "retention_worker_db";

        {
            QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", connName);
            db.setDatabaseName(dbPath);

            if (db.open()) {
                QSqlQuery q(db);
                q.exec("PRAGMA busy_timeout = 5000;");

                if (policy.pruneRawAfterDays > 0) {
                    const QString pruneCutoff =
                        QDateTime::currentDateTime().addDays(-policy.pruneRawAfterDays).toString(Qt::ISODate);

                    while (true) {
                        QSqlQuery upd(db);
                        upd.prepare(R"sql(
                            UPDATE llm_traces
                            SET raw_response = NULL, request_json = NULL
                            WHERE id IN (
                                SELECT id FROM llm_traces
                                WHERE ts < ?
                                  AND (raw_response IS NOT NULL OR request_json IS NOT NULL)
                                LIMIT ?
                            )
                        )sql");
                        upd.addBindValue(pruneCutoff);
                        upd.addBindValue(policy.batchSize);

                        if (!upd.exec() || upd.numRowsAffected() <= 0) break;
                        totalPruned += upd.numRowsAffected();
                        QThread::msleep(20);
                    }
                }

                if (policy.deleteRowsAfterDays > 0) {
                    const QString deleteCutoff =
                        QDateTime::currentDateTime().addDays(-policy.deleteRowsAfterDays).toString(Qt::ISODate);

                    while (true) {
                        QSqlQuery del(db);
                        del.prepare(R"sql(
                            DELETE FROM llm_traces
                            WHERE id IN (
                                SELECT id FROM llm_traces WHERE ts < ? LIMIT ?
                            )
                        )sql");
                        del.addBindValue(deleteCutoff);
                        del.addBindValue(policy.batchSize);

                        if (!del.exec() || del.numRowsAffected() <= 0) break;
                        totalDeleted += del.numRowsAffected();
                        QThread::msleep(20);
                    }
                }

                if (totalPruned > 0 || totalDeleted > 0) {
                    q.exec("PRAGMA incremental_vacuum(500);");
                    q.exec("PRAGMA wal_checkpoint(TRUNCATE);");
                    q.exec("PRAGMA optimize;");
                }

                db.close();
            }
        }

        QSqlDatabase::removeDatabase(connName);

        const qint64 sizeKb = QFileInfo(dbPath).size() / 1024;
        running_.store(false);
        emit cleanupFinished(totalPruned, totalDeleted, sizeKb);
    });

    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
}
