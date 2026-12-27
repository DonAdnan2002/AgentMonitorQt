#include "LogHighlighter.hpp"
#include "ThemeManager.hpp"

LogHighlighter::LogHighlighter(QTextDocument* parent, bool darkMode)
    : QSyntaxHighlighter(parent) {
    rebuildRules(darkMode);
}

void LogHighlighter::setDarkMode(bool darkMode) {
    rebuildRules(darkMode);
    rehighlight();
}

void LogHighlighter::rebuildRules(bool darkMode) {
    rules_.clear();
    const ThemeColors c = ThemeManager::colors(darkMode);

    auto addRule = [&](const QString& regex, const QColor& color, bool bold = false) {
        QTextCharFormat fmt;
        fmt.setForeground(color);
        if (bold) fmt.setFontWeight(QFont::Bold);
        rules_.push_back(Rule{QRegularExpression(regex), fmt});
    };

    addRule(R"rx(\[\d{2}:\d{2}:\d{2}\])rx", c.timestamp, false);
    addRule(R"rx(\[(?!\d{2}:\d{2}:\d{2}|ALERT|DB|GUARD|CLOUD)[^\]]+\])rx", c.agentTag, true);
    addRule(R"rx(\(REQ:[^)]+\))rx", c.reqTag, true);
    addRule(R"rx(\((RES:[^)]+|INFO|CLOUD)\))rx", c.resTag, true);
    addRule(R"rx((\(ERR:[^)]+\)|\[ALERT\]|\[GUARD\]))rx", c.errTag, true);
    addRule(R"rx((\[DB\]|\[CLOUD\]))rx", c.dbTag, true);
    addRule(R"rx((model=[^\s|]+|tools=\[[^\]]+\]|#\d+|\d+(\.\d+)?\s*tok/s|\[REDACTED[^\]]*\]))rx", c.keyHighlight, true);
}

void LogHighlighter::highlightBlock(const QString& text) {
    for (const auto& rule : rules_) {
        auto it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            const auto match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }
}
