// Run from the repository root:
// node tests/audio_response.cjs [both|dmg|cgb] [ROM.gb] [lab|live|all]
// Lab counts from the button to a non-silent pair. Live measures a note
// on a future grid step, relative to a run with the edit button released.
// No save file and no console RAM writes. DMG mode uses the same in-memory
// CGB flag and checksum adjustment as tests/emulate.cjs.
'use strict';
const fs=require('node:fs'),path=require('node:path'),vm=require('node:vm'),assert=require('node:assert/strict');
const root=path.resolve(__dirname,'..');
const {binjgb}=JSON.parse(fs.readFileSync(path.join(root,'tools/local.json'),'utf8').replace(/^\uFEFF/,''));
const romPath=path.resolve(process.argv[3]||path.join(root,'build/pocket-daw.gb'));
const delays=[18,32,44],trials=32,model=process.argv[2]||'both',mode=process.argv[4]||'all';
assert(['dmg','cgb','both'].includes(model)&&['lab','live','all'].includes(mode));
const noi=fs.readFileSync(romPath.replace(/\.gbc?$/i,'.noi'),'utf8');
const sym=Object.fromEntries([...noi.matchAll(/^DEF _(\w+) (0x[\da-f]+)$/gmi)].map(m=>[m[1],+m[2]]));
const hz=4194304,frame=70224,rate=44100,size=256;
global.emulator={serialCallback(){}};
vm.runInThisContext(fs.readFileSync(path.join(binjgb,'binjgb.js'),'utf8'));
async function measure(system,edit,delay){
  const live=edit!==undefined;
  const rom=fs.readFileSync(romPath);
  if(system==='dmg'){
    rom[0x143]=0;let h=0;
    for(let i=0x134;i<0x14d;i++)h=(h-rom[i]-1)&255;
    rom[0x14d]=h;rom[0x14e]=rom[0x14f]=0;
    rom.writeUInt16BE(rom.reduce((a,b)=>a+b,0)&65535,0x14e);
  }
  const M=await Binjgb({wasmBinary:fs.readFileSync(path.join(binjgb,'binjgb.wasm'))});
  const ptr=M._malloc(rom.length);M.HEAPU8.set(rom,ptr);
  const em=M._emulator_new_simple(ptr,rom.length,rate,size);assert(em);
  M._emulator_set_default_joypad_callback(em,M._joypad_new());
  const tick=()=>M._emulator_get_ticks_f64(em),read=a=>M._emulator_read_mem(em,a);
  const state=(key,value)=>assert.equal(read(sym[key]),value,key);
  const line=(x,y,n)=>Array.from({length:n},(_,i)=>String.fromCharCode(read(sym.screen+y*20+x+i)+32)).join('');
  const key=(name,on)=>M['_set_joyp_'+name](em,+on);
  const ms=t=>t*1000/hz;
  // Solo PU1 at the emulator output. PU2 still fires in the emulated APU
  // on beats 1, 2, 3 and 4 and its activity is checked in NR52.
  if(live)for(let i=1;i<4;i++)M._set_audio_channel_mute(em,i,1);
  let dc=-1,flat=0,pu2=false;
  function block(hit){
    const p=M._get_audio_buffer_ptr(em),bytes=M.HEAPU8;
    for(let i=0;i<size;i++){
      const pair=bytes[p+i*2]|bytes[p+i*2+1]<<8;
      if(hit&&pair!==hit.dc){
        // Use the position of the changed pair inside the block, not
        // the time its trailing sample finishes filling the buffer.
        if(hit.audio===undefined)hit.audio=ms(tick()-hit.start)-(size-i-1)*1000/rate;
        hit.changed++;
      }
      flat=pair===dc?flat+1:1;dc=pair;
    }
  }
  function advance(ticks,hit){
    const end=tick()+ticks;
    while(tick()<end){
      const ev=M._emulator_run_until_f64(em,hit?Math.min(end,tick()+(live?256:64)):end);
      assert(!(ev&24),'CPU stopped');
      if(hit&&!live&&hit.nr===undefined&&(read(0xff26)&hit.mask))hit.nr=ms(tick()-hit.start);
      if(hit&&live) {
        const status=read(0xff26),step=read(sym.play_step),now=ms(tick()-hit.start);
        if(status&2)pu2=true;
        if(hit.nr===undefined&&(status&1)){hit.nr=now;hit.nrStep=step;}
        if(hit.note===undefined&&read(sym.project+hit.target))hit.note=now;
        if(hit.visual===undefined&&(read(0xff41)&3)!==3&&read(hit.tile)===104)hit.visual=now;
        if(hit.atStep===undefined&&step===hit.target)hit.atStep=now;
      }
      if(ev&2)block(hit);
    }
  }
  function press(k){key(k,true);advance(frame*(live?10:12));key(k,false);advance(frame*(live?21:55));}
  advance(frame*130);press('start');advance(frame*90);
  for(let i=0;i<3;i++)press('down');
  press('A');state('nav',4);assert.equal(line(2,4,5),'EMPTY');
  press('A');state('nav',19);press('A');state('nav',0);
  assert(Array.from({length:512},(_,i)=>read(sym.project+i)).every(n=>!n),'non-empty note grid');
  if(!live){
    for(let ch=0;ch<3;ch++){
      if(ch)press('down');
      state('track',ch);key('select',true);advance(frame*10);press('B');key('select',false);advance(frame*12);
      state('nav',25);for(let i=0;i<6;i++)press('down');press('A');
      state('choice',6);state('playing',0);assert.equal(line(1,0,9),'SOUND LAB');
      const label=['HARMONY','MELODY','BASS'][ch];assert.equal(line(1,1,label.length),label);
      const wave=read(sym.project+1027+ch*4),results=[];
      for(let j=0;j<trials;j++){
        // Walk through a full scan cycle to avoid sampling the same VBlank.
        advance(Math.floor(frame/trials));state('nav',25);state('playing',0);
        assert(flat>=size*4,'pre-roll is not silent: '+flat);assert.equal(read(0xff26)&15,0,'previous voice active');
        const hit={mask:1<<ch,start:tick(),dc,changed:0};
        key('A',true);advance(frame*5,hit);key('A',false);advance(frame*5,hit);
        state('playing',0);
        assert(Number.isFinite(hit.nr)&&Number.isFinite(hit.audio)&&hit.audio>=hit.nr-0.1&&hit.changed>16,'missing note '+JSON.stringify(hit));
        if(process.env.LAB_TRACE)console.log(system,ch,j,hit);
        results.push(hit);advance(frame*50);
      }
      function stats(k){
        const a=results.map(r=>r[k]).sort((a,b)=>a-b),mid=a.length>>1;
        const round=v=>+v.toFixed(3);
        return {min:round(a[0]),median:round(a.length%2?a[mid]:(a[mid-1]+a[mid])/2),p95:round(a[Math.ceil(.95*a.length)-1]),max:round(a[a.length-1])};
      }
      console.log(JSON.stringify({model:system,channel:['PU1','PU2','Bass'][ch],wave,trials,nr52_ms:stats('nr'),audio_ms:stats('audio')}));
      press('B');press('B');state('nav',0);
    }
    return;
  }
  const target=8;
  press('down');press('right');press('A');state('page',1);state('track',1);
  press('A');assert(read(sym.project+16),'missing PU2');
  for(let j=1;j<=3;j++){
    for(let i=0;i<4;i++)press('right');
    press('A');assert(read(sym.project+16+4*j),'missing PU2 step');
  }
  press('B');if(read(sym.zone))press('B');
  press('up');press('right');press('A');state('page',1);state('track',0);
  state('cursor',0);for(let i=0;i<target;i++)press('right');
  const tile=0x9800+(read(sym.row)+4)*32+target+4;
  // Check initial tile outside the PPU's locked mode.
  while((read(0xff41)&3)===3)advance(16);
  const initial=read(tile);
  key('start',true);advance(frame*5);key('start',false);advance(frame*(delay-5));
  state('playing',1);state('cursor',target);
  assert(flat>size*4);assert(!read(sym.project+target));assert(!(read(0xff26)&1));
  const hit={start:tick(),dc,changed:0,step:read(sym.play_step),target,tile,initial};
  key('A',edit);advance(frame*5,hit);key('A',false);advance(frame*70,hit);
  state('playing',1);state('page',1);
  if(process.env.LAB_TRACE)console.log(hit);
  return {...hit,pu2};
}
(async()=>{
 for(const system of model==='both'?['dmg','cgb']:[model]){
  if(mode!=='live')await measure(system);
  if(mode!=='lab')for(const delay of delays){
    const ctrl=await measure(system,false,delay),hit=await measure(system,true,delay);
    assert(ctrl.pu2&&hit.pu2,'no accompaniment');
    assert.equal(ctrl.start,hit.start);assert.equal(ctrl.step,hit.step);
    assert.equal(ctrl.initial,98);assert.equal(hit.initial,98);
    assert(!ctrl.changed&&ctrl.note===undefined&&ctrl.nr===undefined&&ctrl.visual===undefined,'PU1 busy in control');
    assert(Number.isFinite(ctrl.atStep)&&Number.isFinite(hit.atStep));
    assert(hit.changed>16&&hit.note>0&&hit.visual>0&&hit.nr>0&&hit.audio>0&&Math.abs(hit.nr-hit.audio)<0.2,'missing onset');
    assert.equal(hit.nrStep,hit.target,'note heard off the programmed step');
    assert(hit.note<hit.atStep&&hit.visual<hit.atStep,'note not ready at the target step');
    console.log('LIVE',JSON.stringify({system,delayFrames:delay,pressStep:hit.step+1,noteStep:hit.target+1,ms:{
      pressToWritten:hit.note,pressToVram:hit.visual,pressToPU1:hit.nr,pressToAudio:hit.audio,
      sequencerStepToAudio:hit.audio-hit.atStep,stepDriftVsControl:hit.atStep-ctrl.atStep
    }},(k,v)=>typeof v==='number'?+v.toFixed(3):v));
  }
 }
})().catch(err=>{console.error(err);process.exitCode=1;});
