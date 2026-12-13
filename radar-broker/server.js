'use strict';

const http = require('http');
const fs = require('fs');
const path = require('path');
const { WebSocketServer } = require('ws');

const PORT = parseInt(process.env.PORT || '3000', 10);
const HOST = process.env.HOST || '::';
const STATIC_ROOT = path.resolve(process.env.STATIC_ROOT
    || path.resolve(__dirname, 'public'));
const ROOM_CODE_RE = /^\d{6}$/;
function envInt(name, fallback, min = 1) {
    const raw = process.env[name];
    if (!raw) return fallback;
    const n = parseInt(raw, 10);
    return Number.isFinite(n) && n >= min ? n : fallback;
}

const AUTH_TIMEOUT_MS = envInt('AUTH_TIMEOUT_MS', 5000);
const RATE_WINDOW_MS = envInt('RATE_WINDOW_MS', 60_000);
const RATE_MAX_ATTEMPTS = envInt('RATE_MAX_ATTEMPTS', 8);
const HOST_IDLE_TIMEOUT_MS = envInt('HOST_IDLE_TIMEOUT_MS', 600_000);
const VIEWER_IDLE_TIMEOUT_MS = envInt('VIEWER_IDLE_TIMEOUT_MS', 300_000);
const HEARTBEAT_INTERVAL_MS = envInt('HEARTBEAT_INTERVAL_MS', 15_000);
const HEARTBEAT_MISS_LIMIT = envInt('HEARTBEAT_MISS_LIMIT', 3);
const MAX_VIEWER_BUFFERED_BYTES = envInt('MAX_VIEWER_BUFFERED_BYTES', 256 * 1024);
const TRUST_PROXY = /^(1|true|yes)$/i.test(process.env.TRUST_PROXY || '');

const rooms = new Map();
const attemptCounts = new Map();

function logLine(tag, msg) {
    const t = new Date().toISOString();
    console.log(`${t} [${tag}] ${msg}`);
}

function getOrCreateRoom(code) {
    let room = rooms.get(code);
    if (!room) {
        room = { code, host: null, viewers: new Set(), lastConfig: null };
        rooms.set(code, room);
    }
    return room;
}

function dropEmptyRoom(room) {
    if (!room.host && room.viewers.size === 0) rooms.delete(room.code);
}

function sendJson(ws, obj) {
    if (ws.readyState !== ws.OPEN) return;
    try { ws.send(JSON.stringify(obj)); } catch (_) {}
}

function rateKey(ip, room) {
    return `${ip}|${room}`;
}

function rateCheck(key) {
    const now = Date.now();
    let entry = attemptCounts.get(key);
    if (!entry || now - entry.first > RATE_WINDOW_MS) {
        entry = { first: now, n: 0 };
        attemptCounts.set(key, entry);
    }
    entry.n += 1;
    if (entry.n > RATE_MAX_ATTEMPTS) {
        const seconds = Math.ceil((RATE_WINDOW_MS - (now - entry.first)) / 1000);
        return { ok: false, seconds: Math.max(seconds, 1) };
    }
    return { ok: true };
}

function rateReset(key) {
    attemptCounts.delete(key);
}

function pruneRateCounters(now = Date.now()) {
    for (const [key, entry] of attemptCounts) {
        if (!entry || now - entry.first > RATE_WINDOW_MS) {
            attemptCounts.delete(key);
        }
    }
}

function broadcastToViewers(room, frame, isBinary) {
    let alive = 0;
    const now = Date.now();
    for (const viewer of room.viewers) {
        if (viewer.readyState !== viewer.OPEN) continue;
        const info = viewer._titanInfo;
        if (viewer.bufferedAmount > MAX_VIEWER_BUFFERED_BYTES) {
            if (info) info.skippedFrames = (info.skippedFrames || 0) + 1;
            continue;
        }
        try {
            viewer.send(frame, { binary: isBinary });
            if (info) info.lastSeen = now;
            alive += 1;
        } catch (_) {}
    }
    return alive;
}

function maybeRememberHostConfig(room, data, isBinary) {
    if (isBinary || !room) return;
    let msg;
    try { msg = JSON.parse(data.toString('utf8')); }
    catch (_) { return; }
    if (msg && msg.type === 'config') {
        room.lastConfig = data.toString('utf8');
    }
}

function notifyHostOffline(room) {
    for (const viewer of room.viewers) {
        sendJson(viewer, { error: 'host_offline', message: '数据源已断开，请稍后重试' });
    }
}

function notifyHostOnline(room) {
    for (const viewer of room.viewers) {
        sendJson(viewer, { type: 'host_online', message: '数据源已上线' });
        if (room.lastConfig && viewer.readyState === viewer.OPEN) {
            try { viewer.send(room.lastConfig); } catch (_) {}
        }
    }
}

function broadcastRoomStats(room) {
    const hostOnline = Boolean(room.host && room.host.readyState === room.host.OPEN);
    const stats = {
        type: 'room_stats',
        viewerCount: room.viewers.size,
        hostOnline,
    };
    if (hostOnline) sendJson(room.host, stats);
    for (const viewer of room.viewers) sendJson(viewer, stats);
}

function handleAuth(ws, info, msg) {
    const room = String(msg.room || '');
    const role = String(msg.role || '');
    if (!ROOM_CODE_RE.test(room)) {
        logLine('auth!', `bad-room ip=${info.ip} room=${room || '<empty>'}`);
        sendJson(ws, { error: 'room_not_found', attemptsLeft: 0 });
        return ws.close(4001, 'bad room');
    }
    if (role !== 'host' && role !== 'viewer') {
        logLine('auth!', `bad-role room=${room} ip=${info.ip} role=${role || '<empty>'}`);
        sendJson(ws, { error: 'auth_invalid_identity', message: '未知角色' });
        return ws.close(4002, 'bad role');
    }
    const r = getOrCreateRoom(room);
    if (role === 'host') {
        if (r.host && r.host !== ws && r.host.readyState === r.host.OPEN) {
            sendJson(ws, { error: 'auth_invalid_identity', message: '该房间已有数据源在线' });
            return ws.close(4003, 'host taken');
        }
        r.host = ws;
        info.role = 'host';
        info.room = r;
        clearTimeout(info.authTimer);
        logLine('host+', `room=${room} ip=${info.ip} viewers=${r.viewers.size}`);
        sendJson(ws, { type: 'auth_ok', role: 'host', room });
        notifyHostOnline(r);
        broadcastRoomStats(r);
    } else {
        const limitKey = rateKey(info.ip, room);
        const limit = rateCheck(limitKey);
        if (!limit.ok) {
            logLine('viewer!', `rate-limited room=${room} ip=${info.ip} seconds=${limit.seconds}`);
            sendJson(ws, { error: 'rate_limited', seconds: limit.seconds });
            return ws.close(4029, 'rate limited');
        }
        r.viewers.add(ws);
        info.role = 'viewer';
        info.room = r;
        rateReset(limitKey);
        clearTimeout(info.authTimer);
        sendJson(ws, { type: 'auth_ok', role: 'viewer', room });
        broadcastRoomStats(r);
        if (!r.host || r.host.readyState !== r.host.OPEN) {
            logLine('viewer~', `waiting-host room=${room} ip=${info.ip} viewers=${r.viewers.size}`);
            sendJson(ws, { error: 'host_offline', message: '数据源未在线' });
            return;
        }
        logLine('viewer+', `room=${room} ip=${info.ip} viewers=${r.viewers.size}`);
        sendJson(ws, { type: 'host_online', message: '数据源已在线' });
        if (r.lastConfig && ws.readyState === ws.OPEN) {
            try { ws.send(r.lastConfig); } catch (_) {}
        }
    }
}

function handleMessage(ws, info, data, isBinary) {
    if (info.role === null) {
        if (isBinary) {
            sendJson(ws, { error: 'auth_required', message: '需要先发送 auth 消息' });
            return ws.close(4005, 'no auth');
        }
        let msg;
        try { msg = JSON.parse(data.toString('utf8')); }
        catch (_) {
            sendJson(ws, { error: 'auth_invalid_sig', message: '协议格式错误' });
            return ws.close(4006, 'bad json');
        }
        if (msg && msg.type === 'auth') return handleAuth(ws, info, msg);
        sendJson(ws, { error: 'auth_required', message: '首条消息必须是 auth' });
        return ws.close(4007, 'expected auth');
    }
    info.lastSeen = Date.now();
    info.awaitingPong = false;
    info.missedPongs = 0;
    if (info.role === 'host') {
        if (!info.room || info.room.host !== ws) return;
        maybeRememberHostConfig(info.room, data, isBinary);
        broadcastToViewers(info.room, data, isBinary);
    }
}

function cleanupSocket(ws, info, code, reason) {
    clearTimeout(info.authTimer);
    const room = info.room;
    if (!room) return;
    if (info.role === 'host' && room.host === ws) {
        room.host = null;
        notifyHostOffline(room);
        broadcastRoomStats(room);
        logLine('host-', `room=${room.code} ip=${info.ip} reason=${code}/${reason || ''}`);
    } else if (info.role === 'viewer') {
        room.viewers.delete(ws);
        broadcastRoomStats(room);
        const skipped = info.skippedFrames ? ` skipped=${info.skippedFrames}` : '';
        logLine('viewer-', `room=${room.code} ip=${info.ip} left=${room.viewers.size} reason=${code}/${reason || ''}${skipped}`);
    }
    dropEmptyRoom(room);
}

const STATIC_MIME = {
    '.html': 'text/html; charset=utf-8',
    '.js':   'application/javascript; charset=utf-8',
    '.css':  'text/css; charset=utf-8',
    '.json': 'application/json; charset=utf-8',
    '.png':  'image/png',
    '.jpg':  'image/jpeg',
    '.jpeg': 'image/jpeg',
    '.svg':  'image/svg+xml',
    '.ico':  'image/x-icon',
};

function serveStatic(req, res) {
    if (req.method !== 'GET' && req.method !== 'HEAD') {
        res.writeHead(405); return res.end();
    }
    let urlPath;
    try { urlPath = decodeURIComponent(new URL(req.url, 'http://x').pathname); }
    catch (_) { res.writeHead(400); return res.end(); }
    if (urlPath === '/') urlPath = '/index.html';
    if (urlPath === '/healthz' || urlPath === '/health') {
        res.writeHead(200, { 'Content-Type': 'application/json' });
        return res.end(JSON.stringify({ ok: true, rooms: rooms.size }));
    }
    const safe = path.normalize(urlPath).replace(/^([/\\])+/, '');
    const full = path.resolve(STATIC_ROOT, safe);
    const rel = path.relative(STATIC_ROOT, full);
    if (rel.startsWith('..') || path.isAbsolute(rel)) {
        res.writeHead(403); return res.end();
    }
    fs.stat(full, (err, st) => {
        if (err || !st.isFile()) {
            const wantsAppRoute = req.method === 'GET'
                && !path.extname(urlPath)
                && urlPath !== '/healthz'
                && urlPath !== '/health';
            if (wantsAppRoute) {
                const index = path.resolve(STATIC_ROOT, 'index.html');
                return fs.stat(index, (indexErr, indexSt) => {
                    if (indexErr || !indexSt.isFile()) {
                        res.writeHead(404); return res.end('not found');
                    }
                    res.writeHead(200, {
                        'Content-Type': STATIC_MIME['.html'],
                        'Content-Length': indexSt.size,
                        'Cache-Control': 'no-cache',
                    });
                    if (req.method === 'HEAD') return res.end();
                    fs.createReadStream(index).pipe(res);
                });
            }
            res.writeHead(404); return res.end('not found');
        }
        const ext = path.extname(full).toLowerCase();
        const cacheControl = (ext === '.html' || ext === '.js' || ext === '.css')
            ? 'no-cache'
            : 'public, max-age=3600';
        res.writeHead(200, {
            'Content-Type': STATIC_MIME[ext] || 'application/octet-stream',
            'Content-Length': st.size,
            'Cache-Control': cacheControl,
        });
        if (req.method === 'HEAD') return res.end();
        fs.createReadStream(full).pipe(res);
    });
}

const httpServer = http.createServer(serveStatic);
const wss = new WebSocketServer({ server: httpServer, maxPayload: 64 * 1024 });

function clientIp(req) {
    const xff = req.headers['x-forwarded-for'];
    if (TRUST_PROXY && typeof xff === 'string' && xff.length) return xff.split(',')[0].trim();
    return req.socket.remoteAddress || '?';
}

wss.on('connection', (ws, req) => {
    const info = {
        ip: clientIp(req),
        role: null,
        room: null,
        lastSeen: Date.now(),
        awaitingPong: false,
        missedPongs: 0,
        skippedFrames: 0,
        authTimer: setTimeout(() => {
            logLine('auth!', `timeout ip=${info.ip}`);
            sendJson(ws, { error: 'auth_required', message: '认证超时' });
            ws.close(4008, 'auth timeout');
        }, AUTH_TIMEOUT_MS),
    };
    ws._titanInfo = info;
    ws.on('ping', () => {
        info.lastSeen = Date.now();
        info.awaitingPong = false;
        info.missedPongs = 0;
    });
    ws.on('pong', () => {
        info.lastSeen = Date.now();
        info.awaitingPong = false;
        info.missedPongs = 0;
    });
    ws.on('message', (data, isBinary) => handleMessage(ws, info, data, isBinary));
    ws.on('close', (code, reason) => cleanupSocket(ws, info, code, reason && reason.toString()));
    ws.on('error', (err) => {
        logLine('ws!', `role=${info.role || '-'} room=${info.room ? info.room.code : '-'} ip=${info.ip} error=${err.message}`);
    });
});

const heartbeat = setInterval(() => {
    const now = Date.now();
    pruneRateCounters(now);
    wss.clients.forEach((ws) => {
        const info = ws._titanInfo;
        if (!info) return;
        if (ws.readyState !== ws.OPEN) return;
        const idleLimit = info.role === 'viewer' ? VIEWER_IDLE_TIMEOUT_MS : HOST_IDLE_TIMEOUT_MS;
        const idleMs = now - info.lastSeen;
        if (info.awaitingPong) {
            info.missedPongs += 1;
        } else {
            info.missedPongs = 0;
        }
        if (info.role && idleMs > idleLimit && info.missedPongs >= HEARTBEAT_MISS_LIMIT) {
            logLine('idle!', `closing role=${info.role} room=${info.room ? info.room.code : '-'} ip=${info.ip} idleMs=${idleMs} missedPongs=${info.missedPongs}`);
            try { ws.close(4009, 'idle'); } catch (_) {}
            return;
        }
        info.awaitingPong = true;
        try { ws.ping('tn'); } catch (_) {}
    });
}, HEARTBEAT_INTERVAL_MS);

httpServer.listen(PORT, HOST, () => {
    logLine('boot', `listening on ${HOST}:${PORT} static=${STATIC_ROOT}`);
});

function shutdown(sig) {
    logLine('boot', `shutdown ${sig}`);
    clearInterval(heartbeat);
    wss.close();
    httpServer.close(() => process.exit(0));
    setTimeout(() => process.exit(1), 3000).unref();
}
process.on('SIGINT', () => shutdown('SIGINT'));
process.on('SIGTERM', () => shutdown('SIGTERM'));
