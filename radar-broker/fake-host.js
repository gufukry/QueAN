'use strict';

// Fake Host: 模拟 ELF 端,默认以 60Hz 推二进制雷达帧到 broker
// 用法: node fake-host.js [房间号] [broker地址] [分享令牌]
//   房间号默认 123456
//   broker 默认 ws://127.0.0.1:3000

const WebSocket = require('ws');
const { MAP_TRANSFORMS } = require('./public/radar-transform.js');

const ROOM = process.argv[2] || '123456';
const URL  = process.argv[3] || 'ws://127.0.0.1:3000';
const TOKEN = String(process.argv[4] || '').trim();
const HZ = Math.max(1, Math.min(60, parseInt(process.env.FAKE_RADAR_HZ || '60', 10) || 60));

const MAP_CODES = [
    '', 'Ascent', 'Duality', 'Port', 'Triad', 'Bonsai', 'Foxtrot',
    'Canyon', 'Rook', 'Pitt', 'Jam', 'Juliett', 'YouSuiDiKu', 'Plummet',
];
const MAP_ID = Math.max(1, Math.min(13, parseInt(process.env.FAKE_RADAR_MAP_ID || '1', 10) || 1));
const MAP_CODE = MAP_CODES[MAP_ID];
const MAP_TRANSFORM = MAP_TRANSFORMS[MAP_CODE];
const X_MIN = MAP_TRANSFORM.xMin, X_MAX = MAP_TRANSFORM.xMax;
const Y_MIN = MAP_TRANSFORM.yMin, Y_MAX = MAP_TRANSFORM.yMax;
const CX = (X_MIN + X_MAX) / 2;   // 1037.5
const CY = (Y_MIN + Y_MAX) / 2;   // -4512.5
const RADIUS = Math.min(X_MAX - X_MIN, Y_MAX - Y_MIN) * 0.31;

const MY_TEAM = 0;                // 0 = 蓝队
const HEROES = [28, 3, 4, 5, 6, 7, 8, 9, 12, 13]; // Harbor Sage Phoenix Reyna Sova Viper Raze Cypher Killjoy Brimstone
const WEAPON_VANDAL = 15;

function buildFrame(tickSec) {
    // 帧头 4B + 玩家 12B × 10 + spike 12B = 4 + 120 + 12 = 136 字节
    const N = HEROES.length;
    const buf = Buffer.alloc(4 + N * 12 + 12);
    let off = 0;

    // [type=0x01][mapId][myTeam][playerCount]
    buf.writeUInt8(0x01, off++);
    buf.writeUInt8(MAP_ID, off++);
    buf.writeUInt8(MY_TEAM, off++);
    buf.writeUInt8(N, off++);

    // 玩家:0-4 蓝队顺时针转,5-9 红队逆时针转,自己是 idx 0
    for (let i = 0; i < N; i++) {
        const isBlue = i < 5;
        const dir = isBlue ? 1 : -1;
        const baseAngle = (i % 5) * (2 * Math.PI / 5);
        const angle = baseAngle + dir * tickSec * 0.4;          // 每秒转 0.4 弧度 ≈ 23°
        const wx = CX + Math.cos(angle) * RADIUS;
        const wy = CY + Math.sin(angle) * RADIUS;
        const rotDeg = (((angle * 180 / Math.PI) + 90) % 360 + 360) % 360;     // 朝向切线,规范化到 [0,360)

        // ÷10 缩放 → int16 le
        buf.writeInt16LE(Math.round(wx / 10), off); off += 2;
        buf.writeInt16LE(Math.round(wy / 10), off); off += 2;
        buf.writeUInt16LE(Math.round(rotDeg * 10) % 3600, off); off += 2;

        const team = isBlue ? 0 : 1;
        buf.writeUInt8(team, off++);
        buf.writeUInt8(HEROES[i], off++);
        buf.writeUInt8(100, off++);              // hp
        buf.writeUInt8(50, off++);               // ap
        buf.writeUInt8(WEAPON_VANDAL, off++);
        // flags: bit0=teammate, bit1=self, bit2=hasC4
        let flags = 0;
        if (i === 0) flags |= 0x02;              // self
        if (isBlue && i !== 0) flags |= 0x01;    // teammate
        if (i === 2) flags |= 0x04;              // hasC4 → Phoenix 带包
        buf.writeUInt8(flags, off++);
    }

    // Spike 段:tickSec 第 10 秒起爆,放在 A 点附近
    const spikeActive = tickSec > 10 && tickSec < 55;
    if (spikeActive) {
        const t = tickSec - 10;
        const totalSec = 45;
        const remaining = Math.max(0, totalSec - t);
        const progress = Math.min(1, t / totalSec);
        buf.writeUInt8(1, off++);                                // active
        buf.writeUInt16LE(Math.round(remaining * 10), off); off += 2;  // rt ×10
        buf.writeUInt16LE(Math.round(totalSec * 10), off); off += 2;   // tt ×10
        buf.writeUInt16LE(Math.round(progress * 1000), off); off += 2; // pg ×1000
        buf.writeUInt8(0, off++);                                // sflags: 没人拆
        buf.writeInt16LE(Math.round(-1500 / 10), off); off += 2; // A 点(左上,Ascent)
        buf.writeInt16LE(Math.round(-9000 / 10), off); off += 2;
    } else {
        buf.writeUInt8(0, off++);
        off += 11;
    }

    return buf;
}

console.log(`[fake-host] connecting ${URL} room=${ROOM} map=${MAP_CODE} token=${TOKEN ? 'on' : 'legacy'}`);
const ws = new WebSocket(URL);
let startMs = 0;
let tickTimer = null;

ws.on('open', () => {
    console.log('[fake-host] connected, sending auth');
    const auth = { type: 'auth', role: 'host', room: ROOM };
    if (TOKEN) auth.token = TOKEN;
    ws.send(JSON.stringify(auth));
});

ws.on('message', (data, isBinary) => {
    if (isBinary) return;
    let msg;
    try { msg = JSON.parse(data.toString('utf8')); } catch (_) { return; }
    console.log('[fake-host] recv', msg);
    if (msg.type === 'auth_ok' && msg.role === 'host') {
        startMs = Date.now();
        tickTimer = setInterval(() => {
            const tickSec = (Date.now() - startMs) / 1000;
            const frame = buildFrame(tickSec);
            if (ws.readyState === ws.OPEN) ws.send(frame, { binary: true });
        }, Math.max(1, Math.round(1000 / HZ)));
        console.log(`[fake-host] streaming ${HZ}Hz frames, ctrl-c to stop`);
    }
    if (msg.error) {
        console.error('[fake-host] error from broker:', msg);
        process.exit(1);
    }
});

ws.on('close', (code, reason) => {
    console.log('[fake-host] closed', code, reason && reason.toString());
    if (tickTimer) clearInterval(tickTimer);
    process.exit(0);
});

ws.on('error', (err) => {
    console.error('[fake-host] ws error:', err.message);
});

process.on('SIGINT', () => { try { ws.close(1000); } catch (_) {} });
