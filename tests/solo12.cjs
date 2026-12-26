/* Headless tests against the locally installed GB Studio binjgb WASM core. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'..');
const config=JSON.parse(fs.readFileSync(path.join(root,'tools/local.json'),'utf8').replace(/^\uFEFF/,''));
if(!config.binjgb)throw Error('Set binjgb in tools/local.json to a directory with binjgb.js and binjgb.wasm');
const serial=[];global.emulator={serialCallback:v=>serial.push(v)};vm.runInThisContext(fs.readFileSync(path.join(config.binjgb,'binjgb.js'),'utf8'));
(async()=>{
 const M=await Binjgb({wasmBinary:fs.readFileSync(path.join(config.binjgb,'binjgb.wasm'))});
 const rom=fs.readFileSync(process.env.POCKET_TEST_ROM||path.join(root,'build/pocket-daw.gb'));
 const dmg=process.argv[2]==='dmg';
 if(dmg){rom[0x143]=0;let h=0;for(let a=0x134;a<0x14d;a++)h=(h-rom[a]-1)&255;rom[0x14d]=h;rom[0x14e]=rom[0x14f]=0;let sum=rom.reduce((a,b)=>a+b,0)&65535;rom.writeUInt16BE(sum,0x14e);}
 const symbols=Object.fromEntries([...fs.readFileSync(process.env.POCKET_TEST_NOI||path.join(root,'build/pocket-daw.noi'),'utf8').matchAll(/^DEF (\S+) (0x[0-9A-Fa-f]+)$/gm)].map(m=>[m[1],Number(m[2])]));
 const kernel=["pcmDecode","pcmMix"].includes(process.argv[3])?require("./pcm_kernel.cjs")(root,rom,symbols,process.argv[3]==="pcmDecode"):null;
 // Invoke trigger(2, 0) in an isolated ROM buffer with PCM in flight.
 // SDCC passes channel in A and note in E. Sentinel proves the call returned.
 if(["pcmReject","hatReject"].includes(process.argv[3])){
   const bytes=[0xf3,0x31,0xfc,0xdf];
   const put=(addr,value)=>bytes.push(0x3e,value,0xea,addr&255,addr>>8);
   put(symbols._project+1027+8,3);
   put(symbols._pcm_active+2,1);put(symbols._pcm_was_active,1);
   put(symbols._pan+2,1);put(0xff26,128);put(0xff1a,128);put(0xff25,0xff);
   const hat=process.argv[3]==="hatReject";
   if(hat){
     put(symbols.__cpu,1);put(symbols._playing,0);
     put(symbols._project+1058,0);put(symbols._project+1032,15);
     put(symbols._project+1035,5);put(symbols._pcm_kind+2,1);
   }
   bytes.push(0x1e,hat?25:0,0x3e,2,0xcd,symbols._trigger&255,symbols._trigger>>8);
   put(0xc000,0x55);bytes.push(0x18,0xfe);
   rom.set([0xc3,0x50,1],0x100);rom.set(bytes,0x150);
 }
 const p=M._malloc(rom.length);M.HEAPU8.set(rom,p);
 let e=M._emulator_new_simple(p,rom.length,44100,2048);assert(e,'Emulator creation');
 const joypad=M._joypad_new();M._emulator_set_default_joypad_callback(e,joypad);
 const read=a=>{
   if(a>=0x8000&&a<0xA000){let bank=M._emulator_read_mem(e,0xFF4F)&1;M._emulator_write_mem(e,0xFF4F,0);let value=M._emulator_read_mem(e,a);M._emulator_write_mem(e,0xFF4F,bank);return value;}
   return M._emulator_read_mem(e,a);
 };
 function frames(n){for(let i=0;i<n;i++){let target=M._emulator_get_ticks_f64(e)+70224;let guard=0;while(M._emulator_get_ticks_f64(e)<target){let result;try{result=M._emulator_run_until_f64(e,target)}catch(err){console.log("pc",M._emulator_get_PC(e).toString(16),"bus",state("bus"),"frame",i);throw err}assert(!(result&24),'Emulator stopped at PC '+M._emulator_get_PC(e).toString(16));if(++guard>100)throw Error('Emulator stalled');}}}
 if(process.argv[3]==="pool38"){
   frames(60);let captured=false;
   for(let i=0;i<16000&&!read(symbols._status);i+=20){
     frames(20);
     if(!captured&&read(symbols._stage)===2){
       const data=Buffer.alloc(10240);
       for(let b=5;b<=6;b++){
         write(0x4000,b);
         for(let j=0;j<5120;j++)data[5120*(b-5)+j]=read(0xa000+j);
       }
       write(0x4000,6);
       fs.writeFileSync(path.join(root,"build","stream-"+process.argv[2]+".bin"),data);
       captured=true;
     }
   }
   assert(captured);
   console.log("pool38",dmg?"DMG":"GBC","status",read(symbols._status),"stage",read(symbols._stage),"slot",read(symbols._slot));
   assert.equal(read(symbols._status),99);return;
 }
 let audioFrames=0;function press(button,n=12){audioFrames=0;M['_set_joyp_'+button](e,1);for(let i=0;i<n;i++){frames(1);if(read(0xff26)&4)audioFrames++;}M['_set_joyp_'+button](e,0);for(let i=0;i<55;i++){frames(1);if(read(0xff26)&4)audioFrames++;}}
 function combo(buttons){buttons.forEach(b=>M['_set_joyp_'+b](e,1));frames(12);buttons.forEach(b=>M['_set_joyp_'+b](e,0));frames(24);}
 function readable(){let guard=0;while((read(0xFF41)&3)===3){M._emulator_run_until_f64(e,M._emulator_get_ticks_f64(e)+64);assert(++guard<100,'VRAM wait');}}
 // At the last OAM-search dot binjgb may already return 0xff for VRAM.
 // Inspect graphics in HBlank/VBlank, including on double-speed CGB.
 function blanking(){
   let guard=0;
   while(read(0xff41)&2){
     M._emulator_run_until_f64(e,M._emulator_get_ticks_f64(e)+32);
     assert(++guard<24,"blanking interval timeout");
   }
 }
 function text(x,y,n){
   // An exact frame advance can keep the LCD at the same blocked transfer dot.
   for(let tries=0;tries<8;tries++){
     readable();
     const ids=Array.from({length:n},(_,i)=>read(0x9800+y*32+x+i));
     if(ids.some(v=>v!==255))return ids.map(v=>{
       const flat=y>=14&&v>=160&&v<224&&process.argv.includes("cgb");
       if(flat&&v>=164&&v<=167)v-=99;
       else if(flat)v-=160;
       return v>=65&&v<=68?"\u2190\u2192\u2191\u2193"[v-65]:String.fromCharCode(32+v);
     }).join("");
     M._emulator_run_until_f64(e,M._emulator_get_ticks_f64(e)+128);
   }
   throw Error("Unreadable tile map at "+x+","+y);
 }
 function expectText(x,y,expected){for(let i=0;i<150;i++){if(text(x,y,expected.length)===expected)return;frames(3);}assert.equal(text(x,y,expected.length),expected);}
 function capture(name){let ptr=M._get_frame_buffer_ptr(e),size=M._get_frame_buffer_size(e);fs.writeFileSync(path.join(process.env.POCKET_PREVIEWS||path.join(root,'previews'),name+(dmg?'-dmg':'')+'.rgba'),M.HEAPU8.slice(ptr,ptr+size));}
 const projectAddress=symbols._project;
 function state(name){return read(symbols['_'+name]);}
 function back(){press('B');expectText(0,1,'CHANNEL RACK');}
 function checksum(data){let sum=0x1234;for(const value of data)sum=(((sum<<1)|(sum>>>15))^value)&65535;return sum;}
 const useSong=["backCache","rackDelta","rackClock","pulseScroll","pulseArt","loadStay","browserClock","menuClock","compose35","editClock","oscTiming","editTiming","monitor","follow","meterTiming","playlistTiming","quickBack","engineer","engineerBoot","guideMode","navAudio","stepClock"].some(x=>process.argv.includes(x));
 if(useSong||["showcase","readPlaylist","songList","breaks","emptySav","banks38","migrated38"].some(x=>process.argv.includes(x))){
   const raw=(process.env.POCKET_V10==="1"||process.argv.includes("migrated38"))?fs.readFileSync(process.env.CONVERTED38||path.join(root,"build/migrate38.sav")):process.argv.includes("readPlaylist")?fs.readFileSync(path.join(root,"build/Reordered.sav")):(process.argv.includes("emptySav")||process.argv.includes("banks38"))?Buffer.alloc(131072):fs.readFileSync(path.join(root,"Pocket-DAW-Playlist.sav"));
   if(process.argv.includes("engineerBoot"))raw.set([81,0,151],15*8192);
   write(0,10);
   for(let b=0;b<16;b++){write(0x4000,b);for(let j=0;j<8192;j++)write(0xa000+j,raw[b*8192+j]);}
   write(0x4000,0);
 }
 const fixture=path.join(root,"build","compat-"+process.argv[2]+".sav");
 if(process.argv[3]==="compatRead"){
   const raw=fs.readFileSync(fixture);assert.equal(raw.length,131072);
   write(0,10);
   for(let b=0;b<16;b++){write(0x4000,b);for(let j=0;j<8192;j++)write(0xa000+j,raw[b*8192+j]);}
   write(0x4000,0);
 }
 if(["pcmReject","hatReject"].includes(process.argv[3])){
   frames(3);assert.equal(read(0xc000),0x55);
   assert.equal(read(symbols._pcm_active+2),1);
   assert.equal(read(symbols._pcm_was_active),1);
   if(process.argv[3]==="hatReject")assert.equal(read(symbols._pcm_kind+2),1);
   assert.equal(read(0xff1a)&128,128);assert.equal(read(0xff25),255);
   console.log("PASS rejected note preserves PCM, DAC and stereo routing");return;
 }
 if(kernel)return kernel(read,write,frames);
 if(process.argv.includes("bootMotion")){
   for(let f=0;f<210;f++){frames(1);if(f%4===0)capture("title"+f);}
   console.log("PASS title sampled");return;
 }
 frames(130);capture("emulated-start");assert.equal(state('sound_events'),0);
 const wormKeys=["up","up","down","down","left","right","left","right"];
 if(process.argv.includes("wormTitle")){
   wormKeys.forEach(b=>press(b,5));frames(150);assert.equal(state("nav"),15);
   for(let i=0;i<3&&state("nav")===15;i++)press("B");assert.equal(state("nav"),3);console.log("PASS title shortcut");return;
 }
 press('start');if(process.env.POCKET_V10==="1"||["banks38","migrated38"].includes(process.argv[3]))for(let f=0;f<400&&audioFrames<5;f++){frames(1);if(read(0xff26)&4)audioFrames++;}assert.equal(state('sound_events'),1);assert(audioFrames>3,'startup wave active');
 frames(90);
 const check=(name,n)=>assert.equal(state(name),n,name+" at "+text(2,3,14));
 const snap=n=>{frames(15);capture(n)};
 const go=(b,n=1)=>{while(n--)press(b)};
 const bar=n=>{for(let back=0;back<6&&([5,7,9,12].includes(state("nav"))||state("studio"));back++)press("B");if(state("nav")!==1)press("select");check("nav",1);while(state("icon")!=n)press("right");press("A")};
 const hold=()=>press('A',42);

 function write(a,v){M._emulator_write_mem(e,a,v);}
 function finishSetup(){check("nav",19);expectText(1,1,"SONG SETUP");press("A");check("nav",0);}
 // The default empty project has just a kick. Exercise timing and drum rows on a populated song.
 if(useSong){go("down",2);press("A");check("nav",22);press("A");if(process.env.POCKET_V10==="1")frames(180);finishSetup();}
 if(process.argv[3]==="compose35"){
   const beat=()=>{
     if(dmg)return;
     const group=state("cursor")>>2;
     for(let i=0;i<4;i++)assert.equal(read(symbols._attributes+63+4*i)===9,i===group,"beat "+i);
   };
   snap("rack");press("right");check("zone",1);beat();
   go("right",4);beat();snap("grid");go("left",4);
   press("A");check("page",1);snap("piano");press("right");snap("note");
   press("B");go("down",3);if(!state("zone"))press("right");press("A");check("page",7);
   for(let i=0;i<16;i++){
     if(i)press("right");
     const step=state("cursor");
     expectText(0,3,String(step+1).padStart(2,"0"));beat();
     if(i===5)snap("drums");
   }
   const selected=String(state("cursor")+1).padStart(2,"0");
   press("start");check("playing",1);
   const endSteps=new Set();
   for(let f=0;f<360&&endSteps.size<2;f++){
     frames(1);
     const step=state("play_step");
     if((step===14||step===15)&&!state("dirty")&&text(3+step,3,1).charCodeAt(0)===129){
       expectText(0,3,selected);endSteps.add(step);
     }
   }
   assert.equal(endSteps.size,2,"last two playhead positions");
   press("start");check("playing",0);
   bar(3);check("page",2);expectText(9,16,"HOLD A:CLIP");snap("playlist");
   console.log("PASS composition beat focus and step readout");return;
 }
 if(process.argv[3]==="mapCheck"){
   press("down");press("A");press("A");finishSetup();
   function verify(view){
     frames(10);blanking();
     for(let i=0;i<360;i++){
       const value=read(0x9800+32*Math.floor(i/20)+i%20);
       assert.equal(value,read(symbols._screen+i),view+" map cell "+i);
     }
     capture("map-"+view);
     console.log("PASS map",view);
   }
   verify("rack");press("select");verify("windows");press("right");verify("browser icon");press("left");press("up");verify("tempo");press("down");verify("back");press("B");verify("rack again");
   bar(2);verify("piano");bar(3);verify("playlist");bar(4);verify("mixer");press("B");bar(7);verify("settings");return;
 }
 if(process.argv[3]==="pulseScroll"){
   if(process.argv[4]==="live")press("start");
   bar(1);check("nav",7);
   const start=Number(text(15,2,2));
   for(let i=1;i<=19;i++){
     press("down");frames(40);
     expectText(15,2,String((start-1+i)%19+1).padStart(2,"0"));
     capture("scroll-"+process.argv[4]+"-"+i);
   }
   console.log("PASS pulseScroll");return;
 }
 if(process.argv[3]==="pulseArt"){
   bar(1);check("nav",7);
   for(let i=0;i<7;i++){
     if(i)press("down");
     frames(35);
     capture("pulse-art-"+i);
   }
   console.log("PASS pulseArt");return;
 }
 const profile=process.env.POCKET_PHASES?require("./workflow_profile.cjs")(M,e,state,symbols,rom):null;
 if(process.argv[3]==="browserClock"){
   press("start");bar(1);check("nav",7);
   const now=()=>M._emulator_get_ticks_f64(e),samples=[];
   const sweep=process.argv.includes("--sweep");
   for(let i=0;i<(sweep?38:16);i++){
     const set=M["_set_joyp_"+((sweep?i>=19:i%2)?"up":"down")],cell=0x9800+32*2+16;
     const old=text(16,2,1).charCodeAt(0)-32,t=now();let first=0,done=0;profile?.reset();
     set(e,1);
     while(now()-t<70224*40){
       if(now()-t>=70224*3)set(e,0);
       assert(!(M._emulator_run_until_f64(e,now()+512)&24));
       if(!done)profile?.sample();
       if(!first&&(read(0xff41)&3)!==3&&read(cell)!==old)first=now()-t;
       if(first&&!done&&!state("dirty")&&state("bus")===1){done=now()-t;profile?.end("browser");}
     }
     assert(done,"browser edge "+i);samples.push([first/4194.304,done/4194.304]);
   }
   check("playing",1);console.log("PASS browserClock",process.argv[2],...[0,1].map(i=>Math.max(...samples.map(v=>v[i])).toFixed(2)));return;
 }
 if(process.argv[3]==="loadStay"){
   const ch=Number(process.argv[4]);
   press("start");check("playing",1);
   go("down",ch);bar(1);check("nav",7);
   const inst=projectAddress+1024+4*ch;
   const before=Array.from({length:1024},(_,i)=>read(projectAddress+i));
   const bank=text(3,2,9);
   for(let i=0;i<3;i++){
     press("down");const pos=text(15,2,2);
     combo(["A","left"]);check("nav",7);check("studio",0);check("playing",1);
     expectText(3,2,bank);expectText(15,2,pos);
     if(ch<2)assert.equal(read(inst+1),[0,1,1,2,2,2,3,2][Number(pos)-1]);
     else if(bank.includes("808"))assert.equal(read(projectAddress+1048),Number(pos)-1);
     assert.deepEqual(Array.from({length:1024},(_,j)=>read(projectAddress+j)),before);
   }
   press("B");assert.notEqual(state("nav"),7);
   console.log("PASS loadStay",ch,bank);return;
 }
 if(process.argv[3]==="backCache"&&process.argv.includes("--cross-bar")){
   const project=()=>Buffer.from(Array.from({length:1143},(_,j)=>read(projectAddress+j)));
   const original=project();press("start");check("playing",1);check("song_mode",1);
   const early=process.argv.includes("--early");let prepared=0,hits=0,compared=0;
   for(let i=0;i<8;i++){
     press("select");check("nav",1);const initial=state("song_pos");
     for(let f=0;f<220&&state("song_pos")===initial;f++)frames(1);
     assert.notEqual(state("song_pos"),initial);frames(early?0:15);
     const pos=state("song_pos");
     if(state("rack_cache_state")===7+5*pos)prepared++;
     M._set_joyp_B(e,1);frames(5);M._set_joyp_B(e,0);frames(13);check("nav",0);check("dirty",0);
     if(!state("rack_restore"))continue;
     hits++;
     const body=()=>["screen",...(dmg?[]:["attributes"])].flatMap(id=>Array.from({length:320},(_,j)=>[49,109,169,229].includes(j)?0:read(symbols["_"+id]+40+j)));
     const before=body();write(symbols._dirty,1);frames(18);
     if(pos===state("song_pos")&&!state("dirty")){
       const after=body();const delta=before.flatMap((v,j)=>v===after[j]?[]:[[j,v,after[j]]]);
       assert(!delta.length,"stale rows "+JSON.stringify(delta.slice(0,12)));compared++;
     }
   }
   assert(original.equals(project()));assert((early?prepared<8:prepared===8)&&compared===8,JSON.stringify({prepared,hits,compared}));
   console.log("PASS cross-bar",prepared,hits,compared);return;
 }
 if(process.argv[3]==="backCache"){
   if(!process.argv.includes("--paused")){press("start");check("playing",1);}
   const guard=symbols.s__HEAP;
   for(let i=0;i<128;i++)write(guard+i,165);
   let hits=0;
   for(let i=0;i<12;i++){
     if(i===4)press("down");
     if(i===8)press("right");
     press("select");check("nav",1);
     if(i%2){press("up");check("nav",2);press("right");press("left");}
     press("B");if(state("nav")===1)press("B");check("nav",0);check("page",0);
     if(!state("rack_restore"))continue;
     hits++;
     const body=()=>[...["screen",...(dmg?[]:["attributes"])].flatMap(id=>Array.from({length:360},(_,j)=>{
       const n=read(symbols["_"+id]+j);
       if([89,149,209,269].includes(j))return 0;
       if(id==="screen"&&[103,163,223,283].some(k=>j>=k&&j<k+16))return n===99?97:n===98?((j%60-43)&4?105:96):n;
       return n;
     }))];
     const before=body(),pos=state("song_pos"),pat=state("pattern");
     write(symbols._dirty,1);frames(16);check("dirty",0);
     if(pos===state("song_pos")&&pat===state("pattern")){
       const after=body(),diff=before.map((n,j)=>[j,n,after[j]]).filter(v=>v[1]!==v[2]);
       assert(!diff.length,"cache "+i+" mismatches "+JSON.stringify(diff.slice(0,12)));
     }
   }
   for(let i=0;i<128;i++)assert.equal(read(guard+i),165);
   // A tempo edit is safe, a different pattern must discard the snapshot.
   press("select");check("nav",1);press("up");check("nav",2);
   press("up");press("up");check("field",2);
   const p0=state("pattern");
   press(p0===7?"left":"right");assert.notEqual(state("pattern"),p0);
   press("B");if(state("nav")===1)press("B");check("nav",0);
   check("rack_restore",0);
   assert(hits>=4,"too few restores "+hits);console.log("PASS backCache",hits);return;
 }
 if(process.argv[3]==="rackDelta"){
   let i=0;
   function inspect(key){
     press(key);frames(24);blanking();
     for(let j=0;j<360;j++)assert.equal(read(0x9800+32*Math.floor(j/20)+j%20),read(symbols._screen+j),"tile "+j+" action "+i);
     capture("delta-"+(i++));
   }
   for(let j=0;j<4;j++){
     inspect("down");inspect("right");go("right",3);inspect("right");inspect("left");inspect("B");
   }
   for(const k of ["select","up","right","left","up","right","left","up","right","left","down","B"])inspect(k);
   console.log("PASS rackDelta",i);return;
 }

const status=()=>[state("nav"),state("studio"),state("tab"),state("playing"),read(0xbff4),read(0xbff5),read(0xbff7),read(0xbff8)];
const fx=process.argv.includes("fx"), stopped=process.argv.includes("stop");
if(process.argv.includes("ui")){
 press("select");go("down",7);press("A");check("nav",12);
 go("down",7);check("choice",8);press("right");assert.equal(read(0xbff4),1);press("right");assert.equal(read(0xbff4),2);
 press("left");check("choice",8);press("B");if(state("nav"))press("B");check("nav",0);
}else write(0xbff4,1);
if(fx)write(projectAddress+1035,3);
if(!stopped)press("start");
for(let j=0;j<3;j++){
 if(fx){if(!j)go("down",2);press("A");go("down",3);press("A");}else press("left");
 console.log("enter",status());check("playing",0);assert(read(0xbff5));
 const snap=()=>["song_pos","play_step","pattern","cursor","phase"].map(state);
 const before=snap();press("start");assert(read(0xbff7));frames(90);assert.deepEqual(before,snap());
 if(!fx){press("select");check("mod_page",4);press("B");assert(read(0xbff5));}
 press("start");assert.equal(read(0xbff7),0);press("B");console.log("leave",status());assert.equal(read(0xbff5),0);check("playing",+!stopped);
 if(fx&&state("nav"))press("B");
}
console.log("PASS solo");
})().catch(err=>{console.error(err);process.exitCode=1});
