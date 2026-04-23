#include "SecureBrowserApp.h"
#include "SecureBrowserClient.h"
#include <string>
#include "include/wrapper/cef_helpers.h"
#include <algorithm>

#if defined(OS_WIN)
#include <windows.h>
#endif

#include <iostream>

// Global window handles
HWND g_main_hwnd = NULL;
HWND g_ui_container = NULL;
HWND g_content_container = NULL;

int GetUIHeight(HWND hwnd) {
    if (!hwnd) return 84;
    HDC hdc = GetDC(hwnd);
    int dpiY = GetDeviceCaps(hdc, LOGPIXELSY);
    ReleaseDC(hwnd, hdc);
    return (84 * dpiY) / 96;
}

SecureBrowserApp::SecureBrowserApp() {}

void SecureBrowserApp::OnBeforeCommandLineProcessing(const CefString& process_type, CefRefPtr<CefCommandLine> command_line) {
    if (process_type.empty()) {
        command_line->AppendSwitch("incognito");
        command_line->AppendSwitch("disable-application-cache");
        command_line->AppendSwitch("enable-force-dark");
        command_line->AppendSwitch("disable-background-networking");
        command_line->AppendSwitch("disable-sync");
    }
}

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_SIZE: {
            int width = LOWORD(lp);
            int height = HIWORD(lp);
            int ui_height = GetUIHeight(hwnd);
            
            if (g_ui_container && g_content_container) {
                MoveWindow(g_ui_container, 0, 0, width, ui_height, TRUE);
                MoveWindow(g_content_container, 0, ui_height, width, height - ui_height, TRUE);
                
                // Keep the CEF child windows matched to their containers
                HWND ui_browser_hwnd = GetWindow(g_ui_container, GW_CHILD);
                if (ui_browser_hwnd) MoveWindow(ui_browser_hwnd, 0, 0, width, ui_height, TRUE);
                
                HWND content_browser_hwnd = GetWindow(g_content_container, GW_CHILD);
                if (content_browser_hwnd) MoveWindow(content_browser_hwnd, 0, 0, width, height - ui_height, TRUE);
            }
            return 0;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            CefQuitMessageLoop();
            return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

void SecureBrowserApp::OnContextInitialized() {
    CefRefPtr<SecureBrowserClient> client(new SecureBrowserClient());
#if defined(OS_WIN)
    HINSTANCE hInst = GetModuleHandle(NULL);
    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(18, 18, 18));
    wc.lpszClassName = L"SecureBrowserFrame";
    RegisterClassEx(&wc);

    g_main_hwnd = CreateWindowEx(WS_EX_APPWINDOW, L"SecureBrowserFrame", L"vapor",
                                WS_POPUP | WS_CLIPCHILDREN | WS_VISIBLE,
                                50, 50, 1024, 768, NULL, NULL, hInst, NULL);
    
    RECT rect;
    GetClientRect(g_main_hwnd, &rect);
    int ui_height = GetUIHeight(g_main_hwnd);

    // Create Physical Containers to mathematically guarantee zero overlap
    g_ui_container = CreateWindowEx(0, L"Static", NULL, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 
                                    0, 0, rect.right, ui_height, g_main_hwnd, NULL, hInst, NULL);
    g_content_container = CreateWindowEx(0, L"Static", NULL, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 
                                         0, ui_height, rect.right, rect.bottom - ui_height, g_main_hwnd, NULL, hInst, NULL);

    CefWindowInfo window_info;
    window_info.SetAsChild(g_ui_container, CefRect(0, 0, rect.right, ui_height));
#else
    CefWindowInfo window_info;
    window_info.SetAsPopup(nullptr, "vapor");
#endif
    CefBrowserSettings browser_settings;
    char buffer[MAX_PATH];
    GetModuleFileNameA(NULL, buffer, MAX_PATH);
    std::string exePath(buffer);
    std::string exeDir = exePath.substr(0, exePath.find_last_of("\\/"));
    for (size_t i = 0; i < exeDir.length(); ++i) if (exeDir[i] == '\\') exeDir[i] = '/';
    std::string url = "file:///" + exeDir + "/ui/index.html";
    CefBrowserHost::CreateBrowserSync(window_info, client, url, browser_settings, nullptr, nullptr);
}
