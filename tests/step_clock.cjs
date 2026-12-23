// node tests/emulate.cjs dmg stepClock rack
// Measure sequencer steps on the emulated clock, independent of host speed.
const assert = require("node:assert/strict");

module.exports = function stepClock({M, e, press, go, bar, write, state, check, projectAddress, symbols}) {
  const model = process.argv[2], mode = process.argv[4] || "rack";
  const baseline=process.argv.includes("--static38");
  const vertical = ["down", "down", "down", "up", "up", "up"];
  const horizontal = ["right", "right", "left", "left"];
  const keys = new Map([
    ["stream38", horizontal], ["idle", []], ["rack", vertical], ["loop", vertical], ["bassFxOpen", ["A", "B"]],
    ["piano", horizontal], ["playlist", horizontal], ["monitor", ["up", "down"]],
    ["monitorXY", ["A", "B"]], ["adsr", ["right", "left"]],
    ["bassDrive", ["right", "left"]], ["oscLevel", ["left", "right"]]
  ]).get(mode);
  assert(keys, "Unknown stepClock mode " + mode);
  assert(model === "dmg" || model === "cgb", "Use dmg or cgb");
  if (mode === "loop") write(symbols._song_mode, 0);
  if (mode === "bassFxOpen" || mode === "bassDrive") {
    write(projectAddress + 1035, 3); // Project.inst[2].wave = PCM
    go("down", 2); press("A"); check("nav", 5); go("down", 3);
    if (mode === "bassDrive") {
      press("A"); check("nav", 6); check("mixpage", 2);
    }
  }
  if (mode === "oscLevel") {
    press("left"); check("tab", 12); press("down"); check("focus", 1);
  }
  if (mode === "piano") { bar(2); check("page", 1); }
  if (mode === "playlist" || mode === "stream38") { bar(3); check("page", 2); }
  if (mode === "monitor" || mode === "monitorXY") {
    bar(6); check("nav", 16);
    if (mode === "monitorXY") press("down");
  }
  if (mode === "adsr") {
    press("A"); go("down", 2); press("A"); press("select"); check("mod_page", 4); press("down");
  }
  write(projectAddress + 1057, 150); // Project.bpm
  if(mode==="stream38"){
    require("./fixture38.cjs")({write,symbols,projectAddress,model});
  }
  press("start");
  check("playing", 1);

  const hz = 4194304, frameTicks = 70224, start = M._emulator_get_ticks_f64(e);
  const periods = [], seen=new Set();
  let step = state("play_step"), last, skipped = 0, now = start;
  for (let frame = 0; frame < (mode==="stream38"? 3300:720); frame++) {
    if (keys.length && (frame % 24 === 0 || frame % 24 === 5)) {
      const key = keys[Math.floor(frame / 24) % keys.length];
      M["_set_joyp_" + key](e, frame % 24 === 0 ? 1 : 0);
    }
    // Absolute frame targets avoid accumulating instruction overshoot.
    // Poll in 512-clock slices (~0.122 ms), including between VBlanks.
    const goal = start + (frame + 1) * frameTicks;
    let guard = 0;
    while (now < goal) {
      const event = M._emulator_run_until_f64(e, Math.min(goal, now + 512));
      assert(!(event & 24), "Emulator stopped at frame " + frame);
      assert(++guard < 256, "Emulator stalled at frame " + frame);
      now = M._emulator_get_ticks_f64(e);
      const next = state("play_step");
      // The sequencer briefly writes 16 before wrapping to step 0.
      if (next === 16 || next === step) continue;
      assert(next < 16, "Invalid sequencer step " + next);
      skipped += ((next - step + 16) % 16) - 1;
      if(mode==="stream38"&&next===1){
        const position=state("song_pos");
        seen.add(position);
        if(position || periods.length>50){
          const addr=projectAddress+64*(6+(position&1));
          assert.equal(M._emulator_read_mem(e,addr),37+(baseline?(position&1):position),"wrong pattern at "+position);
        }
      }
      step = next;
      // Playback was already running at start. The first edge only anchors the clock.
      if (last !== undefined) periods.push((now - last) * 1000 / hz);
      last = now;
    }
    assert.equal(state("playing"), 1, "Playback stopped at frame " + frame);
  }

  if (mode === "bassDrive") { check("nav", 6); check("mixpage", 2); }
  if (mode === "oscLevel") { check("tab", 12); check("focus", 1); }
  if(mode==="stream38")assert.equal(seen.size,16,"missing bar");
  periods.sort((a, b) => a - b);
  const count = periods.length;
  assert(count >= 115, "Too few complete step periods: " + count);
  const mean = periods.reduce((a, b) => a + b, 0) / count;
  const quantile = p => Math.round(periods[Math.floor(p * (count - 1))]);
  const stepMs = [count, ...[0.5, 0.95, 0.99, 1].map(quantile)];
  console.log(JSON.stringify({model, mode, stepMs, skipped, meanMs: +mean.toFixed(2), minMs: quantile(0)}));
  assert.equal(skipped, 0, "Sequencer skipped steps");
  assert(Math.abs(mean - 100) <= 2, "Unexpected mean step duration at 150 BPM");
  console.log("PASS stepClock", model, mode);
};
