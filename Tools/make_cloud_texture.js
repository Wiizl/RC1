// Writes SkyTextures/T_Clouds.png: 512x512 tileable fractal noise (billowy cloud density in R, G, B).
const fs = require('fs'), zlib = require('zlib'), path = require('path');
const src = fs.readFileSync(path.join(__dirname, 'make_sky_textures.js'), 'utf8');
eval(src.slice(src.indexOf('function png'), src.indexOf('let seed')));
let seed = 777; const rnd = () => (seed = (seed * 1664525 + 1013904223) >>> 0) / 4294967296;
const S = 512;
function layer(cells) { // periodic value noise with `cells` lattice cells across
  const g = []; for (let i = 0; i < cells * cells; i++) g.push(rnd());
  const at = (x, y) => g[((y % cells + cells) % cells) * cells + ((x % cells + cells) % cells)];
  return (u, v) => { const x = u * cells, y = v * cells, x0 = Math.floor(x), y0 = Math.floor(y); let fx = x - x0, fy = y - y0;
    fx = fx * fx * fx * (fx * (fx * 6 - 15) + 10); fy = fy * fy * fy * (fy * (fy * 6 - 15) + 10);
    const a = at(x0, y0), b = at(x0 + 1, y0), c = at(x0, y0 + 1), d = at(x0 + 1, y0 + 1);
    return (a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy; };
}
const oct = [4, 8, 16, 32, 64].map(layer), amp = [1, 0.5, 0.27, 0.14, 0.07];
const img = Buffer.alloc(S * S * 4); let lo = 1, hi = 0; const val = new Float32Array(S * S);
for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) {
  let s = 0, t = 0; for (let o = 0; o < oct.length; o++) { s += oct[o](x / S, y / S) * amp[o]; t += amp[o]; }
  const v = s / t; val[y * S + x] = v; lo = Math.min(lo, v); hi = Math.max(hi, v);
}
for (let i = 0; i < S * S; i++) { const v = Math.round(255 * (val[i] - lo) / (hi - lo)); img[i * 4] = img[i * 4 + 1] = img[i * 4 + 2] = v; img[i * 4 + 3] = 255; }
png(path.join(__dirname, 'SkyTextures', 'T_Clouds.png'), S, S, img);
console.log('clouds ok');
