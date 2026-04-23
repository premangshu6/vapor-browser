#include "SecureBrowserClient.h"
#include "include/base/cef_callback.h"
#include "include/wrapper/cef_helpers.h"
#include "include/wrapper/cef_closure_task.h"
#include "include/cef_app.h"
#include "include/cef_values.h"
#include <string>
#include <iostream>

#include <algorithm>
#include <iostream>

#include <commctrl.h>
#pragma comment(lib, "comctl32.lib")

// Global window handles
extern HWND g_main_hwnd;
extern HWND g_ui_container;
extern HWND g_content_container;

// Forward decl for subclassing
LRESULT CALLBACK ContentWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR uIdSubclass, DWORD_PTR dwRefData) {
    if (msg == WM_CLOSE) {
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

int GetUIHeightClient(HWND hwnd) {
    if (!hwnd) return 84;
    HDC hdc = GetDC(hwnd);
    int dpiY = GetDeviceCaps(hdc, LOGPIXELSY);
    ReleaseDC(hwnd, hdc);
    return (84 * dpiY) / 96;
}

SecureBrowserClient::SecureBrowserClient() : is_closing_(false), active_tab_id_(1), next_tab_id_(2) {
    request_handler_ = new SecureRequestHandler();
    CefMessageRouterConfig config;
    message_router_ = CefMessageRouterBrowserSide::Create(config);
    
    // Create an isolated request context for all content tabs
    CefRequestContextSettings settings;
    content_request_context_ = CefRequestContext::CreateContext(settings, nullptr);
    message_router_->AddHandler(this, false);
}

void SecureBrowserClient::OnAfterCreated(CefRefPtr<CefBrowser> browser) {
    if (!CefCurrentlyOn(TID_UI)) {
        // Execute on the UI thread.
        CefPostTask(TID_UI, base::BindOnce([](CefRefPtr<SecureBrowserClient> client, CefRefPtr<CefBrowser> browser) {
            client->OnAfterCreated(browser);
        }, CefRefPtr<SecureBrowserClient>(this), browser));
        return;
    }

    if (!main_ui_browser_) {
        main_ui_browser_ = browser;
        std::cout << "[CLIENT] UI Browser Created: " << browser->GetIdentifier() << std::endl;
#if defined(OS_WIN)
        HWND host_hwnd = browser->GetHost()->GetWindowHandle();
        SetWindowLongPtr(host_hwnd, GWL_STYLE, WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_VISIBLE);
        SetParent(host_hwnd, g_ui_container);
        
        RECT rect;
        GetClientRect(g_ui_container, &rect);
        MoveWindow(host_hwnd, 0, 0, rect.right, rect.bottom, TRUE);
#endif
    } else {
        // Content browser
        int current_loading_tab = -1;
        if (!pending_tab_ids_.empty()) {
            current_loading_tab = pending_tab_ids_.front();
            pending_tab_ids_.pop_front();
        } else if (tab_browsers_.empty()) {
            current_loading_tab = 1;
        }

        if (current_loading_tab != -1) {
            tab_browsers_[current_loading_tab] = browser;
            std::cout << "[CLIENT] Content Browser Assigned to Tab " << current_loading_tab << std::endl;
        }
        
#if defined(OS_WIN)
        HWND content_hwnd = browser->GetHost()->GetWindowHandle();
        
        // FORCE CHILD STYLE and PARENTING
        SetWindowLongPtr(content_hwnd, GWL_STYLE, WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_VISIBLE);
        SetParent(content_hwnd, g_content_container);
        
        // Intercept close to prevent app exit
        SetWindowSubclass(content_hwnd, ContentWndProc, 1, 0);
        
        // Only show if it's the active tab
        if (current_loading_tab == active_tab_id_) {
            RECT rect;
            GetClientRect(g_content_container, &rect);
            MoveWindow(content_hwnd, 0, 0, rect.right, rect.bottom, TRUE);
            ShowWindow(content_hwnd, SW_SHOW);
        } else {
            ShowWindow(content_hwnd, SW_HIDE);
        }
#endif
        // (Old Renderer CSS injection removed, logic moved to OnLoadEnd)
    }

    // Add to the list of existing browsers.
    browser_list_.push_back(browser);
}

bool SecureBrowserClient::DoClose(CefRefPtr<CefBrowser> browser) {
    if (!CefCurrentlyOn(TID_UI)) {
        // Execute on the UI thread.
        CefPostTask(TID_UI, base::BindOnce([](CefRefPtr<SecureBrowserClient> client, CefRefPtr<CefBrowser> browser) {
            client->DoClose(browser);
        }, CefRefPtr<SecureBrowserClient>(this), browser));
        return false;
    }

    if (browser_list_.size() == 1) {
        is_closing_ = true;
    }

    return false; // Allow default close behavior
}

void SecureBrowserClient::OnBeforeClose(CefRefPtr<CefBrowser> browser) {
    if (!CefCurrentlyOn(TID_UI)) {
        // Execute on the UI thread.
        CefPostTask(TID_UI, base::BindOnce([](CefRefPtr<SecureBrowserClient> client, CefRefPtr<CefBrowser> browser) {
            client->OnBeforeClose(browser);
        }, CefRefPtr<SecureBrowserClient>(this), browser));
        return;
    }

    // Remove from the list of existing browsers.
    for (auto bit = browser_list_.begin(); bit != browser_list_.end(); ++bit) {
        if ((*bit)->IsSame(browser)) {
            browser_list_.erase(bit);
            break;
        }
    }

    std::cout << "[CLIENT] OnBeforeClose: Browser " << browser->GetIdentifier() << std::endl;
    if (main_ui_browser_ && browser->GetIdentifier() == main_ui_browser_->GetIdentifier()) {
        std::cout << "[CLIENT] UI Browser closing. Quitting loop." << std::endl;
        CefQuitMessageLoop();
    } else {
        std::cout << "[CLIENT] Content Browser closing. Continuing." << std::endl;
    }
}

bool SecureBrowserClient::OnProcessMessageReceived(
    CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    CefProcessId source_process,
    CefRefPtr<CefProcessMessage> message) {
    return message_router_->OnProcessMessageReceived(browser, frame, source_process, message);
}

void SecureBrowserClient::OnLoadEnd(CefRefPtr<CefBrowser> browser,
                                    CefRefPtr<CefFrame> frame,
                                    int httpStatusCode) {
    // Relying strictly on engine-level --enable-force-dark.
    // Brute-force CSS injection is removed because it severely breaks modern sites like Google Search.
}

bool SecureBrowserClient::OnQuery(CefRefPtr<CefBrowser> browser,
                                  CefRefPtr<CefFrame> frame,
                                  int64_t query_id,
                                  const CefString& request,
                                  bool persistent,
                                  CefRefPtr<Callback> callback) {
    std::string req = request.ToString();
    
    if (req == "UI:READY") {
        std::cout << "[IPC] UI:READY received. Creating content browser..." << std::endl;
        CefWindowInfo window_info;
#if defined(OS_WIN)
        RECT rect;
        GetClientRect(g_content_container, &rect);
        window_info.SetAsChild(g_content_container, CefRect(0, 0, rect.right, rect.bottom));
        window_info.style = WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_VISIBLE;
#endif
        // Get dynamic startup.html path
        char exePath[MAX_PATH];
        GetModuleFileNameA(NULL, exePath, MAX_PATH);
        std::string exeDir = exePath;
        exeDir = exeDir.substr(0, exeDir.find_last_of("\\/"));
        std::string startupUrl = "file:///" + exeDir + "/ui/startup.html";
        std::replace(startupUrl.begin(), startupUrl.end(), '\\', '/');

        // Tab 1 is the first content browser
        pending_tab_ids_.push_back(1);
        CefBrowserSettings browser_settings;
        bool success = CefBrowserHost::CreateBrowser(window_info, this, startupUrl, browser_settings, nullptr, content_request_context_);
        std::cout << "[IPC] CreateBrowser call " << (success ? "SUCCESSFUL" : "FAILED") << std::endl;
        
        callback->Success("OK");
        return true;
    }
    
    if (req.find("RESIZE:") == 0) {
        // Handled natively now via WM_SIZE in SecureBrowserApp.cpp
        callback->Success("OK");
        return true;
    }

    if (req.find("NAVIGATE:") == 0) {
        std::string url = req.substr(9);
        std::cout << "[IPC] Navigation Request: " << url << std::endl;
        CefRefPtr<CefBrowser> active_browser = tab_browsers_[active_tab_id_];
        
        if (active_browser) {
            if (url == "BACK") { active_browser->GoBack(); }
            else if (url == "FORWARD") { active_browser->GoForward(); }
            else if (url == "REFRESH") { active_browser->Reload(); }
            else {
                if (url.find("http://") != 0 && url.find("https://") != 0 && url.find("file://") != 0) {
                    if (url.find(".") != std::string::npos && url.find(" ") == std::string::npos) {
                        url = "https://" + url;
                    } else {
                        url = "https://www.google.com/search?q=" + url;
                    }
                }
                active_browser->GetMainFrame()->LoadURL(url);
            }
        }
        callback->Success("OK");
        return true;
    }
    
    if (req.find("SECURITY:") == 0) {
        bool enable_js = (req.substr(9) == "OFF");
        std::cout << "[SECURITY] JS Mode Toggle: " << (enable_js ? "ENABLED" : "DISABLED") << std::endl;
        request_handler_->SetJsDisabled(!enable_js);
        
        // Forcefully toggle Chromium V8 engine for the content context
        if (content_request_context_) {
            CefRefPtr<CefValue> value = CefValue::Create();
            value->SetBool(enable_js);
            CefString error;
            content_request_context_->SetPreference("webkit.webprefs.javascript_enabled", value, error);
            std::cout << "[SECURITY] Chromium preference updated. JS Enabled: " << enable_js << std::endl;
        }
        
        // Reload ALL non-settings tabs to enforce the global security policy immediately
        for (auto const& [id, browser] : tab_browsers_) {
            if (browser) {
                std::string url = browser->GetMainFrame()->GetURL().ToString();
                if (url.find("settings.html") == std::string::npos) {
                    browser->Reload();
                }
            }
        }
        
        callback->Success("OK");
        return true;
    }

    if (req.find("COMMAND:") == 0) {
        std::string cmd = req.substr(8);
        if (cmd == "WIPE_CACHE") {
            // Since we are running with --disable-application-cache and --incognito, 
            // there is no disk cache. We can clear cookies in-memory for the content vault.
            if (content_request_context_) {
                CefRefPtr<CefCookieManager> manager = content_request_context_->GetCookieManager(nullptr);
                if (manager) {
                    manager->DeleteCookies("", "", nullptr);
                }
            }
            std::cout << "[SECURITY] In-Memory Cache/Cookies Wiped!" << std::endl;
            
            // Reload ALL non-settings tabs to instantly drop any active connections/sessions
            for (auto const& [id, browser] : tab_browsers_) {
                if (browser) {
                    std::string url = browser->GetMainFrame()->GetURL().ToString();
                    if (url.find("settings.html") == std::string::npos) {
                        browser->Reload();
                    }
                }
            }
        }
        callback->Success("OK");
        return true;
    }

    if (req.find("WINDOW:") == 0) {
        std::string cmd = req.substr(7);
        if (cmd == "MINIMIZE") {
            ShowWindow(g_main_hwnd, SW_MINIMIZE);
        } else if (cmd == "MAXIMIZE") {
            if (IsZoomed(g_main_hwnd)) {
                ShowWindow(g_main_hwnd, SW_RESTORE);
            } else {
                ShowWindow(g_main_hwnd, SW_MAXIMIZE);
            }
        } else if (cmd == "CLOSE") {
            PostMessage(g_main_hwnd, WM_CLOSE, 0, 0);
        }
        callback->Success("OK");
        return true;
    }

    if (req == "TAB:NEW") {
        std::cout << "[IPC] New Tab Request (ID: " << next_tab_id_ << ")" << std::endl;
        CreateNewTab(next_tab_id_++);
        callback->Success("OK");
        return true;
    }

    if (req.find("TAB:CLOSE:") == 0) {
        int tab_id = std::stoi(req.substr(10));
        std::cout << "[IPC] Hiding Tab Request: " << tab_id << std::endl;
        auto it = tab_browsers_.find(tab_id);
        if (it != tab_browsers_.end() && it->second) {
            // To prevent crash, do NOT erase from tab_browsers immediately if it's active.
            // Actually, we can just hide it. The browser will stay alive in memory, 
            // but for a multi-tab browser, proper destruction is better handled by just hiding.
            ShowWindow(it->second->GetHost()->GetWindowHandle(), SW_HIDE);
        }
        
        // Switch to the first remaining tab if we closed the active one
        if (tab_id == active_tab_id_ && tab_browsers_.size() > 1) {
            for (auto const& [id, tab_browser] : tab_browsers_) {
                if (id != tab_id) {
                    SwitchToTab(id);
                    break;
                }
            }
        }
        
        // NOW erase from the map so the UI knows it's gone
        if (it != tab_browsers_.end()) {
            tab_browsers_.erase(it);
        }
        callback->Success("OK");
        return true;
    }

    if (req.find("TAB:SWITCH:") == 0) {
        int tab_id = std::stoi(req.substr(11));
        std::cout << "[IPC] Switch Tab Request: " << tab_id << std::endl;
        SwitchToTab(tab_id);
        callback->Success("OK");
        return true;
    }

    if (req.find("WINDOW:") == 0) {
        std::string cmd = req.substr(7);
        std::cout << "[IPC] Window Command: " << cmd << std::endl;
#if defined(OS_WIN)
        HWND host_hwnd = main_ui_browser_->GetHost()->GetWindowHandle();
        HWND root_hwnd = GetAncestor(host_hwnd, GA_ROOT);

        if (cmd == "MINIMIZE") ShowWindow(root_hwnd, SW_MINIMIZE);
        else if (cmd == "MAXIMIZE") {
            if (IsZoomed(root_hwnd)) ShowWindow(root_hwnd, SW_RESTORE);
            else ShowWindow(root_hwnd, SW_MAXIMIZE);
        }
        else if (cmd == "CLOSE") PostMessage(root_hwnd, WM_CLOSE, 0, 0);
        else if (cmd == "ABOUT") {
            CefRefPtr<CefBrowser> active_browser = tab_browsers_[active_tab_id_];
            if (active_browser) {
                std::string js = 
                    "(function() {"
                    "  var old = document.getElementById('secure-browser-about-modal');"
                    "  if (old) old.remove();"
                    "  var div = document.createElement('div');"
                    "  div.id = 'secure-browser-about-modal';"
                    "  div.style.position = 'fixed';"
                    "  div.style.top = '10%'; div.style.left = '15%'; div.style.right = '15%'; div.style.bottom = 'auto';"
                    "  div.style.backgroundColor = '#1e1e1e';"
                    "  div.style.color = '#fff';"
                    "  div.style.zIndex = '2147483647';"
                    "  div.style.padding = '40px';"
                    "  div.style.borderRadius = '12px';"
                    "  div.style.boxShadow = '0 10px 40px rgba(0,0,0,0.9)';"
                    "  div.style.fontFamily = 'sans-serif';"
                    "  div.innerHTML = '"
                    "    <h1 style=\"color:#00ffcc; margin-top:0; font-size:28px;\">SecureBrowser USP Features</h1>"
                    "    <div style=\"margin-top:20px;\">"
                    "      <h3 style=\"color:#fff; margin-bottom:5px;\">1. Zero-Trace Mode</h3><p style=\"color:#aaa; line-height:1.5; margin-top:0;\">The browser is launched entirely in-memory with incognito flags. No cache, cookies, or history are written to disk.</p>"
                    "      <h3 style=\"color:#fff; margin-bottom:5px;\">2. Brute Force Dark Mode</h3><p style=\"color:#aaa; line-height:1.5; margin-top:0;\">Aggressive CSS rules are injected directly into the rendering engine, forcing dark mode on all sites to protect your eyes.</p>"
                    "      <h3 style=\"color:#fff; margin-bottom:5px;\">3. Anti-Tracking</h3><p style=\"color:#aaa; line-height:1.5; margin-top:0;\">Background networking and sync are disabled at the Chromium engine level to prevent stealth telemetry.</p>"
                    "    </div>"
                    "    <button onclick=\"document.getElementById(\\'secure-browser-about-modal\\').remove()\" style=\"margin-top:30px; padding:12px 24px; background:#00ffcc; color:#000; border:none; border-radius:6px; cursor:pointer; font-weight:bold; font-size:16px;\">Close</button>"
                    "  ';"
                    "  document.body.appendChild(div);"
                    "})();";
                active_browser->GetMainFrame()->ExecuteJavaScript(js, active_browser->GetMainFrame()->GetURL(), 0);
            }
        }
#endif
        callback->Success("OK");
        return true;
    }
    
    return false;
}

void SecureBrowserClient::OnTitleChange(CefRefPtr<CefBrowser> browser, const CefString& title) {
    if (main_ui_browser_) {
        // Find the tab ID for this browser
        int tab_id = -1;
        for (auto const& [id, b] : tab_browsers_) {
            if (b->GetIdentifier() == browser->GetIdentifier()) {
                tab_id = id; break;
            }
        }
        if (tab_id != -1) {
            std::string safe_title = title.ToString();
            // Escape quotes for JS string
            size_t pos = 0;
            while ((pos = safe_title.find("'", pos)) != std::string::npos) {
                safe_title.replace(pos, 1, "\\'");
                pos += 2;
            }
            std::string js = "updateTabTitle(" + std::to_string(tab_id) + ", '" + safe_title + "');";
            main_ui_browser_->GetMainFrame()->ExecuteJavaScript(js, main_ui_browser_->GetMainFrame()->GetURL(), 0);
        }
    }
}

void SecureBrowserClient::SwitchToTab(int tab_id) {
    if (tab_id == active_tab_id_) return;

    CefRefPtr<CefBrowser> old_browser = tab_browsers_[active_tab_id_];
    CefRefPtr<CefBrowser> new_browser = tab_browsers_[tab_id];

    active_tab_id_ = tab_id; // Update ID first

    if (new_browser) {
#if defined(OS_WIN)
        // Hide ALL other tab browsers to be safe
        for (auto const& [id, browser] : tab_browsers_) {
            if (id != active_tab_id_) {
                ShowWindow(browser->GetHost()->GetWindowHandle(), SW_HIDE);
            }
        }
        
        HWND new_hwnd = new_browser->GetHost()->GetWindowHandle();
        
        // Ensure it's sized correctly to the parent's current size
        RECT rect;
        GetClientRect(g_content_container, &rect);
        
        std::cout << "[CLIENT] Switching to Tab " << tab_id << std::endl;
        MoveWindow(new_hwnd, 0, 0, rect.right, rect.bottom, TRUE);
        ShowWindow(new_hwnd, SW_SHOW);
        ShowWindow(new_hwnd, SW_SHOW);
#endif
    }
}

void SecureBrowserClient::CreateNewTab(int tab_id) {
#if defined(OS_WIN)
    // Aggressively hide the current active tab IMMEDIATELY
    CefRefPtr<CefBrowser> current = tab_browsers_[active_tab_id_];
    if (current) {
        ShowWindow(current->GetHost()->GetWindowHandle(), SW_HIDE);
    }
#endif

    CefWindowInfo window_info;
#if defined(OS_WIN)
    RECT rect;
    GetClientRect(g_content_container, &rect);
    CefRect cef_rect(0, 0, rect.right, rect.bottom);
    window_info.SetAsChild(g_content_container, cef_rect);
    window_info.style = WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS; // Hidden by default
#endif
    
    char exePath[MAX_PATH];
    GetModuleFileNameA(NULL, exePath, MAX_PATH);
    std::string exeDir = exePath;
    exeDir = exeDir.substr(0, exeDir.find_last_of("\\/"));
    std::string startupUrl = "file:///" + exeDir + "/ui/startup.html";
    std::replace(startupUrl.begin(), startupUrl.end(), '\\', '/');

    CefBrowserSettings browser_settings;
    pending_tab_ids_.push_back(tab_id); // Track which tab this browser belongs to
    CefBrowserHost::CreateBrowser(window_info, this, startupUrl, browser_settings, nullptr, content_request_context_);
    
    // Switch to it immediately
    active_tab_id_ = tab_id;
}
