// Private, isolated CGB render. No user save file is opened for writing.
'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const root=__dirname, core=fs.existsSync(path.join(root,'binjgb.js'))?root:path.join(root,'../mobile');
const Binjgb=require(path.join(core,'binjgb.js'));
global.emulator={serialCallback(){}};
const rom=fs.readFileSync(process.argv[2]),sav=fs.readFileSync(process.argv[3]),dir=process.argv[4];
assert(sav.length===131072 && [524288,1048576].includes(rom.length));
// Read the symbols from the matching build. WRAM is only observed: all
// transport and menu changes go through the emulated controller.
const embedded=path.join(root,'pocket-daw.noi');
const symbols=fs.readFileSync(fs.existsSync(embedded)?embedded:path.join(root,'../build/pocket-daw.noi'),'utf8');
const addr=Object.fromEntries([...symbols.matchAll(/^DEF _(\w+) (0x[0-9A-Fa-f]+)$/gm)].map(m=>[m[1],Number(m[2])]));
for(const key of ['project','playing','song_mode','play_step','song_pos','nav','icon','message']){
 assert(addr[key]>=0xc000&&addr[key]<0xe000,'Missing ROM symbol: '+key);
}
async function bounce(voice){
 const M=await Binjgb({wasmBinary:fs.readFileSync(path.join(core,'binjgb.wasm'))});
 const p=M._malloc(rom.length);M.HEAPU8.set(rom,p);
 const e=M._emulator_new_simple(p,rom.length,44100,256);assert(e);
 M._emulator_set_default_joypad_callback(e,M._joypad_new());
 const rd=a=>M._emulator_read_mem(e,a),wr=(a,v)=>M._emulator_write_mem(e,a,v);
 const name=['Mix','PU1','PU2','WAV','NOI'][voice];
 let file,bytes=0,l=0,r=0;
 function frames(n){
  while(n--){
   const target=M._emulator_get_ticks_f64(e)+70224;
   for(let guard=0;M._emulator_get_ticks_f64(e)<target;guard++){
    const ev=M._emulator_run_until_f64(e,target);
    assert(!(ev&24)&&guard<100,'CPU');
    if(file!==undefined && (ev&2)){
     const a=M._get_audio_buffer_ptr(e),buf=Buffer.alloc(1024);
     for(let i=0;i<512;i++){
      const v=M.HEAPU8[a+i]*128;
      if(i&1)r+=0.003*(v-r);else l+=0.003*(v-l);
      buf.writeInt16LE(Math.round(v-((i&1)?r:l)),i*2);
     }
     fs.writeSync(file,buf);bytes+=buf.length;
    }
   }
  }
 }
 function press(k){M['_set_joyp_'+k](e,1);frames(12);M['_set_joyp_'+k](e,0);frames(55);}
 frames(130);press('start');frames(90);press('A');
 for(const bank of [0,1,2,5,15]){
   wr(0x4000,bank);for(let i=0;i<8192;i++)wr(0xa000+i,sav[bank*8192+i]);
 }
 wr(0x4000,3);press('select');
 assert(rd(addr.nav)===1,'Incompatible ROM');
 for(let i=0;i<10&&rd(addr.icon)!==5;i++)press('right');
 press('A');press('down');press('down');press('A');
 assert(rd(addr.nav)===22,'Load slot');press('A');
 assert(rd(addr.message)===2,'Invalid save');press('B');frames(150);
 const bars=rd(addr.project+1056),bpm=rd(addr.project+1057);
 assert(bars===sav[1064]&&bpm===sav[1065]&&!rd(addr.playing)&&rd(addr.song_mode)===1,'Song mismatch');
 const lock=2*8192+0x1504;
 if(sav.toString('ascii',lock,lock+4)==='SML1'){
   wr(0x4000,2);
   for(let i=0;i<64;i++)assert(rd(0xbb00+i)===sav[lock+8+i],'Incompatible Sample Lock ROM');
   wr(0x4000,3);
 }
 for(let c=0;c<4;c++)M._set_audio_channel_mute(e,c,voice&&voice!==c+1?1:0);
 file=fs.openSync(path.join(dir,name+'.wav'),'wx');fs.writeSync(file,Buffer.alloc(44));
 M._set_joyp_start(e,1);
 let prev=0,last=0,steps=0,done=false;
 const goal=16*Array.from(sav.subarray(5*8192+48,5*8192+48+bars)).reduce((n,v)=>n+1+(v>>6),0);
 for(let f=0;f<60*60*12;f++){
  frames(1);if(f===10)M._set_joyp_start(e,0);
  if(f>30&&!rd(addr.playing))throw Error('Transport');
  const step=rd(addr.play_step),pos=rd(addr.song_pos);
  if(step!==prev){
    steps++;
    if(prev>=14&&step<2&&last===bars-1&&pos===0&&steps>=goal){done=true;break;}
    prev=step;last=pos;
  }
 }
 assert(done,'Song did not loop');
 const h=Buffer.alloc(44);h.write('RIFF');h.writeUInt32LE(bytes+36,4);h.write('WAVEfmt ',8);
 h.writeUInt32LE(16,16);h.writeUInt16LE(1,20);h.writeUInt16LE(2,22);
 h.writeUInt32LE(44100,24);h.writeUInt32LE(176400,28);h.writeUInt16LE(4,32);h.writeUInt16LE(16,34);
 h.write('data',36);h.writeUInt32LE(bytes,40);fs.writeSync(file,h,0,44,0);fs.closeSync(file);
 console.log(name,bytes,steps,bpm);return bytes;
}
(async()=>{let n;for(let i=0;i<5;i++){const size=await bounce(i);if(i)assert(size===n);n=size;}})().catch(err=>{console.error(err.message);process.exitCode=1;});
