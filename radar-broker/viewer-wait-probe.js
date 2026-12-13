'use strict';

// 验证 viewer 先进入房间时不会被 broker 断开，并且 Host 后上线后能收到帧。
// 用法: node viewer-wait-probe.js [房间号] [broker地址] [分享令牌]

const WebSocket = require('ws');

const ROOM = process.argv[2] || String(Math.floor(100000 + Math.random() * 900000));
const URL = process.argv[3] || 'ws://127.0.0.1:3000';
const TOKEN = String(process.argv[4] || '').trim();

function buildFrame() {
    const buf = Buffer.alloc(16);
    buf[0] = 0x01;
    buf[1] = 1;
    buf[2] = 0;
    buf[3] = 1;
    buf.writeInt16LE(0, 4);
    buf.writeInt16LE(0, 6);
    buf.writeUInt16LE(0, 8);
    buf[10] = 0;
    buf[11] = 2;
    buf[12] = 100;
    buf[13] = 50;
    buf[14] = 15;
    buf[15] = 0x02;
    return buf;
}

let sawOffline = false;
let sawOnline = false;
let gotFrame = false;
let viewerClosed = false;

console.log(`[wait-probe] viewer first url=${URL} room=${ROOM} token=${TOKEN ? 'on' : 'legacy'}`);
const viewer = new WebSocket(URL);

viewer.on('open', () => {
    const auth = { type: 'auth', role: 'viewer', room: ROOM };
    if (TOKEN) auth.token = TOKEN;
    viewer.send(JSON.stringify(auth));
});

viewer.on('message', (data, isBinary) => {
    if (isBinary) {
        gotFrame = true;
        return;
    }
    let msg;
    try { msg = JSON.parse(data.toString('utf8')); }
    catch (_) { return; }
    console.log('[wait-probe] viewer text', msg);
    if (msg.error === 'host_offline') sawOffline = true;
    if (msg.type === 'host_online') sawOnline = true;
});

viewer.on('close', (code, reason) => {
    viewerClosed = true;
    console.error('[wait-probe] viewer closed', code, reason && reason.toString());
});

viewer.on('error', (err) => {
    console.error('[wait-probe] viewer error', err.message);
});

setTimeout(() => {
    console.log('[wait-probe] host later');
    const host = new WebSocket(URL);
    host.on('open', () => {
        const auth = { type: 'auth', role: 'host', room: ROOM };
        if (TOKEN) auth.token = TOKEN;
        host.send(JSON.stringify(auth));
    });
    host.on('message', (data, isBinary) => {
        if (isBinary) return;
        let msg;
        try { msg = JSON.parse(data.toString('utf8')); }
        catch (_) { return; }
        console.log('[wait-probe] host text', msg);
        if (msg.type === 'auth_ok' && msg.role === 'host') {
            setTimeout(() => {
                if (host.readyState === WebSocket.OPEN) host.send(buildFrame(), { binary: true });
            }, 200);
        }
    });
    host.on('error', (err) => {
        console.error('[wait-probe] host error', err.message);
    });
}, 1000);

setTimeout(() => {
    const ok = sawOffline && sawOnline && gotFrame && !viewerClosed;
    console.log('[wait-probe] result', { ok, sawOffline, sawOnline, gotFrame, viewerClosed });
    try { viewer.close(1000, 'probe done'); } catch (_) {}
    process.exit(ok ? 0 : 1);
}, 3500);
