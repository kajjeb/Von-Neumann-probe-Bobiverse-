// Turns data/stars.json (the list the site uses) into lib/BobSim/src/Stars.h, so the simulator
// has the same stars without reading JSON on the board. ra = right ascension, dec = declination
// (longitude and latitude on the sky), ly = light years.
//   node tools/make-stars.mjs          writes the header
//   node tools/make-stars.mjs --check  fails if the header no longer matches stars.json
import { readFileSync, writeFileSync } from 'node:fs';

const root = new URL('..', import.meta.url);
const out = new URL('lib/BobSim/src/Stars.h', root);
const { stars } = JSON.parse(readFileSync(new URL('data/stars.json', root)));

// How promising a star looks from Earth, 0 to 100: mostly whether it has a belt of dust and rubble to mine,
// then its planets, then how rich in metals it is. Our own weighting of the facts in stars.json.
function promise(s) {
  const belt = s.debris === 'yes' ? 45 : s.debris === 'weak' ? 10 : 0;
  const v = 20 + belt + 4 * Math.min(s.planets, 4) + 2 * Math.min(s.candidates, 3) + Math.round(30 * s.fe_h);
  return Math.max(0, Math.min(100, v));
}

const rows = stars.map((s) => {
  const ra = (s.ra_h * 15 * Math.PI) / 180;
  const dec = (s.dec_deg * Math.PI) / 180;
  // Hundredths of a light year, as whole numbers, so PC and board compute identical distances.
  const [x, y, z] = [Math.cos(dec) * Math.cos(ra), Math.cos(dec) * Math.sin(ra), Math.sin(dec)]
    .map((v) => Math.round(v * s.ly * 100) || 0);
  return `    {"${s.name}", ${x}, ${y}, ${z}, ${promise(s)}},`;
});

const header = `#pragma once
// Generated from data/stars.json by tools/make-stars.mjs. Do not edit by hand.
#include <stdint.h>

namespace bobsim {

// x, y, z: position from Sol in hundredths of a light year.
// promise: how good the star looks from Earth, 0 to 100 (belts, planets, metals: see tools/make-stars.mjs).
struct Star {
    const char* name;
    int16_t x, y, z;
    uint8_t promise;
};

constexpr Star kStars[] = {
${rows.join('\n')}
};
constexpr int kNumStars = ${stars.length};

}  // namespace bobsim
`;

if (process.argv.includes('--check')) {
  if (readFileSync(out, 'utf8') !== header) {
    console.error('Stars.h is out of date: run node tools/make-stars.mjs');
    process.exit(1);
  }
  console.log('Stars.h matches data/stars.json');
} else {
  writeFileSync(out, header);
}
