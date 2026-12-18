// Chain-link tile: SkyTextures/T_ChainLink.png. One tile = 12 x 12 cm with 2 x 2 diamonds; RGB galvanized wire,
// A = wire. Used with world-space UVs by M_ChainLink (compound_yard.py).
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const src = fs.readFileSync(path.join(__dirname, 'make_sky_textures.js'), 'utf8');
eval(src.slice(src.indexOf('function png'), src.indexOf('let seed')));
const S = 256, img = Buffer.alloc(S * S * 4);
const W = 0.055;                                  // wire half-thickness in diamond units
for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) {
  const u = (x + 0.5) / S * 2, v = (y + 0.5) / S * 2;
  const fr = q => q - Math.floor(q);
  const a = Math.abs(fr(u + v) - 0.5), b = Math.abs(fr(u - v) - 0.5);   // distance to the two wire families
  const d = Math.min(0.5 - a, 0.5 - b);
  const m = Math.min(1, Math.max(0, (W - d) / 0.03 + 0.5));
  const shade = 150 + Math.round(60 * (0.5 - Math.min(a, b)));
  const i = (y * S + x) * 4;
  img[i] = shade; img[i + 1] = shade + 4; img[i + 2] = shade + 8; img[i + 3] = Math.round(m * 255);
}
png(path.join(__dirname, 'SkyTextures', 'T_ChainLink.png'), S, S, img);
console.log('ok');
