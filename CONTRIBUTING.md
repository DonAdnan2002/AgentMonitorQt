# Contributing to AgentMonitorQt

Thank you for your interest in improving **AgentMonitorQt**! Contributions of code, bug reports, security enhancements, and translation refinements are welcome.

## Development Setup (Ubuntu 24.04 LTS)

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build dpkg-dev qt6-base-dev libqt6sql6-sqlite
git clone https://github.com/aLiGeNiUs/AgentMonitorQt.git
cd AgentMonitorQt
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
./build/agent_monitor
```

## Guidelines

1. **Fork & Branch:** Create a descriptive feature/fix branch from `main` (e.g., `fix/proxy-timeout` or `i18n/refine-ja`).
2. **Code Style:** Follow modern **C++20** practices, keep zero external dependencies beyond Qt6 + SQLite, and ensure clean builds with `-O3 -DNDEBUG` via `./build_deb.sh`.
3. **Translations (`I18nManager`):** Keep all 117 keys synchronized across all 20 languages and verify both RTL (`ar`, `fa`, `ur`) and LTR layouts.
4. **Pull Requests:** Describe the problem, test steps, and attach screenshots for any UI changes.

---

© 2027 The Hackers | Ali Al-Kazaly (علي عاصف) – aLi GeNiUs  
🔗 https://www.youtube.com/@aLiGeNiUs.TheHackers
