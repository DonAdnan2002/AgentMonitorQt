# Changelog

All notable changes to **AgentMonitorQt** are documented in this file.

## [v1.0.0-beta.1] — First Public Beta Release

### Added
- **Clean-slate 20-language C++20 / Qt6 architecture (`I18nManager`):** 100% localized UI across 20 global languages (`ar, en, zh, es, fr, de, ru, pt, hi, ja, ko, tr, it, id, fa, ur, nl, pl, vi, uk`) with instant header switching and full automatic RTL/LTR layout + QSS re-polishing.
- **Dual Modern Themes (`ThemeManager`):** Instant switching between **Obsidian Neon (Dark)** and **Nordic Daylight (Light)** with `QPainter` live RAM sparklines and syntax-highlighted logs (`LogHighlighter`).
- **Native Telemetry (`ProcMonitor` & `GpuMonitor`):** Direct Linux `/proc/<pid>` CPU% and `VmRSS` tracking with system daemon ignore filtering + asynchronous `nvidia-smi` GPU VRAM & temperature telemetry.
- **Multi-Backend Streaming Reverse Proxy (`LlmProxyServer`, `:8888`):** Unified `/agent/<agent_id>/<backend>/<path>` routing for `ollama`, `llama.cpp`, `openai`, and custom backends (`vllm`, `xai`, `openrouter`), preserving live SSE/NDJSON streaming and calculating `tok/s`.
- **Built-In Security Guard (`SecurityGuard`):** Automatic Secret Redaction (`sk-`, `xai-`, `gsk_`, `hf_`, `ghp_`, `AKIA`, `AIza`, `JWT`, `Bearer`, JSON secrets) before display/SQLite storage + SHA-256 Loop Guard with optional `HTTP 429` blocking.
- **Cloud Agent Telemetry (`EventServer`, `:9099`):** `GET /health`, `POST /heartbeat`, and `POST /event` secured by optional `X-Monitor-Token`, bundled with zero-dependency `cloud_sdk/cloud_agent_reporter.py` for Google Colab, Kaggle, RunPod, Vast.ai, and VPS.
- **Crash-Safe SQLite & Reporting (`DbRetentionManager`, `StatsExporter`, `TraceHistoryWidget`):** `WAL + synchronous=NORMAL + wal_autocheckpoint=100 + auto_vacuum=INCREMENTAL`, background raw payload pruning, full JSON inspector, and **Markdown / CSV / JSON** exports.
- **Developer UX & Packaging:** Quick Agent Connect snippet generator, Ubuntu 24.04 `.deb` CPack packaging (`build_deb.sh`), GitHub Actions CI/CD, 20 localized README guides, and PDF manual.

---

© 2027 The Hackers | Ali Al-Kazaly (علي عاصف) – aLi GeNiUs  
🔗 https://www.youtube.com/@aLiGeNiUs.TheHackers
