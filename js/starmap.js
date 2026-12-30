// BobNet site, the StarMap tab: real stars as glowing points in deep space, with rings every
// 10 light years, the probes, their flight trails and a replay of the followed probe's flight.
// Plain 2D canvas with our own small 3D projection (no three.js), so labels stay sharp and
// never sit on top of each other. Uses COLORS from js/pages.js.
"use strict";

// Star position in light years. RA (right ascension, hours) and Dec (declination, degrees) are
// the star's place on the sky; with the distance they give x, y, z with the Sun at 0 and z
// towards the north celestial pole.
function starXYZ(s) {
  const ra = s.ra_h * 15 * Math.PI / 180, de = s.dec_deg * Math.PI / 180;
  return [s.ly * Math.cos(de) * Math.cos(ra), s.ly * Math.cos(de) * Math.sin(ra), s.ly * Math.sin(de)];
}

// Colour by spectral class (the first letter of the star's type).
const STAR_TINT = { A: "#cfe0ff", F: "#f6f3ff", G: "#ffe9a8", K: "#ffc27a", M: "#ff8f70" };
// Things the gateway reports at a star, shown as a small word under its name.
const SITE_TAG = { asteroids: ["ore", "#c9b48a"], alien: ["alien", "#8dff6a"], anomaly: ["anomaly", "#c58cff"],
  wreck: ["wreck", "#ff8844"] };

function buildStarMap(root, stars, fleet, onProbe) {
  const canvas = root.querySelector("#map"), follow = root.querySelector("#follow"),
    starInfo = root.querySelector("#starInfo"), play = root.querySelector("#play"),
    slider = root.querySelector("#stop"), stopText = root.querySelector("#stopText");
  const ctx = canvas.getContext("2d");
  const S = stars.map((s) => ({ ...s, p: starXYZ(s) }));
  const byName = Object.fromEntries(S.map((s) => [s.name, s]));
  const colour = (i) => COLORS[i % COLORS.length];

  // ---- Camera ----------------------------------------------------------------
  const FAR = 95;                                  // camera distance in light years
  let yaw = -0.55, tilt = 0.5, zoom = 1;
  let centre = [0, 0, 0], goal = [0, 0, 0];        // the point looked at, and where it is gliding to
  let w = 0, h = 0, dirty = true;
  function project([x, y, z]) {
    x -= centre[0]; y -= centre[1]; z -= centre[2];
    const a = x * Math.cos(yaw) - y * Math.sin(yaw), b = x * Math.sin(yaw) + y * Math.cos(yaw);
    const up = b * Math.sin(tilt) + z * Math.cos(tilt), depth = b * Math.cos(tilt) - z * Math.sin(tilt);
    const k = Math.min(w * 1.9, h * 1.45) * zoom / Math.max(10, FAR + depth);
    return [w / 2 + a * k, h * 0.45 - up * k];
  }

  // Background stars: fixed points on the screen, the same at every visit.
  let seed = 7;
  const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647;
  const dust = Array.from({ length: 600 }, () => [rnd(), rnd(), rnd() * 0.9, 0.15 + rnd() * 0.5]);

  // ---- Replay ----------------------------------------------------------------
  // The gateway keeps each probe's last 24 stops in order (p.trail), without times, so the
  // replay steps one probe (the followed one, else the first with a trail) from stop to stop.
  const pick = () => fleet.probes.find((p) => p.id === follow.value);
  const star = () => pick() || fleet.probes.find((p) => p.trail?.length > 1) || fleet.probes[0];
  let replay = null, timer = null;                 // replay = stop index, null = show the present
  const stopsOf = (p) => (p?.trail || []).filter((n) => byName[n]);
  function setSlider() {
    const n = stopsOf(star()).length;              // slider: 0..n-1 are past stops, n is "now"
    slider.max = n; slider.value = replay ?? n;
    root.querySelector("#replay").hidden = n < 1;   // nothing to replay without a trail
    const p = star();
    stopText.textContent = !p ? "" : replay === null || replay >= n ? `now · tick ${fleet.tick}`
      : `${p.name} · stop ${replay + 1} of ${n} · ${stopsOf(p)[replay]}`;
  }
  function stopReplay() { clearInterval(timer); timer = null; play.textContent = "▶"; play.setAttribute("aria-label", "Replay the flight"); }
  function seek(i) { const n = stopsOf(star()).length; replay = i >= n ? null : i; setSlider(); dirty = true; }
  slider.addEventListener("input", () => { stopReplay(); seek(Number(slider.value)); });
  play.addEventListener("click", () => {
    if (timer) return stopReplay();
    seek(replay ?? 0);
    play.textContent = "❚❚"; play.setAttribute("aria-label", "Pause the replay");
    timer = setInterval(() => { seek(replay + 1); if (replay === null) stopReplay(); }, 800);
  });

  // ---- Follow ------------------------------------------------------------------
  follow.innerHTML = `<option value="">whole map</option>` +
    fleet.probes.map((p) => `<option value="${esc(p.id)}">${esc(p.name)}</option>`).join("");
  function position(p) {
    if (p.state === "travel" && byName[p.from] && byName[p.to]) {
      const a = byName[p.from].p, b = byName[p.to].p, f = p.progress ?? 0.5;
      return a.map((v, i) => v + (b[i] - v) * f);
    }
    return byName[p.at]?.p;
  }
  function aim() {
    const p = pick(), at = p && position(p);
    goal = at ? [...at] : [0, 0, 0]; dirty = true;
  }
  follow.addEventListener("change", () => { stopReplay(); replay = null; aim(); setSlider(); if (pick()) onProbe(follow.value); });

  // ---- Drawing -----------------------------------------------------------------
  const hits = [];                                 // what a click can land on
  let used = [];                                   // screen boxes already taken, so names don't collide
  const free = (r) => !used.some((u) => r[0] < u[0] + u[2] && r[0] + r[2] > u[0] && r[1] < u[1] + u[3] && r[1] + r[3] > u[1]);
  // Writes a name beside a point, trying a few sides. A name with no free side is left out.
  function label(text, x, y, color, px, bold) {
    ctx.font = `${bold ? "bold " : ""}${px}px system-ui, sans-serif`;
    const tw = ctx.measureText(text).width;
    for (const [dx, dy] of [[10, 4], [-10 - tw, 4], [-tw / 2, -11], [-tw / 2, 20], [10, -9], [10, 17], [-10 - tw, -9], [-10 - tw, 17], [-tw / 2, -25], [-tw / 2, 34], [-tw / 2, -40], [-tw / 2, 48]]) {
      const r = [x + dx, y + dy - px, tw, px + 3];
      if (!free(r)) continue;
      used.push(r); ctx.fillStyle = color; ctx.fillText(text, x + dx, y + dy); return r;
    }
    return null;
  }
  function path(points, color, width, dash, alpha) {
    ctx.save(); ctx.globalAlpha = alpha; ctx.strokeStyle = color; ctx.lineWidth = width; ctx.setLineDash(dash);
    ctx.beginPath(); points.forEach(([x, y], i) => (i ? ctx.lineTo(x, y) : ctx.moveTo(x, y))); ctx.stroke(); ctx.restore();
  }
  function dot(x, y, r, color, glow) {
    ctx.save(); ctx.shadowColor = color; ctx.shadowBlur = glow; ctx.fillStyle = color;
    ctx.beginPath(); ctx.arc(x, y, r, 0, 7); ctx.fill(); ctx.restore();
  }

  function draw() {
    const ratio = Math.min(2, window.devicePixelRatio || 1);
    ctx.setTransform(ratio, 0, 0, ratio, 0, 0);
    ctx.fillStyle = "#05070d"; ctx.fillRect(0, 0, w, h);
    for (const [fx, fy, rgb] of [[0.25, 0.3, "60,90,190"], [0.75, 0.75, "120,60,150"]]) {
      const g = ctx.createRadialGradient(fx * w, fy * h, 0, fx * w, fy * h, w * 0.4);
      g.addColorStop(0, `rgba(${rgb},0.14)`); g.addColorStop(1, `rgba(${rgb},0)`);
      ctx.fillStyle = g; ctx.fillRect(0, 0, w, h);
    }
    for (const [x, y, r, a] of dust) dot(x * w, y * h, r, `rgba(200,215,255,${a})`, 0);

    // Distance rings in the plane through the Sun.
    for (const ly of [10, 20, 30, 40]) {
      const ring = Array.from({ length: 121 }, (_, i) => project([ly * Math.cos(i / 120 * 6.2832), ly * Math.sin(i / 120 * 6.2832), 0]));
      path(ring, "#4a78b8", 1, [], 0.35);
      const [x, y] = project([ly * Math.cos(-1.2), ly * Math.sin(-1.2), 0]);
      ctx.font = "11px monospace"; ctx.fillStyle = "#5d83b5"; ctx.fillText(ly + " ly", x + 4, y + 12);
    }

    // The fleet as it is now, or the followed probe at one stop of its flight.
    const n = replay === null ? 0 : stopsOf(star()).length;
    const shown = replay !== null && replay < n ? [star()] : fleet.probes;
    const visited = new Set(), view = [];
    for (const p of shown) {
      const past = stopsOf(p), color = colour(fleet.probes.indexOf(p));
      let trail, at = null, to = null, pos;
      if (replay !== null && replay < n) {
        trail = past.slice(0, replay + 1); at = trail[trail.length - 1]; pos = byName[at].p;
      } else {
        trail = past; pos = position(p);
        if (p.state === "travel") to = byName[p.to]; else at = p.at;
      }
      if (!pos) continue;
      for (const name of [...trail, at]) if (name) visited.add(name);
      view.push({ p, color, trail, at, to, pos });
    }

    // Stars, each with a thin line down to the ring plane to show its height.
    for (const s of S) {
      s.xy = project(s.p);
      const base = project([s.p[0], s.p[1], 0]);
      path([base, s.xy], "#6f8fc0", 1, [2, 4], 0.4); dot(base[0], base[1], 1.8, "#46628c", 0);
    }
    hits.length = 0; used = [];
    for (const s of S) {
      const seen = visited.has(s.name), [x, y] = s.xy;
      dot(x, y, seen ? 5 : 3.2, STAR_TINT[s.type?.[0]] || "#fff", seen ? 22 : 12);
      used.push([x - 6, y - 6, 12, 12]); hits.push({ x, y, star: s });
    }

    // Trails first, then the probes on top.
    for (const v of view) {
      const pos = project(v.pos);
      const legs = [...v.trail.map((name) => byName[name].xy), pos];
      // Older legs are fainter, so the latest part of the flight stands out.
      for (let i = 1; i < legs.length; i++) path([legs[i - 1], legs[i]], v.color, 2, [], 0.2 + 0.7 * (i / (legs.length - 1)) ** 2);
      if (v.to) path([pos, v.to.xy], v.color, 1.5, [4, 5], 0.8);
    }
    const parked = {};
    for (const v of view) {
      let [x, y] = project(v.pos);
      if (v.at) {                                  // several probes at one star sit around it
        const k = (parked[v.at] = (parked[v.at] || 0) + 1), a = -2.3 + (k - 1) * 1.7;
        x += Math.cos(a) * 13; y += Math.sin(a) * 13;
      }
      v.xy = [x, y];
      ctx.save(); ctx.translate(x, y); ctx.rotate(Math.PI / 4); ctx.shadowColor = v.color; ctx.shadowBlur = 14;
      ctx.fillStyle = v.color; ctx.fillRect(-5, -5, 10, 10); ctx.restore();
      used.push([x - 7, y - 7, 14, 14]); hits.push({ x, y, probe: v.p });
    }
    for (const v of view) label(v.p.name, v.xy[0], v.xy[1], v.color, 14, true);

    // Star names: visited ones first, so they win the free spots.
    for (const s of [...S].sort((a, b) => visited.has(b.name) - visited.has(a.name))) {
      const seen = visited.has(s.name) || s.name === "Sol";
      const r = label(s.name, s.xy[0], s.xy[1], seen ? "#eef4ff" : "#8391ab", seen ? 14 : 11.5, seen);
      if (!r) continue;
      let y = r[1] + r[3] + 9;
      for (const site of fleet.sites || []) {
        const tag = site.star === s.name && SITE_TAG[site.kind];
        if (!tag) continue;
        ctx.font = "10px monospace";
        const box = [r[0], y - 9, ctx.measureText(tag[0]).width, 11];
        if (free(box)) { used.push(box); ctx.fillStyle = tag[1]; ctx.fillText(tag[0], r[0], y); y += 11; }
      }
    }
  }

  // Redraws only when something changed: a drag, a zoom, a resize, a glide or a replay step.
  function frame() {
    const cw = canvas.clientWidth, ch = canvas.clientHeight;
    if (cw && ch) {                                // zero while the tab is hidden
      const ratio = Math.min(2, window.devicePixelRatio || 1);
      if (cw !== w || ch !== h) { w = cw; h = ch; canvas.width = w * ratio; canvas.height = h * ratio; dirty = true; }
      if (goal.some((v, i) => Math.abs(v - centre[i]) > 0.01)) { centre = centre.map((v, i) => v + (goal[i] - v) * 0.12); dirty = true; }
      if (dirty) { dirty = false; draw(); }
    }
    requestAnimationFrame(frame);
  }

  // ---- Mouse and touch: drag turns, wheel or pinch zooms, a tap picks ----------
  const zoomBy = (f) => { zoom = Math.min(5, Math.max(0.5, zoom * f)); dirty = true; };
  const fingers = new Map();
  let moved = 0;
  canvas.addEventListener("pointerdown", (e) => {
    canvas.setPointerCapture(e.pointerId);
    if (!fingers.size) moved = 0;
    fingers.set(e.pointerId, [e.clientX, e.clientY]);
  });
  canvas.addEventListener("pointermove", (e) => {
    const last = fingers.get(e.pointerId); if (!last) return;
    const dx = e.clientX - last[0], dy = e.clientY - last[1];
    moved += Math.hypot(dx, dy);
    const other = [...fingers].find(([id]) => id !== e.pointerId)?.[1];
    fingers.set(e.pointerId, [e.clientX, e.clientY]);
    if (other) {                                   // pinch
      const before = Math.hypot(last[0] - other[0], last[1] - other[1]);
      if (before) zoomBy(Math.hypot(e.clientX - other[0], e.clientY - other[1]) / before);
      moved = 99; return;
    }
    yaw -= dx * 0.006; tilt = Math.min(1.5, Math.max(0.05, tilt + dy * 0.005)); dirty = true;
  });
  const lift = (e) => {
    if (!fingers.delete(e.pointerId) || e.type !== "pointerup" || moved > 6) return;
    const box = canvas.getBoundingClientRect(), x = e.clientX - box.left, y = e.clientY - box.top;
    const near = hits.map((t) => ({ ...t, d: Math.hypot(t.x - x, t.y - y) - (t.probe ? 4 : 0) }))
      .filter((t) => t.d < 14).sort((a, b) => a.d - b.d)[0];
    starInfo.hidden = !near?.star;
    if (near?.probe) onProbe(near.probe.id);
    if (near?.star) {
      const s = near.star;
      starInfo.innerHTML = `<b>${esc(s.name)}</b><br>${esc(s.type)} star · ${s.ly ? s.ly + " light years from Sol" : "home"}` +
        (s.note ? `<br>${esc(s.note)}` : "");
    }
  };
  canvas.addEventListener("pointerup", lift);
  canvas.addEventListener("pointercancel", lift);
  canvas.addEventListener("wheel", (e) => { e.preventDefault(); zoomBy(Math.exp(-e.deltaY * 0.0015)); }, { passive: false });

  setSlider(); aim(); frame();
  return { select() {} };
}
