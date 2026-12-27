#include "ProcMonitor.hpp"

#include <algorithm>
#include <cctype>
#include <csignal>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <unistd.h>

namespace fs = std::filesystem;

ProcMonitor::ProcMonitor(QStringList keywords, QStringList ignoreKeywords)
    : keywords_(std::move(keywords)),
      ignoreKeywords_(std::move(ignoreKeywords)),
      lastScanTime_(std::chrono::steady_clock::now()),
      clkTck_(sysconf(_SC_CLK_TCK)) {
    if (clkTck_ <= 0) clkTck_ = 100;
}

void ProcMonitor::setFilters(QStringList keywords, QStringList ignoreKeywords) {
    keywords_ = std::move(keywords);
    ignoreKeywords_ = std::move(ignoreKeywords);
}

QString ProcMonitor::readCmdline(int pid) {
    std::ifstream file("/proc/" + std::to_string(pid) + "/cmdline", std::ios::binary);
    if (!file.is_open()) return {};

    std::string raw((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    for (char& c : raw) {
        if (c == '\0') c = ' ';
    }
    return QString::fromStdString(raw).trimmed();
}

double ProcMonitor::readRamMb(int pid) {
    std::ifstream file("/proc/" + std::to_string(pid) + "/status");
    if (!file.is_open()) return 0.0;

    std::string line;
    while (std::getline(file, line)) {
        if (line.rfind("VmRSS:", 0) == 0) {
            std::istringstream iss(line.substr(6));
            unsigned long long kb = 0;
            iss >> kb;
            return static_cast<double>(kb) / 1024.0;
        }
    }
    return 0.0;
}

bool ProcMonitor::readCpuTicks(int pid, QString& outComm, unsigned long long& outTicks) {
    std::ifstream file("/proc/" + std::to_string(pid) + "/stat");
    if (!file.is_open()) return false;

    std::string line;
    if (!std::getline(file, line)) return false;

    const auto openParen = line.find('(');
    const auto closeParen = line.rfind(')');
    if (openParen == std::string::npos || closeParen == std::string::npos || closeParen <= openParen) {
        return false;
    }

    outComm = QString::fromStdString(line.substr(openParen + 1, closeParen - openParen - 1));
    if (closeParen + 2 >= line.size()) return false;

    std::istringstream iss(line.substr(closeParen + 2));
    std::string token;
    unsigned long long utime = 0, stime = 0;

    for (int i = 0; i <= 12 && (iss >> token); ++i) {
        try {
            if (i == 11) utime = std::stoull(token);
            if (i == 12) stime = std::stoull(token);
        } catch (...) {
            return false;
        }
    }
    outTicks = utime + stime;
    return true;
}

QVector<AgentProcess> ProcMonitor::scan() {
    QVector<AgentProcess> results;
    const auto now = std::chrono::steady_clock::now();
    double elapsedSec = std::chrono::duration<double>(now - lastScanTime_).count();
    if (elapsedSec <= 0.0) elapsedSec = 1.0;

    std::unordered_map<int, unsigned long long> currentTicks;
    const int selfPid = getpid();

    std::error_code ec;
    for (const auto& entry : fs::directory_iterator("/proc", ec)) {
        if (ec) break;
        if (!entry.is_directory(ec)) continue;

        const std::string dirName = entry.path().filename().string();
        if (dirName.empty() || !std::all_of(dirName.begin(), dirName.end(),
                                            [](unsigned char ch) { return std::isdigit(ch) != 0; })) {
            continue;
        }

        int pid = 0;
        try {
            pid = std::stoi(dirName);
        } catch (...) {
            continue;
        }
        if (pid == selfPid) continue;

        const QString cmdline = readCmdline(pid);
        QString comm;
        unsigned long long ticks = 0;
        if (!readCpuTicks(pid, comm, ticks)) continue;

        const QString searchable = (cmdline.isEmpty() ? comm : (comm + " " + cmdline)).toLower();

        const bool ignored = std::any_of(ignoreKeywords_.begin(), ignoreKeywords_.end(), [&](const QString& ig) {
            return !ig.isEmpty() && searchable.contains(ig, Qt::CaseInsensitive);
        });
        if (ignored) continue;

        const bool matched = std::any_of(keywords_.begin(), keywords_.end(), [&](const QString& k) {
            return !k.isEmpty() && searchable.contains(k, Qt::CaseInsensitive);
        });
        if (!matched) continue;

        double cpuPct = 0.0;
        if (auto it = prevCpuTicks_.find(pid); it != prevCpuTicks_.end() && ticks >= it->second) {
            const double deltaSec = static_cast<double>(ticks - it->second) / static_cast<double>(clkTck_);
            cpuPct = (deltaSec / elapsedSec) * 100.0;
        }
        currentTicks[pid] = ticks;

        results.push_back(AgentProcess{
            pid,
            comm,
            cmdline.isEmpty() ? comm : cmdline,
            cpuPct,
            readRamMb(pid)
        });
    }

    prevCpuTicks_ = std::move(currentTicks);
    lastScanTime_ = now;
    return results;
}

bool ProcMonitor::terminateProcess(int pid) {
    return ::kill(pid, SIGTERM) == 0;
}
