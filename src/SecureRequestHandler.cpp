#include "SecureRequestHandler.h"
#include <iostream>
#include <string>

SecureRequestHandler::SecureRequestHandler() : js_disabled_mode_(true) {
    // We default js_disabled_mode_ to true here to enforce the Read-Only execution mode.
    // In a full UI, this would be linked to a toggle button.
}

bool SecureRequestHandler::OnBeforeBrowse(CefRefPtr<CefBrowser> browser,
                                          CefRefPtr<CefFrame> frame,
                                          CefRefPtr<CefRequest> request,
                                          bool user_gesture,
                                          bool is_redirect) {
    return false; // Allow navigation to proceed
}

CefResourceRequestHandler::ReturnValue SecureRequestHandler::OnBeforeResourceLoad(
    CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    CefRefPtr<CefRequest> request,
    CefRefPtr<CefCallback> callback) {

    std::string url = request->GetURL().ToString();

    // 1. TRAFFIC FILTERING: Ad-Blocking / Tracker Blocking
    // This intercepts requests BEFORE they are sent to the network.
    if (security_filter_.ShouldBlockUrl(url)) {
        std::cout << "[SECURITY] Blocked Tracker/Ad: " << url << std::endl;
        return RV_CANCEL; // Cancel request
    }

    // 2. READ-ONLY MODE: JS Stripping
    // If strict JS disabled mode is on, we cancel ANY request for a .js file or script resource type.
    if (js_disabled_mode_) {
        // Exception: Allow our custom UI to load its own JavaScript!
        if (url.find("file:///") == 0) {
            return RV_CONTINUE;
        }

        // Block by file extension
        if (url.find(".js") != std::string::npos) {
            std::cout << "[SECURITY] Blocked JS File (Read-Only Mode): " << url << std::endl;
            return RV_CANCEL;
        }
        
        // Block by Resource Type (RT_SCRIPT = 5 in CEF)
        if (request->GetResourceType() == RT_SCRIPT) {
            std::cout << "[SECURITY] Blocked Script Resource (Read-Only Mode): " << url << std::endl;
            return RV_CANCEL;
        }
    }

    return RV_CONTINUE; // Allow safe requests
}

bool SecureRequestHandler::OnResourceResponse(
    CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    CefRefPtr<CefRequest> request,
    CefRefPtr<CefResponse> response) {
    
    // Inject CSP headers to STRICTLY kill all inline and external JavaScript execution
    if (js_disabled_mode_) {
        std::string url = request->GetURL().ToString();
        // Do not break our own local UI
        if (url.find("file:///") != 0 && frame->IsMain()) {
            CefResponse::HeaderMap headerMap;
            response->GetHeaderMap(headerMap);
            // script-src 'none' totally disables JS execution in Chromium.
            headerMap.insert(std::make_pair("Content-Security-Policy", "script-src 'none';"));
            response->SetHeaderMap(headerMap);
            std::cout << "[SECURITY] Injected Strict CSP (script-src 'none') for: " << url << std::endl;
        }
    }
    return false; // allow response to continue
}
