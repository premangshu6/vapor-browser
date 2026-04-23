#ifndef SECURE_BROWSER_CLIENT_H_
#define SECURE_BROWSER_CLIENT_H_

#include "include/cef_client.h"
#include "include/cef_client.h"
#include "include/cef_life_span_handler.h"
#include "include/cef_load_handler.h"
#include "include/cef_display_handler.h"
#include "include/wrapper/cef_message_router.h"
#include "SecureRequestHandler.h"
#include <list>
#include <map>
#include <iostream>

class SecureBrowserClient : public CefClient,
                            public CefLifeSpanHandler,
                            public CefLoadHandler,
                            public CefMessageRouterBrowserSide::Handler,
                            public CefDisplayHandler {
public:
    SecureBrowserClient();

    // CefClient methods:
    virtual CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override { return this; }
    virtual CefRefPtr<CefLoadHandler> GetLoadHandler() override { return this; }
    virtual CefRefPtr<CefRequestHandler> GetRequestHandler() override { return request_handler_; }
    virtual CefRefPtr<CefDisplayHandler> GetDisplayHandler() override { return this; }

    virtual bool OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,
                                          CefRefPtr<CefFrame> frame,
                                          CefProcessId source_process,
                                          CefRefPtr<CefProcessMessage> message) override;

    // CefDisplayHandler methods:
    virtual bool OnConsoleMessage(CefRefPtr<CefBrowser> browser,
                                  cef_log_severity_t severity,
                                  const CefString& message,
                                  const CefString& source,
                                  int line) override {
        std::cout << "[JS LOG] " << message.ToString() << " (" << source.ToString() << ":" << line << ")" << std::endl;
        return false;
    }
    
    virtual void OnTitleChange(CefRefPtr<CefBrowser> browser,
                               const CefString& title) override;

    // CefLoadHandler methods:
    virtual void OnLoadEnd(CefRefPtr<CefBrowser> browser,
                           CefRefPtr<CefFrame> frame,
                           int httpStatusCode) override;

    // CefLifeSpanHandler methods:
    void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
    bool DoClose(CefRefPtr<CefBrowser> browser) override;
    virtual void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;

    // CefMessageRouterBrowserSide::Handler methods:
    virtual bool OnQuery(CefRefPtr<CefBrowser> browser,
                         CefRefPtr<CefFrame> frame,
                         int64_t query_id,
                         const CefString& request,
                         bool persistent,
                         CefRefPtr<Callback> callback) override;

private:
    bool is_closing_;
    std::list<CefRefPtr<CefBrowser>> browser_list_;
    CefRefPtr<SecureRequestHandler> request_handler_;
    CefRefPtr<CefMessageRouterBrowserSide> message_router_;
    
    // Main UI browser and Content browser management
    CefRefPtr<CefBrowser> main_ui_browser_;
    
    // Multi-tab management
    std::map<int, CefRefPtr<CefBrowser>> tab_browsers_;
    std::list<int> pending_tab_ids_;
    int active_tab_id_;
    int next_tab_id_;

    CefRefPtr<CefRequestContext> content_request_context_;

    void SwitchToTab(int tab_id);
    void CreateNewTab(int tab_id);

    IMPLEMENT_REFCOUNTING(SecureBrowserClient);
};

#endif  // SECURE_BROWSER_CLIENT_H_
