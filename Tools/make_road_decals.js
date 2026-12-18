// Road decal textures into SkyTextures/ (reusing the folder): pothole, manhole cover, asphalt patch.
// Each: <name>.png (RGB colour, A = mask) and <name>_N.png (tangent-space normal map).
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const src = fs.readFileSync(path.join(__dirname, 'make_sky_textures.js'), 'utf8');
eval(src.slice(src.indexOf('function png'), src.indexOf('let seed')));
const out = path.join(__dirname, 'SkyTextures');
let seed = 4242; const rnd = () => (seed = (seed * 1664525 + 1013904223) >>> 0) / 4294967296;
function noise(cells) { const g = []; for (let i = 0; i < cells * cells; i++) g.push(rnd());
  const at = (x, y) => g[((y % cells + cells) % cells) * cells + ((x % cells + cells) % cells)];
  return (u, v) => { const x = u * cells, y = v * cells, x0 = Math.floor(x), y0 = Math.floor(y); let fx = x - x0, fy = y - y0;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    return (at(x0, y0) * (1 - fx) + at(x0 + 1, y0) * fx) * (1 - fy) + (at(x0, y0 + 1) * (1 - fx) + at(x0 + 1, y0 + 1) * fx) * fy; }; }
const fbm = (ns, u, v) => { let s = 0, a = 1, t = 0; for (const n of ns) { s += n(u, v) * a; t += a; a *= 0.5; } return s / t; };
const S = 256;
function write(name, colorFn, heightFn, normalStrength) {
  const img = Buffer.alloc(S * S * 4), nrm = Buffer.alloc(S * S * 4), H = new Float32Array(S * S);
  for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) {
    const u = (x + 0.5) / S, v = (y + 0.5) / S; const [r, g, b, a] = colorFn(u, v); const i = (y * S + x) * 4;
    img[i] = r; img[i + 1] = g; img[i + 2] = b; img[i + 3] = a; H[y * S + x] = heightFn(u, v);
  }
  for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) {
    const h = (xx, yy) => H[Math.min(S - 1, Math.max(0, yy)) * S + Math.min(S - 1, Math.max(0, xx))];
    let nx = (h(x - 1, y) - h(x + 1, y)) * normalStrength, ny = (h(x, y - 1) - h(x, y + 1)) * normalStrength, nz = 1;
    const l = Math.hypot(nx, ny, nz); nx /= l; ny /= l; nz /= l; const i = (y * S + x) * 4;
    nrm[i] = Math.round((nx * 0.5 + 0.5) * 255); nrm[i + 1] = Math.round((ny * 0.5 + 0.5) * 255); nrm[i + 2] = Math.round((nz * 0.5 + 0.5) * 255); nrm[i + 3] = 255;
  }
  png(path.join(out, name + '.png'), S, S, img); png(path.join(out, name + '_N.png'), S, S, nrm);
}
const sm = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
// Pothole: ragged blob, dark wet bottom with gravel, broken rim.
{ const ns = [noise(5), noise(11), noise(23)], gr = noise(90);
  const shape = (u, v) => { const dx = u - 0.5, dy = (v - 0.5) * 1.25; const r = Math.hypot(dx, dy); return 0.36 + (fbm(ns, u, v) - 0.5) * 0.28 - r; };
  write('T_Pothole', (u, v) => { const s = shape(u, v); const inside = sm(0.0, 0.04, s), rim = sm(-0.07, -0.01, s) * (1 - inside);
      const g = gr(u, v); const c = inside > 0.5 ? 10 + g * 22 : 55 + g * 45; const a = Math.max(inside, rim * 0.9);
      return [c, c * 0.98, c * 0.95, Math.round(a * 255)]; },
    (u, v) => { const s = shape(u, v); return -sm(0.0, 0.08, s) * 1.0 + gr(u, v) * 0.04 * sm(0.0, 0.05, s); }, 16);
}
// Manhole: iron disc with rings and a cross-hatch grip pattern, rim ring.
{ const ns = [noise(20), noise(60)];
  write('T_Manhole', (u, v) => { const dx = u - 0.5, dy = v - 0.5, r = Math.hypot(dx, dy) * 2; const a = 1 - sm(0.96, 0.99, r);
      const rust = fbm(ns, u, v); let c = 38 + rust * 22; if (r > 0.86) c += 12;
      return [c + rust * 14, c + rust * 6, c, Math.round(a * 255)]; },
    (u, v) => { const dx = u - 0.5, dy = v - 0.5, r = Math.hypot(dx, dy) * 2;
      let h = 0; if (r > 0.86 && r < 0.97) h = 0.6; else if (r < 0.84) { const fr = q => ((q % 1) + 1) % 1; const gx = Math.abs(fr((dx + dy) * 14) - 0.5), gy = Math.abs(fr((dx - dy) * 14) - 0.5); h = (gx < 0.12 || gy < 0.12) ? 0.35 : 0; if (Math.abs(r - 0.5) < 0.03) h = 0.5; }
      return h - sm(0.97, 1.0, r) * 0.5; }, 6);
}
// Patch: a darker, smoother rectangle of newer asphalt with a sealed seam.
{ const ns = [noise(8), noise(30)];
  write('T_Patch', (u, v) => { const e = Math.min(u, v, 1 - u, 1 - v) + (fbm(ns, u, v) - 0.5) * 0.04; const a = sm(0.0, 0.02, e);
      const seam = 1 - sm(0.02, 0.05, e); const c = 20 + fbm(ns, u * 4, v * 4) * 10 - seam * 12; return [c, c, c * 1.02, Math.round(a * 230)]; },
    (u, v) => { const e = Math.min(u, v, 1 - u, 1 - v); return sm(0.0, 0.04, e) * 0.3; }, 5);
}
// Storm drain: iron grate in a concrete frame, dark gaps between the bars (u along the curb, v across).
{ const ns = [noise(16), noise(50)];
  const parts = (u, v) => { const e = Math.min(u, v, 1 - u, 1 - v); const frame = e < 0.09, inner = e >= 0.13;
      const fr = ((u - 0.13) / 0.74 * 9) % 1; const bar = inner && (fr < 0.38 || v < 0.18 || v > 0.82 || Math.abs(v - 0.5) < 0.04); return { e, frame, inner, bar }; };
  write('T_Drain', (u, v) => { const p = parts(u, v); const rust = fbm(ns, u, v); let c;
      if (p.frame) c = 70 + rust * 25; else if (!p.inner) c = 34 + rust * 16; else c = p.bar ? 30 + rust * 22 : 3;
      const a = 1 - sm(0.0, 0.015, -p.e + 0.015); return [c + (p.inner && p.bar ? rust * 12 : 0), c, c * 0.95, Math.round(Math.min(1, Math.max(0, p.e * 60)) * 255)]; },
    (u, v) => { const p = parts(u, v); return p.frame ? 0.3 : (!p.inner ? 0.15 : (p.bar ? 0.1 : -0.6)); }, 6);
}
// Puddle: irregular blob of standing water (u along the curb) with a soft damp fringe, tiny ripples in the normal.
{ const ns = [noise(4), noise(9), noise(19)], rip = noise(70);
  const blob = (u, v, cx, cy, rx, ry) => { const dx = (u - cx) / rx, dy = (v - cy) / ry; return 1 - Math.hypot(dx, dy); };
  const shape = (u, v) => { const w = (fbm(ns, u, v) - 0.5) * 0.55;
    return Math.max(blob(u, v, 0.45, 0.5, 0.40, 0.36), blob(u, v, 0.68, 0.46, 0.24, 0.26) - 0.05) + w; };
  // A = wetness: 1 in the water, fading over a damp fringe. M_PuddleDecal uses it only to make the road smooth.
  write('T_Puddle', (u, v) => { const s = shape(u, v); const water = sm(0.0, 0.05, s), fringe = sm(-0.07, 0.0, s);
      const c = 20; return [c, c, c, Math.round(Math.max(water, fringe * 0.25) * 255)]; },
    (u, v) => rip(u, v) * 0.12 * sm(0.0, 0.12, shape(u, v)), 4);
}
console.log('decal textures ok');
