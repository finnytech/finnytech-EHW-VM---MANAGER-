const express = require('express');
const http = require('http');
const WebSocket = require('ws');
const path = require('path');
const { spawn } = require('child_process');
const multer = require('multer');
const fs = require('fs');
const https = require('https');

const app = express();
const server = http.createServer(app);
const wss = new WebSocket.Server({ server });

const PORT = process.env.PORT || 3000;

const storage = multer.diskStorage({
    destination: (req, file, cb) => {
        const dir = path.join(__dirname, 'virtual_drives');
        if (!fs.existsSync(dir)){
            fs.mkdirSync(dir);
        }
        cb(null, dir);
    },
    filename: (req, file, cb) => {
        cb(null, file.originalname);
    }
});
const upload = multer({ storage: storage });

app.use(express.static(path.join(__dirname, 'public')));

app.post('/api/mount', upload.single('payload'), (req, res) => {
    if (!req.file) {
        return res.status(400).json({ error: 'No file uploaded.' });
    }
    res.json({ message: 'File mounted successfully', filename: req.file.filename });
});

wss.on('connection', (ws) => {
    console.log('Client connected to EHW Web Manager');

    ws.on('message', (message) => {
        try {
            const payload = JSON.parse(message.toString());

            if (payload.type === 'MOUSE') {
                console.log(`[USB] Mouse moved: dx=${payload.dx}, dy=${payload.dy}, btn=${payload.btn}`);
                return;
            } else if (payload.type === 'KEY') {
                console.log(`[USB] Key ${payload.action}: code=${payload.code}`);
                return;
            } else if (payload.type === 'NET_OUTBOUND') {
                // Simulate acting as a NAT Router for the EHW Guest OS
                console.log(`[NET] Routing outbound internet request...`);
                https.get('https://www.google.com', (res) => {
                    let data = '';
                    res.on('data', (chunk) => {
                        data += chunk;
                    });
                    res.on('end', () => {
                        console.log(`[NET] Response received. Relaying to EHW...`);
                        if (ws.readyState === WebSocket.OPEN) {
                            ws.send(JSON.stringify({
                                type: 'NET_INBOUND',
                                data: data.substring(0, 50) + "..."
                            }));
                        }
                    });
                }).on('error', (err) => {
                    console.log(`[NET] Routing Error: ${err.message}`);
                });
                return;
            }

            if (payload.command === 'START_VM') {
                const isPrebuilt = payload.filename === 'EHW_BIOS.fd';
            console.log(`Received START_VM command. Payload: ${payload.filename || 'default.fd'} (Pre-built: ${isPrebuilt})`);

            // Send initial boot logs
            const logs = [
                "[+] Booting EHW Enterprise VMM...",
                isPrebuilt ? "[+] Sourcing payloads from OS Foundry Virtual Drive..." : "[+] Sourcing custom payload from Virtual Drive...",
                "[+] Allocating memory: 20TB VRAM Sparse Mapping...",
                "[*] ACPI MADT: 60000 Cores registered...",
                "[+] Initiating 60,000 x86_64 Cores...",
                "[*] IOAPIC Initialized. Routing IRQs to 60,000 Local APICs...",
                "[+] Connecting 70 TPU Nodes & 50 LPU Clusters...",
                "[+] Mounting 50PB NVMe Array...",
                `[+] BIOS ${payload.filename || 'OVMF.fd'} Loaded at Reset Vector 0xFFFFFFF0.`,
                "[+] Core sync achieved. Executing machine code...",
                "[+] EHW ENTERPRISE VMM: PCIe Root Complex & VGA Framebuffer Online..."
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

                // Simulate VGA framebuffer updates being dispatched by the hardware matrix
                setInterval(() => console.log("[VGA_FRAME_UPDATE]"), 1500);

                // Simulate sporadic Network TX / RX events (Virtio-Net traffic)
                setInterval(() => {
                    if (Math.random() > 0.3) console.log("[NET_TX]");
                    if (Math.random() > 0.5) console.log("[NET_RX]");
                }, 400);

                // Simulate VMEXIT statistics counter based on the 60,000 cores intercepting privileged instructions
                setInterval(() => {
                    const vmExits = Math.floor(Math.random() * (1450000 - 850000 + 1)) + 850000;
                    console.log(JSON.stringify({ type: "VMEXIT_COUNT", count: vmExits.toLocaleString() }));
                }, 1000);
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
        } catch (e) {
            console.error("Failed to parse websocket message", e);
        }
    });
});

server.listen(PORT, () => {
    console.log(`EHW Retro Control Center running on http://localhost:${PORT}`);
});
