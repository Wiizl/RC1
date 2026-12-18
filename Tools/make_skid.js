// Donut tire marks for the cul-de-sac: SkyTextures/T_Skid.png (dark rubber, A = mark) and T_Skid_N.png (flat).
// The texture covers a 1200 x 1200 cm patch of road; marks are pairs of rear-tire tracks 150 cm apart.
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const src = fs.readFileSync(path.join(__dirname, 'make_sky_textures.js'), 'utf8');
eval(src.slice(src.indexOf('function png'), src.indexOf('let seed')));
const out = path.join(__dirname, 'SkyTextures');
let seed = 777; const rnd = () => (seed = (seed * 1664525 + 1013904223) >>> 0) / 4294967296;
const S = 1024, CM = 1200, PX = S / CM;
const M = new Float32Array(S * S);
const noise1 = (() => { const g = []; for (let i = 0; i < 512; i++) g.push(rnd());
  return t => { const x = t, i = Math.floor(x), f = x - i, s = f * f * (3 - 2 * f); return g[i & 511] * (1 - s) + g[(i + 1) & 511] * s; }; })();
function stamp(cx, cy, r, k) {          // soft disc, cm coordinates
  const px = cx * PX, py = cy * PX, rp = r * PX;
  for (let y = Math.max(0, Math.floor(py - rp - 2)); y <= Math.min(S - 1, Math.ceil(py + rp + 2)); y++)
    for (let x = Math.max(0, Math.floor(px - rp - 2)); x <= Math.min(S - 1, Math.ceil(px + rp + 2)); x++) {
      const d = Math.hypot(x + 0.5 - px, y + 0.5 - py); const a = Math.min(1, Math.max(0, (rp - d) / 2.5)) * k;
      const i = y * S + x; M[i] = Math.max(M[i], a);
    }
}
// A track: points(t) -> [x, y], t in 0..1; strength varies along it and fades in/out at the ends.
function track(fn, lenCm, width, base, off) {
  const n = Math.ceil(lenCm * PX * 2);
  for (let k = 0; k <= n; k++) {
    const t = k / n, [x, y] = fn(t);
    const ends = Math.min(1, t / 0.08, (1 - t) / 0.12);
    const k1 = base * ends * (0.45 + 0.55 * noise1(off + t * lenCm / 40)) * (0.8 + 0.2 * noise1(off * 3 + t * lenCm / 6));
    stamp(x, y, width / 2, k1);
  }
}
function donut(cx, cy, r, turns, a0, drift, dir) {
  for (const [rr, w] of [[r, 22], [r + 150, 24]]) {
    const len = 2 * Math.PI * rr * turns;
    track(t => { const a = a0 + dir * t * turns * 2 * Math.PI; const c = [cx + drift[0] * t, cy + drift[1] * t];
      return [c[0] + Math.cos(a) * rr, c[1] + Math.sin(a) * rr]; }, len, w, 0.9, rnd() * 100);
  }
}
donut(500, 560, 180, 1.7, 0.3, [70, -40], 1);
donut(720, 700, 200, 1.25, 2.0, [-50, 30], -1);
donut(420, 380, 150, 0.8, 4.0, [0, 0], 1);
// Lead-in: the car slid in on a long arc from one side.
for (const off of [0, 150]) {
  track(t => { const a = Math.PI * 0.95 - t * 0.9; const R = 700 + off; return [1150 + Math.cos(a) * R, 1250 - Math.sin(a) * R * 0.9]; }, 900, 22, 0.6, rnd() * 100);
}
const img = Buffer.alloc(S * S * 4), nrm = Buffer.alloc(S * S * 4);
for (let i = 0; i < S * S; i++) {
  const c = 3 + (1 - M[i]) * 4;
  img[i * 4] = c; img[i * 4 + 1] = c; img[i * 4 + 2] = c; img[i * 4 + 3] = Math.round(Math.min(1, M[i]) * 235);
  nrm[i * 4] = 128; nrm[i * 4 + 1] = 128; nrm[i * 4 + 2] = 255; nrm[i * 4 + 3] = 255;
}
png(path.join(out, 'T_Skid.png'), S, S, img); png(path.join(out, 'T_Skid_N.png'), S, S, nrm);
console.log('ok');
