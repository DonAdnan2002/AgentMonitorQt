#include "GpuMonitor.hpp"

GpuMonitor::GpuMonitor(QObject* parent) : QObject(parent) {
    connect(&proc_, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &GpuMonitor::onProcessFinished);
    connect(&proc_, &QProcess::errorOccurred, this, &GpuMonitor::onProcessError);
}

void GpuMonitor::poll() {
    if (disabled_ || proc_.state() != QProcess::NotRunning) return;
    proc_.start("nvidia-smi", {
        "--query-gpu=name,memory.used,memory.total,utilization.gpu,temperature.gpu",
        "--format=csv,noheader,nounits"
    });
}

void GpuMonitor::onProcessFinished(int exitCode, QProcess::ExitStatus status) {
    GpuTelemetry info;
    if (status == QProcess::NormalExit && exitCode == 0) {
        const QString line = QString::fromUtf8(proc_.readAllStandardOutput()).split('\n').value(0).trimmed();
        const QStringList parts = line.split(',');
        if (parts.size() >= 5) {
            info.available = true;
            info.name = parts[0].trimmed();
            info.vramUsedMb = parts[1].trimmed().toInt();
            info.vramTotalMb = parts[2].trimmed().toInt();
            info.utilizationPct = parts[3].trimmed().toInt();
            info.tempC = parts[4].trimmed().toInt();
        }
    }
    emit telemetryUpdated(info);
}

void GpuMonitor::onProcessError(QProcess::ProcessError error) {
    if (error == QProcess::FailedToStart) {
        disabled_ = true;
        emit telemetryUpdated(GpuTelemetry{});
    }
}
