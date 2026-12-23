// Check the joined command cards on actual DMG and CGB emulator frames.
// Set POCKET_CAPTURE_DIR before running tests/release.py, then run this file.
const fs = require("node:fs");
const path = require("node:path");
const assert = require("node:assert/strict");
const dir = process.argv[2] || process.env.POCKET_CAPTURE_DIR;
assert(dir, "Expected the folder of captured .rgba files");

// First tile row that must be fully shaded, indexed from zero.
const cards = {
  14: ["midiTake", "quickDrum", "quickEmpty", "quickKit", "quickNote0",
       "quickNote1", "quickNote2", "recordTake", "instrumentQuick0",
       "instrumentQuick1", "instrumentQuick2"],
  15: ["auto11", "createMenu", "graphAdsr", "quickGuide", "rowMenu",
       "wormRank", "wormTimes", "wormVictory", "wormUnlocked"],
  16: ["helpPlaylist", "polishHelp", "strum126", "addEngine", "deleteChannel", "deleteTemplate", "pluggLab", "saveTemplate"],
  17: ["liveFx"]
};

function inspect(frame, row, dmg) {
  const panel = dmg ? 0xaaaaaa : 0x384860;
  const canvas = dmg ? 0xffffff : 0x101828;
  let filled = true, letters = 0;
  for (let x = 0; x < 160; x += 8) {
    let grey = 0, dark = 0;
    for (let v = 1; v < 7; v++) {
      for (let u = 0; u < 8; u++) {
        const color = frame.readUIntBE(4 * ((8 * row + v) * 160 + x + u), 3);
        if (color === panel) grey++;
        if (color === canvas) dark++;
        if (dmg ? color === 0 : (color >> 16) >= 160 || ((color >> 8) & 255) >= 185) letters++;
      }
    }
    // Ignore top/bottom highlights and allow for high-coverage glyphs.
    if (grey < 20 || dark >= 10) filled = false;
  }
  return { filled, letters };
}

let checked = 0;
for (const [first, names] of Object.entries(cards)) {
  for (const name of names) for (const suffix of ["", "-dmg"]) {
    const file = name + suffix + ".rgba";
    const frame = fs.readFileSync(path.join(dir, file));
    assert.equal(frame.length, 160 * 144 * 4, file);
    for (let row = Number(first) - 1; row < 18; row++) {
      const { filled, letters } = inspect(frame, row, suffix === "-dmg");
      if (row >= Number(first)) assert(filled, file + " has an incomplete footer at row " + row);
      if (filled) assert(letters > 0, file + " has an empty grey row at " + row);
    }
    checked++;
  }
}
console.log("PASS footer cards", checked);
