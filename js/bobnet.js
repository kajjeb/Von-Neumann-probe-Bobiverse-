// BobNet site: loads the star list and the latest fleet file, switches tabs and
// runs the StarMap tab (probe panel, avatar; the map is js/starmap.js). The other pages are drawn
// by js/pages.js; the 3D parts live in js/bobnet3d.js. Data: doc/data-format.md.

// Which avatar clip fits each moment: happy probes cheer, unhappy ones slump.
const clipFor = (p) => (p.mood >= 50 ? "victory" : p.mood <= -30 ? "dead" : "idle");
const TABS = ["bobnet", "starmap", "events", "history", "biographies", "factions", "council", "project"];
const IN_MENU = ["history", "biographies", "factions"]; // the Bobiverse menu

// The traits as bars in the probe's own colour (the text pages keep the block-character table).
const traitBars = (p) => `<dl class="bars">${[...TRAITS, ["mood", "Mood"]].map(([k, n]) => {
  const v = k === "mood" ? p.mood : p.traits?.[k];
  return `<dt>${n}</dt><dd><i style="width:${Math.max(0, Math.min(100, v ?? 0))}%"></i></dd><dd>${v ?? "?"}</dd>`;
}).join("")}</dl>`;

function info(fleet, p) {
  const parent = byId(fleet, p.parent);
  $("probe").style.setProperty("--c", colorOf(fleet, p));
  return `<h3 style="color:var(--c)">${esc(p.name)} <small>#${esc(p.id)}</small></h3>
    <p>${STATE[p.state] || esc(p.state)} · ${esc(where(p))}<br>
       generation ${p.generation}${parent ? ", copy of " + esc(parent.name) : ""}<br>
       ${esc(factionOf(p).name)} · drift ${drift(fleet, p)}</p>
    ${traitBars(p)}`;
}

// Tabs: the part after # in the address names the open tab, so links and the
// back button work. Unknown or empty means the home tab.
function showTab() {
  const name = location.hash.slice(1);
  const tab = TABS.includes(name) ? name : "bobnet";
  for (const t of TABS) $("tab-" + t).hidden = t !== tab;
  for (const a of document.querySelectorAll("#tabs a")) a.classList.toggle("on", a.getAttribute("href") === "#" + tab);
  $("menuBtn").classList.toggle("on", IN_MENU.includes(tab));
  closeMenu();
}
function closeMenu() { $("menu").classList.remove("open"); $("menuBtn").setAttribute("aria-expanded", "false"); }

function setupTabs() {
  $("menuBtn").addEventListener("click", (e) => {
    e.stopPropagation();
    const open = $("menu").classList.toggle("open");
    $("menuBtn").setAttribute("aria-expanded", String(open));
  });
  document.addEventListener("click", closeMenu);
  window.addEventListener("hashchange", () => { showTab(); window.scrollTo(0, 0); });
  showTab();
}

// The gateway writes this file on the `data` branch; raw.githubusercontent.com serves it (cached for
// about 5 minutes). Until there is one, the sample fleet in data/fleet/ is shown.
const LIVE = "https://raw.githubusercontent.com/kajjeb/Von-Neumann-probe-Bobiverse-/data/data/fleet/live.json";

async function loadFleet() {
  try {
    // no-store: the browser must not reuse its own copy, which can be minutes old.
    const r = await fetch(LIVE, { cache: "no-store" });
    if (r.ok) return await r.json();
  } catch (e) {
    console.warn("No live fleet file:", e);
  }
  const index = await fetch("data/fleet/index.json").then((r) => r.json());
  return fetch("data/fleet/" + index.latest).then((r) => r.json());
}

async function main() {
  setupTabs();
  const [stars, fleet] = await Promise.all([
    fetch("data/stars.json").then((r) => r.json()),
    loadFleet(),
  ]);
  if (fleet.sample) $("sampleNote").hidden = false;
  $("tick").textContent = `tick ${fleet.tick} · ${fleet.time ? fleet.time.replace("T", " ").slice(0, 16) + " UTC" : "no clock"}`;

  const alive = fleet.probes.length;
  $("gwText").textContent = `BobNet relay online. ${alive} probe${alive === 1 ? "" : "s"} reporting, tick ${fleet.tick}. All quiet.`;
  renderPages(fleet);
  $("cards").innerHTML = fleet.probes.map((p) => card(fleet, p)).join("");

  let map = { select() {} }, avatar = { show() {} };
  const B = window.BobNet3D;
  try {
    B.buildSign($("sign"));
    B.buildGateway($("gateway"));
    avatar = B.buildAvatar($("avatar"));
  } catch (e) {
    console.warn("No 3D:", e);
  }
  // The map is a flat canvas, so it works even where the 3D models cannot be drawn.
  map = buildStarMap($("tab-starmap"), stars.stars, fleet, (id) => select(id));

  function select(id) {
    const p = byId(fleet, id); if (!p) return;
    $("probeInfo").innerHTML = info(fleet, p);
    for (const c of document.querySelectorAll("#cards .card")) c.classList.toggle("on", c.dataset.id === id);
    map.select(id); avatar.show(p.avatar || "captain", clipFor(p));
  }
  $("cards").addEventListener("click", (e) => { const c = e.target.closest(".card"); if (c) select(c.dataset.id); });
  // A probe card on another tab opens the map with that probe picked.
  for (const box of ["homeCards", "councilCards"]) {
    $(box).addEventListener("click", (e) => { const c = e.target.closest(".card"); if (c) { location.hash = "starmap"; select(c.dataset.id); } });
  }
  if (fleet.probes.length) select(fleet.probes[0].id);
}

main().catch((e) => { console.error(e); document.body.insertAdjacentHTML("beforeend", `<p class="err">Could not load the fleet data: ${esc(e.message)}</p>`); });
