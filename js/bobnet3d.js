// BobNet site, the 3D parts: the header sign, the
// probe avatar and the gateway's face. Built with three.js (MIT). Models are kajjeb's Meshy exports in
// assets/models/, shrunk for the web (see assets/README.md).
// Build: "npm run build" bundles this file and the parts of three.js it uses
// into js/bobnet3d.bundle.js, which the page loads (see README "BobNet site").
import * as THREE from "three";
import { GLTFLoader } from "three/addons/loaders/GLTFLoader.js";
import { MeshoptDecoder } from "three/addons/libs/meshopt_decoder.module.js";

const MODELS = "assets/models/";
const loader = new GLTFLoader().setMeshoptDecoder(MeshoptDecoder);
const cache = new Map();
// Each model file is fetched once; every use gets its own copy.
function model(name) {
  if (!cache.has(name)) cache.set(name, loader.loadAsync(MODELS + name + ".glb"));
  return cache.get(name).then((g) => g.scene.clone(true));
}
// Scale a model so its largest side is `size`, and stand it on y = 0, centred.
function fit(obj, size) {
  const box = new THREE.Box3().setFromObject(obj), s = box.getSize(new THREE.Vector3());
  obj.scale.multiplyScalar(size / Math.max(s.x, s.y, s.z));
  box.setFromObject(obj);
  const c = box.getCenter(new THREE.Vector3());
  obj.position.sub(new THREE.Vector3(c.x, box.min.y, c.z));
  const g = new THREE.Group(); g.add(obj); return g;
}
function lights(scene) {
  scene.add(new THREE.AmbientLight("#ffffff", 1.3));
  const d = new THREE.DirectionalLight("#ffffff", 2.4); d.position.set(2, 4, 3); scene.add(d);
}
// Returns false while the canvas is hidden (its tab is not open), so the loop skips drawing.
function fitRenderer(renderer, camera, canvas) {
  const w = canvas.clientWidth, h = canvas.clientHeight;
  if (!w || !h) return false;
  if (canvas.width !== Math.round(w * renderer.getPixelRatio()) || canvas.height !== Math.round(h * renderer.getPixelRatio())) {
    renderer.setSize(w, h, false); camera.aspect = w / h; camera.updateProjectionMatrix();
  }
  return true;
}
function newRenderer(canvas, alpha = false) {
  const r = new THREE.WebGLRenderer({ canvas, antialias: true, alpha });
  r.setPixelRatio(Math.min(2, window.devicePixelRatio || 1));
  r.outputColorSpace = THREE.SRGBColorSpace;
  return r;
}

// ---- Header sign: the orbital banner with BOBNET written on its plate ------
export function buildSign(canvas) {
  const renderer = newRenderer(canvas, true);
  const scene = new THREE.Scene(); lights(scene);
  const camera = new THREE.PerspectiveCamera(30, 1, 0.01, 50); camera.position.set(0, 0.05, 1.5);
  const holder = new THREE.Group(); scene.add(holder);
  model("sign_v2_orbital_banner").then((m) => {
    const g = fit(m, 1.9); const box = new THREE.Box3().setFromObject(g);
    g.position.y -= (box.min.y + box.max.y) / 2; holder.add(g);
    // The plate sits a bit above the middle; measured on the model (see tools/preview/signs.html).
    const cv = document.createElement("canvas"); cv.width = 1024; cv.height = 256;
    const x = cv.getContext("2d");
    x.font = 'bold 190px "Arial Black", Arial, sans-serif'; x.textAlign = "center"; x.textBaseline = "middle";
    x.lineWidth = 14; x.strokeStyle = "#063a3a"; x.shadowColor = "#fff"; x.shadowBlur = 24;
    x.strokeText("BOBNET", 512, 135); x.fillStyle = "#f4fffe"; x.fillText("BOBNET", 512, 135);
    const t = new THREE.CanvasTexture(cv); t.colorSpace = THREE.SRGBColorSpace;
    const plate = new THREE.Mesh(new THREE.PlaneGeometry(0.86, 0.215), new THREE.MeshBasicMaterial({ map: t, transparent: true, depthTest: false }));
    plate.position.set(0, 0.11, 0.16); plate.renderOrder = 5;
    holder.add(plate);
  });
  const timer = new THREE.Timer();
  renderer.setAnimationLoop(() => {
    timer.update(); const t = timer.getElapsed();
    if (!fitRenderer(renderer, camera, canvas)) return;
    holder.rotation.y = Math.sin(t * 0.5) * 0.25; holder.position.y = Math.sin(t * 1.1) * 0.03;
    renderer.render(scene, camera);
  });
}

// ---- Avatar: the selected probe's holographic body, playing a clip ---------
export function buildAvatar(canvas) {
  const renderer = newRenderer(canvas, true);
  const scene = new THREE.Scene(); lights(scene);
  const camera = new THREE.PerspectiveCamera(30, 1, 0.01, 50); camera.position.set(0, 0.55, 2.4); camera.lookAt(0, 0.45, 0);
  let current = null, mixer = null, want = 0;
  const timer = new THREE.Timer();
  renderer.setAnimationLoop(() => {
    timer.update();
    if (!fitRenderer(renderer, camera, canvas)) return;
    if (mixer) mixer.update(timer.getDelta());
    if (current) current.rotation.y = Math.sin(timer.getElapsed() * 0.4) * 0.3;
    renderer.render(scene, camera);
  });
  return {
    // avatar: captain, scholar, worrier or showoff. clip: part of a clip name (idle, victory, dead).
    async show(avatar, clip) {
      const n = ++want;
      if (!cache.has("avatar_" + avatar)) cache.set("avatar_" + avatar, loader.loadAsync(MODELS + "avatar_" + avatar + ".glb"));
      const gltf = await cache.get("avatar_" + avatar);
      if (n !== want) return;       // another probe was picked while this one loaded
      if (current) scene.remove(current);
      // Only one avatar is on screen at a time, so the loaded scene is shown as it is
      // (a rigged model can't be copied with a plain clone: its bones would stay shared).
      current = gltf.scene; current.scale.setScalar(1);
      const box = new THREE.Box3().setFromObject(current); const h = box.max.y - box.min.y;
      current.scale.setScalar(1 / h); current.position.set(0, 0, 0);
      scene.add(current);
      mixer = new THREE.AnimationMixer(current);
      const a = gltf.animations.find((c) => c.name.toLowerCase().includes(clip)) || gltf.animations[0];
      if (a) mixer.clipAction(a).play();
    },
  };
}

// ---- Gateway: the AI face of BobNet floating in a cylinder of light ---------
// Meshy makes only the head (assets/models/gateway_face_detailed.glb). The light cylinder,
// the HUD discs (heads-up-display rings with tick marks), the streaks and the sparks are
// drawn here, so they cost no model size. The head floats, turns slowly and follows the pointer.
function discTexture() {
  const cv = document.createElement("canvas"); cv.width = cv.height = 512;
  const x = cv.getContext("2d"); x.translate(256, 256);
  const glow = x.createRadialGradient(0, 0, 0, 0, 0, 150);
  glow.addColorStop(0, "rgba(210,250,255,0.95)"); glow.addColorStop(1, "rgba(40,150,255,0)");
  x.fillStyle = glow; x.beginPath(); x.arc(0, 0, 150, 0, 7); x.fill();
  x.strokeStyle = "#7fd8ff";
  [[250, 4, []], [228, 2, [14, 10]], [200, 3, []], [176, 2, [3, 7]], [140, 2, [20, 8]]].forEach(([r, w, d]) => {
    x.lineWidth = w; x.setLineDash(d); x.globalAlpha = r > 190 ? 1 : 0.7; x.beginPath(); x.arc(0, 0, r, 0, 7); x.stroke();
  });
  x.setLineDash([]); x.globalAlpha = 0.9; x.lineWidth = 2;
  for (let i = 0; i < 72; i++) { const a = i / 72 * 6.283, l = i % 6 ? 8 : 16; x.beginPath(); x.moveTo(Math.cos(a) * 214, Math.sin(a) * 214); x.lineTo(Math.cos(a) * (214 + l), Math.sin(a) * (214 + l)); x.stroke(); }
  const t = new THREE.CanvasTexture(cv); t.colorSpace = THREE.SRGBColorSpace; return t;
}
function beamTexture() {
  const cv = document.createElement("canvas"); cv.width = 256; cv.height = 256;
  const x = cv.getContext("2d");
  const g = x.createLinearGradient(0, 0, 0, 256);
  g.addColorStop(0, "rgba(60,170,255,0)"); g.addColorStop(0.15, "rgba(60,170,255,0.14)"); g.addColorStop(0.85, "rgba(60,170,255,0.14)"); g.addColorStop(1, "rgba(60,170,255,0)");
  x.fillStyle = g; x.fillRect(0, 0, 256, 256);
  for (let i = 0; i < 40; i++) { x.fillStyle = `rgba(150,220,255,${0.05 + Math.random() * 0.14})`; x.fillRect(Math.random() * 256, 0, 1 + Math.random() * 1.5, 256); }
  const t = new THREE.CanvasTexture(cv); t.colorSpace = THREE.SRGBColorSpace; t.wrapS = THREE.RepeatWrapping; return t;
}
export function buildGateway(canvas) {
  const renderer = newRenderer(canvas, true);
  const scene = new THREE.Scene(); lights(scene);
  const camera = new THREE.PerspectiveCamera(30, 1, 0.01, 50); camera.position.set(0, 0.9, 7.2); camera.lookAt(0, 0, 0);
  const H = 2.6, R = 0.95;                       // cylinder height and radius
  const add = THREE.AdditiveBlending;
  const beam = new THREE.Mesh(new THREE.CylinderGeometry(R, R, H, 48, 1, true),
    new THREE.MeshBasicMaterial({ map: beamTexture(), transparent: true, blending: add, depthWrite: false, side: THREE.DoubleSide }));
  scene.add(beam);
  const dt = discTexture(), discs = [];
  for (const y of [H / 2, -H / 2]) {
    const d = new THREE.Mesh(new THREE.PlaneGeometry(R * 2.5, R * 2.5), new THREE.MeshBasicMaterial({ map: dt, transparent: true, blending: add, depthWrite: false, side: THREE.DoubleSide }));
    d.rotation.x = -Math.PI / 2; d.position.y = y; scene.add(d); discs.push(d);
  }
  // Soft glow behind the head.
  const gl = document.createElement("canvas"); gl.width = gl.height = 128; const gx = gl.getContext("2d");
  const rg = gx.createRadialGradient(64, 64, 0, 64, 64, 64); rg.addColorStop(0, "rgba(70,170,255,0.55)"); rg.addColorStop(1, "rgba(70,170,255,0)");
  gx.fillStyle = rg; gx.fillRect(0, 0, 128, 128);
  const halo = new THREE.Sprite(new THREE.SpriteMaterial({ map: new THREE.CanvasTexture(gl), transparent: true, blending: add, depthWrite: false }));
  halo.scale.set(2.6, 2.6, 1); scene.add(halo);
  // Sparks that rise slowly through the cylinder.
  const N = 60, pos = new Float32Array(N * 3), seed = Array.from({ length: N }, () => [Math.random(), Math.random() * 6.283, 0.3 + Math.random() * 0.7]);
  const sg = new THREE.BufferGeometry(); sg.setAttribute("position", new THREE.BufferAttribute(pos, 3));
  const sparks = new THREE.Points(sg, new THREE.PointsMaterial({ color: "#a8e4ff", size: 0.035, transparent: true, blending: add, depthWrite: false }));
  scene.add(sparks);
  const holder = new THREE.Group(); scene.add(holder);
  model("gateway_face_detailed").then((m) => {
    const g = fit(m, 2.0); const box = new THREE.Box3().setFromObject(g);
    g.position.y -= (box.min.y + box.max.y) / 2; holder.add(g);
  });
  let px = 0, py = 0;                            // pointer, -1..1
  window.addEventListener("pointermove", (e) => { px = e.clientX / innerWidth * 2 - 1; py = e.clientY / innerHeight * 2 - 1; });
  const timer = new THREE.Timer();
  renderer.setAnimationLoop(() => {
    timer.update(); const t = timer.getElapsed();
    if (!fitRenderer(renderer, camera, canvas)) return;
    holder.position.y = Math.sin(t * 1.1) * 0.08;
    holder.rotation.y += ((-0.4 + Math.sin(t * 0.45) * 0.25 + px * 0.5) - holder.rotation.y) * 0.05;   // three-quarter turn, slowly swaying
    holder.rotation.x += (py * 0.2 - holder.rotation.x) * 0.05;
    halo.position.y = holder.position.y;
    discs[0].rotation.z = t * 0.2; discs[1].rotation.z = -t * 0.2;
    beam.material.map.offset.x = t * 0.01;
    for (let i = 0; i < N; i++) {
      const [ph, a, r] = seed[i], f = (ph + t * 0.06 * r) % 1;
      pos[i * 3] = Math.cos(a) * R * r * 0.95; pos[i * 3 + 1] = -H / 2 + f * H; pos[i * 3 + 2] = Math.sin(a) * R * r * 0.95;
    }
    sg.attributes.position.needsUpdate = true;
    renderer.render(scene, camera);
  });
}
