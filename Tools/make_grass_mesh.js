// Writes Tools/meshes/SM_GrassClump.obj: a clump of thin bent blades, ~20 cm tall, normals pointing up
// so the lawn shades like the ground under it. UV v: 1 at the root, 0 at the tip (material uses it for the gradient + wind).
const fs = require("fs");
let seed = 5; const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
const V = [], T = [], F = [];
const BLADES = 32;
for (let b = 0; b < BLADES; b++) {
  const ang = rnd() * Math.PI * 2, r = Math.sqrt(rnd()) * 22;
  const bx = Math.cos(ang) * r, by = Math.sin(ang) * r;
  const face = rnd() * Math.PI * 2; // blade facing
  const lean = (rnd() * 0.3 + 0.08), leanDir = rnd() * Math.PI * 2;
  const h = 12 + rnd() * 11, w = 2.4 + rnd() * 1.4;
  const fx = Math.cos(face), fy = Math.sin(face), lx = Math.cos(leanDir), ly = Math.sin(leanDir);
  const segs = [0, 0.45, 0.8];
  const idx = [];
  for (const t of segs) {
    const off = lean * h * t * t; // curve over
    const cx = bx + lx * off, cy = by + ly * off, cz = h * t * (1 - 0.15 * t * lean);
    const hw = w * (1 - t * 0.8) * 0.5;
    V.push([cx - fx * hw, cy - fy * hw, cz], [cx + fx * hw, cy + fy * hw, cz]);
    T.push([0, 1 - t], [1, 1 - t]);
    idx.push(V.length - 1, V.length);
  }
  const off = lean * h, tip = [bx + lx * off, by + ly * off, h * (1 - 0.15 * lean)];
  V.push(tip); T.push([0.5, 0]); const ti = V.length;
  // idx holds 1-based pairs: [l0,r0,l1,r1,l2,r2]
  const [l0, r0, l1, r1, l2, r2] = idx;
  F.push([l0, r0, r1], [l0, r1, l1], [l1, r1, r2], [l1, r2, l2], [l2, r2, ti]);
}
let s = "# grass clump\n";
for (const v of V) s += `v ${v[0].toFixed(3)} ${v[1].toFixed(3)} ${v[2].toFixed(3)}\n`;
for (const t of T) s += `vt ${t[0].toFixed(3)} ${t[1].toFixed(3)}\n`;
s += "vn 0 0 1\n";
for (const f of F) s += `f ${f.map(i => `${i}/${i}/1`).join(" ")}\n`;
fs.writeFileSync(__dirname + "/meshes/SM_GrassClump.obj", s);
console.log("verts", V.length, "tris", F.length);
