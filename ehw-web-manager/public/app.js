document.addEventListener('DOMContentLoaded', () => {
    const startBtn = document.getElementById('start-btn');
    const terminal = document.getElementById('terminal-output');
    const statusField = document.querySelector('.status-bar-field');

    // Setup WebSocket connection
    const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
    const wsUrl = `${protocol}//${window.location.host}`;
    const socket = new WebSocket(wsUrl);

    socket.onopen = () => {
        appendLog('WebSocket connection established. Ready to control EHW.');
    };

    socket.onmessage = (event) => {
        appendLog(event.data);
        if (event.data.includes("Executing machine code")) {
            statusField.innerText = "Status: Running";
            startBtn.disabled = true;
        }
    };

    socket.onerror = (error) => {
        appendLog(`[ERROR] WebSocket Error: ${error.message || 'Unknown error'}`);
    };

    socket.onclose = () => {
        appendLog('[WARNING] WebSocket connection closed.');
        statusField.innerText = "Status: Disconnected";
    };

    startBtn.addEventListener('click', () => {
        if (socket.readyState === WebSocket.OPEN) {
            appendLog('> Sending START_VM signal to host...');
            socket.send('START_VM');
            statusField.innerText = "Status: Booting...";
            startBtn.disabled = true;
        } else {
            appendLog('[ERROR] Cannot start VM. WebSocket is not open.');
        }
    });

    function appendLog(message) {
        const p = document.createElement('p');
        p.textContent = message;
        terminal.appendChild(p);

        // Auto-scroll to bottom
        terminal.scrollTop = terminal.scrollHeight;
    }
});
