'use strict';

const canvas = document.getElementById('radar');
const ctx = canvas.getContext('2d', { alpha: false });
const joinView = document.getElementById('joinView');
const roomInput = document.getElementById('roomInput');
const serverInput = document.getElementById('serverInput');
const connectBtn = document.getElementById('connectBtn');
const disconnectBtn = document.getElementById('disconnectBtn');
const panelBtn = document.getElementById('panelBtn');
const closePanelBtn = document.getElementById('closePanelBtn');
const settingsPanel = document.getElementById('settingsPanel');
const joinError = document.getElementById('joinError');
const statusBar = document.getElementById('statusBar');
const statusDot = document.getElementById('statusDot');
const statusText = document.getElementById('statusText');
const frameText = document.getElementById('frameText');
const mapNameEl = document.getElementById('mapName');
const roomBadge = document.getElementById('roomBadge');
const playerCount = document.getElementById('playerCount');
const webFps = document.getElementById('webFps');
const scaleText = document.getElementById('scaleText');
const viewerCount = document.getElementById('viewerCount');
const sizeText = document.getElementById('sizeText');
const modeText = document.getElementById('modeText');
const roster = document.getElementById('roster');
const spikePanel = document.getElementById('spikePanel');

const optionIds = [
  'showLabels', 'showHealth', 'showArmor', 'showWeapon',
  'showSpikePos', 'showSpikeTimer', 'showSpikeCarrier', 'showFov', 'showGrid',
  'lockOwnCenter', 'syncOwnHeading',
];

const controls = Object.fromEntries(optionIds.map((id) => [id, document.getElementById(id)]));
const mapScaleSlider = document.getElementById('mapScale');
const iconSizeSlider = document.getElementById('iconSize');
const mapScaleValue = document.getElementById('mapScaleValue');
const iconSizeValue = document.getElementById('iconSizeValue');
const serverInputMirror = document.getElementById('serverInputMirror');
const themeDarkBtn = document.getElementById('themeDarkBtn');
const themeLightBtn = document.getElementById('themeLightBtn');
const fovRadiusSlider = document.getElementById('fovRadiusSlider');
const fovRadiusValue = document.getElementById('fovRadiusValue');

const VIRTUAL_SIZE = 614;
// Time constant of the exponential position smoothing. 15 = ~66ms which felt
// laggy at high host fps; 25 = ~40ms is snappy while still hiding packet
// jitter.
const LERP_SPEED = 25;
const {
  MAP_TRANSFORMS,
  worldToMinimap,
  mapHeadingDegrees,
  selfFollowRotationDegrees,
  transformPointForSelfFollow,
  playerKey,
} = window.TitanRadarTransform;

const MAP_NAMES = [
  '', 'Ascent', 'Duality', 'Port', 'Triad', 'Bonsai',
  'Foxtrot', 'Canyon', 'Rook', 'Pitt', 'Jam', 'Juliett', 'YouSuiDiKu', 'Plummet',
];

const MAP_ASSETS = {
  Ascent: '/maps/Ascent_minimap.png',
  Duality: '/maps/Bind_minimap.png',
  Port: '/maps/Icebox_minimap.png',
  Triad: '/maps/Haven_minimap.png',
  Bonsai: '/maps/Split_minimap.png',
  Foxtrot: '/maps/Breeze_minimap.png',
  Canyon: '/maps/Fracture_minimap.png',
  Rook: '/maps/Corrode_minimap.png',
  Pitt: '/maps/Pearl_minimap.png',
  Jam: '/maps/Lotus_minimap.png',
  Juliett: '/maps/Sunset_minimap.png',
  Infinity: '/maps/Abyss_minimap.png',
  Abyss: '/maps/Abyss_minimap.png',
  YouSuiDiKu: '/maps/Abyss_minimap.png',
  Plummet: '/maps/Summit_minimap.png',
};

const MAP_DISPLAY = {
  Ascent: '亚海悬城',
  Duality: '源工重镇',
  Port: '冬寒深巷',
  Triad: '隐世修所',
  Bonsai: '霓虹町',
  Foxtrot: '微风岛屿',
  Canyon: '裂变峡谷',
  Rook: '古寨',
  Pitt: '深海明珠',
  Jam: '莲花古城',
  Juliett: '日落之城',
  Infinity: '幽邃地窟',
  Abyss: '幽邃地窟',
  YouSuiDiKu: '幽邃地窟',
  Plummet: '天枢云阙',
};

const HERO_CODES = [
  '', 'Bot', 'Jett', 'Sage', 'Phoenix', 'Reyna', 'Sova', 'Viper', 'Raze', 'Cypher',
  'Breach', 'Skye', 'Killjoy', 'Brimstone', 'Omen', 'Yoru', 'Astra', 'KAYO',
  'Chamber', 'Neon', 'Fade', 'Gekko', 'Deadlock', 'Iso', 'Clove', 'Vyse', 'Tejo',
  'Waylay', 'Harbor', 'Veto',
];

const HERO_DISPLAY = {
  Bot: '机器人', Jett: '捷风', Sage: '贤者', Phoenix: '不死鸟', Reyna: '芮娜',
  Sova: '猎枭', Viper: '蝰蛇', Raze: '雷兹', Cypher: '保安', Breach: '铁臂',
  Skye: '斯凯', Killjoy: '奇乐', Brimstone: '炼狱', Omen: '幽影', Yoru: '夜露',
  Astra: '星礈', KAYO: 'KO', Chamber: '钱包', Neon: '霓虹', Fade: '黑梦',
  Gekko: '盖可', Deadlock: '钢锁', Iso: '壹决', Clove: '暮蝶', Vyse: '维斯',
  Tejo: '钛狐', Waylay: '幻棱', Harbor: '海神', Veto: '禁灭',
};

const WEAPON_CODES = [
  '', 'Knife', 'Classic', 'Shorty', 'Frenzy', 'Ghost', 'Sheriff', 'HeadHunter',
  'Stinger', 'Spectre', 'Bucky', 'Judge', 'Bulldog', 'Guardian', 'Phantom',
  'Vandal', 'Marshal', 'Outlaw', 'Operator', 'Ares', 'Odin', 'TourDeForce',
];

const WEAPON_DISPLAY = {
  Knife: '小刀', Classic: '标配', Shorty: '短炮', Frenzy: '狂怒', Ghost: '鬼魅',
  Sheriff: '正义', HeadHunter: '猎头', Stinger: '蜂刺', Spectre: '骇灵',
  Bucky: '雄鹿', Judge: '判官', Bulldog: '獠犬', Guardian: '戍卫',
  Phantom: '幻影', Vandal: '狂徒', Marshal: '飞将', Outlaw: '莽侠',
  Operator: '冥驹', Ares: '战神', Odin: '奥丁', TourDeForce: '大招',
};

const imageCache = new Map();
const mapImage = new Image();
const spikeIcon = new Image();
spikeIcon.src = '/world/spike.png';

const state = {
  ws: null,
  connected: false,
  authed: false,
  hostOnline: false,
  autoReconnect: false,
  connectionId: 0,
  reconnectDelay: 1000,
  reconnectTimer: null,
  currentRoom: '',
  currentMap: '',
  mapReady: false,
  pendingFrame: null,
  pendingRAF: 0,
  animRAF: 0,
  lastAnimAt: 0,
  lastDrawAt: 0,
  lastFrameAt: 0,
  lastRosterAt: 0,
  framesThisSecond: 0,
  fps: 0,
  hostFps: 0,
  frame: null,
  markers: [],
  lastFollowedMarker: null,
  lastFollowedAt: 0,
  rosterPlayers: new Map(),
  rosterMap: '',
  rosterTeam: null,
  spike: null,
  config: {
    webFps: 144,
    radarX: 400,
    radarY: 400,
    radarSize: 100,
    radarScale: 50,
    smallMap: false,
  },
  ui: {
    showLabels: true,
    showHealth: true,
    showArmor: true,
    showWeapon: true,
    showSpikePos: true,
    showSpikeTimer: true,
    showSpikeCarrier: true,
    showFov: true,
    showGrid: false,
    fovRadius: 35,
    mapScale: 100,
    iconSize: 24,
    mapRotation: 0,
    lockOwnCenter: true,
    syncOwnHeading: true,
    isAttackSide: false,
    followPlayerKey: null,
  },
};

const STORAGE_KEYS = Object.freeze({
  ui: 'wbc-cell-radar-ui',
  theme: 'wbc-cell-radar-theme',
  server: 'wbc-cell-radar-server',
  room: 'wbc-cell-radar-room',
});

const NON_RETRY_CLOSE_CODES = new Set([1000, 4001, 4002, 4003, 4005, 4006, 4007, 4029]);

function clamp(v, lo, hi) {
  return Math.max(lo, Math.min(hi, v));
}

function degToRad(deg) {
  return deg * Math.PI / 180;
}

function normalizeMapRotation(value) {
  const snapped = Math.round((Number(value) || 0) / 90) * 90;
  return ((snapped % 360) + 360) % 360;
}

function isEditableElement(el) {
  if (!el) return false;
  const tag = el.tagName;
  return tag === 'INPUT' || tag === 'TEXTAREA' || el.isContentEditable;
}

function updateMapRotationControl() {
  const rotation = normalizeMapRotation(state.ui.mapRotation || 0);
  state.ui.mapRotation = rotation;
  const btn = document.getElementById('mapRotationBtn');
  const value = document.getElementById('mapRotationValue');
  const glyph = document.getElementById('mapRotationGlyph');
  if (value) value.textContent = `${rotation}°`;
  if (btn) btn.dataset.rotation = String(rotation);
  if (glyph) glyph.style.transform = `rotate(${rotation}deg)`;
}

function cycleMapRotation() {
  state.ui.mapRotation = normalizeMapRotation((state.ui.mapRotation || 0) + 90);
  updateMapRotationControl();
  saveUiSettings();
}

function wsDefaultUrl() {
  const proto = location.protocol === 'https:' ? 'wss:' : 'ws:';
  return `${proto}//${location.host}`;
}

function normalizeWsUrl(value) {
  const raw = String(value || '').trim();
  if (!raw) return wsDefaultUrl();
  if (raw.startsWith('ws://') || raw.startsWith('wss://')) return raw;
  if (raw.startsWith('http://')) return 'ws://' + raw.slice('http://'.length);
  if (raw.startsWith('https://')) return 'wss://' + raw.slice('https://'.length);
  return (location.protocol === 'https:' ? 'wss://' : 'ws://') + raw;
}

function parseRoomFromLocation() {
  const path = location.pathname.match(/\/(\d{6})(?:\/)?$/);
  if (path) return path[1];
  const query = new URLSearchParams(location.search);
  const hash = new URLSearchParams(location.hash.replace(/^#/, ''));
  const value = query.get('room') || query.get('r') || hash.get('room') || hash.get('r') || '';
  return /^\d{6}$/.test(value) ? value : '';
}

function setStatus(text, ok = false) {
  statusText.textContent = text;
  statusDot.classList.toggle('ok', ok);
  const waiting = !ok && /等待|重连|未在线|连接中/.test(text);
  if (statusBar) {
    statusBar.classList.toggle('connected', ok);
    statusBar.classList.toggle('waiting', waiting);
    statusBar.classList.toggle('disconnected', !ok && !waiting);
  }
}

function showJoin(message = '') {
  joinView.classList.remove('hidden');
  joinError.textContent = message;
  document.body.classList.remove('radar-live');
  settingsPanel?.classList.remove('open');
  panelBtn?.classList.remove('open');
}

function enterRadar(waiting = false) {
  joinView.classList.add('hidden');
  document.body.classList.add('radar-live');
  setStatus(waiting ? '等待数据源' : '接收中', !waiting);
}

function clearRadar() {
  state.frame = null;
  state.markers = [];
  state.rosterPlayers.clear();
  state.rosterMap = '';
  state.rosterTeam = null;
  state.spike = null;
  state.pendingFrame = null;
  state.lastFrameAt = 0;
  viewerCount.textContent = '0';
  state.currentMap = '';
  state.mapReady = false;
  mapImage.removeAttribute('src');
  mapNameEl.textContent = '等待地图';
  playerCount.textContent = '0/10';
  renderRoster([]);
  updateSpikePanel();
}

function saveUiSettings() {
  localStorage.setItem(STORAGE_KEYS.ui, JSON.stringify(state.ui));
}

function loadUiSettings() {
  let stored = null;
  try {
    stored = JSON.parse(
      localStorage.getItem(STORAGE_KEYS.ui) || localStorage.getItem('titan-radar-ui') || 'null',
    );
  } catch (_) {}
  if (stored && typeof stored === 'object') {
    Object.assign(state.ui, stored);
  }
  for (const id of optionIds) {
    if (controls[id]) controls[id].checked = Boolean(state.ui[id]);
  }
  state.ui.fovRadius = clamp(Number(state.ui.fovRadius) || 35, 15, 80);
  state.ui.mapRotation = normalizeMapRotation(state.ui.mapRotation);
  state.ui.isAttackSide = Boolean(state.ui.isAttackSide);
  state.ui.followPlayerKey = typeof state.ui.followPlayerKey === 'string' ? state.ui.followPlayerKey : null;
  // Follow selection only targets allies. Migrate both historical numeric-team
  // keys and the short-lived team-independent keys to the stable allegiance key.
  if (state.ui.followPlayerKey) {
    state.ui.followPlayerKey = state.ui.followPlayerKey
      .replace(/^\d+:hero:/, 'ally:hero:')
      .replace(/^hero:/, 'ally:hero:');
  }
  mapScaleSlider.value = String(state.ui.mapScale);
  iconSizeSlider.value = String(state.ui.iconSize);
  fovRadiusSlider.value = String(state.ui.fovRadius);
  mapScaleValue.textContent = `${state.ui.mapScale}%`;
  iconSizeValue.textContent = String(state.ui.iconSize);
  fovRadiusValue.textContent = String(state.ui.fovRadius);
  updateMapRotationControl();
  updateSideControl();
}

function updateSideControl() {
  const def = document.getElementById('sideDefBtn');
  const atk = document.getElementById('sideAtkBtn');
  const attack = Boolean(state.ui.isAttackSide);
  def?.classList.toggle('active-def', !attack);
  atk?.classList.toggle('active-atk', attack);
  def?.setAttribute('aria-pressed', String(!attack));
  atk?.setAttribute('aria-pressed', String(attack));
}

function bindUiSettings() {
  for (const id of optionIds) {
    controls[id].addEventListener('change', () => {
      state.ui[id] = controls[id].checked;
      saveUiSettings();
    });
  }
  mapScaleSlider.addEventListener('input', () => {
    state.ui.mapScale = Number(mapScaleSlider.value);
    mapScaleValue.textContent = `${state.ui.mapScale}%`;
    saveUiSettings();
  });
  iconSizeSlider.addEventListener('input', () => {
    state.ui.iconSize = Number(iconSizeSlider.value);
    iconSizeValue.textContent = String(state.ui.iconSize);
    saveUiSettings();
  });
  fovRadiusSlider.addEventListener('input', () => {
    state.ui.fovRadius = clamp(Number(fovRadiusSlider.value), 15, 80);
    fovRadiusValue.textContent = String(state.ui.fovRadius);
    saveUiSettings();
  });
}

function syncServerMirror() {
  if (serverInputMirror) serverInputMirror.value = normalizeWsUrl(serverInput.value);
}

function applyTheme(theme) {
  const light = theme === 'light';
  document.documentElement.dataset.theme = light ? 'light' : 'dark';
  themeDarkBtn?.classList.toggle('active-def', !light);
  themeDarkBtn?.classList.toggle('active-atk', false);
  themeLightBtn?.classList.toggle('active-atk', light);
  themeLightBtn?.classList.toggle('active-def', false);
  localStorage.setItem(STORAGE_KEYS.theme, light ? 'light' : 'dark');
}

function bindShellControls() {
  panelBtn?.addEventListener('click', () => {
    const open = !settingsPanel?.classList.contains('open');
    settingsPanel?.classList.toggle('open', open);
    panelBtn.classList.toggle('open', open);
  });
  closePanelBtn?.addEventListener('click', () => {
    settingsPanel?.classList.remove('open');
    panelBtn?.classList.remove('open');
    panelBtn?.focus();
  });
  document.addEventListener('keydown', (ev) => {
    if (ev.key === 'Escape') {
      settingsPanel?.classList.remove('open');
      panelBtn?.classList.remove('open');
    }
    if ((ev.key === 'r' || ev.key === 'R') && !isEditableElement(ev.target)) {
      cycleMapRotation();
      ev.preventDefault();
    }
  });
  themeDarkBtn?.addEventListener('click', () => applyTheme('dark'));
  themeLightBtn?.addEventListener('click', () => applyTheme('light'));
  document.getElementById('mapRotationBtn')?.addEventListener('click', cycleMapRotation);
  document.getElementById('sideDefBtn')?.addEventListener('click', () => {
    state.ui.isAttackSide = false;
    updateSideControl();
    saveUiSettings();
  });
  document.getElementById('sideAtkBtn')?.addEventListener('click', () => {
    state.ui.isAttackSide = true;
    updateSideControl();
    saveUiSettings();
  });
  serverInput.addEventListener('input', syncServerMirror);
  serverInputMirror?.addEventListener('input', () => {
    serverInput.value = serverInputMirror.value;
    localStorage.setItem(STORAGE_KEYS.server, normalizeWsUrl(serverInput.value));
  });
}

function applyConfig(msg) {
  const cfg = state.config;
  if (Number.isFinite(msg.webFps)) cfg.webFps = clamp(msg.webFps, 1, 144);
  if (Number.isFinite(msg.radarX)) cfg.radarX = msg.radarX;
  if (Number.isFinite(msg.radarY)) cfg.radarY = msg.radarY;
  if (Number.isFinite(msg.radarSize)) cfg.radarSize = clamp(msg.radarSize, 10, 300);
  if (Number.isFinite(msg.radarScale)) cfg.radarScale = clamp(msg.radarScale, 1, 200);
  if (typeof msg.smallMap === 'boolean') cfg.smallMap = msg.smallMap;
  webFps.textContent = String(Math.round(cfg.webFps));
  scaleText.textContent = String(Math.round(cfg.radarScale));
  sizeText.textContent = String(Math.round(cfg.radarSize));
  modeText.textContent = cfg.smallMap ? '小地图' : '标准';
}

function getAgentIcon(heroCode, isTeam) {
  if (!heroCode) return null;
  const key = `${heroCode}_${isTeam ? 'Team' : 'Enemy'}`;
  if (imageCache.has(key)) return imageCache.get(key);
  const img = new Image();
  img.src = `/agent/${heroCode}_${isTeam ? 'Team' : 'Enemy'}.png`;
  imageCache.set(key, img);
  return img;
}

function loadMap(mapCode) {
  if (state.currentMap === mapCode) return;
  state.currentMap = mapCode || '';
  state.mapReady = false;
  const display = MAP_DISPLAY[mapCode] || mapCode || '等待地图';
  mapNameEl.textContent = display;
  if (!mapCode || !MAP_ASSETS[mapCode]) {
    mapImage.removeAttribute('src');
    return;
  }
  mapImage.src = `${MAP_ASSETS[mapCode]}?v=20261011-reference1`;
}

mapImage.onload = () => { state.mapReady = true; };
mapImage.onerror = () => { state.mapReady = false; };

function worldToFallbackMinimap(player, self) {
  const scale = Math.max(1, state.config.radarScale * 100 / Math.max(10, state.config.radarSize));
  let relX = (self.x - player.x) / scale;
  let relY = (self.y - player.y) / scale;
  const middleX = relY;
  relY = -relX;
  relX = middleX;
  const a = degToRad(self.yaw || 0);
  const s = Math.sin(a);
  const c = Math.cos(a);
  return {
    x: VIRTUAL_SIZE / 2 + relX * c - relY * s,
    y: VIRTUAL_SIZE / 2 + relX * s + relY * c,
  };
}

function normalizePlayerTeams(players, myTeam) {
  const self = players.find((player) => player.isSelf);
  const referenceTeam = self ? self.team : myTeam;
  for (const player of players) {
    if (!player.isSelf && player.team === referenceTeam) {
      player.isTeammate = true;
    }
  }
}

function rememberRoster(frame) {
  const now = performance.now();
  const self = frame.players.find((player) => player.isSelf);
  const currentTeam = self ? self.team : (Number.isFinite(frame.myTeam) ? frame.myTeam : state.rosterTeam);
  const mapChanged = Boolean(frame.mapCode && state.rosterMap && frame.mapCode !== state.rosterMap);
  const teamChanged = state.rosterTeam !== null && currentTeam !== null && currentTeam !== state.rosterTeam;
  if (mapChanged || teamChanged) state.rosterPlayers.clear();
  if (frame.mapCode) state.rosterMap = frame.mapCode;
  if (currentTeam !== null) state.rosterTeam = currentTeam;

  const visible = new Set();
  for (const player of frame.players) {
    const key = playerKey(player);
    const previous = state.rosterPlayers.get(key);
    visible.add(key);
    state.rosterPlayers.set(key, {
      ...previous,
      ...player,
      missing: false,
      firstSeenAt: previous?.firstSeenAt ?? now,
      lastSeenAt: now,
    });
  }

  for (const [key, player] of state.rosterPlayers) {
    if (!visible.has(key)) {
      state.rosterPlayers.set(key, {
        ...player,
        hp: 0,
        armor: 0,
        hasC4: false,
        missing: true,
      });
    }
  }

  for (const kind of ['ally', 'enemy']) {
    const entries = [...state.rosterPlayers.entries()]
      .filter(([, player]) => rosterGroup(player) === kind);
    if (entries.length <= 5) continue;
    entries.sort((a, b) =>
      Number(a[1].isSelf) - Number(b[1].isSelf) ||
      Number(b[1].missing) - Number(a[1].missing) ||
      (a[1].lastSeenAt || 0) - (b[1].lastSeenAt || 0));
    const removeCount = entries.length - 5;
    for (let i = 0; i < removeCount; i += 1) state.rosterPlayers.delete(entries[i][0]);
  }

  return [...state.rosterPlayers.values()];
}

function parseFrame(buf) {
  const view = new DataView(buf);
  if (view.byteLength < 4) throw new Error('frame too short');
  const type = view.getUint8(0);
  const mapId = view.getUint8(1);
  const myTeam = view.getUint8(2);
  const count = view.getUint8(3);

  if (type === 0x02) return parseFrameV2(view, mapId, myTeam, count);
  if (type === 0x01) return parseFrameV1(view, mapId, myTeam, count);
  throw new Error(`bad frame type ${type}`);
}

function parseFrameV1(view, mapId, myTeam, count) {
  const need = 4 + count * 12 + 12;
  if (view.byteLength < need) throw new Error(`truncated v1 frame ${view.byteLength}/${need}`);
  let off = 4;
  const players = [];
  for (let i = 0; i < count; i += 1) {
    const x = view.getInt16(off, true) * 10; off += 2;
    const y = view.getInt16(off, true) * 10; off += 2;
    const yaw = view.getUint16(off, true) / 10; off += 2;
    const team = view.getUint8(off++);
    const heroId = view.getUint8(off++);
    const hp = view.getUint8(off++);
    const armor = view.getUint8(off++);
    const weaponId = view.getUint8(off++);
    const flags = view.getUint8(off++);
    const heroCode = HERO_CODES[heroId] || '';
    const weaponCode = WEAPON_CODES[weaponId] || '';
    players.push({
      index: i, x, y, yaw, team, heroId, heroCode,
      hero: HERO_DISPLAY[heroCode] || heroCode || `Hero ${heroId}`,
      hp, armor, weaponId,
      weapon: WEAPON_DISPLAY[weaponCode] || weaponCode || `Weapon ${weaponId}`,
      isTeammate: Boolean(flags & 0x01),
      isSelf: Boolean(flags & 0x02),
      hasC4: Boolean(flags & 0x04),
    });
  }
  off = 4 + count * 12;
  const active = view.getUint8(off++);
  let spike = null;
  if (active) {
    spike = {
      active: true,
      remainingTime: view.getUint16(off, true) / 10,
      totalTime: view.getUint16(off + 2, true) / 10,
      progress: view.getUint16(off + 4, true) / 1000,
      flags: view.getUint8(off + 6),
      x: view.getInt16(off + 7, true) * 10,
      y: view.getInt16(off + 9, true) * 10,
    };
    spike.canDefuse = Boolean(spike.flags & 0x01);
    spike.defusing = Boolean(spike.flags & 0x02);
    spike.halfDefuse = Boolean(spike.flags & 0x04);
  }
  normalizePlayerTeams(players, myTeam);
  return { mapId, mapCode: MAP_NAMES[mapId] || '', myTeam, players, spike };
}

function parseFrameV2(view, mapId, myTeam, count) {
  const need = 4 + count * 20 + 22;
  if (view.byteLength < need) throw new Error(`truncated v2 frame ${view.byteLength}/${need}`);
  let off = 4;
  const players = [];
  for (let i = 0; i < count; i += 1) {
    const x = view.getFloat32(off, true); off += 4;
    const y = view.getFloat32(off, true); off += 4;
    const yaw = view.getFloat32(off, true); off += 4;
    const team = view.getUint8(off++);
    const heroId = view.getUint8(off++);
    const hp = view.getUint8(off++);
    const armor = view.getUint8(off++);
    const weaponId = view.getUint8(off++);
    const flags = view.getUint8(off++);
    off += 2; // pad
    const heroCode = HERO_CODES[heroId] || '';
    const weaponCode = WEAPON_CODES[weaponId] || '';
    players.push({
      index: i, x, y, yaw, team, heroId, heroCode,
      hero: HERO_DISPLAY[heroCode] || heroCode || `Hero ${heroId}`,
      hp, armor, weaponId,
      weapon: WEAPON_DISPLAY[weaponCode] || weaponCode || `Weapon ${weaponId}`,
      isTeammate: Boolean(flags & 0x01),
      isSelf: Boolean(flags & 0x02),
      hasC4: Boolean(flags & 0x04),
    });
  }
  off = 4 + count * 20;
  const active = view.getUint8(off++);
  let spike = null;
  if (active) {
    spike = {
      active: true,
      remainingTime: view.getFloat32(off, true),
      totalTime: view.getFloat32(off + 4, true),
      progress: view.getFloat32(off + 8, true),
      flags: view.getUint8(off + 12),
      x: view.getFloat32(off + 13, true),
      y: view.getFloat32(off + 17, true),
    };
    spike.canDefuse = Boolean(spike.flags & 0x01);
    spike.defusing = Boolean(spike.flags & 0x02);
    spike.halfDefuse = Boolean(spike.flags & 0x04);
  }
  normalizePlayerTeams(players, myTeam);
  return { mapId, mapCode: MAP_NAMES[mapId] || '', myTeam, players, spike };
}

function processFrame(frame) {
  state.frame = frame;
  loadMap(frame.mapCode);
  const rosterPlayers = rememberRoster(frame);
  playerCount.textContent = `${Math.min(10, rosterPlayers.length)}/10`;
  state.lastFrameAt = performance.now();
  state.hostOnline = true;
  setStatus('接收中', true);

  const self = frame.players.find((p) => p.isSelf) || frame.players[0] || { x: 0, y: 0, yaw: 0 };
  const prev = new Map(state.markers.map((m) => [m.key, m]));
  const next = [];
  for (const player of frame.players) {
    const key = playerKey(player);
    const mapped = frame.mapCode ? worldToMinimap(player.x, player.y, frame.mapCode) : null;
    const point = mapped || (player.isSelf ? { x: VIRTUAL_SIZE / 2, y: VIRTUAL_SIZE / 2 } : worldToFallbackMinimap(player, self));
    const old = prev.get(key);
    next.push({
      key,
      player,
      x: old ? old.x : point.x,
      y: old ? old.y : point.y,
      targetX: point.x,
      targetY: point.y,
    });
  }
  state.markers = next;
  if (frame.spike && frame.spike.active) {
    const mappedSpike = frame.mapCode ? worldToMinimap(frame.spike.x, frame.spike.y, frame.mapCode) : null;
    state.spike = { ...frame.spike, point: mappedSpike || worldToFallbackMinimap(frame.spike, self) };
  } else {
    state.spike = null;
  }
  updateSpikePanel();
  if (performance.now() - state.lastRosterAt > 250) {
    renderRoster(rosterPlayers);
    state.lastRosterAt = performance.now();
  }
}

function scheduleProcessFrame(frame) {
  state.pendingFrame = frame;
  if (state.pendingRAF) return;
  state.pendingRAF = requestAnimationFrame(() => {
    state.pendingRAF = 0;
    if (state.pendingFrame) {
      processFrame(state.pendingFrame);
      state.pendingFrame = null;
    }
  });
}

async function handleBinary(data) {
  try {
    const buf = data instanceof ArrayBuffer ? data : await data.arrayBuffer();
    const frame = parseFrame(buf);
    // Count RECEIVED frames so the header FPS reflects real network arrival
    // rate, not the RAF-coalesced processing rate.
    state.framesThisSecond += 1;
    scheduleProcessFrame(frame);
  } catch (e) {
    setStatus(e.message, false);
  }
}

function connect(options = {}) {
  const room = roomInput.value.trim();
  if (!/^\d{6}$/.test(room)) {
    showJoin('请输入 6 位数字房间号');
    roomInput.focus();
    return;
  }
  const url = normalizeWsUrl(serverInput.value);
  localStorage.setItem(STORAGE_KEYS.server, url);
  localStorage.setItem(STORAGE_KEYS.room, room);
  syncServerMirror();
  if (state.reconnectTimer) {
    clearTimeout(state.reconnectTimer);
    state.reconnectTimer = null;
  }
  const resetDelay = options.resetDelay !== false;
  const previousWs = state.ws;
  state.connectionId += 1;
  const connectionId = state.connectionId;
  if (previousWs && previousWs.readyState !== WebSocket.CLOSED) {
    try { previousWs.close(1000, 'superseded'); } catch (_) {}
  }
  clearRadar();
  state.currentRoom = room;
  roomBadge.textContent = room;
  state.autoReconnect = true;
  if (resetDelay) state.reconnectDelay = 1000;
  const ws = new WebSocket(url);
  state.ws = ws;
  ws.binaryType = 'arraybuffer';
  setStatus('连接中', false);
  joinError.textContent = '';
  connectBtn.disabled = true;

  ws.onopen = () => {
    if (connectionId !== state.connectionId || ws !== state.ws) return;
    state.connected = true;
    state.authed = false;
    state.hostOnline = false;
    state.reconnectDelay = 1000;
    ws.send(JSON.stringify({ type: 'auth', role: 'viewer', room }));
  };
  ws.onmessage = (ev) => {
    if (connectionId !== state.connectionId || ws !== state.ws) return;
    if (typeof ev.data !== 'string') {
      handleBinary(ev.data);
      enterRadar(false);
      return;
    }
    let msg = null;
    try { msg = JSON.parse(ev.data); } catch (_) {}
    if (!msg) return;
    if (msg.type === 'auth_ok' || msg.type === 'joined') {
      state.authed = true;
      connectBtn.disabled = false;
      enterRadar(Boolean(msg.waiting));
      return;
    }
    if (msg.type === 'host_online') {
      state.hostOnline = true;
      setStatus(msg.message || '数据源已上线', true);
      enterRadar(false);
      return;
    }
    if (msg.type === 'room_stats') {
      viewerCount.textContent = String(Math.max(0, Number(msg.viewerCount) || 0));
      if (Number.isFinite(msg.hostFps)) state.hostFps = Math.max(0, Number(msg.hostFps));
      return;
    }
    if (msg.type === 'config') {
      applyConfig(msg);
      return;
    }
    if (msg.error) {
      const text = msg.error === 'rate_limited'
        ? `连接过快,请等待 ${Math.max(1, Number(msg.seconds) || 60)}s`
        : (msg.message || msg.error);
      setStatus(text, false);
      if (msg.error === 'host_offline') {
        state.hostOnline = false;
        enterRadar(true);
      } else {
        showJoin(text);
      }
    }
  };
  ws.onclose = (ev) => {
    if (connectionId !== state.connectionId || ws !== state.ws) return;
    state.ws = null;
    state.connected = false;
    state.authed = false;
    connectBtn.disabled = false;
    if (NON_RETRY_CLOSE_CODES.has(ev.code)) {
      state.autoReconnect = false;
    }
    if (!state.autoReconnect) {
      setStatus(ev.code === 1000 ? '已断开' : '连接断开', false);
      showJoin('');
      return;
    }
    const delay = state.reconnectDelay;
    setStatus(`${Math.round(delay / 1000)}s 后重连`, false);
    state.reconnectTimer = setTimeout(() => {
      state.reconnectTimer = null;
      if (state.autoReconnect && connectionId === state.connectionId) connect({ resetDelay: false });
    }, delay);
    state.reconnectDelay = Math.min(delay * 2, 30000);
  };
  ws.onerror = () => {
    if (connectionId !== state.connectionId || ws !== state.ws) return;
    connectBtn.disabled = false;
    setStatus('连接错误', false);
  };
}

function disconnect() {
  state.autoReconnect = false;
  state.connectionId += 1;
  state.connected = false;
  state.authed = false;
  state.reconnectDelay = 1000;
  if (state.reconnectTimer) clearTimeout(state.reconnectTimer);
  state.reconnectTimer = null;
  connectBtn.disabled = false;
  const ws = state.ws;
  state.ws = null;
  if (ws && ws.readyState !== WebSocket.CLOSED) {
    try { ws.close(1000, 'manual'); } catch (_) {}
  }
  clearRadar();
  showJoin('');
}

function fitCanvas() {
  const rect = canvas.getBoundingClientRect();
  const dpr = Math.max(1, Math.min(2, window.devicePixelRatio || 1));
  const w = Math.max(1, Math.floor(rect.width * dpr));
  const h = Math.max(1, Math.floor(rect.height * dpr));
  if (canvas.width !== w || canvas.height !== h) {
    canvas.width = w;
    canvas.height = h;
  }
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  return { w: rect.width, h: rect.height };
}

function mapRect(bounds) {
  // Viewport = fixed on-screen window. Map = zoomable content drawn inside it.
  // mapScale is a real zoom factor: >100 = zoom in (bigger map, less area
  // shown); <100 = zoom out. In self-follow mode, drawing the map larger than
  // the viewport ensures the rotated map still covers the viewport corners.
  const zoom = clamp(state.ui.mapScale, 50, 200) / 100;
  const viewport = Math.max(260, Math.min(bounds.w, bounds.h) * 0.92);
  const mapSize = viewport * zoom;
  return {
    vx: Math.round((bounds.w - viewport) / 2),
    vy: Math.round((bounds.h - viewport) / 2),
    vSize: Math.round(viewport),
    x: Math.round((bounds.w - mapSize) / 2),
    y: Math.round((bounds.h - mapSize) / 2),
    size: Math.round(mapSize),
  };
}

function rawScreenPoint(point, rect) {
  return {
    x: rect.x + point.x / VIRTUAL_SIZE * rect.size,
    y: rect.y + point.y / VIRTUAL_SIZE * rect.size,
  };
}

function selectedCameraMarker() {
  const key = state.ui.followPlayerKey;
  if (key) {
    const chosen = state.markers.find((m) => m.key === key && rosterGroup(m.player) === 'ally');
    if (chosen) {
      state.lastFollowedMarker = chosen;
      state.lastFollowedAt = performance.now();
      return chosen;
    }
    // Followed player temporarily missing from the frame (dead, respawning,
    // or a dropped frame). Stay on their last known position for up to 10s
    // instead of snapping back to self.
    if (state.lastFollowedMarker && state.lastFollowedMarker.key === key
        && performance.now() - state.lastFollowedAt < 10000) {
      return state.lastFollowedMarker;
    }
  } else if (state.lastFollowedMarker) {
    state.lastFollowedMarker = null;
  }
  return state.markers.find((marker) => marker.player.isSelf) || null;
}

function totalUserRotationDegrees() {
  return normalizeMapRotation((state.ui.mapRotation || 0) + (state.ui.isAttackSide ? 180 : 0));
}

function cameraState(rect) {
  const center = { x: rect.vx + rect.vSize / 2, y: rect.vy + rect.vSize / 2 };
  const cameraMarker = selectedCameraMarker();
  const lock = Boolean(state.ui.lockOwnCenter);
  const heading = Boolean(state.ui.syncOwnHeading);
  const userRot = totalUserRotationDegrees();
  const active = Boolean((lock || heading) && cameraMarker) || userRot !== 0;
  if (!active) {
    return { active: false, lock: false, rotation: 0, center, markerPoint: center, yaw: 0, mapCode: state.currentMap };
  }
  const headingRot = heading && cameraMarker
    ? selfFollowRotationDegrees(cameraMarker.player.yaw, state.currentMap)
    : 0;
  return {
    active: true,
    lock: Boolean(lock && cameraMarker),
    rotation: degToRad(headingRot + userRot),
    center,
    markerPoint: cameraMarker ? rawScreenPoint(cameraMarker, rect) : center,
    yaw: cameraMarker ? cameraMarker.player.yaw : 0,
    mapCode: state.currentMap,
  };
}

function transformCameraPoint(point, rect) {
  const camera = cameraState(rect);
  if (!camera.active) return point;
  const anchor = camera.lock ? camera.markerPoint : camera.center;
  const dx = point.x - anchor.x;
  const dy = point.y - anchor.y;
  const sin = Math.sin(camera.rotation);
  const cos = Math.cos(camera.rotation);
  return {
    x: camera.center.x + dx * cos - dy * sin,
    y: camera.center.y + dx * sin + dy * cos,
  };
}

function screenPoint(point, rect) {
  return transformCameraPoint(rawScreenPoint(point, rect), rect);
}

function cameraRotationDegrees() {
  const cameraMarker = selectedCameraMarker();
  const base = (state.ui.syncOwnHeading && cameraMarker)
    ? selfFollowRotationDegrees(cameraMarker.player.yaw, state.currentMap)
    : 0;
  return base + totalUserRotationDegrees();
}

function applyCameraCanvasTransform(rect) {
  const camera = cameraState(rect);
  if (!camera.active) return;
  const anchor = camera.lock ? camera.markerPoint : camera.center;
  ctx.translate(camera.center.x, camera.center.y);
  ctx.rotate(camera.rotation);
  ctx.translate(-anchor.x, -anchor.y);
}

function radarPalette() {
  const light = document.documentElement.dataset.theme === 'light';
  return light ? {
    base: '#eef6f1', map: '#e4efe9', mapOverlay: 'rgba(246, 255, 250, 0.20)',
    border: 'rgba(23, 53, 47, 0.24)', grid: 'rgba(23, 84, 68, 0.16)',
    ring: 'rgba(184, 51, 82, 0.25)', axis: 'rgba(23, 53, 47, 0.13)',
    muted: 'rgba(23, 53, 47, 0.58)', self: '#138b72', ally: '#2b73b6',
    enemy: '#b83352', dead: '#7c8985', outline: '#ffffff', gold: '#b67c1a',
    label: '#17352f', labelStroke: 'rgba(255,255,255,0.92)', barBg: 'rgba(23,53,47,0.20)',
    armor: '#2b73b6', weapon: 'rgba(23,53,47,0.72)',
  } : {
    base: '#091313', map: '#122420', mapOverlay: 'rgba(5, 14, 12, 0.24)',
    border: 'rgba(206, 246, 230, 0.22)', grid: 'rgba(198, 241, 222, 0.11)',
    ring: 'rgba(234, 88, 116, 0.28)', axis: 'rgba(206, 246, 230, 0.10)',
    muted: 'rgba(206, 246, 230, 0.58)', self: '#6fe0b9', ally: '#83c7ed',
    enemy: '#ea5874', dead: '#6e7c79', outline: '#07100f', gold: '#f4c86b',
    label: '#effcf7', labelStroke: 'rgba(3,10,9,0.82)', barBg: 'rgba(0,0,0,0.66)',
    armor: '#83c7ed', weapon: 'rgba(206,246,230,0.76)',
  };
}

function drawBackground(bounds, rect) {
  const palette = radarPalette();
  ctx.fillStyle = palette.base;
  ctx.fillRect(0, 0, bounds.w, bounds.h);
  ctx.save();
  ctx.beginPath();
  ctx.rect(rect.vx, rect.vy, rect.vSize, rect.vSize);
  ctx.clip();
  ctx.fillStyle = palette.map;
  ctx.fillRect(rect.vx, rect.vy, rect.vSize, rect.vSize);
  applyCameraCanvasTransform(rect);
  if (state.mapReady && mapImage.naturalWidth > 0) {
    const imageRot = MAP_TRANSFORMS[state.currentMap]?.imageRot || 0;
    if (imageRot) {
      ctx.save();
      ctx.translate(rect.x + rect.size / 2, rect.y + rect.size / 2);
      ctx.rotate(degToRad(imageRot));
      ctx.drawImage(mapImage, -rect.size / 2, -rect.size / 2, rect.size, rect.size);
      ctx.restore();
    } else {
      ctx.drawImage(mapImage, rect.x, rect.y, rect.size, rect.size);
    }
    ctx.fillStyle = palette.mapOverlay;
    ctx.fillRect(rect.x, rect.y, rect.size, rect.size);
  } else {
    drawFallbackMap(rect);
  }
  if (state.ui.showGrid) drawGrid(rect);
  ctx.restore();
  ctx.strokeStyle = palette.border;
  ctx.lineWidth = 1;
  ctx.strokeRect(rect.vx + 0.5, rect.vy + 0.5, rect.vSize - 1, rect.vSize - 1);
}

function drawFallbackMap(rect) {
  const palette = radarPalette();
  ctx.fillStyle = palette.map;
  ctx.fillRect(rect.x, rect.y, rect.size, rect.size);
  const cx = rect.x + rect.size / 2;
  const cy = rect.y + rect.size / 2;
  ctx.strokeStyle = palette.ring;
  ctx.lineWidth = 1;
  for (let i = 1; i <= 5; i += 1) {
    ctx.beginPath();
    ctx.arc(cx, cy, rect.size * i / 12, 0, Math.PI * 2);
    ctx.stroke();
  }
  ctx.strokeStyle = palette.axis;
  ctx.beginPath();
  ctx.moveTo(cx, rect.y);
  ctx.lineTo(cx, rect.y + rect.size);
  ctx.moveTo(rect.x, cy);
  ctx.lineTo(rect.x + rect.size, cy);
  ctx.stroke();
  ctx.fillStyle = palette.muted;
  ctx.font = '14px -apple-system, BlinkMacSystemFont, Segoe UI, sans-serif';
  ctx.textAlign = 'center';
  ctx.fillText('等待地图数据', cx, cy + 36);
}

function drawGrid(rect) {
  const palette = radarPalette();
  const step = rect.size / 8;
  ctx.strokeStyle = palette.grid;
  ctx.lineWidth = 1;
  for (let i = 1; i < 8; i += 1) {
    const p = rect.x + step * i;
    const q = rect.y + step * i;
    ctx.beginPath();
    ctx.moveTo(p, rect.y);
    ctx.lineTo(p, rect.y + rect.size);
    ctx.moveTo(rect.x, q);
    ctx.lineTo(rect.x + rect.size, q);
    ctx.stroke();
  }
}

function drawFov(point, marker, rect, color) {
  if (!state.ui.showFov || marker.player.hp <= 0) return;
  const angle = degToRad(mapHeadingDegrees(marker.player.yaw, state.currentMap) + cameraRotationDegrees());
  const radius = clamp(state.ui.fovRadius, 15, 80) * rect.size / VIRTUAL_SIZE;
  ctx.save();
  ctx.globalAlpha = 0.16;
  ctx.beginPath();
  ctx.moveTo(point.x, point.y);
  ctx.arc(point.x, point.y, radius, angle - Math.PI / 4, angle + Math.PI / 4);
  ctx.closePath();
  ctx.fillStyle = color;
  ctx.fill();
  ctx.restore();
}

function drawMarker(marker, rect) {
  const palette = radarPalette();
  const p = screenPoint(marker, rect);
  const player = marker.player;
  let color = player.isSelf ? palette.self : (player.isTeammate ? palette.ally : palette.enemy);
  if (player.hp <= 0) color = palette.dead;
  drawFov(p, marker, rect, color);

  const icon = getAgentIcon(player.heroCode, player.isTeammate || player.isSelf);
  const size = clamp(state.ui.iconSize, 14, 40) * rect.size / VIRTUAL_SIZE;
  ctx.save();
  ctx.globalAlpha = player.hp <= 0 ? 0.48 : 1;
  if (icon && icon.complete && icon.naturalWidth > 0) {
    ctx.drawImage(icon, p.x - size / 2, p.y - size / 2, size, size);
  } else {
    ctx.beginPath();
    ctx.arc(p.x, p.y, Math.max(5, size / 4), 0, Math.PI * 2);
    ctx.fillStyle = color;
    ctx.fill();
    ctx.strokeStyle = palette.outline;
    ctx.lineWidth = 2;
    ctx.stroke();
  }

  const yaw = degToRad(mapHeadingDegrees(player.yaw, state.currentMap) + cameraRotationDegrees());
  const tip = Math.max(12, size * 0.72);
  ctx.strokeStyle = color;
  ctx.lineWidth = player.isSelf ? 2.2 : 1.6;
  ctx.beginPath();
  ctx.moveTo(p.x, p.y);
  ctx.lineTo(p.x + Math.cos(yaw) * tip, p.y + Math.sin(yaw) * tip);
  ctx.stroke();

  if (state.ui.showSpikeCarrier && player.hasC4 && player.hp > 0) {
    ctx.fillStyle = palette.gold;
    ctx.font = `700 ${Math.max(9, size * 0.34)}px -apple-system, BlinkMacSystemFont, Segoe UI, sans-serif`;
    ctx.textAlign = 'center';
    ctx.fillText('C4', p.x + size * 0.52, p.y - size * 0.28);
  }

  if (state.ui.showLabels) {
    ctx.font = `700 ${Math.max(10, size * 0.42)}px -apple-system, BlinkMacSystemFont, Segoe UI, sans-serif`;
    ctx.textAlign = 'center';
    ctx.lineWidth = 3;
    ctx.strokeStyle = palette.labelStroke;
    ctx.fillStyle = palette.label;
    const labelY = p.y - size * 0.62;
    ctx.strokeText(player.hero, p.x, labelY);
    ctx.fillText(player.hero, p.x, labelY);
  }

  let markerContentBottom = p.y + size * 0.5;
  if (state.ui.showHealth) {
    const bw = Math.max(38, size * 1.75);
    const bh = Math.max(4, size * 0.16);
    const bx = p.x - bw / 2;
    const by = p.y + size * 0.56;
    const hpRatio = clamp(player.hp, 0, 100) / 100;
    const armorMax = player.armor > 50 ? 100 : 50;
    const armorRatio = clamp(player.armor, 0, armorMax) / armorMax;
    ctx.fillStyle = palette.barBg;
    ctx.fillRect(bx, by, bw, bh);
    ctx.fillStyle = player.hp <= 0 ? '#747b86' : `hsl(${Math.round(hpRatio * 120)} 82% 50%)`;
    ctx.fillRect(bx, by, bw * hpRatio, bh);

    let barsBottom = by + bh;
    if (state.ui.showArmor) {
      const armorY = by + bh + 2;
      ctx.fillStyle = palette.barBg;
      ctx.fillRect(bx, armorY, bw, bh);
      ctx.fillStyle = palette.armor;
      ctx.fillRect(bx, armorY, bw * armorRatio, bh);
      barsBottom = armorY + bh;
    }

    const vitalFont = Math.max(9, size * 0.32);
    const vitalY = barsBottom + vitalFont + 2;
    const vitalText = state.ui.showArmor
      ? `HP ${Math.round(player.hp)}  AP ${Math.round(player.armor)}`
      : `HP ${Math.round(player.hp)}`;
    ctx.font = `700 ${vitalFont}px -apple-system, BlinkMacSystemFont, Segoe UI, sans-serif`;
    ctx.textAlign = 'center';
    ctx.lineWidth = 3;
    ctx.strokeStyle = palette.labelStroke;
    ctx.fillStyle = palette.label;
    ctx.strokeText(vitalText, p.x, vitalY);
    ctx.fillText(vitalText, p.x, vitalY);
    markerContentBottom = vitalY;
  }

  if (state.ui.showWeapon && player.weapon && player.hp > 0) {
    const weaponFont = Math.max(9, size * 0.34);
    const weaponY = state.ui.showHealth
      ? markerContentBottom + weaponFont + 2
      : p.y + size * 0.94;
    ctx.font = `${weaponFont}px -apple-system, BlinkMacSystemFont, Segoe UI, sans-serif`;
    ctx.textAlign = 'center';
    ctx.fillStyle = palette.weapon;
    ctx.fillText(player.weapon, p.x, weaponY);
  }
  ctx.restore();
}

function drawSpike(rect) {
  const palette = radarPalette();
  if (!state.ui.showSpikePos || !state.spike || !state.spike.point) return;
  const p = screenPoint(state.spike.point, rect);
  const size = Math.max(18, rect.size * 0.036);
  if (spikeIcon.complete && spikeIcon.naturalWidth > 0) {
    ctx.drawImage(spikeIcon, p.x - size / 2, p.y - size / 2, size, size);
  } else {
    ctx.fillStyle = palette.gold;
    ctx.fillRect(p.x - size / 3, p.y - size / 3, size * 0.66, size * 0.66);
  }
}

function render(now = performance.now()) {
  const dt = Math.min((now - (state.lastAnimAt || now)) / 1000, 0.1);
  state.lastAnimAt = now;
  const factor = 1 - Math.exp(-LERP_SPEED * dt);
  for (const marker of state.markers) {
    marker.x += (marker.targetX - marker.x) * factor;
    marker.y += (marker.targetY - marker.y) * factor;
  }

  const minDrawInterval = 1000 / clamp(state.config.webFps || 60, 1, 144);
  if (now - state.lastDrawAt >= minDrawInterval) {
    state.lastDrawAt = now;
    const bounds = fitCanvas();
    const rect = mapRect(bounds);
    drawBackground(bounds, rect);
    ctx.save();
    ctx.beginPath();
    ctx.rect(rect.vx, rect.vy, rect.vSize, rect.vSize);
    ctx.clip();
    drawSpike(rect);
    for (const marker of state.markers) drawMarker(marker, rect);
    ctx.restore();
    if (!state.frame) {
      ctx.fillStyle = radarPalette().muted;
      ctx.font = '15px -apple-system, BlinkMacSystemFont, Segoe UI, sans-serif';
      ctx.textAlign = 'center';
      ctx.fillText('等待细胞数据', bounds.w / 2, bounds.h / 2);
    }
  }
  state.animRAF = requestAnimationFrame(render);
}

function rosterGroup(player) {
  return player.isSelf || player.isTeammate ? 'ally' : 'enemy';
}

function createRosterGroup(title, count, kind) {
  const header = document.createElement('div');
  header.className = `roster-group ${kind}`;
  const name = document.createElement('span');
  name.textContent = title;
  const value = document.createElement('strong');
  value.textContent = `${count}/5`;
  header.append(name, value);
  return header;
}

function createRosterRow(player, group) {
  const placeholder = !player;
  const p = player || {
    hero: '等待同步', heroCode: '', weapon: '等待细胞信息',
    hp: 0, armor: 0, isSelf: false, isTeammate: group === 'ally',
    hasC4: false, missing: true,
  };
  const row = document.createElement('div');
  const isFollowed = !placeholder && group === 'ally' && player
    && (state.ui.followPlayerKey
      ? state.ui.followPlayerKey === playerKey(player)
      : player.isSelf);
  row.className = `player-row ${group}${p.missing ? ' missing' : ''}${placeholder ? ' placeholder' : ''}${isFollowed ? ' following' : ''}`;
  if (!placeholder && group === 'ally') {
    const key = playerKey(player);
    row.style.cursor = 'pointer';
    row.title = isFollowed ? '点击取消跟随(回到自己)' : '点击跟随此队友';
    row.addEventListener('click', () => {
      if (player.isSelf) {
        state.ui.followPlayerKey = null;
      } else {
        state.ui.followPlayerKey = (state.ui.followPlayerKey === key) ? null : key;
      }
      saveUiSettings();
    });
  }
  const mark = document.createElement('span');
  mark.className = `team-mark ${p.isSelf ? 'self' : (group === 'ally' ? 'ally' : 'enemy')}`;
  const icon = getAgentIcon(p.heroCode, group === 'ally');
  if (icon?.src) {
    const avatar = document.createElement('img');
    avatar.src = icon.src;
    avatar.alt = '';
    avatar.addEventListener('error', () => avatar.remove(), { once: true });
    mark.append(avatar);
  }

  const main = document.createElement('div');
  main.className = 'player-main';
  const name = document.createElement('strong');
  name.textContent = p.hero;
  if (p.isSelf || p.hasC4) {
    const badges = document.createElement('span');
    badges.className = 'player-badges';
    if (p.isSelf) badges.textContent = '自己';
    if (p.hasC4) badges.textContent += `${badges.textContent ? '  ' : ''}C4`;
    name.append(badges);
  }
  const sub = document.createElement('span');
  sub.textContent = placeholder
    ? p.weapon
    : (p.missing ? `${p.weapon}  未在当前帧` : `${p.weapon}  ${Math.round(p.x)}, ${Math.round(p.y)}`);

  const vitals = document.createElement('div');
  vitals.className = 'player-vitals';
  const hpValue = clamp(Number(p.hp) || 0, 0, 100);
  const hp = document.createElement('div');
  hp.className = 'vital health';
  hp.innerHTML = `<span>HP</span><strong>${Math.round(hpValue)}</strong><i><b style="width:${hpValue}%;background:hsl(${Math.round(hpValue * 1.2)} 82% 50%)"></b></i>`;
  const armorValue = Math.max(0, Number(p.armor) || 0);
  const armorMax = armorValue > 50 ? 100 : 50;
  const armor = document.createElement('div');
  armor.className = 'vital armor';
  armor.innerHTML = `<span>AP</span><strong>${Math.round(armorValue)}</strong><i><b style="width:${clamp(armorValue, 0, armorMax) / armorMax * 100}%"></b></i>`;
  vitals.append(hp, armor);
  main.append(name, sub);
  row.append(mark, main, vitals);
  return row;
}

function renderRoster(players) {
  const sorted = [...players].sort((a, b) =>
    Number(b.isSelf) - Number(a.isSelf) ||
    Number(a.missing) - Number(b.missing) ||
    a.heroId - b.heroId);
  const allies = sorted.filter((player) => rosterGroup(player) === 'ally').slice(0, 5);
  const enemies = sorted.filter((player) => rosterGroup(player) === 'enemy').slice(0, 5);
  const frag = document.createDocumentFragment();

  frag.append(createRosterGroup('我方', allies.length, 'ally'));
  for (let i = 0; i < 5; i += 1) frag.append(createRosterRow(allies[i] || null, 'ally'));
  frag.append(createRosterGroup('敌方', enemies.length, 'enemy'));
  for (let i = 0; i < 5; i += 1) frag.append(createRosterRow(enemies[i] || null, 'enemy'));

  playerCount.textContent = `${allies.length + enemies.length}/10`;
  roster.replaceChildren(frag);
}

function updateSpikePanel() {
  if (!state.ui.showSpikeTimer || !state.spike || !state.spike.active || state.spike.remainingTime <= 0) {
    spikePanel.classList.add('hidden');
    return;
  }
  const s = state.spike;
  spikePanel.classList.remove('hidden');
  spikePanel.classList.toggle('urgent', s.remainingTime < 10);
  const time = s.remainingTime < 10 ? s.remainingTime.toFixed(1) : String(Math.floor(s.remainingTime));
  spikePanel.querySelector('.spike-time').textContent = time;
  spikePanel.querySelector('.spike-status').textContent =
    `${s.canDefuse ? '可拆' : '不可拆'}${s.defusing ? ' 拆除中' : ''}${s.halfDefuse ? ' 已半拆' : ''}`;
  spikePanel.querySelector('.spike-bar i').style.width = `${Math.round(clamp(s.progress, 0, 1) * 100)}%`;
}

connectBtn.addEventListener('click', connect);
disconnectBtn.addEventListener('click', disconnect);
roomInput.addEventListener('keydown', (ev) => {
  if (ev.key === 'Enter') connect();
});

setInterval(() => {
  state.fps = state.framesThisSecond;
  state.framesThisSecond = 0;
  if (state.hostOnline && state.hostFps > 0) {
    frameText.textContent = `发 ${state.hostFps} · 收 ${state.fps}`;
  } else {
    frameText.textContent = `${state.fps} fps`;
  }
  const frameAge = performance.now() - state.lastFrameAt;
  // Match HOST_OFFLINE_GRACE_MS on the server so viewer never sees a stale
  // empty radar with a green "接收中" status — either the frame is fresh, or
  // the offline notification has arrived.
  if (state.frame && frameAge > 16000) {
    state.frame = null;
    state.markers = [];
    state.rosterPlayers.clear();
    state.spike = null;
    playerCount.textContent = '0/10';
    renderRoster([]);
    updateSpikePanel();
  }
  if (state.authed && frameAge > 16000) {
    setStatus(state.hostOnline ? '等待数据源' : '数据源未上线', false);
  }
}, 1000);

loadUiSettings();
bindUiSettings();
bindShellControls();
applyTheme(localStorage.getItem(STORAGE_KEYS.theme) || localStorage.getItem('titan-radar-theme') || 'light');
applyConfig(state.config);
roomInput.value = parseRoomFromLocation() || localStorage.getItem(STORAGE_KEYS.room) || localStorage.getItem('titan-radar-room') || '';
serverInput.value = parseRoomFromLocation()
  ? wsDefaultUrl()
  : (localStorage.getItem(STORAGE_KEYS.server) || localStorage.getItem('titan-radar-server') || wsDefaultUrl());
syncServerMirror();
roomBadge.textContent = roomInput.value || '未连接';
state.animRAF = requestAnimationFrame(render);
if (parseRoomFromLocation()) setTimeout(connect, 0);
