# Security Policy

## Supported Versions

| Version | Supported |
| :--- | :---: |
| `v1.0.0-beta.1` | ✅ |

## Security Architecture & Best Practices

- **Localhost Binding by Default:** Both `LlmProxyServer` (`127.0.0.1:8888`) and `EventServer` (`127.0.0.1:9099`) bind strictly to `127.0.0.1` so they are never exposed to LAN or the public internet unless you explicitly create a tunnel.
- **Cloud Tunnel Protection:** Whenever exposing port `9099` for Colab, Kaggle, or RunPod telemetry, **always** configure a strong random secret in **Settings → Security & Cloud → Auth Token (`X-Monitor-Token`)** and shut down temporary tunnels (`Ctrl+C`) immediately after your session.
- **Do Not Expose Port `8888` Unprotected:** The local LLM proxy (`:8888`) is designed for local agent routing without proxy-side authentication. If testing a remote IDE temporarily, close the tunnel immediately afterward.
- **Secret Redaction:** `SecurityGuard` masks common API keys, Bearer tokens, JWTs, and JSON secrets before displaying logs or writing to `agents_monitor.db`. Always review exported traces before sharing publicly.

## Reporting a Vulnerability

Please **do not** open a public issue for security vulnerabilities. Instead, report privately via **GitHub Security Advisories** on [https://github.com/aLiGeNiUs/AgentMonitorQt/security/advisories](https://github.com/aLiGeNiUs/AgentMonitorQt/security/advisories).

---

© 2027 The Hackers | Ali Al-Kazaly (علي عاصف) – aLi GeNiUs  
🔗 https://www.youtube.com/@aLiGeNiUs.TheHackers
