#include <windows.h>
#include "include/cef_app.h"
#include "SecureBrowserApp.h"

// Entry point
int main(int argc, char* argv[]) {
    // Provide CEF with command-line arguments.
#if defined(OS_WIN)
    CefMainArgs main_args(GetModuleHandle(NULL));
#else
    CefMainArgs main_args(argc, argv);
#endif

    // CEF applications have multiple sub-processes (render, plugin, GPU, etc)
    // that share the same executable. This function checks the command-line and,
    // if this is a sub-process, executes the appropriate logic.
    CefRefPtr<SecureBrowserApp> app(new SecureBrowserApp);
    int exit_code = CefExecuteProcess(main_args, app.get(), nullptr);
    if (exit_code >= 0) {
        // The sub-process has completed so return here.
        return exit_code;
    }

    // Specify CEF global settings here.
    CefSettings settings;
    settings.no_sandbox = true; // For simplicity in this project. In prod, sandbox should be enabled.

    // ENFORCE VOLATILE MEMORY (Zero-Trace)
    // By setting cache_path to empty, CEF will not write cache data or cookies to disk.
    CefString(&settings.cache_path).FromASCII("");
    
    // We also set persist_session_cookies to false
    settings.persist_session_cookies = false;
    
    // Disable logging to prevent traces
    settings.log_severity = LOGSEVERITY_DISABLE;
    
    // Initialize CEF.
    CefInitialize(main_args, settings, app.get(), nullptr);

    // Run the CEF message loop. This will block until CefQuitMessageLoop() is called.
    CefRunMessageLoop();

    // Shut down CEF cleanly to ensure memory buffers are wiped.
    CefShutdown();

    return 0;
}
