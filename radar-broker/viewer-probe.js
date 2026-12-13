'use strict';

// Viewer 端真实数据探针:连上 broker、做 viewer auth、收到第一帧二进制解析出来看看
// 用法: node viewer-probe.js <房间号> <broker> [分享令牌]

const WebSocket = require('ws');

const ROOM = process.argv[2] || '123456';
const URL  = process.argv[3] || 'ws://127.0.0.1:80';
const TOKEN = String(process.argv[4] || '').trim();

const heroNames = ['', 'Bot', 'Jett', 'Sage', 'Phoenix', 'Reyna', 'Sova', 'Viper', 'Raze', 'Cypher',
                   'Breach', 'Skye', 'Killjoy', 'Brimstone', 'Omen', 'Yoru', 'Astra', 'KAYO',
                   'Chamber', 'Neon', 'Fade', 'Gekko', 'Deadlock', 'Iso', 'Clove', 'Vyse', 'Tejo', 'Waylay', 'Harbor', 'Veto'];
const mapNames = ['', 'Ascent', 'Duality', 'Port', 'Triad', 'Bonsai', 'Foxtrot', 'Canyon', 'Rook',
                  'Pitt', 'Jam', 'Juliett', 'Abyss', 'Plummet'];

function parseFrame(buf) {
    if (buf[0] !== 0x01) return { error: 'bad type ' + buf[0] };
    const mapId = buf[1], myTeam = buf[2], count = buf[3];
    const players = [];
    let off = 4;
    for (let i = 0; i < count; i++) {
        const x = buf.readInt16LE(off) * 10; off += 2;
        const y = buf.readInt16LE(off) * 10; off += 2;
        const rot = buf.readUInt16LE(off) / 10; off += 2;
        const team = buf[off++], heroId = buf[off++], hp = buf[off++],
              ap = buf[off++], weaponId = buf[off++], flags = buf[off++];
        players.push({
            i, x, y, rot, team,
            hero: heroNames[heroId] || `?${heroId}`,
            hp, ap, weaponId,
            isSelf: !!(flags & 0x02),
            isTeammate: !!(flags & 0x01),
            hasC4: !!(flags & 0x04),
        });
    }
    let spike = null;
    if (off + 12 <= buf.length) {
        const active = buf[off++];
        if (active) {
            const rt = buf.readUInt16LE(off) / 10; off += 2;
            const tt = buf.readUInt16LE(off) / 10; off += 2;
            const pg = buf.readUInt16LE(off) / 1000; off += 2;
            const sflags = buf[off++];
            const sx = buf.readInt16LE(off) * 10; off += 2;
            const sy = buf.readInt16LE(off) * 10; off += 2;
            spike = { active: true, rt, tt, pg, sflags, sx, sy };
        } else {
            off += 11;
        }
    }
    return { mapId, mapName: mapNames[mapId] || `?${mapId}`, myTeam, count, players, spike };
}

console.log(`[probe] connecting ${URL} room=${ROOM} token=${TOKEN ? 'on' : 'legacy'}`);
const ws = new WebSocket(URL);
let framesGot = 0;
const MAX_FRAMES = 3;

ws.on('open', () => {
    console.log('[probe] connected, auth as viewer');
    const auth = { type: 'auth', role: 'viewer', room: ROOM };
    if (TOKEN) auth.token = TOKEN;
    ws.send(JSON.stringify(auth));
});

ws.on('message', (data, isBinary) => {
    if (!isBinary) {
        console.log('[probe] text:', data.toString('utf8'));
        return;
    }
    framesGot++;
    const parsed = parseFrame(data);
    console.log(`[probe] frame #${framesGot} bytes=${data.length}`);
    console.log(JSON.stringify(parsed, null, 2));
    if (framesGot >= MAX_FRAMES) {
        console.log('[probe] got enough samples, closing');
        ws.close();
    }
});

ws.on('close', () => process.exit(0));
ws.on('error', (e) => { console.error('[probe] err:', e.message); process.exit(1); });

setTimeout(() => { console.error('[probe] timeout'); process.exit(2); }, 15000);
