#pragma once

#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QStringList>

class AgentConnectDialog : public QDialog {
    Q_OBJECT
public:
    explicit AgentConnectDialog(const QStringList& backends, const QString& cloudToken,
                                const QString& langCode, QWidget* parent = nullptr);

private slots:
    void regenerateSnippet();
    void copySnippet();

private:
    QString cloudToken_;
    QString langCode_;
    QComboBox* presetCombo_ = nullptr;
    QComboBox* backendCombo_ = nullptr;
    QLineEdit* agentNameEdit_ = nullptr;
    QLineEdit* tunnelUrlEdit_ = nullptr;
    QPlainTextEdit* snippetView_ = nullptr;
    QLabel* copyFeedback_ = nullptr;
};
