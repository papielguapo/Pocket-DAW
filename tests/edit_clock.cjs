// Time the path from an injected D-pad edge to the correct number in VRAM.
// Video scanout and host audio buffering are outside this measurement.
const assert = require("node:assert/strict");
module.exports = ({M, e, profile, press, go, read, write, state, check, projectAddress}) => {
  const model = process.argv[2], mode = process.argv[4], hz = 4194304;
  const interval=Number(process.argv[5]||16);
  assert(Number.isInteger(interval) && interval >= 6, "Expected at least six frames per edit");
  let x, y;
  if (mode === "bassDrive") {
    write(projectAddress + 1035, 3);
    go("down", 2); press("A"); go("down", 3); press("A");
    check("nav", 6); check("mixpage", 2);
    x = 15; y = 9;
  } else {
    press("left"); check("tab", 12);
    if (mode === "adsr") {
      press("select"); check("mod_page", 4);
      x = 16; y = 10;
    } else {
      assert.equal(mode, "oscLevel");
      x = 15; y = 11;
    }
    press("down"); check("focus", 1);
  }
  write(projectAddress + 1057, 150);
  press("start"); check("playing", 1);
  const now = () => M._emulator_get_ticks_f64(e);
  const digits = () => {
    if ((read(0xff41) & 3) === 3) return;
    const pos = 0x9800 + 32*y + x;
    const a = read(pos)-16, b = read(pos+1)-16;
    if (a >= 0 && a < 10 && b >= 0 && b < 10) return 10*a+b;
  };
  function advance(t) {
    const ev = M._emulator_run_until_f64(e,t);
    assert(!(ev&24),"CPU stopped");
  }
  for (let i=0; digits()===undefined && i<250; i++) advance(now()+64);
  const first = digits(), dir = first > 0 ? -1 : 1;
  assert(first !== undefined && first <= 15, "missing initial value for "+mode);
  const times=[];
  // Optional integrity pass. Wait for VBlank so reads at the final OAM
  // dot never return 0xff. The default benchmark keeps its original phase.
  const verify = process.argv.includes("--tiles") && mode !== "bassDrive";
  function tiles() {
    for(let i=0; i<2000 && (read(0xff41)&3)!==1; i++) advance(now()+64);
    assert.equal(read(0xff41)&3,1,"VBlank timeout");
    const count = mode==="oscLevel" ? 108 : 80;
    return Buffer.from(Array.from({length:count*16},(_,i)=>read(0x8800+i)));
  }
  const initial = verify && tiles();
  let paused=0, tail=0;
  let previous = state("play_step"), skipped=0;
  for (let i=0; i<32; i++) {
    const key = M["_set_joyp_"+((i%2 ? -dir : dir)<0?"left":"right")];
    const start = now(), goal = start + 70224*interval + 17777;
    const target = first + (i%2 ? 0 : dir);
    let held = true, elapsed;
    profile?.reset();key(e,1);
    while (now()<goal) {
      if (held && now()-start>=70224*5) {key(e,0);held=false;}
      advance(Math.min(goal,now()+1024));
      if (verify) {
        const pending = state("osc_tail");
        if (pending && !tail) paused++;
        tail = pending;
      }
      const step=state("play_step");
      if (step<16 && step!==previous) {
        skipped+=((step-previous+16)%16)-1;
        previous=step;
      }
      if(elapsed===undefined)profile?.sample();
      if (elapsed===undefined && digits()===target){ elapsed=(now()-start)*1000/hz;profile?.end(mode); }
    }
    assert(elapsed!==undefined,"missed edit "+i+" target "+target+" got "+digits());
    times.push(elapsed); check("playing",1);
  }
  if (verify) {
    // The alternating edits return to the original value. Allow the last
    // resident upload to settle and compare every byte of the trace.
    const until = now()+190*70224;
    while (now()<until) advance(until);
    check("osc_pending",0); check("osc_tail",0); check("playing",1);
    const final = tiles();
    assert.equal(final.filter((v,i)=>v!==initial[i]).length,0,"chart tiles changed");
    if (mode==="adsr" && process.argv.includes("--check-redraw")) {
      // An unchanged trace could also mean the renderer never ran.
      // End on a different attack value, then restore it and check both plots.
      for (const delta of [dir,-dir]) {
        press(delta<0?"left":"right");
        const end=now()+190*70224;
        while (now()<end) advance(end);
        check("osc_pending",0); check("osc_tail",0); check("playing",1);
        const plot=tiles();
        assert.equal(digits(),delta===dir?first+dir:first,"attack readout");
        assert.equal(plot.equals(initial),delta!==dir,"stale ADSR plot");
      }
      console.log("PASS redraw", model);
    }
    console.log("PASS chart",model,mode,initial.length/16,"tiles",paused,"interruptions");
  }
  times.sort((a,b)=>a-b);
  const ms = times.map(v=>+v.toFixed(2));
  console.log(JSON.stringify({model,mode,interval,edits:times.length,median:ms[15],p95:ms[30],max:ms[31],skipped}));
  assert.equal(skipped,0);
  console.log("PASS editClock",model,mode);
};
