function sendIPCMessage(message) {
    if (window.cefQuery) {
        window.cefQuery({
            request: message,
            onSuccess: function(response) {
                console.log("Settings IPC Response: " + response);
            },
            onFailure: function(error_code, error_message) {
                console.error("Settings IPC Error: " + error_message);
            }
        });
    } else {
        console.warn("cefQuery not found. Are we running inside CEF?");
    }
}

document.getElementById('toggle-js').addEventListener('change', (e) => {
    let disableJs = e.target.checked;
    // We send SECURITY:OFF to DISABLE Javascript (Read-Only Mode ON)
    // Wait, the UI app.js sends SECURITY:ON when the shield is ACTIVE.
    // Let's send a specialized message from settings if needed, or reuse SECURITY.
    // If shield is active, JS is disabled. 
    // So toggle JS disabled = SECURITY:ON
    sendIPCMessage("SECURITY:" + (disableJs ? "ON" : "OFF"));
});

document.getElementById('btn-wipe').addEventListener('click', () => {
    sendIPCMessage("COMMAND:WIPE_CACHE");
    const status = document.getElementById('wipe-status');
    status.style.opacity = '1';
    setTimeout(() => {
        status.style.opacity = '0';
    }, 2000);
});
