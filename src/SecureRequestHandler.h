#ifndef SECURE_REQUEST_HANDLER_H_
#define SECURE_REQUEST_HANDLER_H_

#include "include/cef_request_handler.h"
#include "SecurityFilter.h"

class SecureRequestHandler : public CefRequestHandler, public CefResourceRequestHandler {
public:
    SecureRequestHandler();

    void SetJsDisabled(bool disabled) { js_disabled_mode_ = disabled; }
    
    // CefRequestHandler methods:
    CefRefPtr<CefResourceRequestHandler> GetResourceRequestHandler(
        CefRefPtr<CefBrowser> browser,
        CefRefPtr<CefFrame> frame,
        CefRefPtr<CefRequest> request,
        bool is_navigation,
        bool is_download,
        const CefString& request_initiator,
        bool& disable_default_handling) override {
        return this; // Return ourselves to handle resource requests
    }

    bool OnBeforeBrowse(CefRefPtr<CefBrowser> browser,
                        CefRefPtr<CefFrame> frame,
                        CefRefPtr<CefRequest> request,
                        bool user_gesture,
                        bool is_redirect) override;

    // CefResourceRequestHandler methods:
    ReturnValue OnBeforeResourceLoad(CefRefPtr<CefBrowser> browser,
                                     CefRefPtr<CefFrame> frame,
                                     CefRefPtr<CefRequest> request,
                                     CefRefPtr<CefCallback> callback) override;

    bool OnResourceResponse(CefRefPtr<CefBrowser> browser,
                            CefRefPtr<CefFrame> frame,
                            CefRefPtr<CefRequest> request,
                            CefRefPtr<CefResponse> response) override;

private:
    SecurityFilter security_filter_;
    bool js_disabled_mode_;

    IMPLEMENT_REFCOUNTING(SecureRequestHandler);
};

#endif  // SECURE_REQUEST_HANDLER_H_
