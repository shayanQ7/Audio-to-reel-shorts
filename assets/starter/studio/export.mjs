import * as T from "three";
import { createCanvas, Path2D } from "@napi-rs/canvas";
import fs from "node:fs";
import { make } from "../src/film.mjs";
globalThis.Path2D = Path2D;
globalThis.document = { createElement: () => createCanvas(1, 1) };
const {frames}=JSON.parse(fs.readFileSync("reel.json","utf8"));
const {path}=await import("../src/camera.mjs");
if(path.length<2 || path[0][0]!==0 || path.at(-1)[0]<(frames-1)/30 ||
   path.some((k,i)=>k.length!==8||!k.every(Number.isFinite)||k[4]<=0||Math.abs(k[6])>1.57079633||(i&&k[0]<=path[i-1][0])))
  throw Error("Camera keys must cover the narration with strictly increasing times and positive distances.");
const film = await make();
const out = fs.openSync("movie.bin", "w"),
  write = (b) => fs.writeSync(out, b),
  floats = (...a) => write(new Float32Array(a)),
  ints = (...a) => write(new Int32Array(a));
let { sets, scene, cam, focus } = film.engine;
let geom = new Map(),
  objects = [],
  textures = [],
  texList = new Map();
const texId = (m) => {
  if (!m) return -1;
  if (!texList.has(m)) {
    texList.set(m, textures.length);
    textures.push(m);
  }
  return texList.get(m);
};
for (let [k, p] of sets.entries())
  p.traverse((o) => {
    if (
      !o.isMesh ||
      o.material.side === T.BackSide ||
      o.material.opacity < 1 ||
      (o.material.map?.image?.width === 128 && o.material.transparent)
    )
      return;
    if (!geom.has(o.geometry)) geom.set(o.geometry, geom.size);
    let mat = o.material;
    const type = mat.userData.mode ?? 0;
    objects.push({ o, k, type, id: texId(mat.map) });
  });
ints(geom.size, objects.length, textures.length);
for (let g of geom.keys()) {
  const { position: a, normal: n, uv: u } = g.attributes;
  const ix = g.index
    ? new Uint32Array(g.index.array)
    : Uint32Array.from({ length: a.count }, (_, i) => i);
  ints(a.count, ix.length / 3);
  let data = new Float32Array(8 * a.count);
  for (let i = 0; i < a.count; i++)
    data.set(
      [
        a.getX(i),
        a.getY(i),
        a.getZ(i),
        n.getX(i),
        n.getY(i),
        n.getZ(i),
        u?.getX(i) || 0,
        u?.getY(i) || 0,
      ],
      i * 8,
    );
  write(data);
  write(ix);
}
for (let { o, k, type, id } of objects) {
  ints(geom.get(o.geometry), k, type, id);
  floats(
    ...o.material.color.toArray(),
    o.material.map?.repeat.x || 1,
    o.material.map?.repeat.y || 1,
  );
}
function raster(m) {
  let cn = m.image;
  if (!cn.getContext) {
    let q = createCanvas(cn.width, cn.height);
    q.getContext("2d").drawImage(cn, 0, 0);
    cn = q;
  }
  ints(cn.width, cn.height);
  write(cn.getContext("2d").getImageData(0, 0, cn.width, cn.height).data);
}
let last = new Map();
const isShown = (o) =>
  o === scene || (o.visible && o.parent && isShown(o.parent));
console.log(
  "geometry",
  geom.size,
  "objects",
  objects.length,
  "textures",
  textures.length,
);
for (let f = 0; f < frames; f++) {
  if(process.argv.length>2&&!process.argv.slice(2).includes(String(f))){ints(f,0,0,0); floats(...Array(18).fill(0));continue}
  film.draw(f / 30);
  scene.updateMatrixWorld(true);
  cam.updateMatrixWorld(true);
  if (!cam.matrixWorld.elements.every(Number.isFinite) || !(focus.distance>0)) throw Error("Bad camera at frame "+f);
  const set = 0;
  let visible = objects
    .map(({ o, k }, i) => (isShown(o) ? i : -1))
    .filter((i) => i !== -1);
  let updates = [];
  for (let id of new Set(visible.map((i) => objects[i].id))) {
    if (id < 0) continue;
    let tex = textures[id];
    if (last.get(id) === tex.version) continue;
    updates.push(id);
    last.set(id, tex.version);
  }
  ints(f, set, visible.length, updates.length);
  floats(...cam.matrixWorld.elements, cam.fov, focus.distance);
  for (let id of updates) {
    ints(id);
    raster(textures[id]);
  }
  let matrices = new Float32Array(visible.length * 17);
  for (let [i, j] of visible.entries()) {
    matrices[17 * i] = j;
    matrices.set(objects[j].o.matrixWorld.elements, i * 17 + 1);
  }
  if(!visible.length || !matrices.every(Number.isFinite)) throw Error("Empty frame or invalid transform at "+f);
  write(matrices);
}
fs.closeSync(out);
