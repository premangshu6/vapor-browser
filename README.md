# vapor 🌐

> **Secure Zero-Trace Cybernetic Browser**  
> A custom Chromium-based browser with a hardware-level JavaScript Kill Switch, isolated session memory, and real-time heuristic network filtering.

---

## Overview

**vapor** is a fully-functional, privacy-first desktop web browser built using the **Chromium Embedded Framework (CEF)**. Unlike traditional browsers that rely on extensions for privacy, vapor enforces security at the **engine architecture level**, making tracking and script-based attacks fundamentally impossible when the shield is active.

This project was developed as a **Software Engineering Major Project**.

---

## Features

| Feature | Description |
|---|---|
| 🛡 **V8 Kill Switch** | Disables the Chromium V8 JavaScript engine via `SetPreference` on the isolated `CefRequestContext`. All scripts (inline & external) are killed at the engine level. |
| 🔒 **Isolated Memory Vault** | Web content runs in a dedicated `CefRequestContext` — completely separate from the UI shell. No cookies, history, or cache are ever written to disk. |
| 🚫 **Heuristic Network Filter** | A C++ `SecureRequestHandler` intercepts every network request and blocks known trackers, ad-networks, and crypto-miners using a domain blocklist. |
| 💥 **Session Memory Wipe** | Instantly flushes the in-memory cookie vault and force-reloads all open tabs, logging the user out of all active sessions. |
| 💨 **vapor Startup Page** | A custom branded new-tab page with a live 60fps canvas particle animation background. |
| 🏷 **Dynamic Tab Titles** | Tab headers update to reflect the title of the currently loaded page. |

---

## Project Structure

```
secure_browser/
├── src/                        # C++ Source Code
│   ├── main.cpp                # Entry point
│   ├── SecureBrowserApp.cpp/h  # CEF App lifecycle
│   ├── SecureBrowserClient.cpp/h  # IPC bridge, tab management
│   ├── SecureRequestHandler.cpp/h # Network interception engine
│   ├── SecurityFilter.cpp/h   # Heuristic blocklist
├── ui/                         # Frontend (HTML/CSS/JS)
│   ├── index.html              # Browser chrome (tab bar, URL bar)
│   ├── style.css               # UI styling
│   ├── app.js                  # IPC messaging, tab logic
│   ├── startup.html            # New tab page with live animation
│   ├── settings.html           # Security settings panel
│   └── settings.js             # Settings IPC logic
├── CMakeLists.txt              # CMake build configuration
├── build.py                    # Automated build script
└── .gitignore
```

---

## Tech Stack

- **Language:** C++17, HTML5, CSS3, JavaScript (ES6)
- **Framework:** Chromium Embedded Framework (CEF)
- **Build System:** CMake + MSBuild (Windows)
- **Platform:** Windows 10+ (64-bit)

---

## Branches

| Branch | Purpose |
|---|---|
| `main` | Stable, demo-ready release |
| `dev` | Active development integration |
| `feature/security-engine` | Isolated security feature development |

---

## How to Build

> **Prerequisites:** Visual Studio 2022 (with C++ Desktop workload), Python 3, CMake.

```bash
# Clone the repository
git clone https://github.com/YOUR_USERNAME/vapor-browser.git
cd vapor-browser

# Run the automated build script (downloads CEF, configures CMake, compiles)
python build.py

# Launch the browser
.\build\Release\SecureBrowser.exe
```

---

## License

MIT License — see `LICENSE` for details.

---

*Built with the Chromium Embedded Framework. This project is for educational purposes.*
