#include "AgentConnectDialog.hpp"
#include "I18nManager.hpp"

#include <QApplication>
#include <QClipboard>
#include <QFontDatabase>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

AgentConnectDialog::AgentConnectDialog(const QStringList& backends, const QString& cloudToken,
                                       const QString& langCode, QWidget* parent)
    : QDialog(parent), cloudToken_(cloudToken), langCode_(I18nManager::resolveLanguage(langCode)) {
    const bool isRtl = I18nManager::isRightToLeft(langCode_);
    auto T = [&](const char* key) { return I18nManager::tr(langCode_, key); };

    setWindowTitle(T("conn_title"));
    resize(660, 490);

    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(10);

    auto* form = new QFormLayout();
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    form->setLabelAlignment(isRtl ? (Qt::AlignRight | Qt::AlignVCenter)
                                  : (Qt::AlignLeft | Qt::AlignVCenter));

    presetCombo_ = new QComboBox(this);
    presetCombo_->addItems({
        "Ollama CLI (Local)",
        "OpenCode JSON Config (Local)",
        "OpenAI-Compatible CLI / Aider / Python (Local)",
        "Grok CLI (xAI)",
        "Cloud Agent: Colab / Kaggle / RunPod (Python Telemetry)",
        "Cloudflare Tunnel (Expose :9099 for Cloud)"
    });

    agentNameEdit_ = new QLineEdit("my-agent", this);
    agentNameEdit_->setLayoutDirection(Qt::LeftToRight);

    backendCombo_ = new QComboBox(this);
    backendCombo_->setLayoutDirection(Qt::LeftToRight);
    backendCombo_->addItems(backends.isEmpty() ? QStringList{"ollama", "llama", "openai"} : backends);

    tunnelUrlEdit_ = new QLineEdit("https://YOUR-TUNNEL.trycloudflare.com", this);
    tunnelUrlEdit_->setLayoutDirection(Qt::LeftToRight);

    form->addRow(T("conn_lbl_preset"), presetCombo_);
    form->addRow(T("conn_lbl_agent"), agentNameEdit_);
    form->addRow(T("conn_lbl_backend"), backendCombo_);
    form->addRow(T("conn_lbl_tunnel"), tunnelUrlEdit_);
    layout->addLayout(form);

    snippetView_ = new QPlainTextEdit(this);
    snippetView_->setReadOnly(true);
    snippetView_->setLayoutDirection(Qt::LeftToRight);
    snippetView_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    layout->addWidget(snippetView_, 1);

    auto* btnRow = new QHBoxLayout();
    copyFeedback_ = new QLabel("", this);
    copyFeedback_->setObjectName("mutedLabel");

    auto* btnCopy = new QPushButton(T("conn_btn_copy"), this);
    btnCopy->setObjectName("primaryBtn");
    auto* btnClose = new QPushButton(T("conn_btn_close"), this);

    btnRow->addWidget(copyFeedback_);
    btnRow->addStretch();
    btnRow->addWidget(btnCopy);
    btnRow->addWidget(btnClose);
    layout->addLayout(btnRow);

    connect(presetCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &AgentConnectDialog::regenerateSnippet);
    connect(backendCombo_, &QComboBox::currentTextChanged, this, &AgentConnectDialog::regenerateSnippet);
    connect(agentNameEdit_, &QLineEdit::textChanged, this, &AgentConnectDialog::regenerateSnippet);
    connect(tunnelUrlEdit_, &QLineEdit::textChanged, this, &AgentConnectDialog::regenerateSnippet);
    connect(btnCopy, &QPushButton::clicked, this, &AgentConnectDialog::copySnippet);
    connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);

    regenerateSnippet();
}

void AgentConnectDialog::regenerateSnippet() {
    const int idx = presetCombo_->currentIndex();
    const QString agent = agentNameEdit_->text().trimmed().isEmpty() ? "my-agent" : agentNameEdit_->text().trimmed();
    const QString bk = backendCombo_->currentText().trimmed();
    const QString tunnel = tunnelUrlEdit_->text().trimmed();
    const QString tokenLine = cloudToken_.isEmpty() ? "" : cloudToken_;

    QString out;
    if (idx == 0) {
        out = "# Interactive Ollama session via AgentMonitor Proxy:\n"
              "OLLAMA_HOST=http://127.0.0.1:8888 ollama run qwen2.5:0.5b\n\n"
              "# Named agent request via curl:\n"
              "curl -s http://127.0.0.1:8888/agent/" + agent + "/" + bk + "/api/chat \\\n"
              "  -H 'Content-Type: application/json' \\\n"
              "  -d '{\"model\":\"qwen2.5:0.5b\",\"messages\":[{\"role\":\"user\",\"content\":\"Hello\"}],\"stream\":false}'";
    } else if (idx == 1) {
        out = "// ~/.config/opencode/opencode.json\n"
              "{\n"
              "  \"$schema\": \"https://opencode.ai/config.json\",\n"
              "  \"provider\": {\n"
              "    \"" + bk + "\": {\n"
              "      \"npm\": \"@ai-sdk/openai-compatible\",\n"
              "      \"name\": \"" + bk + " (via AgentMonitor)\",\n"
              "      \"options\": {\n"
              "        \"baseURL\": \"http://127.0.0.1:8888/agent/" + agent + "/" + bk + "/v1\"\n"
              "      },\n"
              "      \"models\": {\n"
              "        \"qwen2.5-coder:3b\": { \"name\": \"qwen2.5-coder:3b\" }\n"
              "      }\n"
              "    }\n"
              "  }\n"
              "}";
    } else if (idx == 2) {
        out = "export OPENAI_BASE_URL=\"http://127.0.0.1:8888/agent/" + agent + "/" + bk + "/v1\"\n"
              "export OPENAI_API_KEY=\"local-or-real-key\"\n"
              "# Launch Aider, OpenHands, LangGraph, CrewAI, or any Python SDK agent";
    } else if (idx == 3) {
        out = "# Add xai=https://api.x.ai under Settings -> Proxy Backends -> Custom Backends\n"
              "grok --base-url http://127.0.0.1:8888/agent/" + agent + "/xai";
    } else if (idx == 4) {
        out = "# Paste into your first cell on Google Colab, Kaggle, or RunPod:\n"
              "import os, time, json, socket, threading, subprocess, urllib.request\n\n"
              "MONITOR_URL = \"" + tunnel + "\"\n"
              "AGENT_ID    = \"" + agent + "\"\n"
              "PLATFORM    = \"Colab\" if \"COLAB_GPU\" in os.environ else (\"Kaggle\" if \"KAGGLE_KERNEL_RUN_TYPE\" in os.environ else (\"RunPod\" if \"RUNPOD_POD_ID\" in os.environ else \"Cloud\"))\n"
              "TOKEN       = \"" + tokenLine + "\"\n\n"
              "def _post(path, payload):\n"
              "    headers = {\"Content-Type\": \"application/json\"}\n"
              "    if TOKEN: headers[\"X-Monitor-Token\"] = TOKEN\n"
              "    req = urllib.request.Request(MONITOR_URL.rstrip('/') + path, data=json.dumps(payload).encode(), headers=headers)\n"
              "    try: urllib.request.urlopen(req, timeout=4)\n"
              "    except Exception: pass\n\n"
              "def _vram_mb():\n"
              "    try:\n"
              "        out = subprocess.check_output([\"nvidia-smi\",\"--query-gpu=memory.used\",\"--format=csv,noheader,nounits\"], text=True)\n"
              "        return float(out.strip().splitlines()[0])\n"
              "    except Exception: return 0.0\n\n"
              "def _ram_mb():\n"
              "    try:\n"
              "        with open(\"/proc/self/status\") as f:\n"
              "            for l in f:\n"
              "                if l.startswith(\"VmRSS:\"): return int(l.split()[1]) / 1024.0\n"
              "    except Exception: return 0.0\n\n"
              "def start_telemetry(task=\"running\"):\n"
              "    def loop():\n"
              "        while True:\n"
              "            _post(\"/heartbeat\", {\"agent_id\": AGENT_ID, \"platform\": PLATFORM, \"host\": socket.gethostname(),\n"
              "                                 \"cpu_percent\": round(min(100.0, os.getloadavg()[0]*10.0), 1), \"ram_mb\": round(_ram_mb(),1),\n"
              "                                 \"gpu_vram_mb\": _vram_mb(), \"status\": \"running\", \"task\": task})\n"
              "            time.sleep(5)\n"
              "    threading.Thread(target=loop, daemon=True).start()\n\n"
              "def report_event(event_type, content):\n"
              "    _post(\"/event\", {\"agent_id\": AGENT_ID, \"type\": event_type, \"content\": str(content)})\n\n"
              "start_telemetry(\"Agent active in cloud\")\n"
              "report_event(\"cloud\", f\"Connected from {PLATFORM}!\")";
    } else {
        out = "# 1. On your Ubuntu machine, open a secure tunnel to port 9099:\n"
              "cloudflared tunnel --config /dev/null --url http://127.0.0.1:9099\n\n"
              "# 2. Copy the generated https://xxxx.trycloudflare.com URL above.\n"
              "# 3. Recommended: configure X-Monitor-Token in Settings -> Security & Cloud.\n"
              "# 4. Verify tunnel health:\n"
              "curl " + tunnel + "/health";
    }

    snippetView_->setPlainText(out);
    copyFeedback_->setText("");
}

void AgentConnectDialog::copySnippet() {
    QApplication::clipboard()->setText(snippetView_->toPlainText());
    copyFeedback_->setText("✓ " + I18nManager::tr(langCode_, "conn_copied"));
}
