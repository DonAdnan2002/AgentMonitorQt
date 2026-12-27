#include "SecurityGuard.hpp"

#include <QCryptographicHash>
#include <QDateTime>

SecurityGuard::SecurityGuard() {
    auto addRule = [&](const QString& pattern, const QString& repl) {
        rules_.push_back(RedactRule{QRegularExpression(pattern), repl});
    };

    addRule(R"rx(Bearer\s+[A-Za-z0-9\-._~+/]+=*)rx", "Bearer [REDACTED_TOKEN]");
    addRule(R"rx(\beyJ[A-Za-z0-9_-]{8,}\.eyJ[A-Za-z0-9_-]{8,}\.[A-Za-z0-9_-]{8,}\b)rx", "[REDACTED_JWT]");
    addRule(R"rx(\bsk-(?:proj-|ant-)?[A-Za-z0-9_-]{20,}\b)rx", "[REDACTED_API_KEY]");
    addRule(R"rx(\bxai-[A-Za-z0-9_-]{20,}\b)rx", "[REDACTED_XAI_KEY]");
    addRule(R"rx(\bgsk_[A-Za-z0-9_-]{20,}\b)rx", "[REDACTED_GROQ_KEY]");
    addRule(R"rx(\bhf_[A-Za-z0-9]{20,}\b)rx", "[REDACTED_HF_TOKEN]");
    addRule(R"rx(\b(?:ghp|gho|ghu|ghs)_[A-Za-z0-9]{20,}\b)rx", "[REDACTED_GH_TOKEN]");
    addRule(R"rx(\bgithub_pat_[A-Za-z0-9_]{20,}\b)rx", "[REDACTED_GH_PAT]");
    addRule(R"rx(\bAKIA[0-9A-Z]{16}\b)rx", "[REDACTED_AWS_KEY]");
    addRule(R"rx(\bAIza[0-9A-Za-z\-_]{35}\b)rx", "[REDACTED_GOOGLE_KEY]");
    addRule(R"rx(("(?:api_key|apikey|secret|password|access_token|private_key)"\s*:\s*")([^"]{6,})("))rx",
            R"rx(\1[REDACTED_SECRET]\3)rx");
}

void SecurityGuard::configure(bool redactSecrets, int loopThreshold, int loopWindowSec, bool blockLoops) {
    redactSecrets_ = redactSecrets;
    loopThreshold_ = loopThreshold;
    loopWindowSec_ = (loopWindowSec > 5) ? loopWindowSec : 60;
    blockLoops_ = blockLoops;
}

QString SecurityGuard::redactText(const QString& input) const {
    if (!redactSecrets_ || input.isEmpty()) return input;
    QString out = input;
    for (const auto& r : rules_) {
        out.replace(r.regex, r.replacement);
    }
    return out;
}

QByteArray SecurityGuard::redactBytes(const QByteArray& input) const {
    if (!redactSecrets_ || input.isEmpty()) return input;
    return redactText(QString::fromUtf8(input)).toUtf8();
}

LoopCheckResult SecurityGuard::recordAndCheckLoop(const QString& agentId, const QString& model,
                                                  const QByteArray& reqBody) {
    LoopCheckResult res;
    if (loopThreshold_ <= 1 || reqBody.isEmpty()) return res;

    const qint64 nowSec = QDateTime::currentSecsSinceEpoch();
    const qint64 cutoff = nowSec - loopWindowSec_;

    QCryptographicHash hasher(QCryptographicHash::Sha256);
    hasher.addData(model.toUtf8());
    hasher.addData("|");
    hasher.addData(reqBody);
    const QByteArray digest = hasher.result();

    auto& dq = history_[agentId];
    while (!dq.empty() && dq.front().epochSec < cutoff) {
        dq.pop_front();
    }

    dq.push_back(RequestFingerprint{nowSec, digest});
    if (dq.size() > 64) dq.pop_front();

    int matches = 0;
    for (const auto& fp : dq) {
        if (fp.hash == digest) ++matches;
    }

    res.repeatCount = matches;
    res.loopDetected = (matches >= loopThreshold_);
    return res;
}
