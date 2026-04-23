#ifndef SECURE_BROWSER_APP_H_
#define SECURE_BROWSER_APP_H_

#include "include/cef_app.h"
#include "include/wrapper/cef_message_router.h"

class SecureBrowserApp : public CefApp, public CefBrowserProcessHandler, public CefRenderProcessHandler {
public:
    SecureBrowserApp();

    // CefApp methods:
    CefRefPtr<CefBrowserProcessHandler> GetBrowserProcessHandler() override { return this; }
    CefRefPtr<CefRenderProcessHandler> GetRenderProcessHandler() override { return this; }
    
    void OnBeforeCommandLineProcessing(const CefString& process_type, CefRefPtr<CefCommandLine> command_line) override;

    // CefBrowserProcessHandler methods:
    void OnContextInitialized() override;

    // CefRenderProcessHandler methods:
    void OnWebKitInitialized() override {
        CefMessageRouterConfig config;
        // Ensure the function names match what app.js uses
        config.js_query_function = "cefQuery";
        config.js_cancel_function = "cefQueryCancel";
        message_router_ = CefMessageRouterRendererSide::Create(config);
    }

    void OnContextCreated(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context) override {
        message_router_->OnContextCreated(browser, frame, context);
    }

    void OnContextReleased(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefRefPtr<CefV8Context> context) override {
        message_router_->OnContextReleased(browser, frame, context);
    }

    bool OnProcessMessageReceived(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefProcessId source_process, CefRefPtr<CefProcessMessage> message) override {
        return message_router_->OnProcessMessageReceived(browser, frame, source_process, message);
    }

private:
    CefRefPtr<CefMessageRouterRendererSide> message_router_;
    IMPLEMENT_REFCOUNTING(SecureBrowserApp);
};

#endif  // SECURE_BROWSER_APP_H_
