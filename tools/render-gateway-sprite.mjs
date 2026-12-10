// Renders the gateway's sprite model (assets/models/gateway_face_sprite.glb) into a short turn
// animation for the 2.8" screen, and packs it two ways:
//   assets/sprites/gateway_sheet.png      all frames in a grid, to look at (and for the site if wanted)
//   assets/sprites/gateway_96x112_16.rgb565   raw frames for the gateway display code
// Usage: node tools/render-gateway-sprite.mjs     (needs `npm ci`, and Playwright installed on its own:
// it is only a build helper, so it is not in package.json. Playwright is Apache-2.0.)
//
// Words used below:
// - sprite: a small picture drawn on the screen; here a few frames played one after the other.
// - RGB565: 16 bits per pixel (5 red, 6 green, 5 blue), what the ILI9341 screen takes. Stored as
//   two bytes per pixel, high byte first (the order the screen wants over SPI).
// - colour key: pure black (0,0,0) means "transparent": the display code skips those pixels, so the
//   sprite can sit on any background. A real black pixel is nudged to (0,0,8) so it is not skipped.
import { createRequire } from "node:module";
const { chromium } = createRequire(import.meta.url)("playwright");   // found on the normal Node path or NODE_PATH
import { createServer } from "node:http";
import { readFile, writeFile } from "node:fs/promises";
import { extname, join, normalize } from "node:path";

const W = 96, H = 112, FRAMES = 16, COLS = 4, TURN = 0.55;   // frame size, count, sheet columns, turn in radians
const root = process.cwd();
const types = { ".html": "text/html", ".js": "text/javascript", ".glb": "model/gltf-binary", ".json": "application/json" };
const srv = createServer(async (q, r) => {
  try { const f = join(root, normalize(q.url.split("?")[0]).replace(/^(\.\.[/\\])+/, ""));
    r.writeHead(200, { "content-type": types[extname(f)] || "application/octet-stream" }); r.end(await readFile(f)); }
  catch { r.writeHead(404); r.end(); }
}).listen(0);
const port = srv.address().port;

const page = `<!doctype html><script type="importmap">{"imports":{"three":"/node_modules/three/build/three.module.js","three/addons/":"/node_modules/three/examples/jsm/"}}</script>
<script type="module">
import * as T from "three"; import { GLTFLoader } from "three/addons/loaders/GLTFLoader.js"; import { MeshoptDecoder } from "three/addons/libs/meshopt_decoder.module.js";
const W=${W},H=${H},N=${FRAMES},COLS=${COLS},TURN=${TURN};
const r=new T.WebGLRenderer({antialias:true,preserveDrawingBuffer:true}); r.setSize(W,H); r.setPixelRatio(1); r.outputColorSpace=T.SRGBColorSpace;
const s=new T.Scene(); s.background=new T.Color(0x000000); s.add(new T.AmbientLight(0xffffff,1.3)); const d=new T.DirectionalLight(0xffffff,2.4); d.position.set(2,4,3); s.add(d);
const c=new T.PerspectiveCamera(24,W/H,.01,50);
const l=new GLTFLoader().setMeshoptDecoder(MeshoptDecoder);
const g=(await l.loadAsync("/assets/models/gateway_face_sprite.glb")).scene;
const b=new T.Box3().setFromObject(g), sz=b.getSize(new T.Vector3()), ct=b.getCenter(new T.Vector3()); g.position.sub(ct);
const holder=new T.Group(); holder.add(g); s.add(holder); const m=Math.max(sz.x,sz.y,sz.z); g.scale.setScalar(1/m); g.position.multiplyScalar(1/m); c.position.set(0,0,2.6);
const sheet=document.createElement("canvas"); sheet.width=W*COLS; sheet.height=H*Math.ceil(N/COLS); const sx=sheet.getContext("2d");
const raw=[];
for(let i=0;i<N;i++){ holder.rotation.y=-0.35+Math.sin(i/N*Math.PI*2)*TURN*0.5; r.render(s,c);
  sx.drawImage(r.domElement,(i%COLS)*W,Math.floor(i/COLS)*H);
  const t=document.createElement("canvas"); t.width=W; t.height=H; const tx=t.getContext("2d"); tx.drawImage(r.domElement,0,0); raw.push(Array.from(tx.getImageData(0,0,W,H).data)); }
window.RESULT={sheet:sheet.toDataURL("image/png"),raw};
</script>`;
const b = await chromium.launch({ args: ["--use-gl=swiftshader", "--enable-unsafe-swiftshader"] });
const p = await b.newPage();
await p.route("**/__page", (rt) => rt.fulfill({ contentType: "text/html", body: page }));
await p.goto(`http://localhost:${port}/__page`);
await p.waitForFunction("window.RESULT", { timeout: 120000 });
const { sheet, raw } = await p.evaluate("window.RESULT");
await b.close(); srv.close();

const out = Buffer.alloc(FRAMES * W * H * 2);
let o = 0;
for (const f of raw) for (let i = 0; i < W * H; i++) {
  let R = f[i * 4], G = f[i * 4 + 1], B = f[i * 4 + 2];
  const key = R < 6 && G < 6 && B < 6;                       // near black counts as background
  let v = key ? 0 : (((R >> 3) << 11) | ((G >> 2) << 5) | (B >> 3)) || 1;   // 0 stays "transparent"
  out[o++] = v >> 8; out[o++] = v & 255;
}
await writeFile("assets/sprites/gateway_96x112_16.rgb565", out);
await writeFile("assets/sprites/gateway_sheet.png", Buffer.from(sheet.split(",")[1], "base64"));
console.log("frames", FRAMES, "bytes", out.length);
