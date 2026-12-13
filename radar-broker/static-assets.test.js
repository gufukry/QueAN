'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');

const publicDir = path.join(__dirname, 'public');
const html = fs.readFileSync(path.join(publicDir, 'index.html'), 'utf8');
const app = fs.readFileSync(path.join(publicDir, 'app.js'), 'utf8');
const plummetMap = path.join(publicDir, 'maps', 'Summit_minimap.png');

assert.doesNotMatch(html, /rel=["']icon["']/, 'missing logo must not be a required favicon');
assert.match(
  html,
  /img\.optional-image[\s\S]*image\.remove\(\)/,
  'optional DOM images must remove themselves after a load error',
);
assert.ok(fs.statSync(plummetMap).size > 0, 'Plummet map asset must be packaged');
assert.match(
  app,
  /avatar\.addEventListener\(['"]error['"][\s\S]*avatar\.remove\(\)/,
  'missing agent assets must fall back to the colored team marker',
);
assert.match(
  app,
  /mapImage\.onerror\s*=\s*\(\)\s*=>\s*\{\s*state\.mapReady\s*=\s*false/,
  'missing map assets must retain the canvas fallback',
);

console.log('static asset fallback regression passed');
