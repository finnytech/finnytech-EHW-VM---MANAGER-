const express = require('express');
const http = require('http');
const WebSocket = require('ws');
const path = require('path');
const { spawn } = require('child_process');

const app = express();
const server = http.createServer(app);
const wss = new WebSocket.Server({ server });

const PORT = process.env.PORT || 3000;

app.use(express.static(path.join(__dirname, 'public')));

wss.on('connection', (ws) => {
    console.log('Client connected to EHW Web Manager');

    ws.on('message', (message) => {
        const command = message.toString();
        if (command === 'START_VM') {
            console.log('Received START_VM command');

            // Send initial boot logs
            const logs = [
                "[+] Booting EHW Enterprise VMM...",
                "[+] Allocating memory: 20TB VRAM Sparse Mapping...",
                "[+] Initiating 60,000 x86_64 Cores...",
                "[+] Connecting 70 TPU Nodes & 50 LPU Clusters...",
                "[+] Mounting 50PB NVMe Array...",
                "[+] BIOS OVMF.fd Loaded at Reset Vector 0xFFFFFFF0.",
                "[+] Core sync achieved. Executing machine code..."
            ];

            // Stub for child_process simulating launching BOOTX64.EFI via QEMU or Bare-Metal execution
            const efiSimulatorProcess = spawn('node', ['-e', `
                const logs = ${JSON.stringify(logs)};
                let d = 500;
                logs.forEach((log) => {
                    setTimeout(() => console.log(log), d);
                    d += 800;
                });
                setInterval(() => console.log("[*] System Cycle Tick - All 60,000 Cores OK"), 3000);
            `]);

            efiSimulatorProcess.stdout.on('data', (data) => {
                const msgs = data.toString().trim().split('\\n');
                msgs.forEach(msg => {
                    if (ws.readyState === WebSocket.OPEN && msg.length > 0) {
                        ws.send(msg);
                    }
                });
            });

            efiSimulatorProcess.stderr.on('data', (data) => {
                if (ws.readyState === WebSocket.OPEN) {
                    ws.send('[ERROR] ' + data.toString().trim());
                }
            });
        }
    });
});

server.listen(PORT, () => {
    console.log(`EHW Retro Control Center running on http://localhost:${PORT}`);
});
