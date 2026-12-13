'use strict';

// 验证 Host 端即使暂时不推二进制帧，只要有 WebSocket ping/pong 保活，
// broker 就不会按 idle 误踢。配合短 HOST_IDLE_TIMEOUT_MS 做本地快速测试。

const WebSocket = require('ws');

const ROOM = process.argv[2] || '654321';
const URL = process.argv[3] || 'ws://127.0.0.1:3000';
const HOLD_MS = parseInt(process.argv[4] || '2800', 10);

const ws = new WebSocket(URL);
let authed = false;

console.log(`[idle-probe] connecting ${URL} room=${ROOM}`);

ws.on('open', () => {
    console.log('[idle-probe] connected, auth as host');
    ws.send(JSON.stringify({ type: 'auth', role: 'host', room: ROOM }));
});

ws.on('message', (data, isBinary) => {
    if (isBinary) return;
    const text = data.toString('utf8');
    console.log('[idle-probe] text:', text);
    let msg = null;
    try { msg = JSON.parse(text); } catch (_) {}
    if (msg && msg.type === 'auth_ok') {
        authed = true;
        setInterval(() => {
            if (ws.readyState === WebSocket.OPEN) ws.ping('tn');
        }, 300).unref();
        setTimeout(() => {
            console.log('[idle-probe] still open after hold, closing normally');
            ws.close(1000, 'ok');
        }, HOLD_MS).unref();
    }
    if (msg && msg.error) {
        console.error('[idle-probe] broker error:', text);
        process.exit(1);
    }
});

ws.on('close', (code, reason) => {
    console.log('[idle-probe] closed', code, reason && reason.toString());
    if (!authed || code === 4009) process.exit(2);
    process.exit(0);
});

ws.on('error', (err) => {
    console.error('[idle-probe] ws error:', err.message);
    process.exit(1);
});

setTimeout(() => {
    console.error('[idle-probe] timeout');
    process.exit(3);
}, HOLD_MS + 3000).unref();
