// Turns data/stars.json (the list the site uses) into lib/BobSim/src/Stars.h, so the simulator
// has the same stars without reading JSON on the board. ra = right ascension, dec = declination
// (longitude and latitude on the sky), ly = light years.
//   node tools/make-stars.mjs          writes the header
//   node tools/make-stars.mjs --check  fails if the header no longer matches stars.json
import { readFileSync, writeFileSync } from 'node:fs';

const root = new URL('..', import.meta.url);
const out = new URL('lib/BobSim/src/Stars.h', root);
const { stars } = JSON.parse(readFileSync(new URL('data/stars.json', root)));

const rows = stars.map((s) => {
  const ra = (s.ra_h * 15 * Math.PI) / 180;
  const dec = (s.dec_deg * Math.PI) / 180;
  // Hundredths of a light year, as whole numbers, so PC and board compute identical distances.
  const [x, y, z] = [Math.cos(dec) * Math.cos(ra), Math.cos(dec) * Math.sin(ra), Math.sin(dec)]
    .map((v) => Math.round(v * s.ly * 100) || 0);
  return `    {"${s.name}", "${s.code}", ${x}, ${y}, ${z}, ${s.potential}},`;
});

const header = `#pragma once
// Generated from data/stars.json by tools/make-stars.mjs. Do not edit by hand.
#include <stdint.h>

namespace bobsim {

// x, y, z: position from Sol in hundredths of a light year.
// potential: how good a target the star is, 0 to 100 (scored in data/stars.json).
// code: short form of the name, the first half of a probe's ID (SOL-1 = first probe born at Sol).
struct Star {
    const char* name;
    const char* code;
    int16_t x, y, z;
    uint8_t potential;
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
