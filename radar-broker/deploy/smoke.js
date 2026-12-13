'use strict';

const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const fs = require('node:fs');
const path = require('node:path');
const WebSocket = require('ws');

const base = new URL(process.argv[2] || 'http://127.0.0.1:3000');
const room = String(crypto.randomInt(100000, 1000000));
const sockets = [];
const root = path.resolve(__dirname, '..');
const wsUrl = new URL(base);
wsUrl.protocol = base.protocol === 'https:' ? 'wss:' : 'ws:';

function waitFor(ws, predicate) {
    return new Promise((resolve, reject) => {
        const timer = setTimeout(() => finish(new Error('message timeout')), 8000);
        function finish(err, data) {
            clearTimeout(timer);
            ws.off('message', onMessage);
            ws.off('error', onError);
            ws.off('close', onClose);
            err ? reject(err) : resolve(data);
        }
        function onMessage(data, binary) {
            try { if (predicate(data, binary)) finish(null, data); }
            catch (err) { finish(err); }
        }
        const onError = err => finish(err);
        const onClose = () => finish(new Error('socket closed before expected message'));
        ws.on('message', onMessage);
        ws.on('error', onError);
        ws.on('close', onClose);
    });
}

async function connect(role) {
    const ws = new WebSocket(wsUrl, { handshakeTimeout: 8000 });
    sockets.push(ws);
    const authenticated = waitFor(ws, (data, binary) => {
        if (binary) return false;
        const message = JSON.parse(data.toString());
        if (message.error && message.error !== 'host_offline') throw new Error(message.error);
        return message.type === 'auth_ok' && message.role === role;
    });
    ws.on('open', () => ws.send(JSON.stringify({ type: 'auth', role, room })));
    await authenticated;
    return ws;
}

function files(dir) {
    return fs.readdirSync(dir, { withFileTypes: true }).flatMap(entry => {
        const name = path.join(dir, entry.name);
        return entry.isDirectory() ? files(name) : [name];
    });
}

async function main() {
    const health = await fetch(new URL('/healthz', base), { signal: AbortSignal.timeout(8000) });
    assert.equal(health.status, 200);
    assert.equal((await health.json()).ok, true);
    const publicDir = path.join(root, 'public');
    const assets = files(publicDir);
    for (const file of assets) {
        const relative = path.relative(publicDir, file).split(path.sep).join('/');
        const response = await fetch(new URL('/' + relative, base), { signal: AbortSignal.timeout(15000) });
        assert.equal(response.status, 200, relative);
        const actual = Buffer.from(await response.arrayBuffer());
        assert.equal(crypto.createHash('sha256').update(actual).digest('hex'),
            crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex'), relative);
    }
    const roomPage = await fetch(new URL('/' + room, base), { signal: AbortSignal.timeout(8000) });
    assert.equal(roomPage.status, 200);
    assert.match(await roomPage.text(), /id="roomInput"/);
    const host = await connect('host');
    const viewer = await connect('viewer');
    const config = JSON.stringify({ type: 'config', web_fps: 60, small_map_mode: false });
    const configReceived = waitFor(viewer, (data, binary) => !binary && data.toString() === config);
    host.send(config);
    await configReceived;
    // Native EncodeFrame layout: 4-byte header + 20 bytes/player + 22-byte spike.
    const frame = Buffer.alloc(4 + 20 * 2 + 22);
    frame.set([2, 13, 0, 2]);
    for (let i = 0; i < 2; i++) {
        const at = 4 + i * 20;
        frame.writeFloatLE(1037.5 + i * 200, at);
        frame.writeFloatLE(-4512.5, at + 4);
        frame.writeFloatLE(90, at + 8);
        frame.set([i, 3 + i, 100, 50, 15, i === 0 ? 2 : 0, 0, 0], at + 12);
    }
    const received = waitFor(viewer, (_data, binary) => binary);
    host.send(frame, { binary: true });
    assert.deepEqual(await received, frame);
    const offline = waitFor(viewer, (data, binary) => !binary && JSON.parse(data.toString()).error === 'host_offline');
    host.close(1000);
    await offline;
    console.log(JSON.stringify({ ok: true, base: base.origin, room, assets: assets.length,
        frameVersion: 2, frameBytes: frame.length, byteExact: true, hostOffline: true }));
}

main().catch(err => { console.error(err); process.exitCode = 1; }).finally(() => {
    for (const ws of sockets) ws.terminate();
});
