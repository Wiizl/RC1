// Generates T_Stars.png (star field) and T_Moon.png (cratered moon disc with alpha) into Tools/SkyTextures.
// node make_sky_textures.js
const fs = require('fs'), zlib = require('zlib'), path = require('path');
const out = path.join(__dirname, 'SkyTextures');
fs.mkdirSync(out, { recursive: true });

function png(file, w, h, rgba) {
  const raw = Buffer.alloc((w * 4 + 1) * h);
  for (let y = 0; y < h; y++) { raw[y * (w * 4 + 1)] = 0; rgba.copy(raw, y * (w * 4 + 1) + 1, y * w * 4, (y + 1) * w * 4); }
  const crcT = []; for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; crcT[n] = c >>> 0; }
  const crc = b => { let c = 0xffffffff; for (const x of b) c = crcT[(c ^ x) & 255] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };
  const chunk = (t, d) => { const l = Buffer.alloc(4); l.writeUInt32BE(d.length); const td = Buffer.concat([Buffer.from(t), d]); const c = Buffer.alloc(4); c.writeUInt32BE(crc(td)); return Buffer.concat([l, td, c]); };
  const ihdr = Buffer.alloc(13); ihdr.writeUInt32BE(w, 0); ihdr.writeUInt32BE(h, 4); ihdr[8] = 8; ihdr[9] = 6;
  fs.writeFileSync(file, Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', ihdr), chunk('IDAT', zlib.deflateSync(raw, { level: 9 })), chunk('IEND', Buffer.alloc(0))]));
}

let seed = 12345; const rnd = () => (seed = (seed * 1664525 + 1013904223) >>> 0) / 4294967296;

// --- Stars: mostly faint single pixels, a few brighter soft ones, slight colour tints. Tileable (wraps).
{
  const S = 2048, img = Buffer.alloc(S * S * 4);
  for (let i = 0; i < S * S; i++) img[i * 4 + 3] = 255;
  const add = (x, y, r, g, b, a) => { x = (x + S) % S; y = (y + S) % S; const i = (y * S + x) * 4; img[i] = Math.min(255, img[i] + r * a); img[i + 1] = Math.min(255, img[i + 1] + g * a); img[i + 2] = Math.min(255, img[i + 2] + b * a); };
  for (let n = 0; n < 2500; n++) {
    const x = Math.floor(rnd() * S), y = Math.floor(rnd() * S);
    let m = Math.pow(rnd(), 3.5);                // most stars faint
    if (rnd() < 0.04) m = 0.85 + rnd() * 0.15;   // ~100 bright ones
    const t = rnd(); const tint = t < 0.15 ? [255, 210, 170] : t < 0.35 ? [190, 210, 255] : [255, 255, 255];
    const b = 0.25 + m * 0.75 + (m > 0.85 ? 0.6 : 0);
    add(x, y, ...tint, b);
    if (m > 0.45) { const s = (m - 0.45) * 0.9; for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) add(x + dx, y + dy, ...tint, b * s); }
    if (m > 0.8) { for (const [dx, dy] of [[1, 1], [-1, 1], [1, -1], [-1, -1], [2, 0], [-2, 0], [0, 2], [0, -2]]) add(x + dx, y + dy, ...tint, b * 0.3); }
  }
  png(path.join(out, 'T_Stars.png'), S, S, img);
}

// --- Moon: grey disc, fBm "maria" (dark seas), craters with bright rims, limb darkening, alpha = disc.
{
  const S = 512, img = Buffer.alloc(S * S * 4);
  const G = 64, grid = []; for (let i = 0; i < (G + 1) * (G + 1); i++) grid.push(rnd());
  const vn = (x, y) => { const xi = Math.floor(x) % G, yi = Math.floor(y) % G, xf = x - Math.floor(x), yf = y - Math.floor(y);
    const s = t => t * t * (3 - 2 * t), g = (a, b) => grid[(b % G) * (G + 1) + (a % G)];
    const a = g(xi, yi), b = g(xi + 1, yi), c = g(xi, yi + 1), d = g(xi + 1, yi + 1);
    return a + (b - a) * s(xf) + (c - a) * s(yf) + (a - b - c + d) * s(xf) * s(yf); };
  const fbm = (x, y) => { let v = 0, a = 0.5, f = 1; for (let o = 0; o < 5; o++) { v += a * vn(x * f, y * f); a *= 0.5; f *= 2; } return v; };
  const craters = []; for (let i = 0; i < 70; i++) craters.push([rnd(), rnd(), 0.01 + Math.pow(rnd(), 2.5) * 0.09]);
  for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) {
    const u = x / S, v = y / S, dx = u - 0.5, dy = v - 0.5, r = Math.sqrt(dx * dx + dy * dy) / 0.49;
    const i = (y * S + x) * 4;
    if (r > 1) { img[i + 3] = 0; continue; }
    let L = 0.78;
    const mare = fbm(u * 3.2 + 7, v * 3.2 + 3); L -= Math.max(0, mare - 0.48) * 1.25;          // dark seas
    L += (fbm(u * 24, v * 24) - 0.5) * 0.12;                                                     // fine grain
    for (const [cx, cy, cr] of craters) { const d = Math.hypot(u - cx, v - cy) / cr;
      if (d < 1) L -= 0.10 * (1 - d * d); else if (d < 1.25) L += 0.07 * (1 - (d - 1) / 0.25); }
    L *= 0.82 + 0.18 * Math.sqrt(Math.max(0, 1 - r * r));                                       // limb darkening
    L = Math.max(0.05, Math.min(1, L));
    img[i] = L * 245; img[i + 1] = L * 247; img[i + 2] = L * 255;
    img[i + 3] = Math.round(255 * Math.min(1, (1 - r) * 60));                                    // anti-aliased edge
  }
  png(path.join(out, 'T_Moon.png'), S, S, img);
}
console.log('done', out);
