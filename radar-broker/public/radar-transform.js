'use strict';

(function initRadarTransform(root, factory) {
  const api = factory();
  if (typeof module === 'object' && module.exports) module.exports = api;
  if (root) root.TitanRadarTransform = api;
}(typeof globalThis !== 'undefined' ? globalThis : this, function createRadarTransform() {
  const VIRTUAL_SIZE = 614;

  // Keep this table aligned with the downloaded reference viewer. The PNG files
  // in public/maps are byte-identical to that viewer, so their coordinate and
  // image rotations must be treated as one contract.
  const MAP_TRANSFORMS = Object.freeze({
    Ascent: Object.freeze({ xMin: -6110, xMax: 8185, yMin: -11660, yMax: 2635, rot: 0 }),
    Duality: Object.freeze({ xMin: -560, xMax: 16240, yMin: -9680, yMax: 7120, rot: 90 }),
    // Port y-bounds repaired 2026-08-07. They read yMin:-6015/yMax:7245, a span
    // of 13260 against an x span of 13790 -- 4% anisotropic, while every other
    // map here is square to within its 5-unit rounding. (13260 is also Triad's
    // exact x span, so this looks like a copy-paste.) The minimap PNG is square
    // and worldToMinimap stretches [xMin,xMax]x[yMin,yMax] onto 614x614, so a
    // non-square world rect skews positions -- Port markers sat ~4.7% off along
    // the short axis. Recovered from the reference viewer's published constants
    // (xScalar 0.460214): for rot=180, yMin = -xScalar * span. That same formula
    // reproduces Port's *trusted* x bounds to 0.12%, which is the control that
    // makes this a repair rather than a guess.
    Port: Object.freeze({ xMin: -9605, xMax: 4185, yMin: -6345, yMax: 7445, rot: 180 }),
    Triad: Object.freeze({ xMin: -4735, xMax: 8525, yMin: -14530, yMax: -1320, rot: 0 }),
    Bonsai: Object.freeze({ xMin: -3850, xMax: 8875, yMin: -10770, yMax: 1955, rot: 0 }),
    Foxtrot: Object.freeze({ xMin: -2370, xMax: 11915, yMin: -6670, yMax: 7620, rot: 90 }),
    Canyon: Object.freeze({ xMin: 2075, xMax: 14800, yMin: -7130, yMax: 5620, rot: 90 }),
    Rook: Object.freeze({ xMin: -6900, xMax: 7100, yMin: -6900, yMax: 7100, rot: 0 }),
    Pitt: Object.freeze({ xMin: -1010, xMax: 11715, yMin: -6160, yMax: 6565, rot: 90 }),
    Jam: Object.freeze({ xMin: -1050, xMax: 12545, yMin: -6210, yMax: 7385, rot: 90 }),
    Juliett: Object.freeze({ xMin: -6160, xMax: 6565, yMin: -6340, yMax: 6390, rot: 90 }),
    Infinity: Object.freeze({ xMin: -6173, xMax: 6173, yMin: -6173, yMax: 6173, rot: 0, imageRot: 90 }),
    Abyss: Object.freeze({ xMin: -6173, xMax: 6173, yMin: -6173, yMax: 6173, rot: 0, imageRot: 90 }),
    YouSuiDiKu: Object.freeze({ xMin: -6173, xMax: 6173, yMin: -6173, yMax: 6173, rot: 0, imageRot: 90 }),
    // Keep native wire ID 13 / Plummet; use the captured viewer's Summit PNG
    // together with its bounds, coordinate rotation and image rotation.
    Plummet: Object.freeze({ xMin: -5402, xMax: 17011, yMin: -5341, yMax: 17466, rot: 270, imageRot: 180 }),
  });

  function degToRad(degrees) {
    return Number(degrees) * Math.PI / 180;
  }

  function worldToMinimap(worldX, worldY, mapCode) {
    const t = MAP_TRANSFORMS[mapCode];
    if (!t || !Number.isFinite(worldX) || !Number.isFinite(worldY)) return null;
    const nx = (worldX - t.xMin) / (t.xMax - t.xMin);
    const ny = (worldY - t.yMin) / (t.yMax - t.yMin);
    switch (t.rot || 0) {
      case 90: return { x: ny * VIRTUAL_SIZE, y: (1 - nx) * VIRTUAL_SIZE };
      case 180: return { x: (1 - nx) * VIRTUAL_SIZE, y: (1 - ny) * VIRTUAL_SIZE };
      case 270: return { x: (1 - ny) * VIRTUAL_SIZE, y: nx * VIRTUAL_SIZE };
      default: return { x: nx * VIRTUAL_SIZE, y: ny * VIRTUAL_SIZE };
    }
  }

  // Canvas angles grow clockwise because screen Y grows downward.
  //
  // UE4 world forward for yaw t is (cos t, sin t) in (worldX, worldY). Feed that
  // through worldToMinimap and the screen direction falls out as a plain
  // rotation by -rot:
  //   rot=0   -> ( dX,  dY) = angle t
  //   rot=90  -> ( dY, -dX) = angle t-90
  //   rot=180 -> (-dX, -dY) = angle t-180
  //   rot=270 -> (-dY,  dX) = angle t-270  (i.e. t+90)
  // so heading is uniformly `yaw - rot`. Cross-checked against the pre-rewrite
  // reference viewer, which used `yaw - 90 + assetRotation` over an axis-swapped
  // basis: for Duality (assetRot 0, equivalent to rot=90) both give t-90, and
  // for Ascent (assetRot 90, equivalent to rot=0) both give t.
  //
  // NOTE: this was `-yaw - rot` until 2026-08-07. Negating yaw mirrors the arrow
  // about the map's vertical axis on the rot=90 maps (most of the pool), which is
  // exactly the "left/right is backwards" users reported.
  function mapHeadingDegrees(yaw, mapCode) {
    const mapRotation = MAP_TRANSFORMS[mapCode]?.rot || 0;
    return (Number.isFinite(yaw) ? yaw : 0) - mapRotation;
  }

  function selfFollowRotationDegrees(yaw, mapCode) {
    return -90 - mapHeadingDegrees(yaw, mapCode);
  }

  function transformPointForSelfFollow(point, selfPoint, center, yaw, mapCode) {
    const angle = degToRad(selfFollowRotationDegrees(yaw, mapCode));
    const dx = point.x - selfPoint.x;
    const dy = point.y - selfPoint.y;
    const sin = Math.sin(angle);
    const cos = Math.cos(angle);
    return {
      x: center.x + dx * cos - dy * sin,
      y: center.y + dx * sin + dy * cos,
    };
  }

  function playerKey(player) {
    // Relative allegiance remains stable when the numeric team changes at
    // halftime, while keeping mirrored ally/enemy hero picks distinct.
    const allegiance = player.isSelf || player.isTeammate ? 'ally' : 'enemy';
    const identity = player.heroId > 0 ? `hero:${player.heroId}` : `slot:${player.index}`;
    return `${allegiance}:${identity}`;
  }

  return Object.freeze({
    VIRTUAL_SIZE,
    MAP_TRANSFORMS,
    degToRad,
    worldToMinimap,
    mapHeadingDegrees,
    selfFollowRotationDegrees,
    transformPointForSelfFollow,
    playerKey,
  });
}));
