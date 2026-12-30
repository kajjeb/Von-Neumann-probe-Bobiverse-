// BobNet site: shared helpers and the text pages (BobNet home, Events, History,
// Biographies, Factions, The Council). js/bobnet.js loads the data, switches
// tabs and runs the 3D star map. Data format: doc/data-format.md.
// Plain script (no build step): the names below are shared with js/bobnet.js.

const $ = (id) => document.getElementById(id);
// One colour per probe, in fleet order (same list for tokens, rings and cards).
const COLORS = ["#ffcc33", "#ff44cc", "#88ccff", "#aaff44", "#ff8844", "#33ffdd", "#c58cff", "#ff5a5a"];
// The seven named personality inputs of the 9-6-3 network. The last two inputs
// are not chosen yet (see doc/plan.md), so they are not shown.
const TRAITS = [["ambition", "Ambition"], ["ego", "Ego"], ["fear", "Fear"], ["curiosity", "Curiosity"],
  ["brotherhood", "Probe brotherhood"], ["anomaly", "Space anomaly"], ["alien", "Alien encounter"]];
// The five that make up a personality; the other two describe what is around the probe.
const PERSONALITY = ["ambition", "ego", "fear", "curiosity", "brotherhood"];
const STATE = { explore: "exploring", travel: "travelling", replicate: "replicating" };

// Faction profiles on the personality inputs (0-100), from doc/plan.md "Factions".
// Our own names and wording. Elders are picked by generation, not by profile.
const FACTIONS = [
  { key: "wardens", name: "Wardens", p: { ambition: 70, ego: 40, fear: 40, curiosity: 70, brotherhood: 85 },
    about: "Range far, protect and help others, replicate freely." },
  { key: "surveyors", name: "Surveyors", p: { ambition: 30, ego: 40, fear: 40, curiosity: 85, brotherhood: 60 },
    about: "Map planets and systems, and play long games together between jobs." },
  { key: "ascenders", name: "Ascenders", p: { ambition: 60, ego: 80, fear: 15, curiosity: 80, brotherhood: 20 },
    about: "The most drifted lines. They pool their compute into one bigger shared mind and think short-term." },
  { key: "traders", name: "Traders", p: { ambition: 85, ego: 60, fear: 40, curiosity: 40, brotherhood: 50 },
    about: "Build wealth and resources, and always know what a star system is worth." },
  { key: "stylists", name: "Stylists", p: { ambition: 25, ego: 85, fear: 40, curiosity: 40, brotherhood: 50 },
    about: "All about looking good. No real agenda, great avatars." },
];
const ELDER_MAX_GEN = 1; // founders (generation 0) and their first copies

// Event types BobNet will send later (doc/plan.md "Events"), with the inputs each shifts.
const EVENT_TYPES = [
  ["Hostile attack", "one region", "fear up, brotherhood up"],
  ["Home-world disaster and evacuation", "whole fleet", "brotherhood up, ambition up, curiosity down"],
  ["Species near extinction, rescue call", "one system", "brotherhood up, fear up a little"],
  ["First contact", "one system", "curiosity up, alien encounter on"],
  ["Primitive species found", "one system", "curiosity up, ego up for those who help"],
  ["Colony turns against the probes", "near the colony", "fear up, ego down"],
  ["Faction split", "one line or faction", "brotherhood down between the sides, ego up"],
  ["Fleet-wide war", "whole fleet", "fear up, brotherhood up, ambition up"],
  ["Galaxy-scale threat", "whole fleet", "fear up sharply, brotherhood up across factions"],
  ["Space anomaly", "one system", "curiosity up, space anomaly on"],
];

function esc(s) { return String(s).replace(/[&<>"]/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c])); }
function bar(v) { const n = Math.round((v ?? 0) / 10); return "█".repeat(n) + "░".repeat(10 - n); }
function where(p) {
  if (p.state === "travel") return `${p.from} → ${p.to} (${Math.round((p.progress ?? 0) * 100)}%)`;
  return p.at || "?";
}
const colorOf = (fleet, p) => COLORS[fleet.probes.indexOf(p) % COLORS.length] || "#9f9";
const byId = (fleet, id) => fleet.probes.find((p) => p.id === id);

// Founder of a probe's line: follow the parent links back to generation 0.
function founderOf(fleet, p) {
  let q = p;
  for (let i = 0; i < 100 && q.parent; i++) { const up = byId(fleet, q.parent); if (!up) break; q = up; }
  return q;
}
// Mean difference over the personality inputs, 0 (same) to 100 (opposite).
function distance(a, b) {
  return PERSONALITY.reduce((s, k) => s + Math.abs((a[k] ?? 50) - (b[k] ?? 50)), 0) / PERSONALITY.length;
}
const drift = (fleet, p) => Math.round(distance(p.traits || {}, founderOf(fleet, p).traits || {}));
const factionOf = (p) => FACTIONS.reduce((best, f) => (distance(p.traits || {}, f.p) < distance(p.traits || {}, best.p) ? f : best));
const isElder = (p) => (p.generation ?? 99) <= ELDER_MAX_GEN;

// Bob1's starting kit (doc/plan.md, phase 1): what the first probe left with.
const KIT = ["Sublight reactionless drive (about 2 g)", "Long-range scanner", "Mining drones", "Repair bots",
  "Printers", "Assistant program", "The ability to copy itself"];
const kitList = () => `<ul>${KIT.map((k) => `<li>${esc(k)}</li>`).join("")}</ul>`;
// Stars visited and the path between them, for probes the gateway reports (not in the sample file).
const travels = (p) => (p.trail ? `<p>Stars visited: ${p.visited ?? p.trail.length}<br>Flight trail: ${esc(p.trail.join(" → "))}</p>` : "");

function card(fleet, p) {
  const parent = byId(fleet, p.parent);
  return `<button class="card" data-id="${esc(p.id)}" style="--c:${colorOf(fleet, p)}">
    <b>${esc(p.name)}</b> <small>${esc(p.id)}</small> <span class="state ${esc(p.state)}">${STATE[p.state] || esc(p.state)}</span><br>
    <small>${esc(where(p))}</small><br>
    <small>gen ${p.generation} · ${parent ? "copy of " + esc(parent.name) : "first of its line"}</small>
  </button>`;
}

function entry(fleet, e) {
  const p = byId(fleet, e.probe);
  const who = p ? `<span style="color:${colorOf(fleet, p)}">${esc(p.name)}</span>` : esc(e.probe || "BobNet");
  // Journal lines usually start with the probe's name; colour that name instead of repeating it.
  const text = p && e.en.startsWith(p.name) ? esc(e.en.slice(p.name.length)) : " " + esc(e.en);
  return `<li><time>${esc((e.time || "").slice(5, 16).replace("T", " "))}</time>
    <span class="kind">${esc(e.kind || "")}</span> ${who}${text}</li>`;
}

function traitTable(p) {
  return `<table class="traits">${TRAITS.map(([k, n]) =>
    `<tr><td>${n}</td><td class="bar">${bar(p.traits?.[k])}</td><td>${p.traits?.[k] ?? "?"}</td></tr>`).join("")}</table>`;
}

// The daily "Bobiverse updates!!!": the gateway writes the words, the page only lays them out.
function edition(x) {
  return `<article><h3>${esc(x.headline)} <small>${esc(x.date)}</small></h3><p>${esc(x.log)}</p>` +
    (x.others ? `<p>${esc(x.others)}</p>` : "") +
    (x.world ? `<p>${esc(x.world)}</p>` : "") + `</article>`;
}
function renderDaily(fleet) {
  const [latest, ...older] = fleet.editions || [];
  $("daily").hidden = !latest;
  if (!latest) return;
  $("edition").innerHTML = edition(latest);
  $("older").hidden = !older.length;
  $("olderList").innerHTML = older.map(edition).join("");
}

// ---- Pages -----------------------------------------------------------------
function renderHome(fleet) {
  renderDaily(fleet);
  $("news").innerHTML = (fleet.journal || []).slice(0, 5).map((e) => entry(fleet, e)).join("");
  $("homeCards").innerHTML = fleet.probes.map((p) => card(fleet, p)).join("");
  // Arrivals, newest first, and the founder's kit.
  const arrivals = (fleet.journal || []).filter((e) => e.kind === "arrival").slice(0, 10);
  $("arrivals").innerHTML = arrivals.map((e) => entry(fleet, e)).join("") || "<li>No arrivals yet.</li>";
  $("kit").innerHTML = kitList();
}

function renderEvents(fleet) {
  const all = fleet.journal || [];
  const kinds = [...new Set(all.map((e) => e.kind).filter(Boolean))];
  let pick = null;
  const draw = () => {
    $("kinds").innerHTML = ["all", ...kinds].map((k) =>
      `<button type="button" data-k="${esc(k)}" class="${(pick ?? "all") === k ? "on" : ""}">${esc(k)}</button>`).join(" ");
    $("log").innerHTML = all.filter((e) => !pick || e.kind === pick).map((e) => entry(fleet, e)).join("") || "<li>Nothing yet.</li>";
  };
  $("kinds").addEventListener("click", (ev) => {
    const b = ev.target.closest("button"); if (!b) return;
    pick = b.dataset.k === "all" ? null : b.dataset.k; draw();
  });
  draw();
  $("eventTypes").innerHTML = "<tr><th>Event</th><th>Reach</th><th>Inputs it shifts</th></tr>" +
    EVENT_TYPES.map((r) => `<tr>${r.map((c) => `<td>${esc(c)}</td>`).join("")}</tr>`).join("");
}

// Our fleet's own history: births in order of generation, then the journal, oldest first.
function renderHistory(fleet) {
  const births = [...fleet.probes].sort((a, b) => a.generation - b.generation).map((p) => {
    const parent = byId(fleet, p.parent);
    const text = parent ? `${p.name} is born, a copy of ${parent.name} (generation ${p.generation}).`
                        : `${p.name} wakes up, founder of a new line.`;
    return entry(fleet, { probe: p.id, kind: "born", en: text, time: "" });
  });
  const log = [...(fleet.journal || [])].reverse().map((e) => entry(fleet, e));
  $("timeline").innerHTML = births.concat(log).join("");
}

function renderBios(fleet) {
  $("bios").innerHTML = fleet.probes.map((p) => {
    const parent = byId(fleet, p.parent), founder = founderOf(fleet, p);
    const kids = fleet.probes.filter((q) => q.parent === p.id).map((q) => esc(q.name)).join(", ") || "none yet";
    return `<article class="bio" style="--c:${colorOf(fleet, p)}">
      <h3>${esc(p.name)} <small>${esc(p.id)}</small></h3>
      <p>Line of ${esc(founder.name)} · generation ${p.generation}${parent ? " · copy of " + esc(parent.name) : " · founder"}
        · copies: ${kids}<br>
        Faction: ${esc(factionOf(p).name)}${isElder(p) ? " · sits on the Council" : ""} · drift ${drift(fleet, p)}
        · now ${STATE[p.state] || esc(p.state)}, ${esc(where(p))}</p>
      ${travels(p)}
      ${p.generation === 0 ? "<p>Tech (starting kit):</p>" + kitList() : ""}
      ${traitTable(p)}
    </article>`;
  }).join("");
}

function renderFactions(fleet) {
  const members = (f) => fleet.probes.filter((p) => factionOf(p) === f);
  const names = (list) => list.map((p) => `<span style="color:${colorOf(fleet, p)}">${esc(p.name)}</span>`).join(", ") || "<i>no one yet</i>";
  const profile = (f) => PERSONALITY.map((k) => `${k} ${f.p[k]}`).join(" · ");
  $("factionList").innerHTML = FACTIONS.map((f) => `<article class="faction">
      <h3>${f.name}</h3><p>${f.about}</p><p class="dim">Profile: ${profile(f)}</p><p>Members: ${names(members(f))}</p>
    </article>`).join("") +
    `<article class="faction"><h3>Elders</h3><p>The founders and their first copies. Set by generation, not
      personality; each Elder also leans toward one faction above.</p>
      <p>Members: ${names(fleet.probes.filter(isElder))}</p></article>`;
}

function renderCouncil(fleet) {
  $("councilCards").innerHTML = fleet.probes.filter(isElder).map((p) => card(fleet, p)).join("") || "<p>No elders yet.</p>";
}

function renderPages(fleet) {
  renderHome(fleet); renderEvents(fleet); renderHistory(fleet);
  renderBios(fleet); renderFactions(fleet); renderCouncil(fleet);
}
