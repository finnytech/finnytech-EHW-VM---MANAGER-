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

    const fileInput = document.getElementById('payload-upload');
    const radioPrebuilt = document.getElementById('payload-prebuilt');
    const radioCustom = document.getElementById('payload-custom');
    const customUploadRow = document.getElementById('custom-upload-row');

    radioPrebuilt.addEventListener('change', () => {
        if (radioPrebuilt.checked) {
            customUploadRow.style.display = 'none';
        }
    });

    radioCustom.addEventListener('change', () => {
        if (radioCustom.checked) {
            customUploadRow.style.display = 'flex';
        }
    });

    startBtn.addEventListener('click', async () => {
        if (socket.readyState !== WebSocket.OPEN) {
            appendLog('[ERROR] Cannot start VM. WebSocket is not open.');
            return;
        }

        let filename = null;

        if (radioCustom.checked) {
            const file = fileInput.files[0];
            if (file) {
                appendLog(`> Uploading ${file.name} via Payload Bridge...`);
                const formData = new FormData();
                formData.append('payload', file);

                try {
                    const response = await fetch('/api/mount', {
                        method: 'POST',
                        body: formData
                    });
                    const result = await response.json();
                    if (response.ok) {
                        appendLog(`[SUCCESS] Custom file mounted to VRAM MMU at 0xFFFFFFF0.`);
                        filename = result.filename;
                    } else {
                        appendLog(`[ERROR] Mount failed: ${result.error}`);
                        return;
                    }
                } catch (err) {
                    appendLog(`[ERROR] Upload exception: ${err.message}`);
                    return;
                }
            } else {
                appendLog('[ERROR] Custom payload selected but no file chosen.');
                return;
            }
        } else {
            appendLog('> Using Pre-built FinnyTech EHW-OS & BIOS...');
            filename = 'EHW_BIOS.fd';
        }

        appendLog('> Sending START_VM signal to host...');
        socket.send(JSON.stringify({ command: 'START_VM', filename: filename }));
        statusField.innerText = "Status: Booting...";
        startBtn.disabled = true;
    });

    function appendLog(message) {
        const p = document.createElement('p');
        p.textContent = message;
        terminal.appendChild(p);

        // Auto-scroll to bottom
        terminal.scrollTop = terminal.scrollHeight;
    }
});
