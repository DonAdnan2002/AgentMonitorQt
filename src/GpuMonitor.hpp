#pragma once

#include <QObject>
#include <QProcess>
#include <QString>

struct GpuTelemetry {
    bool available = false;
    QString name;
    int vramUsedMb = 0;
    int vramTotalMb = 0;
    int utilizationPct = 0;
    int tempC = 0;
};

class GpuMonitor : public QObject {
    Q_OBJECT
public:
    explicit GpuMonitor(QObject* parent = nullptr);
    void poll();

signals:
    void telemetryUpdated(const GpuTelemetry& info);

private slots:
    void onProcessFinished(int exitCode, QProcess::ExitStatus status);
    void onProcessError(QProcess::ProcessError error);

private:
    QProcess proc_;
    bool disabled_ = false;
};
