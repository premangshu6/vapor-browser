// Secure Browser UI Logic

function sendIPCMessage(message) {
    if (window.cefQuery) {
        window.cefQuery({
            request: message,
            onSuccess: function(response) {
                console.log("C++ Response: " + response);
            },
            onFailure: function(error_code, error_message) {
                console.error("IPC Error: " + error_message);
            }
        });
    } else {
        console.warn("cefQuery not found. Are we running inside the CEF engine?");
    }
}

let nextTabId = 2;
const tabData = {
    1: { url: "", title: "New Tab" }
};

// Tab Management
function closeTab(id, tabEl) {
    // Tell C++ to close/hide that browser
    sendIPCMessage("TAB:CLOSE:" + id);
    // Remove tab element from DOM
    tabEl.remove();
    // If it was the active tab, switch to the first remaining tab
    const remaining = document.querySelectorAll('.tab');
    if (remaining.length > 0) {
        const firstId = remaining[0].getAttribute('data-tab-id');
        switchTab(parseInt(firstId));
    }
}

function updateTabTitle(id, title) {
    if (tabData[id]) {
        tabData[id].title = title;
        const tabEl = document.querySelector(`.tab[data-tab-id="${id}"]`);
        if (tabEl) {
            tabEl.querySelector('.tab-title').textContent = title;
        }
    }
}

function createTabElement(id) {
    const tab = document.createElement('div');
    tab.className = 'tab';
    tab.setAttribute('data-tab-id', id);
    tab.setAttribute('draggable', 'true');
    tab.innerHTML = `
        <span class="tab-title">New Tab</span>
        <span class="material-icons-round tab-close">close</span>
    `;
    
    tab.addEventListener('click', (e) => {
        // If click was on the close button, close tab
        if (e.target.classList.contains('tab-close')) {
            e.stopPropagation();
            closeTab(id, tab);
        } else {
            switchTab(id);
        }
    });

    // Drag and Drop Logic
    tab.addEventListener('dragstart', (e) => {
        tab.classList.add('dragging');
        e.dataTransfer.effectAllowed = 'move';
        e.dataTransfer.setData('text/plain', id); // just to satisfy HTML5 requirement
    });

    tab.addEventListener('dragend', () => {
        tab.classList.remove('dragging');
    });

    return tab;
}

// Add dropzone logic to the container
const tabsContainer = document.querySelector('.tabs-container');

tabsContainer.addEventListener('dragover', (e) => {
    e.preventDefault(); // Necessary to allow dropping
    const draggingTab = document.querySelector('.dragging');
    if (!draggingTab) return;

    // Determine where to place the dragged tab
    const afterElement = getDragAfterElement(tabsContainer, e.clientX);
    const newTabBtn = document.querySelector('.new-tab-btn');
    
    if (afterElement == null || afterElement === newTabBtn) {
        tabsContainer.insertBefore(draggingTab, newTabBtn);
    } else {
        tabsContainer.insertBefore(draggingTab, afterElement);
    }
});

function getDragAfterElement(container, x) {
    // Get all tabs except the one currently dragging and the new tab button
    const draggableElements = [...container.querySelectorAll('.tab:not(.dragging)')];

    return draggableElements.reduce((closest, child) => {
        const box = child.getBoundingClientRect();
        const offset = x - box.left - box.width / 2;
        if (offset < 0 && offset > closest.offset) {
            return { offset: offset, element: child };
        } else {
            return closest;
        }
    }, { offset: Number.NEGATIVE_INFINITY }).element;
}

function switchTab(id) {
    document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));
    const targetTab = document.querySelector(`.tab[data-tab-id="${id}"]`);
    if (targetTab) {
        targetTab.classList.add('active');
        // Restore the URL for this tab
        document.getElementById('url-input').value = tabData[id] ? tabData[id].url : "";
        sendIPCMessage("TAB:SWITCH:" + id);
        
        // Auto-focus the URL bar if it's a completely new tab
        if (!tabData[id] || !tabData[id].url) {
            const urlInput = document.getElementById('url-input');
            urlInput.focus();
            urlInput.select();
        }
    }
}

document.querySelector('.new-tab-btn').addEventListener('click', () => {
    const id = nextTabId++;
    tabData[id] = { url: "", title: "New Tab" };
    const tab = createTabElement(id);
    document.querySelector('.tabs-container').insertBefore(tab, document.querySelector('.new-tab-btn'));
    switchTab(id);
    sendIPCMessage("TAB:NEW");
});

// Wire up close button for the initial static Tab 1
document.querySelector('.tab[data-tab-id="1"]').addEventListener('click', (e) => {
    if (e.target.classList.contains('tab-close')) {
        e.stopPropagation();
        closeTab(1, e.currentTarget);
    } else {
        switchTab(1);
    }
});

// Initial tab is active
document.querySelector('.tab[data-tab-id="1"]').classList.add('active');

// Window Controls
document.getElementById('btn-minimize').addEventListener('click', () => {
    sendIPCMessage("WINDOW:MINIMIZE");
});
document.getElementById('btn-maximize').addEventListener('click', () => {
    sendIPCMessage("WINDOW:MAXIMIZE");
});
document.getElementById('btn-close').addEventListener('click', () => {
    sendIPCMessage("WINDOW:CLOSE");
});

// Navigation Controls
document.getElementById('url-input').addEventListener('keypress', function (e) {
    if (e.key === 'Enter') {
        let url = this.value.trim();
        if (url !== "") {
            // Update local tab data
            const activeTab = document.querySelector('.tab.active');
            if (activeTab) {
                const id = activeTab.getAttribute('data-tab-id');
                tabData[id].url = url;
            }
            sendIPCMessage("NAVIGATE:" + url);
        }
    }
});

document.getElementById('btn-back').addEventListener('click', () => {
    sendIPCMessage("NAVIGATE:BACK");
});
document.getElementById('btn-forward').addEventListener('click', () => {
    sendIPCMessage("NAVIGATE:FORWARD");
});
document.getElementById('btn-refresh').addEventListener('click', () => {
    sendIPCMessage("NAVIGATE:REFRESH");
});

// Security Toggle
document.getElementById('btn-security').addEventListener('click', function() {
    this.classList.toggle('security-active');
    let isActive = this.classList.contains('security-active');
    sendIPCMessage("SECURITY:" + (isActive ? "ON" : "OFF"));
});

// 3-Dots Menu - Triggers Settings Page
const menuBtn = document.getElementById('btn-menu');

menuBtn.addEventListener('click', (e) => {
    // Programmatically click the new tab button
    document.querySelector('.new-tab-btn').click();
    
    // Construct the settings URL
    let settingsUrl = window.location.href.replace('index.html', 'settings.html');
    
    // We must wait for the new browser to actually be created in C++ before navigating.
    // 500ms should be enough for the async CreateBrowser call to finish.
    setTimeout(() => {
        sendIPCMessage("NAVIGATE:" + settingsUrl);
    }, 500);
});

// Tell C++ that the UI is ready
window.onload = () => {
    setTimeout(() => {
        sendIPCMessage("UI:READY");
    }, 100);
};

// Handle window resizing
window.addEventListener('resize', () => {
    sendIPCMessage("RESIZE:" + window.innerWidth + "," + window.innerHeight);
});
