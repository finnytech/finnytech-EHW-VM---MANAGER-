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

    const vgaCanvas = document.getElementById('vga-display');
    const vgaStatusText = document.getElementById('vga-status-text');
    const ctx = vgaCanvas.getContext('2d');

    // Helper to draw a mock Arch Linux boot screen
    function drawVGAFrame() {
        vgaCanvas.style.display = 'block';
        vgaStatusText.style.display = 'block';
        ctx.fillStyle = '#000';
        ctx.fillRect(0, 0, 800, 600);

        ctx.fillStyle = '#0f0';
        ctx.font = '14px Courier New';
        ctx.fillText('Arch Linux 6.8.0-EHW-hypervisor x86_64', 10, 20);
        ctx.fillText('vga: framebuffer at 0xFD000000, 800x600, 32bpp', 10, 40);
        ctx.fillText('smp: Brought up 1 node, 60000 CPUs', 10, 60);
        ctx.fillText('srat: NUMA node 0 (VRAM), node 1 (TPU), node 2 (LPU)', 10, 80);
        ctx.fillText('[ OK ] Started EHW Virtualized Environment.', 10, 100);
        ctx.fillText('archlinux login: root (automatic login)', 10, 120);

        ctx.fillStyle = '#fff';
        ctx.fillText('root@ehw-guest ~ #', 10, 150);

        // Random blinking cursor effect
        if (Math.random() > 0.5) {
            ctx.fillRect(160, 140, 8, 14);
        }
    }

    // Pointer Lock and Input Event Handling
    let isLocked = false;

    vgaCanvas.addEventListener('click', async () => {
        if (!isLocked) {
            try {
                await vgaCanvas.requestPointerLock();
            } catch (err) {
                appendLog(`[ERROR] Pointer lock failed: ${err.message}`);
            }
        }
    });

    document.addEventListener('pointerlockchange', () => {
        if (document.pointerLockElement === vgaCanvas) {
            isLocked = true;
            vgaStatusText.style.color = '#008000';
            vgaStatusText.innerText = 'Captured. Press ESC to release.';

            document.addEventListener('mousemove', onMouseMove, false);
            document.addEventListener('keydown', onKeyDown, false);
            document.addEventListener('keyup', onKeyUp, false);
        } else {
            isLocked = false;
            vgaStatusText.style.color = '#000';
            vgaStatusText.innerText = 'Click screen to capture mouse/keyboard. Press ESC to release.';

            document.removeEventListener('mousemove', onMouseMove, false);
            document.removeEventListener('keydown', onKeyDown, false);
            document.removeEventListener('keyup', onKeyUp, false);
        }
    }, false);

    function onMouseMove(e) {
        if (socket.readyState === WebSocket.OPEN) {
            // Simplified button tracking mapping to 1, 2, 4. (For now we send 0 since we just track movement)
            socket.send(JSON.stringify({ type: 'MOUSE', dx: e.movementX, dy: e.movementY, btn: 0 }));
        }
    }

    function onKeyDown(e) {
        e.preventDefault(); // Prevent browser shortcuts
        if (socket.readyState === WebSocket.OPEN) {
            socket.send(JSON.stringify({ type: 'KEY', code: e.keyCode, action: 'DOWN' }));
        }
    }

    function onKeyUp(e) {
        e.preventDefault(); // Prevent browser shortcuts
        if (socket.readyState === WebSocket.OPEN) {
            socket.send(JSON.stringify({ type: 'KEY', code: e.keyCode, action: 'UP' }));
        }
    }

    const ledTx = document.getElementById('led-tx');
    const ledRx = document.getElementById('led-rx');
    const vmExitStat = document.getElementById('vmexit-stat');
    const uplinkBtn = document.getElementById('test-uplink-btn');

    uplinkBtn.addEventListener('click', () => {
        if (socket.readyState === WebSocket.OPEN) {
            appendLog('> Initiating Real-World Uplink Test via Virtual NAT Gateway...');
            socket.send(JSON.stringify({ type: 'NET_OUTBOUND', payload: 'GET / HTTP/1.1' }));
        } else {
            appendLog('[ERROR] WebSocket offline.');
        }
    });

    function blinkLed(ledElement) {
        ledElement.style.backgroundColor = '#0f0';
        ledElement.style.boxShadow = '0 0 5px #0f0, inset 1px 1px #8f8';
        setTimeout(() => {
            ledElement.style.backgroundColor = '#555';
            ledElement.style.boxShadow = 'inset 1px 1px #222';
        }, 100);
    }

    socket.onmessage = (event) => {
        if (event.data.includes("[VGA_FRAME_UPDATE]")) {
            drawVGAFrame();
            return;
        } else if (event.data.includes("[NET_TX]")) {
            blinkLed(ledTx);
            return;
        } else if (event.data.includes("[NET_RX]")) {
            blinkLed(ledRx);
            return;
        }

        try {
            const dataObj = JSON.parse(event.data);
            if (dataObj.type === "VMEXIT_COUNT") {
                vmExitStat.innerText = `VMExits / sec: ${dataObj.count}`;
                return;
            } else if (dataObj.type === "NET_INBOUND") {
                appendLog(`[UPLINK] Real-World Response Received: ${dataObj.data}`);
                return;
            }
        } catch (e) {
            // Not JSON, continue to append log
        }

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
