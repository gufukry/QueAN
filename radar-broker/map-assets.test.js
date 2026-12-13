'use strict';

// Pin image bytes and their paired coordinate metadata from the captured viewer.
// This catches a replaced/cropped image even when the transform-only tests pass.
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const contract = require('./test-fixtures/reference-map-contract.json');
const { MAP_TRANSFORMS, worldToMinimap, mapHeadingDegrees } = require('./public/radar-transform.js');
const app = fs.readFileSync(path.join(__dirname, 'public/app.js'), 'utf8');
const names = app.match(/const MAP_NAMES = (\[[\s\S]*?\]);/)[1];
const assets = app.match(/const MAP_ASSETS = (\{[\s\S]*?\});/)[1];
const tables = vm.runInNewContext(`({ names: ${names}, assets: ${assets} })`, {}, { timeout: 1000 });
const failures = [];

for (const map of contract.maps) {
  try {
    assert.equal(tables.names[map.id], map.code, 'Wire map ID must not change');
    assert.equal(tables.assets[map.code], map.asset, 'Use the paired reference image');
    const image = fs.readFileSync(path.join(__dirname, 'public', map.asset));
    assert.equal(crypto.createHash('sha256').update(image).digest('hex'), map.sha256, 'Image must be byte-identical');
    assert.equal(image.readUInt32BE(16), map.width, 'PNG width');
    assert.equal(image.readUInt32BE(20), map.height, 'PNG height');
    assert.deepEqual(MAP_TRANSFORMS[map.code], map.transform, 'Reference coordinate and image rotation');
    const t = map.transform;
    for (const [u, v] of [[0, 0], [1, 0], [0, 1], [1, 1], [0.5, 0.5], [0.2, 0.7]]) {
      const p = worldToMinimap(t.xMin + u * (t.xMax - t.xMin), t.yMin + v * (t.yMax - t.yMin), map.code);
      const [x, y] = { 0: [u, v], 90: [v, 1 - u], 180: [1 - u, 1 - v], 270: [1 - v, u] }[t.rot];
      assert.ok(Math.abs(p.x - x * 614) < 1e-7 && Math.abs(p.y - y * 614) < 1e-7, 'Reference point mapping');
    }
    assert.equal(mapHeadingDegrees(37, map.code), 37 - t.rot, 'Reference player heading');
  } catch (error) { failures.push(`${map.code}: ${error.message}`); }
}

assert.equal(failures.length, 0, failures.join('\n'));
const html = fs.readFileSync(path.join(__dirname, 'public/index.html'), 'utf8');
assert.match(app, /mapImage\.src = `\$\{MAP_ASSETS\[mapCode\]\}\?v=20261011-reference1`;/, 'Do not reuse cached old maps');
for (const file of ['radar-transform.js', 'app.js']) {
  assert.ok(html.includes(`/${file}?v=20261011-reference1`), `${file} cache version`);
}
assert.deepEqual(MAP_TRANSFORMS.Infinity, MAP_TRANSFORMS.YouSuiDiKu, 'Legacy Abyss alias');
assert.deepEqual(MAP_TRANSFORMS.Abyss, MAP_TRANSFORMS.YouSuiDiKu, 'Abyss alias');
console.log(`map asset contract passed (${contract.maps.length} maps, byte-exact reference images)`);
