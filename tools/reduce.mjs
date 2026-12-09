// Cuts a Meshy model down to a target number of triangles, for the web.
// Usage: node tools/reduce.mjs in.glb out.glb targetTris   (then run gltf-transform optimize with --simplify false)
//
// Words used below:
// - UV seam: an edge where the texture coordinates (UV = the 2D position in the texture image) jump,
//   so one corner of the mesh is stored as several vertices. Meshy models have seams everywhere.
// - meshoptimizer (MIT): the library that does the simplifying; the normal simplify will not
//   move a seam, so it stops early on Meshy models. "Permissive" lets it collapse across seams,
//   "Prune" drops small disconnected bits that would shrink to nothing.
// - weld: merge vertices that are exactly the same, so the simplifier sees connected surfaces.
// - primitive: one drawable part of a mesh (its vertices, triangles and material).
import { NodeIO } from '@gltf-transform/core';
import { ALL_EXTENSIONS } from '@gltf-transform/extensions';
import { weld, compactPrimitive } from '@gltf-transform/functions';
import { MeshoptSimplifier } from 'meshoptimizer';
await MeshoptSimplifier.ready;
const [inp, out, target] = process.argv.slice(2);
const io = new NodeIO().registerExtensions(ALL_EXTENSIONS);
const doc = await io.read(inp);
await doc.transform(weld());
let total = 0; const prims = [];
for (const m of doc.getRoot().listMeshes()) for (const p of m.listPrimitives()) { prims.push(p); total += p.getIndices().getCount() / 3; }
const ratio = Math.min(1, Number(target) / total); // same share kept in every part
for (const p of prims) {
  const pos = p.getAttribute('POSITION'), idx = p.getIndices();
  const P = new Float32Array(pos.getCount() * 3); for (let i = 0, e = []; i < pos.getCount(); i++) { pos.getElement(i, e); P.set(e, i * 3); }
  const uv = p.getAttribute('TEXCOORD_0'), n = p.getAttribute('NORMAL');
  // Texture position (2 numbers) and normal (3 numbers, half weight) per vertex, so the simplifier
  // keeps the texture and the shading in place while it removes triangles.
  const attrs = new Float32Array(pos.getCount() * 5);
  for (let i = 0, e = []; i < pos.getCount(); i++) { if (uv) { uv.getElement(i, e); attrs[i*5]=e[0]; attrs[i*5+1]=e[1]; } if (n) { n.getElement(i, e); attrs[i*5+2]=e[0]*.5; attrs[i*5+3]=e[1]*.5; attrs[i*5+4]=e[2]*.5; } }
  const I = new Uint32Array(idx.getArray());
  const tgt = Math.max(3, Math.floor(I.length * ratio / 3) * 3);
  const [res] = MeshoptSimplifier.simplifyWithAttributes(I, P, 3, attrs, 5, [1, 1, .5, .5, .5], null, tgt, 0.05, ['Permissive', 'Prune']);
  idx.setArray(res);
  compactPrimitive(p);
}
let after = 0; for (const p of prims) after += p.getIndices().getCount() / 3;
console.log(inp.split('/').pop(), Math.round(total), '->', Math.round(after), 'triangles');
await io.write(out, doc);
