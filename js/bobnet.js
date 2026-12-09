// BobNet site: loads the star list and the latest fleet file, then fills the
// fleet cards, the journal and the probe panel. The 3D parts (map, sign,
// avatar) live in js/bobnet3d.js. Data format: doc/data-format.md.

const $ = (id) => document.getElementById(id);
// One colour per probe, in fleet order (same list for tokens, rings and cards).
const COLORS = ["#ffcc33", "#ff44cc", "#88ccff", "#aaff44", "#ff8844", "#33ffdd", "#c58cff", "#ff5a5a"];
// The seven named personality inputs of the 9-6-3 network. The last two inputs
// are not chosen yet (see doc/plan.md), so they are not shown.
const TRAITS = [["ambition", "Ambition"], ["ego", "Ego"], ["fear", "Fear"], ["curiosity", "Curiosity"],
  ["brotherhood", "Probe brotherhood"], ["anomaly", "Space anomaly"], ["alien", "Alien encounter"]];
const STATE = { explore: "exploring", travel: "travelling", replicate: "replicating" };
// Which avatar clip fits each moment: happy probes cheer, unhappy ones slump.
const clipFor = (p) => (p.mood >= 50 ? "victory" : p.mood <= -30 ? "dead" : "idle");

function where(p) {
  if (p.state === "travel") return `${p.from} → ${p.to} (${Math.round((p.progress ?? 0) * 100)}%)`;
  return p.at || "?";
}
function bar(v) { const n = Math.round((v ?? 0) / 10); return "█".repeat(n) + "░".repeat(10 - n); }
function esc(s) { return String(s).replace(/[&<>"]/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c])); }

function card(p, i, fleet) {
  const parent = fleet.probes.find((q) => q.id === p.parent);
  return `<button class="card" data-id="${p.id}" style="--c:${COLORS[i % COLORS.length]}">
    <b>${esc(p.name)}</b> <span class="state ${p.state}">${STATE[p.state] || esc(p.state)}</span><br>
    <small>${esc(where(p))}</small><br>
    <small>gen ${p.generation} · ${parent ? "copy of " + esc(parent.name) : "first of its line"} · fuel ${p.fuel ?? "?"}%</small>
  </button>`;
}

function info(p, i, fleet) {
  const parent = fleet.probes.find((q) => q.id === p.parent);
  const traits = TRAITS.map(([k, n]) => `<tr><td>${n}</td><td class="bar">${bar(p.traits?.[k])}</td><td>${p.traits?.[k] ?? "?"}</td></tr>`).join("");
  return `<h3 style="color:${COLORS[i % COLORS.length]}">${esc(p.name)} <small>#${esc(p.id)}</small></h3>
    <p>${STATE[p.state] || esc(p.state)} · ${esc(where(p))}<br>
       generation ${p.generation}${parent ? ", copy of " + esc(parent.name) : ""} · fuel ${p.fuel ?? "?"}% · mood ${p.mood ?? "?"}</p>
    <table class="traits">${traits}</table>`;
}

async function main() {
  const [stars, index] = await Promise.all([
    fetch("data/stars.json").then((r) => r.json()),
    fetch("data/fleet/index.json").then((r) => r.json()),
  ]);
  const fleet = await fetch("data/fleet/" + index.latest).then((r) => r.json());
  if (fleet.sample) $("sampleNote").hidden = false;
  $("tick").textContent = `tick ${fleet.tick} · ${fleet.time ? fleet.time.replace("T", " ").slice(0, 16) + " UTC" : "no clock"}`;

  $("cards").innerHTML = fleet.probes.map((p, i) => card(p, i, fleet)).join("");
  const byId = (id) => fleet.probes.find((p) => p.id === id);
  $("entries").innerHTML = (fleet.journal || []).map((e) => {
    const p = byId(e.probe), i = fleet.probes.indexOf(p);
    return `<li><time>${esc(e.time.slice(5, 16).replace("T", " "))}</time>
      <span style="color:${COLORS[i % COLORS.length] || "#9f9"}">${esc(p ? p.name : e.probe)}</span>${esc(p && e.en.startsWith(p.name) ? e.en.slice(p.name.length) : " " + e.en)}</li>`;
  }).join("");

  let map = { select() {} }, avatar = { show() {} };
  const B = window.BobNet3D;
  try {
    B.buildSign($("sign"));
    avatar = B.buildAvatar($("avatar"));
    map = B.buildMap($("map"), stars.stars, fleet, COLORS, (id) => select(id));
  } catch (e) {
    console.warn("No 3D:", e); $("mapNote").hidden = false;
  }

  function select(id) {
    const p = byId(id); if (!p) return;
    const i = fleet.probes.indexOf(p);
    $("probeInfo").innerHTML = info(p, i, fleet);
    for (const c of document.querySelectorAll(".card")) c.classList.toggle("on", c.dataset.id === id);
    map.select(id); avatar.show(p.avatar || "captain", clipFor(p));
  }
  $("cards").addEventListener("click", (e) => { const c = e.target.closest(".card"); if (c) select(c.dataset.id); });
  if (fleet.probes.length) select(fleet.probes[0].id);
}

main().catch((e) => { console.error(e); document.body.insertAdjacentHTML("beforeend", `<p class="err">Could not load the fleet data: ${esc(e.message)}</p>`); });
