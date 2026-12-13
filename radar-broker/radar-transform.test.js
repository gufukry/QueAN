'use strict';

const assert = require('node:assert/strict');
const {
  VIRTUAL_SIZE,
  MAP_TRANSFORMS,
  worldToMinimap,
  mapHeadingDegrees,
  selfFollowRotationDegrees,
  transformPointForSelfFollow,
} = require('./public/radar-transform.js');

const expectedMaps = [
  'Ascent', 'Duality', 'Port', 'Triad', 'Bonsai', 'Foxtrot', 'Canyon',
  'Rook', 'Pitt', 'Jam', 'Juliett', 'Infinity', 'Abyss', 'YouSuiDiKu', 'Plummet',
];
assert.deepEqual(Object.keys(MAP_TRANSFORMS), expectedMaps);
assert.equal(MAP_TRANSFORMS.Rook.rot, 0, 'Corrode/Rook must retain the reference orientation');
assert.equal(MAP_TRANSFORMS.Abyss.imageRot, 90, 'Abyss PNG requires the reference 90 degree image rotation');
assert.equal(MAP_TRANSFORMS.Plummet.rot, 270, 'Plummet uses the reference Summit coordinate rotation');
assert.equal(MAP_TRANSFORMS.Plummet.imageRot, 180, 'Summit PNG requires its paired image rotation');

function close(actual, expected, message) {
  assert.ok(Math.abs(actual - expected) < 1e-7, `${message}: ${actual} != ${expected}`);
}

for (const [mapCode, t] of Object.entries(MAP_TRANSFORMS)) {
  const center = worldToMinimap((t.xMin + t.xMax) / 2, (t.yMin + t.yMax) / 2, mapCode);
  close(center.x, VIRTUAL_SIZE / 2, `${mapCode} center x`);
  close(center.y, VIRTUAL_SIZE / 2, `${mapCode} center y`);

  const corner = worldToMinimap(t.xMin, t.yMin, mapCode);
  const expectedCorner = {
    0: [0, 0],
    90: [0, VIRTUAL_SIZE],
    180: [VIRTUAL_SIZE, VIRTUAL_SIZE],
    270: [VIRTUAL_SIZE, 0],
  }[t.rot || 0];
  close(corner.x, expectedCorner[0], `${mapCode} corner x`);
  close(corner.y, expectedCorner[1], `${mapCode} corner y`);

  for (const yaw of [0, 37, 90, 181, 270, 359]) {
    close(
      mapHeadingDegrees(yaw, mapCode) + selfFollowRotationDegrees(yaw, mapCode),
      -90,
      `${mapCode} yaw ${yaw} must face up while following self`,
    );
  }
}

const selfPoint = { x: 127, y: 391 };
const screenCenter = { x: 500, y: 350 };
for (const mapCode of expectedMaps) {
  for (const yaw of [0, 90, 180, 270]) {
    const centered = transformPointForSelfFollow(selfPoint, selfPoint, screenCenter, yaw, mapCode);
    close(centered.x, screenCenter.x, `${mapCode} self center x`);
    close(centered.y, screenCenter.y, `${mapCode} self center y`);

    const heading = mapHeadingDegrees(yaw, mapCode) * Math.PI / 180;
    const forwardPoint = {
      x: selfPoint.x + Math.cos(heading) * 100,
      y: selfPoint.y + Math.sin(heading) * 100,
    };
    const followed = transformPointForSelfFollow(forwardPoint, selfPoint, screenCenter, yaw, mapCode);
    close(followed.x, screenCenter.x, `${mapCode} forward x`);
    close(followed.y, screenCenter.y - 100, `${mapCode} forward must be up`);
  }
}

console.log(`radar transform regression passed (${expectedMaps.length} map codes)`);
