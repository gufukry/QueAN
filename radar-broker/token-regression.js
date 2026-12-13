'use strict';


const http = require('http');
const path = require('path');
const { spawn } = require('child_process');
const WebSocket = require('ws');

const ROOT = __dirname;
const TOKEN = 'AaBbCcDdEeFfGgHh1234567890_-TOK';
const BAD_TOKEN = 'ZzYyXxWwVvUuTtSs1234567890_-BAD';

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

function freePort() {
    return new Promise((resolve, reject) => {
        const server = http.createServer();
        server.listen(0, '127.0.0.1', () => {
            const port = server.address().port;
            server.close(() => resolve(port));
        });
        server.on('error', reject);
    });
}

function wait(ms) {
    return new Promise(resolve => setTimeout(resolve, ms));
}

function httpGet(url) {
    return new Promise((resolve, reject) => {
        const req = http.get(url, res => {
            res.resume();
            res.on('end', () => resolve(res.statusCode));
        });
        req.on('error', reject);
        req.setTimeout(500, () => {
            req.destroy(new Error('timeout'));
        });
    });
}

async function waitHealth(port) {
    const url = `http://127.0.0.1:${port}/healthz`;
    const deadline = Date.now() + 5000;
    while (Date.now() < deadline) {
        try {
            if (await httpGet(url) === 200) return;
        } catch (_) {}
        await wait(100);
    }
    throw new Error('broker health timeout');
}

async function startBroker() {
    const port = await freePort();
    const child = spawn(process.execPath, [path.join(ROOT, 'server.js')], {
        cwd: ROOT,
        env: {
            ...process.env,
            PORT: String(port),
            STATIC_ROOT: path.join(ROOT, 'public'),
            TRUST_PROXY: 'true',
        },
        stdio: ['ignore', 'pipe', 'pipe'],
    });
    let logs = '';
    child.stdout.on('data', chunk => { logs += chunk.toString(); });
    child.stderr.on('data', chunk => { logs += chunk.toString(); });
    try {
        await waitHealth(port);
    } catch (err) {
        child.kill();
        throw new Error(`${err.message}\n${logs}`);
    }
    return {
        port,
        url: `ws://127.0.0.1:${port}`,
        httpUrl: `http://127.0.0.1:${port}`,
        stop: async () => {
            if (child.exitCode !== null) return;
            child.kill('SIGTERM');
            await Promise.race([
                new Promise(resolve => child.once('exit', resolve)),
                wait(1500),
            ]);
            if (child.exitCode === null) child.kill('SIGKILL');
        },
    };
}

function authPayload(role, room, token) {
    const msg = { type: 'auth', role, room };
    if (token) msg.token = token;
    return JSON.stringify(msg);
}

function openAuthed(url, role, room, token = '', clientIp = '') {
    return new Promise((resolve, reject) => {
        const ws = new WebSocket(url, clientIp
            ? { headers: { 'x-forwarded-for': clientIp } }
            : undefined);
        const messages = [];
        const timer = setTimeout(() => {
            ws.close();
            reject(new Error(`${role} auth timeout room=${room}`));
        }, 3000);
        ws.on('open', () => ws.send(authPayload(role, room, token)));
        ws.on('message', (data, isBinary) => {
            if (isBinary) return;
            let msg;
            try { msg = JSON.parse(data.toString('utf8')); }
            catch (_) { return; }
            messages.push(msg);
            if (msg.type === 'auth_ok' && msg.role === role) {
                clearTimeout(timer);
                resolve({ ws, messages });
            }
            if (msg.error && msg.error !== 'host_offline') {
                clearTimeout(timer);
                reject(new Error(`${role} auth failed ${msg.error}: ${msg.message || ''}`));
            }
        });
        ws.on('error', err => {
            clearTimeout(timer);
            reject(err);
        });
    });
}

function expectRejected(url, role, room, expectedError) {
    return new Promise((resolve, reject) => {
        const ws = new WebSocket(url);
        let sawExpected = false;
        const timer = setTimeout(() => {
            ws.close();
            reject(new Error(`${role} expected ${expectedError} timeout`));
        }, 3000);
        ws.on('open', () => ws.send(authPayload(role, room)));
        ws.on('message', (data, isBinary) => {
            if (isBinary) return;
            let msg;
            try { msg = JSON.parse(data.toString('utf8')); }
            catch (_) { return; }
            if (msg.error === expectedError) sawExpected = true;
        });
        ws.on('close', () => {
            clearTimeout(timer);
            sawExpected ? resolve() : reject(new Error(`${role} close without ${expectedError}`));
        });
        ws.on('error', err => {
            clearTimeout(timer);
            reject(err);
        });
    });
}

function waitBinary(ws, action) {
    return new Promise((resolve, reject) => {
        const timer = setTimeout(() => reject(new Error('binary frame timeout')), 3000);
        ws.on('message', (data, isBinary) => {
            if (!isBinary) return;
            clearTimeout(timer);
            resolve(data);
        });
        action();
    });
}

async function roomOnlyForward(url) {
    const room = '510001';
    const host = await openAuthed(url, 'host', room);
    const viewer = await openAuthed(url, 'viewer', room);
    const frame = await waitBinary(viewer.ws, () => host.ws.send(buildFrame(), { binary: true }));
    if (frame.length !== 16) throw new Error('room-only frame length mismatch');
    host.ws.close();
    viewer.ws.close();
}

async function hostTokenIsIgnored(url) {
    const room = '510002';
    const host = await openAuthed(url, 'host', room, TOKEN);
    const viewer = await openAuthed(url, 'viewer', room);
    const frame = await waitBinary(viewer.ws, () => host.ws.send(buildFrame(), { binary: true }));
    if (frame.length !== 16) throw new Error('host-token ignored frame length mismatch');
    host.ws.close();
    viewer.ws.close();
}

async function viewerTokenDoesNotLockRoom(url) {
    const room = '510003';
    const tokenViewer = await openAuthed(url, 'viewer', room, BAD_TOKEN);
    const host = await openAuthed(url, 'host', room);
    const plainViewer = await openAuthed(url, 'viewer', room);
    const waits = Promise.all([
        waitBinary(tokenViewer.ws, () => {}),
        waitBinary(plainViewer.ws, () => {}),
    ]);
    host.ws.send(buildFrame(), { binary: true });
    const frames = await waits;
    if (frames.some(frame => frame.length !== 16)) {
        throw new Error('viewer-token ignored frame length mismatch');
    }
    host.ws.close();
    tokenViewer.ws.close();
    plainViewer.ws.close();
}

async function duplicateHostRejected(url) {
    const room = '510004';
    const host = await openAuthed(url, 'host', room);
    await expectRejected(url, 'host', room, 'auth_invalid_identity');
    host.ws.close();
}

async function waitingViewerIsNotRateLimited(url) {
    const room = '510005';
    for (let i = 0; i < 12; i += 1) {
        const viewer = await openAuthed(url, 'viewer', room);
        viewer.ws.close();
    }
}

async function multipleViewersAcrossIps(url) {
    const room = '510006';
    const host = await openAuthed(url, 'host', room, '', '198.51.100.1');
    const viewers = [];
    for (let i = 0; i < 12; i += 1) {
        viewers.push(await openAuthed(url, 'viewer', room, '', `203.0.113.${i + 1}`));
    }

    await wait(30);
    const waits = viewers.map(viewer => waitBinary(viewer.ws, () => {}));
    host.ws.send(buildFrame(), { binary: true });
    const frames = await Promise.all(waits);
    if (frames.some(frame => frame.length !== 16)) {
        throw new Error('multi-viewer frame length mismatch');
    }
    const finalStatsReachedAll = viewers.every(viewer => viewer.messages.some(msg =>
        msg.type === 'room_stats' && msg.viewerCount === viewers.length));
    if (!finalStatsReachedAll) {
        throw new Error('multi-viewer room stats mismatch');
    }

    host.ws.close();
    for (const viewer of viewers) viewer.ws.close();
}

async function healthAliases(httpUrl) {
    const healthz = await httpGet(`${httpUrl}/healthz`);
    const health = await httpGet(`${httpUrl}/health`);
    if (healthz !== 200 || health !== 200) {
        throw new Error(`health alias status mismatch ${healthz}/${health}`);
    }
}

async function main() {
    const broker = await startBroker();
    const tests = [
        ['纯房间号转发', () => roomOnlyForward(broker.url)],
        ['旧 Host token 被忽略', () => hostTokenIsIgnored(broker.url)],
        ['viewer token 不锁房', () => viewerTokenDoesNotLockRoom(broker.url)],
        ['重复 Host 拦截', () => duplicateHostRejected(broker.url)],
        ['等待 Host 的 viewer 不被限流', () => waitingViewerIsNotRateLimited(broker.url)],
        ['12 个不同 IP 可同时观看同一房间', () => multipleViewersAcrossIps(broker.url)],
        ['health/healthz 都可用', () => healthAliases(broker.httpUrl)],
    ];
    try {
        for (const [name, run] of tests) {
            await run();
            console.log(`[room-regression] ok ${name}`);
        }
    } finally {
        await broker.stop();
    }
}

main().catch(err => {
    console.error('[room-regression] failed:', err.message);
    process.exit(1);
});
