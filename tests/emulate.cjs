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
 if(["menuClock","rackClock"].includes(process.argv[3])){
   press("start");check("playing",1);
   if(process.argv.includes("--pinned")){press("down");press("up");}
   const now=()=>M._emulator_get_ticks_f64(e), results={};
   function edge(key,row,col,value,label){
     const start=now(),set=M["_set_joyp_"+key],addr=0x9800+32*row+col;
     let seen=false,settled=false;profile?.reset();
     set(e,1);
     while(now()-start<70224*15+17777){
       if(now()-start>70224*(key==="select"?1:4))set(e,0);
       assert(!(M._emulator_run_until_f64(e,now()+512)&24));
       if(!settled)profile?.sample();
       if(!seen&&(read(0xff41)&3)!==3&&read(addr)===value){
         (results[label]??=[]).push((now()-start)/4194.304);seen=true;
       }
       if(seen&&!settled&&!state("dirty")&&state("bus")===1){
         (results[label+"-settled"]??=[]).push((now()-start)/4194.304);settled=true;profile?.end(label);
       }
     }
     if(process.argv.includes("--trace")&&label==="rack")console.log("cache",state("rack_restore"),results["rack-settled"].at(-1).toFixed(2));assert(settled,label+" did not settle "+JSON.stringify({seen,nav:state("nav"),dirty:state("dirty"),bus:state("bus"),count:results.open?.length,cell:read(addr)} ));assert(seen,label+" missing at "+addr+" got "+read(addr));
   }
   if(process.argv[3]==="rackClock"){
     press("down");press("up");
     for(let i=0;i<12;i++){
       edge("down",7,0,30,"lane");edge("up",4,0,30,"lane");
     }
     press("right");
     for(let i=0;i<12;i++){
       edge("right",2,19,18,"step");edge("left",2,19,17,"step");
     }
     press("B");press("select");press("up");
     const bpm=read(projectAddress+1057);
     for(let i=0;i<12;i++){
       edge("right",5,14,16+(bpm+1)%10,"bpm");edge("left",5,14,16+bpm%10,"bpm");
     }
   }else for(let i=0;i<16;i++){
     edge("select",4,4,35,"open");
     edge("right",5,0,30,"move");
     edge("left",4,0,30,"move");
     edge("up",5,2,52,"tempo");
     edge("down",4,4,35,"return");
     edge("B",2,0,35,"rack");
   }
   check("playing",1);
   for(const [label,v] of Object.entries(results))console.log("PASS",process.argv[2],label,"max",Math.max(...v).toFixed(2));
   return;
 }
 if(process.argv[3]==="editClock"){
   const verify=process.env.POCKET_STREAM38==="1"&&require("./fixture38.cjs")({write,read,symbols,projectAddress,model:process.argv[2]});
   require("./edit_clock.cjs")({M,e,profile,press,go,bar,read,write,state,check,projectAddress});if(verify)verify();return;
 }
 if(process.argv[3]==="stepClock"){
   require("./step_clock.cjs")({M,e,press,go,bar,frames,read,write,state,check,projectAddress,symbols});return;
 }
 if(process.argv[3]==="dmgBands"){
   assert(dmg);
   require("./dmg_bands.cjs")({M,e,press,frames,read,write,state,check,finishSetup,projectAddress,symbols});return;
 }
 if(process.argv[3]==="designerLive"){
   // Edit four controls in bursts, then make one isolated undoable change.
   // A continuous PCM loop makes a transport mute audible even when editing PU1/PU2.
   const env=process.argv[4]!=="osc",ch=Number(process.argv[5]||0),bpm=150,p=projectAddress;
   const dry=process.argv.includes("dry"); // baseline closes history without undo/redo
   assert([0,1,2].includes(ch));
   press("down");press("A");press("A");finishSetup();
   write(p+1035,3);write(p+1048,0);write(p+1056,1);write(p+1057,bpm);write(symbols._song_mode,1);
   for(let c=0;c<4;c++)write(p+1075+8*c,0);
   for(const j of [0,4,8,12]){
     write(p+32+j,13);write(p+544+j,4);
     if(ch<2){write(p+16*ch+j,37);write(p+512+16*ch+j,4);}
   }
   const probe=process.argv.includes("--pcm-probe");
   let peakDelta=0,deltaEnergy=0;
   if(probe)for(const voice of [0,1,3])M._set_audio_channel_mute(e,voice,1);
   const pattern=()=>Buffer.from(Array.from({length:1143},(_,i)=>read(p+i))),before=pattern();
   go("down",ch);press("left");check("tab",12);check("staff",ch);
   if(env)press("select");check("mod_page",env?4:0);go("down",env?1:3);
   const guard=symbols.s__HEAP;
   for(let i=0;i<96;i++)write(guard+i,0xa5);
   press("start");check("playing",1);
   let displayLag=null,finalAt=0,f=0,steps=0,late=0,skips=0,prev=state("play_step"),last=0,longest=0,worst="",phase="",
     blocks=0,sample=-1,flat=0,maxFlat=0,off=0,maxOff=0,cut="";
   const amp=new Set(),values=[],gaps={};
   function listen(n){
     for(let i=0;i<n;i++){
       f++;
       const goal=M._emulator_get_ticks_f64(e)+70224;
       while(M._emulator_get_ticks_f64(e)<goal){
         const ev=M._emulator_run_until_f64(e,goal);assert(!(ev&24),"CPU stopped");

         if((ev&1)&&phase==="final"&&displayLag===null){
           const x=env?16:15,y=env?13:15;
           if(read(0x9800+y*32+x)===16&&read(0x9800+y*32+x+1)===24)displayLag=f-finalAt;
         }
         if(ev&2){
           const a=M._get_audio_buffer_ptr(e),buf=M.HEAPU8;blocks++;
           for(let j=a;j<a+4096;j+=2){
             const pair=buf[j]+(buf[j+1]<<8);
             if(probe&&phase==="probe"){
               const delta=Math.max(Math.abs(buf[j]-(sample&255)),Math.abs(buf[j+1]-(sample>>8)));
               peakDelta=Math.max(peakDelta,delta);deltaEnergy+=delta*delta;
             }
             flat=sample===pair?flat+1:0;maxFlat=Math.max(maxFlat,flat);sample=pair;
           }
         }
       }
       assert.equal(state("playing"),1);
       if(read(symbols._pcm_active+2))off=0;
       else if(++off>maxOff){maxOff=off;cut=phase;}
       if(state("env_active")&(1<<ch))amp.add(ch===2?read(symbols._pcm_gain+2):read(ch?0xff17:0xff12)>>4);
       const step=state("play_step");
       if(step<16&&prev!==step){
         const n=(step-prev+16)%16;skips+=n-1;steps+=n;prev=step;
         if(last)gaps[phase]=Math.max(gaps[phase]||0,f-last);
         if(last&&f-last>longest){longest=f-last;worst=phase;}
         if(last&&f-last>9)late++;last=f;
       }
     }
   }
   function tap(b,period=32,hold=5){
     M["_set_joyp_"+b](e,1);listen(hold);M["_set_joyp_"+b](e,0);listen(period-hold);
   }
   function inspect(){
     const a=Array.from({length:4},(_,i)=>text(16,10+i,2));values.push(a.join("-"));
   }
   if(probe){
     assert(env&&ch===0);
     phase="warmup";listen(90);
     phase="probe";maxOff=maxFlat=longest=late=skips=steps=blocks=0;flat=0;
     const idle=process.argv.includes("--idle");
     for(let i=0;i<32;i++){
       for(const key of ["right","left"]){
         if(idle)listen(32);else tap(key);
         // This fixture plays PCM on channel 2 only. The scope reads all
         // four blocks, including the silent ones, after every retrigger.
         for(const v of [0,1,3])for(let j=0;j<16;j++)
           assert.equal(read(symbols._pcm_blocks+16*v+j),0x88,"stale PCM "+v+"/"+j);
         expectText(16,10,!idle&&key==="right"?"01":"00");
       }
     }
     console.log(JSON.stringify({model:process.argv[2],idle,blocks,steps,skips,late,longest,maxOff,peakDelta,rmsDelta:Math.sqrt(deltaEnergy/(blocks*2048)),flatMs:+(maxFlat/44.1).toFixed(2)}));
     assert(blocks>700&&steps>330&&skips===0&&maxOff<=2&&maxFlat<44.1*(dmg?45:28));
     console.log("PASS isolated PCM");return;
   }
   const soak=process.argv.includes("--soak");
   if(soak){
     // Ten minutes of ADSR editing over continuous PCM. Paired moves
     // restore the attack before testing the four-row change and undo.
     assert(env&&!dry&&ch===0);
     phase="soak";
     for(let i=0;i<300;i++){
       tap("right",60);expectText(16,10,"01");
       tap("left",60);expectText(16,10,"00");
     }
     console.log("SOAK",JSON.stringify({frames:f,steps,skips,longest,maxOff,maxFlat}));
   }
   phase="edit";
   for(let i=0;i<4;i++){
     if(i)tap("down");
     for(let n=0;n<4;n++)tap(i===2?"left":"right",12);
     listen(80);
   }
   phase="final";finalAt=f;tap("right",120);const display=text(env?16:15,env?13:15,2);
   phase="exit";if(env)tap("B",60);tap("B",60);check("studio",0);check("nav",0);
   function reopen(){
     tap("left",60);tap("select",100);check("mod_page",4);inspect();tap("B",60);tap("B",60);
   }
   phase="read";reopen();
   for(const key of ["left","right"]){
     phase="menu";tap("select",108,65);phase=key==="left"?"undo":"redo";
     tap(dry?"B":key,100);check("nav",0);check("studio",0);
     phase="read";reopen();
   }
   const stats={env,ch,dry,f,steps,skips,late,longest,worst,blocks,maxOff,cut,flatMs:Math.round(maxFlat/44.1),levels:amp.size,display,displayLag,values,gaps};
   console.log(JSON.stringify(stats));assert(before.equals(pattern()),"editing ADSR changed notes");
   assert.equal(display,"08","release display stale");assert(displayLag!==null&&displayLag<=(dmg?8:5),"release digit lag");
   const edited="04-07-06-08";
   assert.deepEqual(values,[edited,dry?edited:"04-07-06-07",edited],"ADSR edits / undo / redo");
   assert(amp.size>=4,"no audible envelope modulation");
   assert(Math.abs(steps-f*70224*bpm/(4194304*15))<3,"transport drift");
   assert.equal(skips,0,"step missing at video frame resolution");
   assert(longest<=(dmg?15:11),"late sequencer");
   assert(blocks>680&&maxOff<=2&&stats.flatMs<=(dmg?45:28),"PCM gap during "+cut);
   for(let i=0;i<96;i++)assert.equal(read(guard+i),0xa5,"designer stack guard "+i);
   if(soak){
     press("start");check("playing",0);
     bar(5);press("down");press("A");check("message",1);
     write(p,0); // Prove the saved note is actually read back.
     press("down");press("A");check("nav",22);press("A");check("message",2);
     assert(before.subarray(0,1024).equals(pattern().subarray(0,1024)),"notes after soak and reload");
     press("B");check("page",0);check("nav",0);
     press("left");check("tab",12);press("select");check("mod_page",4);
     inspect();assert.equal(values.at(-1),edited,"ADSR after reload");
     console.log("PASS 600 live changes, undo/redo, save and reload");
   }
   console.log("PASS live ADSR",ch,env?"ENV":"OSC",dry?"baseline":"history");return;
 }
 if(process.argv[3]==="navStress7"){
   // Fixed 24-second route. Only the bass plays, so silence cannot hide behind
   // another voice. Four contiguous low 808s avoid natural tail gaps.
   const mode=process.argv[4]||"route",bpm=Number(process.argv[5]||150),p=projectAddress;
   assert(["route","osc","idle"].includes(mode)&&[150,240].includes(bpm));
   press("down");press("A");press("A");finishSetup();
   write(p+1035,3);write(p+1048,0);write(p+1056,1);write(p+1057,bpm);write(symbols._song_mode,1);
   for(let ch=0;ch<4;ch++)write(p+1075+8*ch,0);
   for(const j of [0,4,8,12]){write(p+32+j,13);write(p+544+j,4);}
   const project=()=>Buffer.from(Array.from({length:1143},(_,i)=>read(p+i))),before=project();
   const route=("down down A down down down A B B left B up up "+
     "select right A down up B right A B right A B right A B right right A B right right right A").split(" ");
   const seq=mode==="osc"?["down","down",...Array(35).fill(["left","B"]).flat()]:route;
   // Exercise two complete trips, wrapping from Monitor through Settings and More to Rack.
   const framesRun=mode==="route"?route.length*40:1440,gaps=[],views=new Map(),audio=process.env.POCKET_NAV_AUDIO?[]:null;
   press("start");check("playing",1);
   let last=0,step=state("play_step"),skips=0,pcm=0,off=0,maxOff=0,sample=-1,flat=0,maxFlat=0,blocks=0;
   let longest=0,worst="",missed=[];
   for(let f=1;f<=framesRun;f++){
     const at=(f-1)%20,b=seq[Math.floor((f-1)/20)%seq.length];
     if(mode!=="idle"&&(at===0||at===5))M["_set_joyp_"+b](e,at===0?1:0);
     const goal=M._emulator_get_ticks_f64(e)+70224;
     while(M._emulator_get_ticks_f64(e)<goal){
       const ev=M._emulator_run_until_f64(e,goal);assert(!(ev&24),"CPU stopped");
       if(ev&2){
         const a=M._get_audio_buffer_ptr(e),buf=M.HEAPU8;blocks++;
         if(audio)audio.push(Buffer.from(buf.subarray(a,a+4096)));
         for(let j=a;j<a+4096;j+=2){
           const pair=buf[j]+(buf[j+1]<<8);
           flat=sample===pair?flat+1:0;maxFlat=Math.max(maxFlat,flat);sample=pair;
         }
       }
     }
     assert.equal(state("playing"),1);
     const nav=state("nav"),view=state("studio")?"OSC":nav===6&&state("mixpage")===2?"FX":nav+"/"+state("page");
     if(read(symbols._pcm_active+2)){views.set(view,(views.get(view)||0)+1);pcm++;off=0;}
     else maxOff=Math.max(maxOff,++off);
     const next=state("play_step");
     if(next<16&&next!==step){
       const skip=((next-step+16)%16)-1;
       if(skip)missed.push([f,view,step,next]);
       if(last){gaps.push(f-last);if(f-last>longest){longest=f-last;worst=view;}}
       skips+=skip;step=next;last=f;
     }
   }
   if(audio)fs.writeFileSync(process.env.POCKET_NAV_AUDIO,Buffer.concat(audio));
   const flatMs=Math.round(maxFlat/44.1),steps=gaps.length+1;
   const stats={mode,bpm,steps,skips,longest,worst,late:gaps.filter(g=>g>9).length,
     pcm,maxOff,flatMs,blocks,views:[...views],missed:missed.slice(0,6)};
   const report=JSON.stringify(stats);console.log(report);
   frames(90);assert(before.equals(project()),"navigation modified the project");
   check("nav",0);check("page",0);check("studio",0);check("track",mode==="osc"?2:0);
   if(mode==="route")for(const v of ["5/0","FX","OSC","7/0","0/1","0/2","6/0","16/0"])
     assert(views.get(v)>=8,"screen never active with PCM: "+v);
   if(mode==="osc")assert(views.get("OSC")>400);
   assert(blocks>490&&pcm>framesRun*.9&&maxOff<=2&&flatMs<=(dmg?38:24),"PCM continuity");
   assert.equal(skips,0,"step missing at video frame resolution");
   assert(Math.abs(steps-Math.round(framesRun*70224*bpm/15/4194304))<=2,"transport drift");
   assert(longest<=(mode==="idle"?8:dmg?18:12),"late sequencer during navigation");
   console.log("PASS navStress7",report);return;
 }
 if(process.argv[3]==="navAudio"){
   const mode=process.argv[4]||"rack";
   const seq=mode==="bassFxOpen"?["A","B"]:mode==="windows"?["select","right","right","left","left","B"]:
     ["env","lfo"].includes(mode)?["down","down","up","up"]:
     mode==="curve"?["left","left","right","right"]:
     mode==="switch"?["select","right","right","A","B"]:
     ["playlist","mixer","piano"].includes(mode)?["right","right","left","left"]:
     ["down","down","down","up","up","up"];
   if(mode==="bassFxOpen"){
     write(projectAddress+1035,3);go("down",2);press("A");check("nav",5);go("down",3);
   }
   if(mode==="env"){
     press("A");go("down",2);press("A");check("tab",12);press("select");check("mod_page",4);
   }
   if(mode==="curve"||mode==="lfo"){
     press("A");go("down",7);press("A");check("nav",31);
     if(mode==="lfo")go("down",2);
     press("A");
   }
   const initialView=[state("nav"),state("studio"),state("tab"),state("mod_page")];
   if(mode==="playlist")bar(3);
   if(mode==="browser"){bar(1);check("nav",7);}
   if(mode==="bassBrowse"){go("down",2);bar(1);check("nav",7);}
   if(mode==="kitBrowse"){go("down",3);bar(1);check("nav",7);}
   if(mode==="mixer"){bar(4);check("nav",6);}
   if(mode==="piano"){bar(2);check("page",1);}
   if(mode==="drums"){go("down",3);press("right");press("A");check("page",7);}
   if(mode==="loop")write(symbols._song_mode,0);
   // Playlist always starts in SONG. Repeat only bar one in all views.
   if(process.argv.includes("--loop"))write(projectAddress+1056,1);
   const song=()=>Buffer.from(Array.from({length:1143},(_,j)=>read(projectAddress+j)));
   const before=song(),gaps=[],views=new Set(),guard=symbols.s__HEAP;
   const captureAudio=process.env.POCKET_NAV_AUDIO?[]:null;
   for(let i=0;i<32;i++)write(guard+i,0xa5);
   press("start");check("playing",1);
   let last=0,prev=state("play_step"),skips=0,quiet=0,maxQuiet=0,blocks=0,changes=0;
   const cycles=Number(process.env.POCKET_NAV_CYCLES||1);
   assert(Number.isSafeInteger(cycles)&&cycles>=1&&cycles<=100);
   for(let f=0;f<1440*cycles;f++){
     const key=seq[Math.floor(f/24)%seq.length];
     if(mode!=="idle"&&(f%24===0||f%24===5))M["_set_joyp_"+key](e,f%24===0?1:0);
     const goal=M._emulator_get_ticks_f64(e)+70224;
     while(M._emulator_get_ticks_f64(e)<goal){
       const ev=M._emulator_run_until_f64(e,goal);assert(!(ev&24));
       if(ev&2){
         const a=M._get_audio_buffer_ptr(e),buf=M.HEAPU8;
         if(captureAudio)captureAudio.push(Buffer.from(buf.subarray(a,a+4096)));
         blocks++;
         for(let j=a+2;j<a+4096;j+=2){
           if(buf[j]===buf[j-2]&&buf[j+1]===buf[j-1])quiet++;
           else {quiet=0;changes++;}
           maxQuiet=Math.max(maxQuiet,quiet);
         }
       }
     }
     views.add(state("nav")+"/"+state("page"));
     const next=state("play_step");
     if(next<16&&next!==prev){
       if(last)gaps.push(f-last);
       skips+=((next-prev+16)%16)-1;prev=next;last=f;
     }
     check("playing",1);
   }
   const stats={mode,views:[...views],steps:gaps.length+1,skips,max:Math.max(...gaps),
     long:gaps.filter(g=>g>9).length,blocks,changes,flatMs:Math.round(maxQuiet/44.1)};
   console.log(JSON.stringify(stats));
   if(captureAudio)fs.writeFileSync(process.env.POCKET_NAV_AUDIO,Buffer.concat(captureAudio));
   // Let the last browser preview return from drawing before inspecting RAM.
   frames(90);assert(before.equals(song()));assert(blocks>490&&changes>1000);
   assert.equal(skips,0,"navigation skipped a step at frame resolution");
   // 150 BPM, four steps per beat, using the physical frame duration.
   assert(Math.abs(stats.steps-Math.round(1440*cycles*70224*10/4194304))<=2,"unexpected transport drift");
   assert(stats.max<=(mode==="idle"?8:dmg?17:12),"late transport during navigation");
   if(["env","curve","lfo"].includes(mode)){
     assert.deepEqual([state("nav"),state("studio"),state("tab"),state("mod_page")],initialView);
     assert(stats.max<=(dmg?12:9),"late transport while drawing graphs");
   }
   if(mode==="windows"||mode==="switch")assert(views.size>1);
   if(mode==="bassFxOpen"){
     assert.deepEqual([...views].sort(),["5/0","6/0"],"FX backtracking drifted out of Instrument");
     check("nav",5);check("choice",3);
   }
   for(let i=0;i<32;i++)assert.equal(read(guard+i),0xa5,"navigation stack guard "+i);
   if(process.argv.includes("--loop"))assert(stats.flatMs<20,"flat audio on reference loop");
   console.log("PASS navAudio",JSON.stringify(stats));return;
 }
 if(process.argv[3]==="compatWrite"||process.argv[3]==="compatRead"){
   const notes=()=>Buffer.from(Array.from({length:1024},(_,j)=>read(projectAddress+j)));
   if(process.argv[3]==="compatWrite"){
     press("down");press("A");press("A");finishSetup();bar(2);
     press("A");go("right",4);press("up");press("A");
     const before=notes();assert(before[0]&&before[4]&&before[0]!==before[4]);
     bar(5);press("down");press("A");check("message",1);
     const raw=Buffer.alloc(131072);
     for(let b=0;b<16;b++){write(0x4000,b);for(let j=0;j<8192;j++)raw[b*8192+j]=read(0xa000+j);}
     assert.equal(raw.toString("ascii",0,3),"PDA");
     fs.writeFileSync(fixture,raw);fs.writeFileSync(fixture+".notes",before);
   }else{
     go("down",2);press("A");check("nav",22);press("A");finishSetup();
     assert(notes().equals(fs.readFileSync(fixture+".notes")));
     press("start");check("playing",1);frames(120);press("start");check("playing",0);
   }
   console.log("PASS",process.argv[3]);return;
 }
 if(process.argv.includes("mixReadout")){
   press("down");press("A");press("A");finishSetup();bar(4);check("strip",1);
   press("A");check("field",1);expectText(15,2,"CTR");press("up");expectText(15,2,"LEFT");snap("panReadout");
   press("up");expectText(15,2,"RIGHT");press("A");expectText(17,2,"OFF");press("down");expectText(17,2,"ON");snap("muteReadout");
   press("up");press("A");press("up");expectText(17,2,"ON");snap("soloReadout");press("down");
   press("A");expectText(16,2,"OPEN");press("left");check("strip",0);expectText(0,16,"MASTER VOLUME");
   press("right");press("start");press("B");check("playing",1);
   console.log("PASS mixer values, actions and transport");return;
 }
 if(process.argv.includes("viewRecall")){
   press("down");press("A");press("A");finishSetup();
   const view=()=>["track","cursor","row","floor_note","octave"].map(state);
   const enterName=()=>{
     check("zone",0);combo(["select","A"]);check("page",1);check("nav",0);
   };
   const emptySlide=()=>{
     // Project.inst, bass sample (song[8]) and pulse mode for pattern 1.
     const sound=()=>[...Array.from({length:16},(_,i)=>read(projectAddress+1024+i)),
                      read(projectAddress+1048),read(projectAddress+1391)];
     check("pattern",0);assert.equal(read(projectAddress+16*state("track")+state("cursor")),0);
     const before=sound();combo(["select","A"]);check("page",1);check("nav",0);
     assert.deepEqual(sound(),before,"Slide in empty space changed the sound");
   };
   enterName();go("right",3);combo(["select","up"]);press("up");emptySlide();
   const harmony=view();press("B");check("page",0);
   press("down");enterName();go("right",5);combo(["select","down"]);press("down");emptySlide();
   const melody=view();assert.notEqual(harmony[1],melody[1]);assert.notEqual(harmony[3],melody[3]);
   press("B");press("up");enterName();assert.deepEqual(view(),harmony,"Harmony name shortcut");
   press("B");press("down");press("A");check("nav",5);check("choice",0);
   press("A");check("page",1);assert.deepEqual(view(),melody,"Melody via Instrument");
   press("B");check("nav",5);press("B");check("page",0);check("zone",0);
   go("right",3);check("cursor",2);press("A");check("page",1);check("cursor",2);
   press("B");check("zone",1);press("B");press("down");check("track",2);enterName();emptySlide();
   press("B");bar(3);check("page",2);press("up");check("track",1);
   // Paint P01 into bar 3 on both tracks, then keep P02 as the paint brush.
   go("right",2);press("A");go("down",2);press("A");combo(["B","right"]);
   const roundTrip=(track,menu=false)=>{
     check("track",track);check("cursor",2);check("pattern",1);
     if(menu){hold();check("nav",10);go("down",7);press("A");}
     else combo(["B","start"]);
     check("page",track===3?7:1);check("nav",0);check("pattern",0);check("cursor",0);
     press("B");check("page",2);check("nav",0);check("track",track);check("cursor",2);check("pattern",1);
     expectText(0,15,"B+START:OPEN P01");expectText(0,16,"A:PUT 02 HOLD A:CLIP");
   };
   roundTrip(3);snap("playlistReturn");go("up",2);roundTrip(1);roundTrip(1,true);
   console.log("PASS independent piano views, explicit grid, safe slide and playlist returns");return;
 }
 if(process.argv.includes("clipReadout")){
   press("down");press("A");press("A");finishSetup();bar(3);check("page",2);
   press("A");expectText(0,15,"B+START:OPEN P01");
   combo(["B","right"]);expectText(0,16,"A:PUT 02 HOLD A:CLIP");expectText(0,15,"B+START:OPEN P01");snap("clipSource");
   press("right");expectText(0,15,"EMPTY");snap("clipBlank");
   press("A");expectText(0,15,"B+START:OPEN P02");
   console.log("PASS playlist clip and brush readouts");return;
 }
 if(process.argv.includes("meterTiming")){
   bar(3);const mix=process.argv.includes("mixer");
   bar(mix?4:6);check("nav",mix?6:16);press("start");check("playing",1);
   const area=(x,y,w,h)=>{
     const p=M._get_frame_buffer_ptr(e),b=Buffer.from(M.HEAPU8.buffer,p,92160);
     let hash=0;
     for(let j=y;j<y+h;j+=2)for(let i=x;i<x+w;i+=3)hash=(Math.imul(hash,31)+b[(160*j+i)*4+1])|0;
     return hash;
   };
   function bars(){
     let h=0;
     for(let i=0;i<(mix?40:32);i++){
       const off=mix?80+20*Math.floor(i/5)+4*(i%5):182+60*(i>>4)+(i&15);
       h=Math.imul(h,31)+read(symbols._screen+off);
     }
     return h;
   }
   let prev=[],last=[],count=[0,0,0,0],max=[0,0,0,0];
   for(let f=0;f<1200;f++){
     frames(1);
     let v=[state("play_step"),mix?area(0,32,144,64):area(16,72,128,32),mix?0:area(8,16,144,48),bars()];
     for(let i=0;i<4;i++)if(prev[i]!==v[i]){
       if(f){count[i]++;max[i]=Math.max(max[i],f-last[i]);}
       prev[i]=v[i];last[i]=f;
     }
   }
   check("playing",1);assert(count[1]>0);
   console.log("PASS timing",JSON.stringify({count,max}));return;
 }
 if(process.argv.includes("follow")){
   const which=process.argv[4]||"rack";
   if(which==="playlist")bar(3);
   if(which==="drums")go("down",3);
   if(which==="drums"||which==="piano"){press("right");press("A");}
   check("page",{rack:0,piano:1,drums:7,playlist:2}[which]);
   if(process.argv.includes("live"))write(symbols._options,state("options")&~2);
   const cur=state("cursor"),pat=state("pattern");
   const snapshot=()=>Buffer.from(Array.from({length:1143},(_,j)=>read(projectAddress+j)));
   const original=snapshot();
   press("start");check("playing",1);
   const seen=new Set();let matched=0;
   for(let j=0;j<90;j++){
     frames(10);const pos=state("song_pos"),step=state("play_step");
     if(step>15||step<4||state("dirty"))continue;
     if(which==="playlist"){
       if(text(4,13,2)!==String(pos+1).padStart(2,"0"))continue;
       if(text(7+4*(pos&3),4,1).charCodeAt(0)!==129)continue;
     }else if(text((which==="piano"?4:3)+step,3,1).charCodeAt(0)!==129)continue;
     if(pos===4&&!seen.has(pos))snap("follow"+which);
     seen.add(pos);matched++;
   }
   assert(seen.has(4)&&matched>25,JSON.stringify([which,matched,[...seen]]));
   press("start");check("playing",0);check("cursor",cur);check("pattern",pat);
   assert(original.equals(snapshot()),"follow changed song");
   if(which==="playlist"){
     press("start");frames(460);press("right");const pinned=state("cursor");
     frames(200);check("cursor",pinned);assert.equal(text(4,13,2),String(pinned+1).padStart(2,"0"));
     press("start");check("playing",0);
   }
   console.log("PASS follow",which,matched,seen.size);return;
 }
 if(process.argv.includes("oscTiming")){
   press("left");check("tab",12);press("down");check("focus",1);
   const bpm=150;write(projectAddress+1057,bpm);press("start");check("playing",1);
   const addr=projectAddress+1024;
   let last=0,prev=state("play_step"),min=999,max=0,skips=0,steps=0,edits=0,level=read(addr),first=1,maxlag=0;
   for(let f=1;f<=720;f++){
     const key=(f-1)%24<12?"left":"right";
     if(f%12===1||f%12===6)M["_set_joyp_"+key](e,f%12===1?1:0);
     frames(1);
     if(level!==read(addr)){edits++;level=read(addr);maxlag=Math.max(maxlag,f-first);first+=12;}
     const now=state("play_step");
     if(now<16&&now!==prev){
       const diff=(now-prev+16)%16;steps+=diff;skips+=diff-1;prev=now;
       if(last){min=Math.min(min,f-last);max=Math.max(max,f-last);}
       last=f;
     }
   }
   assert.equal(edits,60);assert.equal(skips,0);
   assert(Math.abs(steps-120)<=2&&max<=12&&maxlag<=6,JSON.stringify({steps,min,max,maxlag}));
   frames(24);snap("oscLive");press("start");check("playing",0);
   assert.equal(read(symbols._screen+61),128,"restore full waveform after transport stops");
   console.log("PASS live OSC",JSON.stringify({bpm,steps,skips,min,max,edits,maxlag}));
   check("tab",12);check("focus",1);return;
 }
 if(process.argv.includes("editTiming")){
   bar(4);check("strip",1);hold();check("mixpage",1);
   const bpm=Number(process.argv[4]||150);write(projectAddress+1057,bpm);
   press("start");check("playing",1);
   let last=0,prev=state("play_step"),min=999,max=0,skips=0,steps=0,edits=0,level;
   const addr=projectAddress+1024;
   level=read(addr);
   for(let f=1;f<=720;f++){
     const key=(f-1)%24<12?"left":"right";
     if(f%12===1||f%12===6)M["_set_joyp_"+key](e,f%12===1?1:0);
     frames(1);
     if(level!==read(addr)){edits++;level=read(addr);}
     const now=state("play_step");
     if(now<16&&now!==prev){
       const diff=(now-prev+16)%16;steps+=diff;skips+=diff-1;prev=now;
       if(last){min=Math.min(min,f-last);max=Math.max(max,f-last);}
       last=f;
     }
   }
   check("playing",1);check("mixpage",1);
   const report=JSON.stringify({model:process.argv[2],bpm,steps,skips,min,max,edits});
   console.log(report);
   assert.equal(edits,60);assert.equal(skips,0);assert(max<=Math.ceil(900/bpm)+6);
   assert(Math.abs(steps-720*70224*bpm/(4194304*15))<3);
   press("start");frames(90);check("playing",0);check("mixpage",1);
   console.log("PASS live volume "+report);return;
 }
 if(process.argv.includes("playlistTiming")){
   const mins=Number(process.argv[4]||1),mode="studio";
   assert(Number.isInteger(mins)&&mins>0);
   check("nav",0);
   const view=process.argv[5]||"playlist";
   if(view==="playlist"){bar(3);check("page",2);}
   else if(view!=="rack"){if(view==="drums")go("down",3);press("right");press("A");}
   check("song_mode",1);
   assert(state("options")&2,"Studio profile required");
   const project=()=>Buffer.from(Array.from({length:1143},(_,j)=>read(projectAddress+j)));
   const before=project();press("start");check("playing",1);
   const started=M._emulator_get_ticks_f64(e),wall=Date.now(),hz=4194304;
   let wraps=0,oldPos=state("song_pos");let prev=state("play_step"),last=0,steps=0,max=0,min=999,skips=0,long=0,silent=0,quiet=0,report=1,hist={};
   const bpm=read(projectAddress+1057);
   for(let f=1;;f++){
     frames(1);
     const t=M._emulator_get_ticks_f64(e)-started;
     const pos=state("song_pos"),now=state("play_step");
     if(pos===0&&oldPos!==0)wraps++;
     oldPos=pos;
     // Step 16 is transient while the engine wraps back to zero.
     assert(now<=16);
     if(now<16&&now!==prev){
       const diff=(now-prev+16)%16;
       steps+=diff;
       skips+=diff-1;
       prev=now;
       if(last){
         const gap=f-last;
         max=Math.max(max,gap);
         min=Math.min(min,gap);
         if(gap>12)long++;
         hist[gap]=(hist[gap]||0)+1;
       }
       last=f;
     }
     quiet=(read(0xff26)&15)?0:quiet+1;
     silent=Math.max(quiet,silent);
     assert(f-last<120,"clock stalled");
     assert(quiet<600,"APU inactive");
     if(t>=report*hz*60){
       check("playing",1);
       check("nav",0);
       assert(before.equals(project()),"project changed");
       console.log(JSON.stringify({model:process.argv[2],mode,minutes:report,seconds:t/hz,
         wall:(Date.now()-wall)/1000,bpm,steps,wraps,effectiveBpm:steps*15*hz/t,
         min,max,skips,long,silent,hist}));
       if(report++>=mins)break;
     }
   }
   press("start");check("playing",0);check("nav",0);assert(before.equals(project()));
   assert.equal(skips,0);assert.equal(long,0);assert(wraps>0);
   assert(Math.abs(steps-4*bpm*mins)<5,"unexpected average tempo");
   if(view!=="playlist"){console.log("PASS playback timing",view);return;}
   // Read actual background tiles separately to avoid perturbing frame timing.
   function markers(){
     return [7,11,15,19].map(x=>text(x,4,1).charCodeAt(0)-32);
   }
   frames(32);assert.deepEqual(markers(),[0,0,0,0]);
   press("start");
   for(let i=0;i<12;i++){
     frames(47);
     const pos=state("song_pos");
     frames(10);
     if(state("song_pos")===pos)
       assert.deepEqual(markers(),[0,1,2,3].map(x=>x===(pos&3)?97:0));
   }
   press("start");frames(32);assert.deepEqual(markers(),[0,0,0,0]);
   console.log("PASS Studio playlist timing and markers");return;
 }
 if(process.argv.includes("timedBeat")){
   const wavKick=process.argv.includes("wavKick");
   const challenge=process.argv.includes("plugRun");
   // Four left moves wrap from Rack to Songs through More, Settings and Monitor.
   let route="dAAAurA"+(wavKick?"uArB":"")+"ArrrrrrrrAdlllllArrrrrrrrAdrllFABBuAAllllllllABuuAArrrruuuArrrrddArrrruuAppBsllllAdA";
   if(challenge)route=route.replace("AllllllllAB","AullllllllATB").split("BsllllAdA")[0]+"B";
   const holds=process.argv.includes("holds");
   let actions=1;
   for(let i=0;i<route.length;i++){
      const c=route[i];actions++;
      let repeat=1;
      if(holds&&"lrud".includes(c)&&route[i-1]!=="d"){
        while(route[i+1]===c){repeat++;i++;}
      }
      if(holds&&c==="p"&&route[i-1]==="p")frames(240);
      if(c==="T"){combo(["select","A"]);expectText(0,16,"SEL+A:SLIDE ON");continue;}
      if(c==="F"){combo(["select","right"]);continue;}
      const key=({r:"right",l:"left",u:"up",d:"down",s:"select",p:"start"})[c]||c;
      M["_set_joyp_"+key](e,1);frames(repeat===1?10:22+4*(repeat-2));M["_set_joyp_"+key](e,0);frames(22);
   }
   if(challenge){
     const p=projectAddress;check("page",0);
     assert(read(p+34)&&read(p+42)&&read(p+34)!==read(p+42));
     assert(read(p+1133)||read(p+1134));
     bar(3);check("track",0);press("A");hold();go("down",3);press("A");press("right");hold();go("down",5);
     expectText(8,10,"LINKED");
     if(process.argv.includes("linked")){
       press("A");check("nav",0);assert.equal(read(p+1075),0);
       hold();go("down",7);press("A");check("page",1);check("pattern",0);
       const before=Array.from({length:16},(_,i)=>read(p+i));
       go("right",2);press("A");assert.notDeepEqual(before,Array.from({length:16},(_,i)=>read(p+i)));
       assert.equal(read(p+1075),0);console.log("PASS linked clips share the edited pattern");return;
     }
     press("right");expectText(8,10,"NEW COPY");snap("pasteNew");press("A");check("nav",0);
     const id=state("pattern");assert(id>0&&id<8);
     const notes=v=>Array.from({length:16},(_,i)=>read(p+v*64+i));
     const src=notes(0);assert.deepEqual(src,notes(id));hold();go("down",7);press("A");check("page",1);
     go("right",2);press("A");assert.notDeepEqual(src,notes(id));assert.deepEqual(src,notes(0));
     bar(5);press("down");press("A");check("message",1);
     console.log("PASS scripted bass slide, hats, new clip, variation and save",M._emulator_get_ticks_f64(e)/4194304,"seconds");return;
   }
   frames(6);check("message",1);
   const p=projectAddress,mask=k=>read(p+1119+2*k)+256*read(p+1120+2*k);
   assert.deepEqual([mask(4),mask(6),mask(7)],[257,4112,wavKick?17733:17476]);
   for(const [ch,n] of [[0,4],[2,2]])assert.equal(Array.from({length:16},(_,i)=>read(p+16*ch+i)).filter(Boolean).length,n);
   if(process.argv.includes("arrangeSong")){
     press("B");bar(3);check("page",2);check("song_mode",1);check("track",0);
     press("up");combo(["B","A"]);press("up");combo(["B","A"]);
     for(let j=1;j<=3;j++){press("right");hold();press("down");press("A");}
     combo(["B","A"]);press("down");press("left");combo(["B","A"]);snap("beatToSong");
     const clips=()=>Array.from({length:32},(_,i)=>read(p+1075+i));
     const before=clips();assert.equal(read(p+1056),4);
     assert.equal(before[16],240);assert.equal(before[17],15);assert.equal(before[24],240);assert.equal(before[25],240);
     bar(5);press("right");check("save_slot",1);press("down");press("A");check("message",1);press("down");press("A");press("A");check("message",2);
     assert.deepEqual(clips(),before);assert.equal(read(p+1056),4);press("B");bar(3);press("start");
     const seen=new Set();let loop=false;
     for(let i=0;i<140;i++){frames(5);const pos=state("song_pos");seen.add(pos);if(pos===0&&seen.has(3)){loop=true;break;}}
     assert(loop&&seen.size===4);console.log("PASS beat, intro, full section, break, ending, reload and loop");return;
   }
   console.log("PASS from boot",actions,"actions",M._emulator_get_ticks_f64(e)/4194304,"seconds");return;
 }
 if(process.argv.includes("favoritesFlow")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");press("down");press("A");
   press("A");check("nav",7);press("down");hold();expectText(0,16,"FAVORITE SAVED");press("down");combo(["A","up"]);
   check("nav",7);expectText(0,16,"FAVORITE RECALLED");expectText(15,2,"02");snap("favoriteRecall");press("select");
   write(symbols._options,0);const songBefore=Array.from({length:1152},(_,i)=>read(projectAddress+i));press("select");assert(audioFrames>0);expectText(15,2,"02");
   assert.deepEqual(songBefore,Array.from({length:1152},(_,i)=>read(projectAddress+i)));
   combo(["A","start"]);check("nav",7);check("playing",0);press("B");check("page",7);
   console.log("PASS recall sample favorite, preview and cancel");return;
 }
 if(process.argv.includes("drumLab")||process.argv.includes("hatBrush")){
   const hats=process.argv.includes("hatBrush");
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
   press("down");press(hats?"right":"left");press("right");check("track",3);check("rack_row",0);
   M._set_joyp_select(e,1);frames(10);press("B");M._set_joyp_select(e,0);frames(10);check("nav",24);go("right",2);
   for(let i=1;i<=8;i++){press("down");press("right");}
   check("nav",24);check("drum_brush",2);expectText(15,3,"X3");expectText(15,7,"LITE");snap(hats?"hatLab":"drumLab");press("B");check("nav",0);
   press("left");press("A");assert.equal(read(0xa060)>>6,2);press("right");press("right");press("A");
   expectText(3,7,"3");assert.equal(read(symbols._screen+145),131);snap(hats?"hatRoll":"brushRoll");press("start");frames(90);press("start");assert(state("roll_triggered")>0);
   if(hats){
     check("drum_brush",2);assert.equal(read(symbols._pitch_drop+1),1);assert.equal(read(symbols._roll_slope+1),2);
     M._set_joyp_A(e,1);frames(6);press("right",6);M._set_joyp_A(e,0);frames(15);
     assert.equal(read(0xa062),0);assert.equal(read(0xa063),0);
     M._set_joyp_A(e,1);frames(6);press("right",6);M._set_joyp_A(e,0);frames(15);
     assert.equal(read(0xa063)>>6,2);assert.equal(read(0xa064)>>6,2);snap("hatPaint");
   }
   press("B");bar(5);press("down");press("A");check("message",1);press("down");press("A");press("A");check("message",2);
   assert.equal(read(0xa500),73);assert.equal(read(projectAddress+1327+2)&136,136);
   console.log("PASS brush, rolls, drum kit, groove, save and reload");return;
 }
 if(process.argv.includes("threeBars")){
   press("down");press("A");press("A");finishSetup();press("A");go("up",5);check("choice",12);press("A");check("page",9);
   go("A",2);press("right");press("up");press("right");go("up",2);snap("threeBars");
   press("B");bar(3);hold();check("nav",10);press("A");check("nav",0);snap("threePlaylist");
   if(!dmg)for(const [r,c] of [[5,2],[7,3],[9,5],[11,4]])assert.equal(read(symbols._attributes+20*r+4),c);
   go("down",3);snap("colorDrums");if(!dmg)assert.equal(read(symbols._attributes+224),4);
   assert.equal(read(projectAddress+1056),3);assert.equal(read(projectAddress+1075),1);assert.equal(read(projectAddress+1076)>>4,2);assert.equal(read(projectAddress+1083)&15,15);console.log("PASS three bars");return;
 }
 if(process.argv.includes("deleteRow")){
    press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
    press("A");press("down");press("left");press("right");press("A");
    press("down");press("left");press("right");press("A");
    const addr=(p,k)=>projectAddress+1119+20*p+2*k;
    assert.equal(read(addr(0,6)),2);assert.equal(read(addr(0,7)),4);
    write(addr(7,7),8);
    combo(["select","up"]);check("nav",23);expectText(3,4,"SNARE");expectText(5,3,"03");snap("deleteChannel");
    press("B");check("nav",0);assert.equal(read(addr(0,7)),4);
    combo(["select","A"]);press("up");check("choice",11);expectText(3,14,"DELETE CHANNEL");
    press("right");check("nav",5);check("choice",11);press("A");check("nav",23);
    press("down");press("A");expectText(2,8,"+ ADD");expectText(3,6,"SNARE");
    assert.equal(read(addr(0,6)),2);assert.equal(read(addr(0,7)),0);assert.equal(read(addr(7,7)),0);assert.equal(read(addr(0,4)),1);
    press("down");press("left");assert.equal(read(addr(0,7)),0);
    console.log("PASS delete only selected snare, cancel, kick and reuse");return;
 }
 if(process.argv.includes("flow")){
   press("down");press("A");press("A");finishSetup();
   press("up");press("right");press("A");press("A");press("down");snap("quickAdd");
   press("left");expectText(3,6,"SNARE");go("right",4);press("A");
   press("down");press("right");expectText(3,8,"CLOSED HAT");
   combo(["select","right"]);check("nav",18);expectText(1,2,"FILL 2");snap("fastFill");
   press("A");press("B");check("page",7);check("nav",0);
   assert.equal(read(projectAddress+1133),68); // NOI kick owns step 1 alongside the snare on 5.
   press("B");bar(5);snap("projectMenu");press("down");press("A");check("message",1);
   press("down");press("A");check("nav",22);expectText(6,5,"UNTITLED");snap("namedSlots");
   press("down");check("field",0);check("nav",22);check("save_slot",0);press("B");check("nav",9);
   press("A");press("select");check("nav",22);check("field",0);press("B");check("nav",9);
   press("B");if(state("page")===4)press("B");check("page",0);
   write(symbols._project_dirty,1);write(projectAddress+1057,171);
   bar(5);go("down",2);press("A");press("A");check("confirm_action",2);
   press("B");check("confirm_action",0);assert.equal(read(projectAddress+1057),171);
   press("A");press("A");check("confirm_action",2);press("down");press("A");
   assert.equal(read(projectAddress+1057),120);
   console.log("PASS quick drums, named slots, cancel, songs and discard confirmation");return;
 }
 if(process.argv.includes("groups")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
   press("down");press("A");press("A");press("select");expectText(2,1,"SAMPLE LIBRARY");snap("sampleLibrary");
   go("down",3);press("A");expectText(3,2,"VOCALS");snap("vocals");press("up");expectText(15,2,"03");
   press("left");expectText(3,2,"FX");snap("fxGroup");press("left");expectText(3,2,"CRASH");
   press("left");expectText(3,2,"PERCS");press("A");check("nav",7);press("B");check("nav",0);
   check("page",7);console.log("PASS sample library and categories");return;
 }
 const selectThenB=()=>{M._set_joyp_select(e,1);frames(10);press("B");M._set_joyp_select(e,0);frames(12)};
 if(process.argv.includes("helpSettings")){
   press("down");press("A");press("A");finishSetup();selectThenB();press("A");frames(185);
   expectText(2,9,"=:VAR ,:PART");expectText(1,17,"START:PLAY / STOP");snap("pluggHelp");
   press("B");go("down",6);press("A");frames(185);expectText(2,9,",:CHANNEL");expectText(1,11,"=:CHOOSE");snap("fxHelp");
   press("B");go("down",3);press("A");frames(185);expectText(2,8,"ATTACK");expectText(1,15,",:ROW =:CHANGE");snap("soundHelp");
   press("B");press("B");press("up");press("right");press("A");selectThenB();frames(185);
   expectText(1,17,"SEL:ENGINE B:BACK");press("select");frames(185);expectText(2,8,"ENGINE");expectText(1,15,",:ROW =:CHANGE");
   console.log("PASS Create, FX, Sound Lab, drum controls and engine help");return;
 }
 if(process.argv.includes("helpRows")){
   press("down");press("A");press("A");finishSetup();frames(185);snap("rackHelp");
   expectText(0,16,"SEL:MENU");press("right");press("A");check("page",1);
   frames(185);expectText(0,16,"SEL+A:FX");snap("pianoHelp");
   frames(185);expectText(0,16,"B+,:LENGTH");
   frames(185);expectText(0,16,"B+START:BARS");
   frames(185);expectText(0,16,"SEL:MENU");
   frames(185);expectText(0,16,"A:NOTE");
   bar(3);frames(185);snap("playlistHelp");expectText(0,16,"B+,:LENGTH");
   console.log("PASS rotating rack, piano, playlist hints");return;
 }
 if(process.argv.includes("phaseThree")){
   press("down");press("A");press("A");finishSetup();selectThenB();go("down",2);press("A");go("select",3);
   expectText(6,7,"DOWN");expectText(15,7,"2");snap("strum126");
   press("A");press("A");expectText(0,13,"APPLIED");
   const p=projectAddress;assert.deepEqual([0,18,4,22].map(x=>read(p+x)),[49,44,40,37]);
   console.log("PASS descending strum gap two with alternating pulse channels");return;
 }
 if(process.argv.includes("phaseFour")){
   press("down");press("A");press("A");finishSetup();bar(3);press("A");
   combo(["select","right"]);check("cursor",1);press("left");combo(["select","left"]);
   check("cursor",2);assert.equal(read(projectAddress+1056),4);assert.equal(read(projectAddress+1076),0);snap("part126");
   press("select",65);press("left");assert.equal(read(projectAddress+1056),2);
   console.log("PASS append two bars together and undo");return;
 }
 if(process.argv.includes("phaseFive")){
   press("down");press("A");press("A");finishSetup();bar(4);press("left");check("strip",0);expectText(0,16,"A:MONITOR");
   press("start");press("A");check("nav",16);check("playing",1);snap("master126");
   press("B");check("nav",6);check("strip",0);check("playing",1);
   console.log("PASS master monitor and back during playback");return;
 }
 if(process.argv[3]==="scopeMenus"){
   press("down");press("A");press("A");finishSetup();
   press("A");press("down");expectText(3,6,"CHANGE SOUND");snap("channelGreen");
   go("down",2);expectText(3,8,"SOUND FX");press("A");check("tab",12);check("mod_page",6);snap("pulseFX");
   bar(7);check("nav",12);snap("prefsGroups");
   for(const id of [0,1,2,4,5,6,3,7]){check("choice",id);press("down");}
   bar(3);hold();check("nav",10);press("up");check("choice",6);expectText(2,16,"DELETE");snap("clipScope");
   press("B");bar(0);press("A");go("down",9);press("A");check("tools_open",1);
   go("down",9);check("tool_choice",10);press("A");check("page",8);expectText(1,2,"PATTERN FX");snap("fxScope");
   console.log("PASS FX scope, settings, clip groups");return;
 }
 if(process.argv[3]==="menuOrder"){
   press("down");press("A");press("A");finishSetup();
   const walk=(field,order,shots)=>{
     for(const id of order){
       check(field,id);
       if(shots[id])snap(shots[id]);
       press("down");
     }
     check(field,order[0]);press("up");check(field,order.at(-1));press("down");
   };
   press("A");check("nav",5);
   walk("choice",[0,1,2,3,4,10,5,6,7,11,12,8,14,13,9],{2:"channelMenu",6:"noteMenu",9:"liveMenu"});
   go("down",9);press("A");check("tools_open",1);
   walk("tool_choice",[0,1,2,3,4,5,6,7,8,10,11,12,9,13],{2:"editMenu",11:"kitMenu"});
   press("B");bar(5);check("nav",9);
   walk("choice",[0,1,2,10,9,5,3,4,6,8,11,7],{8:"songMenu"});
   bar(0);selectThenB();check("nav",25);
   walk("choice",[0,1,2,3,16,5,4,14,15,6,17,18,7,8,12,13,9,10,11],{1:"composeMenu",6:"soundMenu"});
   console.log("PASS menu order");return;
 }
 if(process.argv[3]==="producer13"){
   const id=process.argv[4],p=projectAddress;
   go("down",3);press("A");check("nav",4);
   if(id.startsWith("style")){
     const i=+id.slice(-1);
     go("down",i);snap("genres"+i);
     press("right");press("A");press("A");expectText(16,4+2*i,"OFF");
     press("A");press("A");expectText(16,4+2*i,"   ");
     press("A");finishSetup();if(!i){console.log("PASS empty restore");return;}
     assert.equal(read(p+1057),[0,144,142,155,130][i]);
     let mask=0;
     for(const k of [4,6,7,8,9]){
       const a=p+1119+2*k,v=read(a)+256*read(a+1);
       assert(v&&!(v&mask),k+" overlap "+mask);mask|=v;
     }
     go("down",3);press("right");press("A");check("page",7);snap(id);
     press("start");let heard=false;
     for(let j=0;j<180;j++){frames(1);heard||=!!(read(0xff26)&8);}
     assert(heard);press("start");console.log("PASS "+id);return;
   }
   press("A");finishSetup();
   selectThenB();check("nav",25);
   if(id==="studio26"){
     go("select",2);expectText(1,0,"PRODUCTION");snap("production26");
     press("A");expectText(1,0,"PERFORMANCE PADS");press("right");press("A");
     check("playing",1);check("pattern",1);press("right");press("A");snap("pads26");
     frames(200);check("pattern",2);press("start");check("playing",0);
     press("B");press("down");press("A");expectText(1,0,"GROOVE DESIGNER");
     go("right",5);press("select");go("right",3);snap("groove26");
     press("B");press("down");press("A");expectText(1,0,"ADV TABLES");
     press("A");go("down",2);press("right");press("down");press("right");snap("tables26");
     press("B");press("down");press("A");expectText(1,0,"SAMPLE SLICER");
     press("down");press("right");press("A");press("select");press("select");snap("slicer26");
     const settings=()=>{write(0x4000,1);const t=Array.from({length:28},(_,i)=>read(0xa7c0+i));write(0x4000,3);return t;};
     let t=settings();assert.equal(t[0],53);assert.equal(t[13],1);assert.equal(t[14],5);assert.equal(t[26],1);assert.equal(t[27],1);
     go("B",3);check("nav",0);
     write(0x4000,0);write(0xa000,0);write(0x4000,3);
     bar(5);press("down");press("A");check("message",1);
     write(0x4000,1);write(0xa7c0,0);write(0x4000,3);
     press("down");press("A");check("nav",22);press("A");check("message",2);
     assert.deepEqual(settings(),t);console.log("PASS production controls and SRAM recall");return;
   }
   if(id==="edit15"){
     go("down",10);press("A");go("A",2);
     write(p+32,25);write(p+544,16);
     press("select");press("right");press("down");press("start");check("playing",1);
     let prev=state("play_step"),skips=0,steps=0,max=0,last=0,active=0,seen=new Set(),changes=0,display=0;
     const n=process.env.POCKET_MORPH_SOAK?36000:1440;
     for(let i=0;i<n;i++){
       if(!(i%16))M._set_joyp_right(e,1);
       if(i%16===5)M._set_joyp_right(e,0);
       frames(1);const val=read(symbols._screen+197);if(val&&val!==display){changes++;display=val;}
       const next=state("play_step");seen.add(read(symbols._morph_last));
       if(read(0xff26)&4)active++;
       if(next<16&&next!==prev){max=Math.max(max,i-last);last=i;steps++;skips+=((next-prev+16)%16)-1;prev=next;}
     }
     frames(130);snap("liveFilter");
     console.log(JSON.stringify({n,steps,skips,active,max,changes,phases:seen.size}));
     assert(steps>n/9&&changes>n/24&&active>n*.8);assert.equal(skips,0);assert.equal(seen.size,16);
     console.log("PASS morph while editing");return;
   }
   if(id==="slots15"){
     const slot=+process.argv[5], addr=0xa000+696+24*slot;
     write(0x4000,15);write(addr-1,199);write(addr+24,166);write(0x4000,3);
     press("select");go("down",3);press("A");press("right");go("A",3);
     check("mod_page",9);go("right",slot);go("A",2);expectText(0,15,"SAVED");
     write(0x4000,15);assert.equal(read(addr),87);assert.equal(read(addr-1),199);assert.equal(read(addr+24),166);
     write(addr+3,255);write(0x4000,3);
     press("down");press("A");expectText(0,15,"APPLIED");
     bar(0);selectThenB();press("select");go("down",3);press("A");expectText(10,8,"SINE");
     console.log("PASS slot bounds and damaged recipe fallback",slot);return;
   }
   if(id==="patch15"){
     const openWave=()=>{
       press("select");check("choice",14);snap("fastCreate");
       go("down",3);press("A");expectText(1,8,"SOURCE");
     };
     const song=()=>Array.from({length:1143},(_,i)=>read(p+i));
     const before=song();openWave();press("right");assert(audioFrames>0,"preview WAV");
     press("B");assert.deepEqual(song(),before);
     press("A");write(symbols._options,state("options")&254);press("right");assert.equal(audioFrames,0);
     write(symbols._options,state("options")|1);press("select");press("right");press("down");press("right");
     go("A",3);check("mod_page",9);go("A",2);expectText(0,15,"SAVED");
     write(0x4000,15);assert.equal(read(0xa000+696),87);write(0x4000,3);
     press("down");press("A");expectText(0,15,"APPLIED");
     bar(0);selectThenB();openWave();expectText(1,14,"PATCH RESTORED");expectText(10,8,"DEEP SUB");
     press("select");expectText(10,8,"LOW PASS");expectText(16,9,"11");snap("recipe15");
     console.log("PASS preview, cancel, CREATE shortcut, Bass recipe");return;
   }
   const item={kit:14,browse:15,riff:16,wave:17,wavepro:17,bounce:17,once:17,reverse:17,cycle:17,table:18}[id];
   go("down",({14:7,15:8,16:4,17:10,18:11})[item]);check("choice",item);press("A");snap("pro"+id);
   if(id==="kit"){
     press("right");press("A");press("A");expectText(1,14,"DONE");
     const x=read(p+1052);write(p+1052,5);write(p+1127,79);
     press("left");press("A");press("A");expectText(1,14,"DONE");
     assert.equal(read(p+1052),x);assert.equal(read(p+1127),79);
   }
   if(id==="browse"){
     assert.equal(read(symbols._screen+79),246);
     go("down",4);expectText(14,1,"02/02");assert.equal(read(symbols._screen+179),246);
     go("down",3);press("right");expectText(13,13,"VOICE");
     assert.equal(read(symbols._screen+259),246);snap("provoice");
     press("left");press("down");go("down",3);press("A");check("nav",7);expectText(3,11,"KICK");}
   if(id==="riff"){
     go("down",8);expectText(3,11,"DNB BREAK");snap("proriff");
     press("A");press("A");assert(read(p));press("start");check("playing",1);}
   if(id==="wavepro"){
     const phase=()=>read(symbols._morph_last);
     expectText(1,8,"SOURCE");go("down",3);press("right");expectText(16,11,"01");
     press("select");expectText(1,8,"FILTER");press("right");expectText(10,8,"LOW PASS");snap("wpFilter");
     press("right");expectText(10,8,"HIGH PASS");press("right");expectText(10,8,"BAND PASS");
     press("select");expectText(1,8,"DRIVE");go("right",2);expectText(10,8,"FOLD");snap("wpDrive");
     press("select");expectText(1,8,"START");go("down",3);press("right");expectText(10,11,"ONE SHOT");
     frames(190);snap("wpMorph");press("down");press("left");expectText(12,1,"HOLD");
     press("select");expectText(1,8,"MOTION");press("left");expectText(10,8,"STEPS");
     press("down");press("right");snap("wpMod");
     go("A",2);expectText(1,14,"APPLIED");press("A");check("mod_page",9);snap("wpSave");
     press("A");press("A");expectText(0,15,"SAVED");
     const wave=()=>Array.from({length:16},(_,i)=>read(p+1059+i)),saved=wave();
     write(p+1059,saved[0]^255);assert.notDeepEqual(wave(),saved);
     press("down");press("A");expectText(0,15,"APPLIED");assert.deepEqual(wave(),saved);
   }
   if(["cycle","bounce","once","reverse"].includes(id)){
     press("select");press("select");press("select");go("down",3);
     if(id==="cycle")press("left");
     if(id==="once")press("right");
     if(id==="reverse")go("right",2);
     expectText(10,11,{cycle:"LOOP",bounce:"PING PONG",once:"ONE SHOT",reverse:"REVERSE"}[id]);go("A",2);press("B");press("B");check("nav",0);
     write(p+32,25);write(p+544,16);press("start");
     if(process.env.POCKET_MORPH_SOAK&&id==="cycle"){
     let prev=state("play_step"),skips=0,steps=0,active=0,seen=new Set();
     for(let i=0;i<7200;i++){
       frames(1);const t=read(symbols._morph_last),next=state("play_step");
       seen.add(t);if(read(0xff26)&4)active++;
       if(next!==prev){steps++;skips+=((next-prev+16)%16)-1;prev=next;}
     }
     console.log("120 seconds", {steps,skips,active,frames:seen.size});assert.equal(skips,0);assert.equal(seen.size,16);assert(steps>900);
     console.log("PASS morph soak");return;
     }
     const seq=[],unique=new Set();
     for(let i=0;i<200;i++){
       if(id!=="once"){frames(1);const t=read(symbols._morph_last);unique.add(t);if(seq.at(-1)!==t)seq.push(t);continue;}
       // Monitor each upload even when two transitions fit in one video frame.
       const end=M._emulator_get_ticks_f64(e)+70224;
       while(M._emulator_get_ticks_f64(e)<end){
         const ev=M._emulator_run_until_f64(e,Math.min(end,M._emulator_get_ticks_f64(e)+1024));
         assert(!(ev&24));
         const t=read(symbols._morph_last);unique.add(t);if(seq.at(-1)!==t)seq.push(t);
       }
     }
     console.log("morph",seq.slice(0,35).join(","));
     assert.equal(unique.size,16);
     if(id==="once")assert(seq.length<40&&seq.includes(15)&&seq.every((v,i)=>!i||v===0||v===seq[i-1]+1));
     if(id==="bounce")assert(seq.join(",").includes("13,14,15,14,13"));
     if(id==="reverse")assert(seq.join(",").includes("15,14,13,12"));
     if(id==="cycle")assert(seq.join(",").includes("13,14,15,0,1"));
   }
   if(id==="wave"){
     press("A");press("A");expectText(1,14,"APPLIED");assert.equal(read(p+1035),9);
     press("B");press("B");check("nav",0);
     write(p+32,25);write(p+544,16);press("start");
     let cycles=new Set();for(let i=0;i<80;i++){frames(1);cycles.add(Array.from({length:16},(_,i)=>read(0xff30+i)).join(","));}
     console.log("wave frames",cycles.size);if(!dmg)assert(cycles.size>=4);
   }
   if(id==="table"){press("A");check("mod_page",8);press("A");press("up");check("focus",7);press("right");snap("rotate");}
   console.log("PASS producer "+id);return;
 }
 if(process.argv[3]==="labGrid"){
   // No SRAM fixture. Check the stock template list and every control in
   // the three synth lanes, including the CGB tile bank when highlighted.
   go("down",3);press("A");check("nav",4);expectText(2,4,"EMPTY");
   expectText(2,6,"PLUG");expectText(2,8,"DRILL");expectText(2,10,"HARD TECHNO");expectText(2,12,"FAVELA FUNK");snap("cleanTemplates");press("A");finishSetup();
   for(let ch=0;ch<3;ch++){
     if(ch)press("down");
     check("track",ch);
     selectThenB();check("nav",25);go("down",6);press("A");
     expectText(1,1,["HARMONY","MELODY","BASS"][ch]);
     const curve=()=>{
       blanking();
       return Buffer.from(Array.from({length:1280},(_,i)=>read(0x8800+i)));
     };
     for(let id=0;id<7;id++){
       if(id)press("down");
       if(id>=5)expectText(17,8+id,"00");
       const prev=curve();
       press("right");expectText(11,1,"ADSR ON");
       if(id>=5)expectText(17,8+id,"01");
       if(id<4)assert(!prev.equals(curve()),"stale envelope "+ch+" "+id);
       if(id===2) snap("labCurve"+ch);
       if(id===5)expectText(1,2,"WRITES AUTOMATION");
       if(id===6)expectText(1,2,"DECAY RELEASE TONE");
       if(!dmg){
         for(let x=11;x<16;x++)assert.equal(read(symbols._attributes+20*(8+id)+x),1);
         assert.equal(read(symbols._attributes+21)&7,[2,3,5][ch]);
       }
       if(id<4){press("left");assert(curve().equals(prev),"curve restore "+ch+" "+id);}
     }
     press("B");press("A");expectText(17,13,"01");expectText(17,14,"01");
     press("B");press("right");press("A");expectText(17,13,"00");expectText(17,14,"01");
     press("B");press("B");check("nav",0);
   }
   console.log("PASS empty templates and 21 Sound Lab adjustments, graph updates and restore");return;
 }
 if(process.argv.includes("creator")){
   press("down");press("A");press("A");finishSetup();selectThenB();check("nav",25);snap("createMenu");
   press("A");snap("pluggLab");press("A");press("A");expectText(0,13,"APPLIED");
   const p=projectAddress;assert(read(p)>0);assert(read(p+16)>0);assert(read(p+33)>0);assert(read(p+1127)>0);
   press("B");go("down",6);press("A");press("right");go("down",2);press("right");snap("graphAdsr");
   expectText(2,10,"SUSTAIN");expectText(17,10,"11");
   const labState=(id)=>{
     blanking();
     const tile=(x,y)=>read(0x9800+y*32+x);
     assert.equal(tile(2,3),128);assert.equal(tile(17,7),207);
     assert.equal(tile(0,8+id),30);
     if(!dmg)for(let x=11;x<16;x++)
       assert.equal(read(symbols._attributes+20*(8+id)+x),1,"Lab slider must stay in VRAM bank 0");
     for(let row=8;row<15;row++){
       const strip=Array.from({length:5},(_,i)=>tile(11+i,row));
       assert(strip.every(n=>n>=208&&n<=217),"Sound Lab slider "+row);
       assert.equal(strip.filter(n=>n>=208&&n<=215).length,1);
     }
   };
   labState(2);
   for(let i=3;i<=8;i++){press("down");labState(i%7);}
   press("start");check("playing",1);press("right");frames(48);
   labState(1);press("start");check("playing",0);
   press("B");go("down",3);press("A");press("right");snap("quickGuide");press("B");press("B");check("nav",0);
   bar(3);selectThenB();check("nav",26);press("down");press("right");press("down");go("right",3);
   expectText(17,0,"04");expectText(13,4,"INTRO");expectText(1,2,"TIME");snap("songForm");
   if(process.argv.includes("maxForm")){go("down",2);go("A",15);expectText(17,0,"64");snap("song64");console.log("PASS 64 bars");return;}
   go("down",2);press("A");check("nav",26);expectText(17,0,"08");press("B");assert.equal(read(p+1056),2);
   bar(5);press("down");press("A");check("message",1);press("down");press("A");press("A");check("message",2);press("B");
   bar(3);selectThenB();expectText(17,0,"08");press("start");frames(260);check("song_pos",0);frames(270);check("song_pos",1);press("start");
   go("down",7);press("A");check("nav",27);press("select");M._set_joyp_start(e,1);frames(10);M._set_joyp_start(e,0);frames(10);press("right");press("A");frames(88);snap("liveSet");press("start");press("select");press("down");press("A");press("A");check("nav",0);
   assert.equal(read(p+1075),1);console.log("PASS create, ADSR, guide, repeats, copy, reload, live cue and arrangement");return;
 }
 if(process.argv.includes("melRoll")){
   const ch=Number(process.argv[4]||0),p=projectAddress,w=Number(process.argv[5]||0);
   press("down");press("A");press("A");finishSetup();
   write(p+ch*16,ch===2?25:37);write(p+512+ch*16,4);write(p+1027+ch*4,w);
   go("down",ch);press("right");press("A");check("page",1);check("track",ch);press("right");
   const cycle=()=>{M._set_joyp_select(e,1);frames(10);press("B");M._set_joyp_select(e,0);frames(10)};
   const checkRoll=n=>{expectText(0,17,"HOLD A:EDIT B:BACK");expectText(18,16,"X"+n);};
   cycle();cycle();checkRoll(3);
   if(w===3){combo(["select","A"]);expectText(0,16,"SEL+A:SLIDE ON");}else expectText(0,16,"SEL+A:SLIDE OFF");
   if(w===3){assert.equal(read(symbols._screen+20*(15+state("floor_note")-25)+4),131);assert.equal(read(symbols._screen+64),62);}
   snap("melRoll"+ch+w);
   const count=state("roll_triggered");press("start");assert.equal(state("roll_triggered")-count,2);press("start");
   cycle();checkRoll(4);cycle();checkRoll(1);
   console.log("PASS melodic rolls",ch,w);return;
 }
 if(process.argv.includes("rollNumbers")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
   press("A");combo(["B","A"]);check("drum_piano",1);
   const roll=()=>combo(["select","right"]);
   roll();press("right");press("up");press("A");roll();press("right");press("up");press("A");roll();
   const cell=(x,y)=>read(symbols._screen+20*y+x);
   snap("rollNumbers");assert.equal(cell(4,9),130);assert.equal(cell(5,8),131);assert.equal(cell(6,7),20);
   press("down");assert.equal(cell(6,7),132);snap("rollGrid");
   press("B");check("page",7);press("select");go("right",5);check("icon",5);snap("toolbarProject");go("right",2);snap("toolbarSettings");
   console.log("PASS numbered drum rolls and cursor");return;
 }
 if(process.argv.includes("quickAdd")){
   press("down");press("A");press("A");finishSetup();press("up");combo(["select","A"]);
   check("page",7);check("rack_row",4);expectText(0,17,"B+\u2193:ADD");snap("quickKick");
   const add=()=>{M._set_joyp_B(e,1);frames(6);press("down");M._set_joyp_B(e,0);frames(10);};
   add();check("rack_plus",1);snap("quickAdd");press("B");check("rack_plus",0);check("page",7);check("rack_row",4);
   add();press("A");check("nav",17);check("choice",9);
   expectText(3,4,"SAMPLE LIBRARY");expectText(3,6,"NOISE SYNTH");expectText(1,10,"LIBRARY : SAMPLES");expectText(1,12,"NOISE   : GB SYNTH");snap("addLibrary");
   press("A");check("nav",7);expectText(2,1,"SAMPLE LIBRARY");snap("addGroups");
   press("B");check("nav",17);check("choice",9);
   press("down");check("choice",10);press("down");check("choice",9);
   press("A");press("left");go("down",2);press("A");check("nav",7);press("B");expectText(2,1,"SAMPLE LIBRARY");
   press("A");expectText(3,2,"CLAP");press("A");check("rack_plus",0);check("rack_row",1);press("B");expectText(3,6,"CLAP");
   console.log("PASS Kick to Add, cancel, library and clap");return;
 }
 if(process.argv.includes("quickRack")){
   const ch=Number(process.argv[4]);
   press("down");press("A");press("A");finishSetup();go("down",ch);
   snap("rackQuick"+ch);
   const quick=()=>{M._set_joyp_select(e,1);frames(7);press("A");M._set_joyp_select(e,0);frames(10);};
   quick();check("page",ch===3?7:1);check("nav",0);
   press("B");check("page",0);check("zone",0);check("track",ch);
   press("right");go("right",2);check("cursor",2);snap("rackGrid"+ch);
   quick();check("nav",5);press("B");check("nav",0);check("zone",1);check("cursor",2);
   if(ch<3){
     write(projectAddress+ch*16,49);write(projectAddress+512+ch*16,4);
     press("A");check("page",1);check("cursor",2);
     assert.equal(state("floor_note")+11-state("row"),49);
   }
   console.log("PASS quick rack",ch);return;
 }
 if(process.argv.includes("rackHeaders")){
   press("A");press("down");press("right");press("right");check("zone",1);check("cursor",1);
   snap("rackHeaders");
   for(let i=0;i<4;i++){
     if(!dmg)for(let row=2;row<4;row++)for(let x=0;x<20;x++)
       assert(read(symbols._attributes+80+60*row+x)&8,"Header gap at "+row+","+x);
     press("down");
   }
   console.log("PASS continuous Bass and Drums headers");return;
 }
 if(process.argv.includes("horizontal")){
    press("A");press("right");check("zone",1);check("cursor",0);
    go("right",15);check("cursor",15);snap("rack16");press("right");check("cursor",0);check("pattern",1);snap("rackNext");
    press("left");check("cursor",15);check("pattern",0);press("A");check("page",1);check("cursor",15);
    press("right");check("cursor",0);check("pattern",1);press("left");check("cursor",15);check("pattern",0);
    press("B");if(state("zone"))press("B");check("page",0);
    press("up");press("right");go("right",15);press("A");check("page",7);check("cursor",15);
    press("right");check("cursor",0);check("pattern",1);press("left");check("cursor",15);check("pattern",0);
    console.log("PASS horizontal rack, piano and drums boundaries");return;
 }
 if(process.argv.includes("templateImport")){
   const data=fs.readFileSync(path.join(root,"build/template-fixture.sav"));
   for(let bank=12;bank<=15;bank++){
     write(0x4000,bank);
     for(let i=0;i<8192;i++)write(0xa000+i,data[bank*8192+i]);
   }
   write(0x4000,3);
   go("down",3);press("A");go("down",3);press("A");finishSetup();
   assert.equal(read(projectAddress+1057),142);
   console.log("PASS Windows save to ROM template 3");return;
 }
 if(process.argv.includes("wormSafe")){
   press("down");press("A");press("A");check("nav",19);
   const before=read(projectAddress+1057);
   for(const b of ["select","B","up"])M["_set_joyp_"+b](e,1);
   frames(6);for(const b of ["B","up"])M["_set_joyp_"+b](e,0);frames(10);
   wormKeys.slice(1).forEach(b=>press(b,5));M._set_joyp_select(e,0);frames(24);
   check("nav",15);press("B");check("nav",19);check("choice",0);
   assert.equal(read(projectAddress+1057),before);
   console.log("PASS protected shortcut from setup");return;
 }
 if(process.argv.includes("myTemplates")){
   press("A");bar(5);go("down",5);press("A");check("nav",4);
   const legacy=()=>{write(0x4000,15);const copy=Buffer.from(Array.from({length:3*0x990},(_,i)=>read(0xa300+i)));write(0x4000,3);return copy;};
   const before=legacy();
   for(let i=0;i<5;i++){
     press("right");press("A");press("B");expectText(16,4+2*i,"   ");
     press("right");press("A");press("A");expectText(16,4+2*i,"OFF");press("down");
   }
   snap("disabledTemplates");press("B");check("nav",9);press("A");check("nav",4);
   for(let i=0;i<5;i++){
     expectText(16,4+2*i,"OFF");press("A");press("A");expectText(16,4+2*i,"   ");press("down");
   }
   assert.deepEqual(legacy(),before);snap("factoryTemplates");
   console.log("PASS five independent templates, cancel, remove, reopen, restore, slots 18-20 unchanged");return;
 }
 if(process.argv.includes("keyGuess")){
   press("down");press("A");press("A");finishSetup();
   for(const [x,pitch] of [37,41,44,37,42,48,39,46,37].entries())write(projectAddress+x,pitch);
   bar(5);go("down",4);press("A");expectText(2,15,"GUESS");snap("keyGuess");
   go("down",3);press("A");check("root",0);check("scale",2);press("A");check("guide_off",128);press("B");
   bar(5);press("down");press("A");check("message",1);
   press("down");press("A");check("nav",22);press("A");check("message",2);check("scale",2);check("guide_off",128);
   press("B");bar(2);write(symbols._cursor,12);write(symbols._floor_note,37);write(symbols._row,10);
   press("A");assert.equal(read(projectAddress+12),38);
   console.log("PASS suggested C major, saved guide off, chromatic entry");return;
 }
 if(process.argv.includes("setup")){
   press("down");press("A");press("A");check("nav",19);snap("newSetup");
   press("right");assert.equal(read(projectAddress+1057),121);
   press("down");press("right");check("root",1);
   press("down");press("right");check("scale",1);
   press("down");press("A");check("guide_off",128);check("scale",1);snap("guideOff");
   press("B");check("nav",0);bar(5);go("down",7);check("choice",4);press("A");check("nav",19);
   go("down",3);press("A");check("guide_off",0);snap("guideOn");
   go("down",2);press("A");check("studio",1);press("right");press("A");check("nav",19);check("root",2);
   press("down");press("A");press("right");press("B");check("nav",19);check("scale",1);press("B");
   bar(5);press("down");press("A");check("message",1);
   press("down");press("A");check("nav",22);press("A");check("message",2);check("root",2);check("scale",1);
   console.log("PASS setup, guide, transpose, cancel and reload");return;
 }
 function useSampleKick(){
   selectThenB();check("nav",24);press("select");check("nav",28);
   expectText(14,8,"NOI");press("right");expectText(14,8,"WAV");press("B");check("nav",24);press("B");check("nav",0);
 }
 function restoreLanes(){
   press("up");check("nav",17);
   for(let i=1;i<9;i++){press("down");press("A");}
   press("down");press("B");check("rack_row",4);
 }
 if(process.argv.includes("guideExtra")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");hold();snap("stepWindow");
   press("select");for(let j=0;j<11;j++){snap("lane"+j);if(j==6)press("A");press("select");}
   press("B");press("B");press("B");bar(5);press("down");press("A");snap("savePage");
   press("A");snap("confirmSave");press("B");press("B");
   check("confirm_action",0);
   console.log("PASS step lane screenshots");return;
 }
 if(process.argv.includes("halfPattern")||process.argv.includes("halfAll")){
   const all=process.argv.includes("halfAll");
   press("down");press("A");press("A");finishSetup();
   write(projectAddress,37);write(projectAddress+512,4);
   write(projectAddress+48,25);write(projectAddress+560,4);
   write(projectAddress+32,25);write(projectAddress+544,4);
   bar(0);press("A");go("up",5);check("choice",12);press("A");check("page",9);
   press("select");expectText(9,9,"K+P");
   if(all){go("select",6);expectText(13,9,"BAS DRM");}
   M._set_joyp_start(e,1);
   for(let f=0;f<40 && !read(symbols._remaining+3);f++)frames(1);
   check("remaining",8);assert.equal(read(symbols._remaining+2),all?8:4);assert.equal(read(symbols._remaining+3),all?8:4);
   assert.equal(read(projectAddress),37);
   console.log("PASS pattern half time");return;
 }
 if(process.argv.includes("guide")){
   press("A");press("select");snap("toolBar");press("up");snap("tempoBar");press("B");
   bar(5);snap("projectMenu");go("down",3);press("A");snap("songName");press("B");
   bar(0);press("A");go("down",3);press("A");snap("beatFx");press("B");
   bar(0);press("A");go("up",5);check("choice",12);press("A");snap("patBars");go("A",3);press("right");press("up");press("select");expectText(9,9,"K+P");go("select",6);expectText(13,9,"BAS DRM");snap("chainFour");press("select");press("B");
   bar(0);press("A");go("up",6);press("A");check("tools_open",1);snap("editTools");press("B");
   bar(4);go("A",4);press("up");check("tab",5);snap("submix");press("B");check("nav",6);press("B");
   for(const [row,id,title] of [[8,6,"groove"],[5,8,"velocity"],[7,9,"automation"],[9,10,"liveFx"]]){
     bar(0);press("A");go("down",row);press("A");
     if(id===9){expectText(1,1,"AUTOMATION");press("down");press("A");}
     check("tab",id);snap(title);press("B");
     if(id===9){expectText(1,1,"AUTOMATION");press("B");}
   }
   bar(7);check("nav",12);snap("settings");press("select");snap("memory");press("B");press("B");
   console.log("PASS manual screenshots");return;
 }
 if(process.argv.includes("sampleEnd")){
   press("down");press("A");press("A");finishSetup();
   const p=projectAddress;
   write(p+32,25);write(p+544,12);write(p+44,13);write(p+556,2);write(p+1035,3);
   go("down",2);press("right");press("A");hold();press("select");press("select");
   expectText(1,2,"808 SLIDE");expectText(6,13,"12");expectText(10,13,"EST");
   const width=()=>read(symbols._wave_plot+50);
   const initial=width();assert(initial>0&&initial<96);
   snap("sampleEnd");
   const trim=0xa000+272*8+13+2;
   write(0x4000,4);const saved=read(trim);write(trim,12);write(0x4000,3);
   press("right");assert(Math.abs(2*width()-initial)<=2,"gate affects audible width");
   write(0x4000,4);write(trim,saved);write(0x4000,3);press("left");
   write(p+32,37);press("right");assert(width()<initial);
   write(p+1057,240);press("right");assert(Math.abs(width()-initial)<=1);
   write(p+1035,1);press("right");assert.equal(width(),96);
   console.log("PASS sample end, pitch, tempo and WAV bypass",initial);return;
 }
 if(process.argv.includes("rollReturn")){
   const ch=+process.argv[4],p=projectAddress;
   press("down");press("A");press("A");finishSetup();write(p+1027+ch*4,0);
   go("down",ch);press("right");press("A");go("right",5);go("up",2);press("A");
   const fields=["cursor","row","floor_note","baridx","pattern","track","page"];
   const before=fields.map(state);
   hold();check("nav",8);press("select");check("nav",18);press("select");press("B");press("B");
   check("nav",0);assert.deepEqual(fields.map(state),before);
   press("select",65);snap("pianoHelp"+ch);press("B");assert.deepEqual(fields.map(state),before);
   console.log("PASS note, lane and help return",ch);return;
 }
 if(process.argv.includes("hearEdit")){
   press("down");press("A");press("A");finishSetup();write(projectAddress,37);write(projectAddress+512,6);
   write(symbols._song_mode,1);
   press("A");go("down",6);press("A");check("nav",18);press("A");check("playing",1);check("song_mode",0);
   press("up");expectText(13,2,"ON");snap("hearSlide");press("select");check("playing",1);press("start");check("playing",0);check("song_mode",1);
   press("A");check("playing",1);press("B");check("playing",0);check("song_mode",1);check("nav",5);
   press("up");press("A");check("tab",8);combo(["A","start"]);check("playing",1);check("song_mode",0);press("B");check("playing",0);check("song_mode",1);
   console.log("PASS pattern audition and song restore");return;
 }
 if(process.argv.includes("patchSlide")){
   const p=projectAddress;
   press("down");press("A");press("A");finishSetup();go("down",2);
   write(p+32,37);write(p+544,12);
   press("A");go("down",6);
   for(const [wav,id,pcm] of [[3,14,false],[1,1,true],[3,0,true],[1,0,false]]){
     write(p+1035,wav);
     write(0x4000,4);write(0xa000+212,(id&7)<<5);write(0xa000+213,(id>>3)<<5);write(0x4000,3);
     press("A");check("nav",18);expectText(1,2,pcm?"808 SLIDE":"BASS SLIDE");
     if(pcm)expectText(10,13,"EST");
     else assert.equal(read(symbols._wave_plot+50),96);
     press("B");check("nav",5);check("choice",6);
   }
   console.log("PASS Slide follows 808 and native pattern sounds");return;
 }
 if(process.argv.includes("instrumentSlide")){
   const ch=Number(process.argv[4]),pcm=process.argv.includes("pcm"),base=projectAddress+16*ch;
   press("down");press("A");press("A");finishSetup();go("down",ch);
   write(base,37);write(base+4,33);write(base+512,4);write(base+516,2);write(projectAddress+1027+ch*4,pcm?3:0);
   press("A");check("nav",5);go("down",6);check("choice",6);expectText(3,8,"SLIDE");snap("instrumentSlide"+ch);
   press("A");check("nav",18);expectText(1,2,pcm?"808 SLIDE":["PU1 SLIDE","PU2 SLIDE","BASS SLIDE"][ch]);
   combo(["select","right"]);expectText(12,14,"FAST");combo(["select","right"]);expectText(12,14,"SLOW");
   go("right",2);press("up");expectText(13,2,"ON");snap("slideFromMenu"+ch+(pcm?"pcm":""));
   press("B");check("nav",5);check("choice",6);press("A");expectText(13,2,"ON");press("down");expectText(13,2,"OFF");press("B");
   press("down");expectText(3,8,"AUTOMATION");press("A");press("down");press("A");check("tab",9);
   console.log("PASS direct instrument slide and automation",ch,pcm);return;
 }
 if(process.argv.includes("nativeSlide")){
   const ch=+process.argv[4],p=projectAddress,base=p+16*ch,from=ch===2?25:37;
   press("down");press("A");press("A");finishSetup();
   write(base,from);write(base+4,from-4);write(base+512,4);write(base+516,2);write(p+1027+ch*4,0);
   go("down",ch);press("right");press("A");go("right",2);combo(["select","A"]);expectText(0,16,"SEL+A:SLIDE ON");snap("nativeSlide"+ch);
   const cell=symbols._screen+20*(15+state("floor_note")-from)+4;
   assert.equal(read(cell+85),160);
   M._set_joyp_start(e,1);frames(4);M._set_joyp_start(e,0);frames(10);
   // The final sample can land inside a mixer bank switch. Read the
   // actual bend records from bank 3 after the last emulated frame.
   write(0x4000,3);
   assert.equal(read(0xbf45+ch),from-4);
   const u16=a=>read(a)+256*read(a+1);
   assert(((u16(symbols._ticks)-u16(0xbf4a+2*ch))&65535)<128,"slide lost the high byte of note time");
   console.log('PASS native bend',ch);return;
 }
 if(process.argv.includes("labNav")){
   const ch=Number(process.argv[4]),pcm=process.argv.includes("pcm");
   press("down");press("A");press("A");finishSetup();
   if(ch===2)write(projectAddress+1035,pcm?3:0);
   go("down",ch);press("A");go("down",2);press("A");press("down");check("focus",1);
   combo(["select","up"]);check("mod_page",7);press("A");press("down");
   press("select",65);snap("labHelp"+ch+(pcm?"PCM":""));expectText(1,2,"SOUND LAB");
   press("B");check("mod_page",7);check("focus",1);press("B");check("mod_page",0);check("focus",1);
   console.log("PASS lab navigation",ch,pcm);return;
 }
 if(process.argv.includes("toneBank")){
   const ch=Number(process.argv[4]),p=projectAddress+1035;
   press("down");press("A");press("A");finishSetup();write(p,0);
   go("down",ch);press("A");go("down",2);press("A");combo(["select","up"]);check("mod_page",7);
   press("A");press("up");check("focus",6);
   const names=["PLUGG","TRAP","CHIP","ACID","SUB","BELL","RUBBER","PAD"];
   for(let i=0;i<8;i++){
     expectText(11,15,names[i]);press("A");check("mod_page",7);
     if(ch===2)assert.equal(read(p),[0,10,2,20,11,24,22,28][i]);
     if(i===3||i===7)snap("lab"+names[i]+ch);
     press("right");
   }
   expectText(11,15,"PLUGG");press("left");expectText(11,15,"PAD");
   go("down",2);press("A");if(ch===2)assert.equal(read(p),0);
   press("A");if(ch===2)assert.equal(read(p),28);
   console.log("PASS eight Sound Lab presets and A/B channel",ch);return;
 }
 if(process.argv.includes("lab")){
   press("down");press("A");press("A");finishSetup();write(projectAddress+1035,0);
   go("down",2);press("A");go("down",2);press("A");combo(["select","up"]);check("mod_page",7);
   press("A");go("down",2);press("right");expectText(14,11,"1/16");press("down");press("A");snap("soundLab");
   go("up",2);press("A");expectText(14,11,"FREE");press("A");expectText(14,11,"1/16");
   press("B");press("B");press("B");bar(5);press("down");press("A");check("message",1);
   write(0x4000,4);assert.equal(read(0xa97f),16);write(0xa97f,0);write(0x4000,3);
   press("down");press("A");check("nav",22);press("A");check("message",2);
   write(0x4000,4);assert.equal(read(0xa97f),16);assert.equal(read(0xbdf0),0);write(0x4000,3);
   console.log("PASS Lab A/B and song recall");return;
 }
 if(process.argv.includes("slideLane")){
   const p=projectAddress;press("down");press("A");press("A");finishSetup();
   write(p+32,25);write(p+544,4);write(p+36,21);write(p+548,process.argv.includes("shortDest")?1:2);write(p+1035,3);
   go("down",2);press("right");press("A");go("right",2);combo(["select","A"]);expectText(0,16,"SEL+A:SLIDE ON");snap(process.argv.includes("shortDest")?"shortSlide":"slideRoll");
   const cell=symbols._screen+20*(15+state("floor_note")-25)+4;
   if(process.argv.includes("shortDest")){
     assert.equal(read(cell+84),164);
     go("right",2);go("down",4);
     for(let r=1;r<=3;r++){M._set_joyp_select(e,1);frames(10);press("B");M._set_joyp_select(e,0);frames(10);assert.equal(read(cell+84),160+r);snap("shortDest"+r);}
     console.log("PASS short slide rolls");process.exit(0);
   }
   const target=cell+85;assert.equal(read(target-1),172);assert.equal(read(target),160);assert.notEqual(read(cell),160);
   for(let j=84;j<320;j++)assert(![165,166].includes(read(symbols._screen+j)),"stray slide line");
   go("right",3);go("down",4);snap("slideSelected");assert.equal(read(target),160);go("up",4);go("left",3);
   combo(["select","A"]);expectText(0,16,"SEL+A:SLIDE OFF");go("left",2);hold();check("nav",8);press("select");check("nav",18);
   press("select");expectText(1,2,"808 SLIDE");press("up");expectText(13,2,"ON");go("right",2);
   expectText(6,12,"01");expectText(13,12,"04");expectText(6,13,"04");
   press("down");expectText(13,2,"OFF");press("up");expectText(13,2,"ON");
   snap("slideDetail");
   press("B");press("B");M._set_joyp_start(e,1);frames(4);M._set_joyp_start(e,0);frames(6);
   assert(read(symbols._slide_delta+1)&128,"expected downward slide");console.log("PASS descending PCM slide");return;
 }
 if(process.argv.includes("laneSave")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");hold();press("select");
   go("select",3);press("up");press("B");press("B");press("B");
   bar(5);press("down");press("A");check("message",1);press("down");press("A");check("nav",22);press("A");check("message",2);press("B");
   if(!state("zone"))press("right");press("A");hold();press("select");go("select",3);expectText(13,2,"50%");
   press("B");press("B");press("start");
   const seen=new Set();
   for(let f=0;f<1200;f++){frames(1);if(state("play_step")===0)seen.add(read(symbols._levels+7)>0);}
   assert.equal(seen.size,2,"chance must both play and skip");console.log("PASS saved probability, plays and skips");return;
 }
 if(process.argv.includes("lanes")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");hold();press("select");
   check("nav",18);expectText(1,2,"VELOCITY");press("down");expectText(15,2,"14");
   press("select");press("up");expectText(13,2,"LEFT");
   press("select");press("up");expectText(15,2,"26");
   press("select");press("up");expectText(13,2,"50%");
   press("select");go("up",2);expectText(15,2,"03");
   press("select");press("up");expectText(13,2,"RISE");press("select");
   press("A");assert.equal(read(projectAddress+1127),85);snap("quickFill");
   go("select",3);press("A");press("select");press("A");press("select");snap("laneVelocity");
   press("select");snap("lanePan");press("B");check("nav",11);press("B");press("B");
   bar(5);press("up");press("A");check("nav",14);combo(["select","A"]);check("nav",18);
   press("select");check("dj_next",9);press("start");press("down");snap("performance");
   M._set_joyp_A(e,1);frames(24);check("live",2);M._set_joyp_A(e,0);frames(24);check("live",0);
   press("B");check("nav",14);console.log("PASS lanes, fill, pan, rolls, scene and performance FX");return;
 }
 if(process.argv.includes("hatRuler")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
   press("down");press("right");press("right");check("track",3);check("rack_row",0);
   press("left");press("A");combo(["B","A"]);check("drum_piano",1);
   const ruler=()=>expectText(4,3,"1   2   3   4");
   hold();press("down");press("left");press("B");ruler();expectText(3,3," ");
   hold();go("down",3);press("right");press("B");
   snap("hatRuler");ruler();expectText(3,3,"L");
   press("start");frames(90);press("start");ruler();
   console.log("PASS hat ruler and pan");return;
 }
 if(process.argv.includes("panStep")){
   press("down");press("A");press("A");finishSetup();
   bar(4);go("A",4);press("up");check("tab",5);snap("submix");expectText(2,10,"KICK");
   press("up");check("staff",7);press("down");check("staff",0);press("B");press("B");press("B");
   press("up");press("right");press("A");selectThenB();press("select");expectText(14,8,"NOI");press("right");expectText(14,8,"WAV");press("B");press("B");press("A");combo(["B","A"]);check("drum_piano",1);
   hold();check("choice",3);go("down",3);press("right");
   expectText(13,15,"LEFT");assert.equal(read(symbols._pan+7),1);
   go("up",2);press("left");expectText(15,11,"14");snap("notePan");press("B");
   press("right");press("A");hold();go("down",3);go("right",2);expectText(13,15,"RIGHT");assert.equal(read(symbols._pan+7),2);
   press("B");press("B");press("B");bar(5);press("down");press("A");check("message",1);
   press("down");press("A");check("nav",22);press("A");check("message",2);press("B");
   bar(0);for(let i=0;i<4&&state("track")!==3;i++)press("down");check("track",3);if(!state("zone"))press("right");press("A");check("page",7);go("left",state("cursor"));combo(["B","A"]);check("drum_piano",1);
   hold();go("down",3);expectText(13,15,"LEFT");expectText(15,11,"14");press("B");
   press("right");hold();go("down",3);expectText(13,15,"RIGHT");
   press("B");press("B");press("B");
   M._set_joyp_start(e,1);
   const routes=new Set();
   for(let f=0;f<120;f++){
     frames(1);if(f===12)M._set_joyp_start(e,0);
     if(state("playing")&&(read(0xff26)&4))routes.add(read(0xff25)&0x44);
   }
   assert(routes.has(64)&&routes.has(4),JSON.stringify([...routes]));
   press("start");check("playing",0);
   console.log("PASS active mixer and drum note pan/velocity across save and load");return;
 }
 if(process.argv.includes("noisePan")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
   press("down");press("A");press("down");press("A");press("A");check("track",3);check("nav",28);press("B");press("B");press("A");
   hold();go("up",3);press("A");check("drum_piano",1);
   hold();go("down",3);press("right");expectText(13,15,"LEFT");
   assert.equal(read(symbols._pan+3+state('drum_kind')),1);press("B");press("right");press("A");
   hold();go("down",3);go("right",2);expectText(13,15,"RIGHT");assert.equal(read(symbols._pan+3+state('drum_kind')),2);
   press("B");press("B");press("B");M._set_joyp_start(e,1);
   const routes=new Set();
   for(let f=0;f<120;f++){
     frames(1);if(f===12)M._set_joyp_start(e,0);
     if(state("playing")&&(read(0xff26)&8))routes.add(read(0xff25)&0x88);
   }
   assert(routes.has(128)&&routes.has(8),JSON.stringify([...routes]));
   console.log("PASS independent noise routing");return;
 }
 // Seed the two on-disk label variants independently of a name editor.
 function oldLabels(packed,kit={},melodic=[]){
   const image=Buffer.alloc(81);
   function encode(name){
     const result=Buffer.alloc(6);
     for(let i=0;i<name.length;i++){
       const bit=6*i,v=(name.charCodeAt(i)-31)<<(bit&7);
       result[bit>>3]|=v;if((bit&7)>2)result[(bit>>3)+1]|=v>>8;
     }
     return result;
   }
   for(let i=0;i<9;i++){
     const name=kit[i+1]||"";
     if(packed){
       encode(name).copy(image,9*i);
       const label=encode(melodic[Math.floor(i/3)]||""),src=(i%3)*2;
       label.copy(image,9*i+6,src,src+2);image[9*i+8]=254;
     }else image.write(name,9*i,8,"ascii");
   }
   write(0x4000,4);image.forEach((v,i)=>write(0xa000+2318+i,v));write(0x4000,3);
   return image;
 }
 function checkOldLabels(expected){
   write(0x4000,4);
   const image=Buffer.from(Array.from({length:81},(_,i)=>read(0xa000+2318+i)));
   write(0x4000,3);assert.deepEqual(image,expected,"preserve the complete label trailer");
 }
 if(process.argv.includes("customRow")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
   press("down");press("left");oldLabels(true,{6:"AB"},["OLD PU1","OLD PU2","OLD BASS"]);
   combo(["select","down"]);expectText(3,8,"MOVE UP");press("B");expectText(3,6,"AB");
   combo(["select","down"]);press("A");press("right");check("track",2);press("B");press("B");expectText(3,6,"AB");check("track",2);
   for(let j=0;j<4;j++){press("down");press("right");check("track",3);}
   go("up",4);check("track",2);combo(["select","down"]);press("A");press("left");check("track",2);expectText(1,14,"OTHER BANK FULL");
   console.log("PASS existing alias, engine back, full bank");return;
 }
 if(process.argv.includes("rackWindows")){
   press("down");press("A");press("A");finishSetup();
   function windows(){
     const ch=state("track"),where=state("page"),add=state("rack_plus");
     press("select");check("nav",1);check("icon",0);
     expectText(2,4,"1 CHANNEL RACK");expectText(4,12,"MORE / SHORTCUTS");
     assert(!text(0,3,20).includes("RENAME"));
     press("left");check("icon",8);expectText(2,13," FIRST BEAT GUIDE");
     press("right");check("icon",0);press("up");check("nav",2);
     press("down");check("nav",1);check("icon",0);
     if(!ch)snap("rackWindows");
     press("B");check("nav",0);check("page",where);check("track",ch);check("rack_plus",add);
   }
   windows();press("down");windows();press("down");press("start");check("playing",1);
   windows();check("playing",1);press("start");press("down");windows();
   press("right");press("A");check("page",7);windows();
   press("down");check("rack_plus",1);windows();
   console.log("PASS nine Windows destinations, direct tempo, playback and rack focus");return;
 }
 if(process.argv.includes("rackActions")){
   press("down");press("A");press("A");finishSetup();
   for(let ch=0;ch<4;ch++){
     check("track",ch);press("A");check("nav",5);
     const melodic=ch<3;
     expectText(16,3,ch<2?"15":melodic?"14":"12");
     press("up");expectText(3,14,"LIVE FX");go("up",melodic?2:1);expectText(3,melodic?10:12,melodic?"ONE SOUND":"PRODUCE FX");
     go("up",melodic?2:3);expectText(3,8,"PATTERN BARS");
     press("up");expectText(3,8,"EDIT TOOLS");
     press("A");check("tools_open",1);check("tool_choice",0);expectText(3,4,"UNDO");
     press("B");check("tools_open",0);check("track",ch);
     if(state("nav"))press("B");
     if(melodic)press("down");
   }
   press("right");press("A");check("page",7);combo(["B","select"]);
   expectText(3,4,"UNDO");go("up",3);check("tool_choice",12);expectText(3,10,"PASTE DRUMS");
   press("down");expectText(3,12,"RENAME SONG");press("A");check("page",6);
   press("B");check("page",4);
   console.log("PASS instrument actions, edit tools, song name and wrap");return;
 }
 if(process.argv.includes("rowNoise")||process.argv.includes("rowQuick")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
   press("down");press("A");press("down");press("A");press("down");press("A");
   check("nav",28);press("B");press("B");check("track",3);check("rack_row",0);
   oldLabels(false,{6:"NOI HAT"});
   press("A");assert(read(projectAddress+1131)&1);
   const row=state("rack_row"),step=state("cursor"),lane=state("track");
   if(process.argv.includes("rowQuick")){
     press("select",65);expectText(3,4,"RENAME");expectText(3,5,"ROLL");expectText(1,4,">");snap("rowQuick");press("down");
     press("A");check("nav",11);check("choice",5);press("B");check("nav",0);
     check("page",7);check("cursor",step);check("rack_row",row);check("track",lane);
     press("select",65);go("up",2);press("A");
   }else combo(["select","down"]);
   check("nav",17);check("choice",11);expectText(3,4,"ENGINE/EDIT NOI");
   expectText(3,6,"CHANGE SOUND");expectText(3,8,"MOVE UP");expectText(3,10,"MOVE DOWN");
   press("up");check("choice",14);press("down");check("choice",11);
   press("start");check("playing",1);
   let hit=false;
   for(let f=0;f<180;f++){frames(1);if(read(0xff26)&8)hit=true;}
   assert(hit,"NOI hit while browsing row actions");
   press("start");check("playing",0);press("B");expectText(3,6,"NOI HAT");
   console.log("PASS live noise, legacy label, focused row and menu wrap");return;
 }
 if(process.argv.includes("aliases")||process.argv.includes("legacyAliases")){
   const packed=process.argv.includes("aliases"),names=["ABCDEFGH","PLUCK","REESE"];
   press("down");press("A");press("A");finishSetup();
   const expected=oldLabels(packed,{4:"OPEN HAT",6:"SNR",9:"CRASH"},names);
   bar(5);press("down");press("A");check("message",1);
   oldLabels(false);press("down");press("A");check("nav",22);press("A");check("message",2);press("B");check("page",0);
   checkOldLabels(expected);
   if(packed)for(let ch=0;ch<3;ch++)expectText(10,4+ch*3,names[ch]);
   press("up");if(!state("zone"))press("right");press("A");expectText(3,4,"OPEN HAT");
   press("B");bar(4);go("A",4);press("up");check("tab",5);
   if(packed)for(let ch=0;ch<3;ch++)expectText(2,4+ch*2,names[ch]);
   expectText(2,10,"OPEN HAT");checkOldLabels(expected);snap(packed?"aliasMix":"legacyMix");
   console.log("PASS existing "+(packed?"packed":"legacy")+" labels, SAV reload and submix order");return;
 }
 if(process.argv.includes("synthLabels")){
   press("down");press("A");press("A");finishSetup();
   oldLabels(false,{4:"OPEN HAT",6:"PERC"});
   const edit=(ch,engine=["PU1","PU2","WAV"][ch])=>{
     press("A");check("nav",5);go("down",5);check("choice",10);expectText(3,8,"RENAME");expectText(14,2,engine);if(ch===0)snap("synthNameEntry");
     press("A");check("nav",17);expectText(1,2,"RENAME SOUND");expectText(15,2,["PU1","PU2","BASS"][ch]);
     expectText(2,4,"WHOLE CHANNEL");
   };
   const skip=(engine="PCM")=>{
     press("A");check("nav",5);go("down",8);check("choice",10);expectText(3,8,"EDIT TOOLS");expectText(14,2,engine);
     press("B");check("nav",0);
   };
   edit(0);press("up");press("B");check("nav",5);check("choice",10);press("B");check("nav",0);
   edit(0);for(let i=0;i<8;i++){go("up",i+1);if(i<7)press("right");}
   expectText(6,7,"ABCDEFGH");snap("nameSynth");press("A");expectText(10,4,"ABCDEFGH");
   press("down");edit(1);go("select",2);press("A");expectText(10,7,"PLUCK");
   press("down");write(projectAddress+1035,3);skip();
   write(0x4000,4);write(0xa882,95);write(0x4000,3);skip("SPEECH");
   write(0x4000,4);write(0xa882,15);write(0xa0d4,192);write(0xa0d5,32);write(0x4000,3);
   edit(2);press("B");press("B"); // Native shape overrides global 808 in this pattern
   write(0x4000,4);write(0xa0d4,32);write(0xa0d5,0);write(0x4000,3);
   write(projectAddress+1035,10);skip(); // A sample locked to the pattern
   write(0x4000,4);write(0xa0d4,0);write(0x4000,3);
   write(projectAddress+1035,30);edit(2,"PU1");press("B");press("B"); // bass on PU1
   write(projectAddress+1035,10);edit(2);go("up",3);press("A");expectText(10,10,"C");
   press("down");press("right");press("A");expectText(3,4,"OPEN HAT");
   press("select",65);expectText(3,4,"RENAME");press("A");go("select",2);press("A");expectText(3,4,"SNARE");
   bar(5);press("down");press("A");check("message",1);oldLabels(false);
   press("down");press("A");press("A");check("message",2);press("B");
   expectText(10,4,"ABCDEFGH");expectText(10,7,"PLUCK");expectText(10,10,"C");
   press("up");if(!state("zone"))press("right");press("A");expectText(3,4,"SNARE");
   console.log("PASS synth-only aliases, cancellation, packed slots, drum preservation and SAV reload");return;
 }
 if(process.argv.includes("noiseLabels")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
   const instrument=label=>{combo(["select","A"]);expectText(1,2,"DRUM / "+label);press("B");check("page",7);};
   instrument("NOISE"); // Fixed kick is on track 2, even when it uses NOI
   press("down");press("left");check("track",3);check("rack_row",0);
   const p=projectAddress,initial=Buffer.from(Array.from({length:1143},(_,i)=>read(p+i)));
   const quick=()=>{press("select",65);expectText(3,4,"RENAME");press("A");check("nav",17);expectText(15,2,"NOI");expectText(2,4,"DRUM ROW");};
   quick();press("up");press("B");check("nav",0);check("page",7);
   quick();press("up");press("right");go("up",2);expectText(6,7,"AB");snap("nameNoise");press("A");expectText(3,6,"AB");
   assert.deepEqual(initial,Buffer.from(Array.from({length:1143},(_,i)=>read(p+i))));
   press("A");assert(read(p+1131)&1);
   write(0xbf60,32);write(0xbf68,11);
   quick();press("right");press("up");expectText(6,7,"AC");press("start");check("playing",1);
   let hit=false;
   for(let f=0;f<180;f++){frames(1);if(read(0xff26)&8)hit=true;}
   assert(hit,"noise active while editing label");expectText(6,7,"AC");press("A");check("playing",1);press("start");
   expectText(3,6,"AC");assert.equal(read(0xbf60),32);assert.equal(read(0xbf68),11);
   press("select",65);press("left");expectText(3,6,"AB");
   press("select",65);press("right");expectText(3,6,"AC");
   const swap=dir=>{combo(["select","down"]);press("A");press(dir);press("B");press("B");expectText(3,6,"AC");};
   swap("right");check("track",2);instrument("WAV");press("select",65);expectText(3,4,"ROLL");press("B");
   press("right");press("select",65);expectText(3,4,"PIANO ROLL");press("B");
   swap("left");check("track",3);quick();press("B");check("cursor",1);
   bar(5);press("down");press("A");check("message",1);oldLabels(false);
   press("down");press("A");press("A");check("message",2);press("B");
   press("up");if(!state("zone"))press("right");press("A");expectText(3,6,"AC");
   console.log("PASS active NOI-only alias on empty pad and hit, playback, brush isolation, undo/redo, WAV round trip and SAV");return;
 }
 if(process.argv.includes("rowEdit")){
   const p=projectAddress,hit=(pat,k)=>p+1119+20*pat+2*k;
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
   press("down");press("A");check("nav",17);check("choice",9);snap("addEngine");
   press("up");check("choice",10);press("A");check("nav",7);press("down");press("A");check("nav",28);
   expectText(14,8,"NOI");press("down");press("right");const env=read(0xa500);
   press("B");press("B");check("nav",0);check("track",3);check("rack_row",0);
   press("right");press("A");assert.equal(read(hit(0,6)),2);write(hit(7,6),4);write(0xa061,90);
   const options=()=>{combo(["select","down"]);check("nav",17);check("choice",11);};
   oldLabels(false,{6:"HI-HAT"});options();expectText(3,4,"ENGINE/EDIT NOI");expectText(3,8,"MOVE UP");
   check("footer_line",119);expectText(4,15,"QUICK MOVE");expectText(2,16,"CHOOSE");expectText(0,17,"B:BACK");
   assert.equal(read(0x9800+14*32),0,"row 14 must remain part of the editor");
   snap("rowMenu");press("B");expectText(3,6,"HI-HAT");
   assert.equal(read(0xa500),env);assert.equal(read(hit(0,6)),2);
   options();press("A");check("nav",28);press("right");check("track",2);check("rack_row",1);expectText(14,8,"WAV");snap("rowWav");
   assert.equal(read(hit(0,1)),2);assert.equal(read(hit(7,1)),4);assert.equal(read(0xa011),90);
   press("left");check("track",3);check("rack_row",0);expectText(14,8,"NOI");snap("rowNoise");
   assert.equal(read(0xa500),env);assert.equal(read(hit(0,6)),2);assert.equal(read(hit(7,6)),4);assert.equal(read(0xa061),90);
   press("B");press("B");check("nav",0);expectText(3,6,"HI-HAT");
   press("down");press("left");options();go("down",2);press("A");expectText(3,8,"HI-HAT");
   press("B");bar(5);press("down");press("A");check("message",1);
   press("down");press("A");check("nav",22);press("A");check("message",2);press("B");check("page",0);
   press("up");if(!state("zone"))press("right");press("A");expectText(3,8,"HI-HAT");
   console.log("PASS engine swap, name, reorder, undo-safe lane data and SAV reload");return;
 }
 if(process.argv.includes("freeRack")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
   expectText(3,4,"KICK");expectText(2,6,"+ ADD");snap("emptyRack");
   hold();check("nav",11);check("choice",5);assert.equal(read(projectAddress+1127)&1,1);
   go("right",2);expectText(10,15,"TRI");snap("stepRoll");assert.equal(read(0xa040)>>6,2);
   go("up",3);press("A");check("drum_piano",1);press("B");check("nav",11);press("B");check("page",7);
   press("down");press("A");press("A");check("nav",7);press("right");press("down");snap("pickKit");press("A");
   check("nav",7);press("B");check("nav",0);check("rack_row",1);expectText(3,6,"TICK");press("right");press("A");assert.equal(read(projectAddress+1121),2);
   press("down");press("A");press("A");press("right");go("down",2);press("A");
   check("nav",7);press("B");expectText(3,8,"TIN");combo(["B","up"]);expectText(3,6,"TIN");expectText(3,8,"TICK");
   press("down");press("down");press("A");press("down");press("A");press("A");check("track",3);check("nav",28);expectText(1,0,"NOISE OSC");press("B");check("nav",7);press("B");snap("customRack");
   press("B");bar(5);press("down");press("A");check("message",1);
   press("down");press("A");check("nav",22);press("A");check("message",2);press("B");check("page",0);
   check("track",0);press("up");if(!state("zone"))press("right");press("A");expectText(3,6,"TIN");expectText(3,8,"TICK");
   for(let i=0;i<6&&state("rack_row")!==4;i++)press("up");go("down",2);press("right");hold();check("choice",5);go("up",5);press("A");check("nav",7);
   press("right");press("A");check("nav",7);press("B");check("nav",11);press("B");check("nav",0);check("rack_row",1);
   assert.equal(read(projectAddress+1121),2);expectText(3,6,"TIN");
   console.log("PASS empty + add, duplicate hats, reorder, noise, hold to roll, piano, reload and replace");return;
 }
 if(process.argv.includes("protectHistory")){
   press("down");press("A");press("A");finishSetup();bar(5);go("left",4);check("save_slot",16);press("down");press("A");check("message",1);
   press("up");press("left");check("save_slot",15);press("down");press("A");check("message",1);press("B");
   const records=()=>{let data=[];for(const bank of [13,14]){write(0x4000,bank);for(let j=0xa980;j<0xc000;j++)data.push(read(j));}write(0x4000,3);return data;};
   const before=records();press("right");press("A");check("page",1);
   for(let j=0;j<4;j++){press("A");press("right");}
   assert.deepEqual(records(),before);press("select",65);press("left");check("undo_valid",1);assert.deepEqual(records(),before);
   console.log("PASS occupied slots 16/17 byte-identical across edits and undo");return;
 }
 if(process.argv.includes("autoDraw")){
   press("down");press("A");press("A");finishSetup();press("A");go("down",7);combo(["select","A"]);check("tab",9);
   const get=(p,x)=>{write(0x4000,4);let v=read(0xa000+p*272+208+x);write(0x4000,3);return v;};
   const other=get(1,1);press("up");combo(["A","right"]);assert.equal(get(0,0),get(0,1));assert.notEqual(get(0,1),other);
   combo(["select","right"]);check("pattern",1);assert.equal(get(1,1),other);
   console.log("PASS drawn automation isolated to pattern");return;
 }
 if(process.argv.includes("midiTake")){
   press("up");press("A");go("down",6);press("right");check("linkmode",1);press("B");go("down",2);press("A");press("A");finishSetup();
   go("down",2);press("right");press("A");check("track",2);check("page",1);
   press("select",65);press("start",5);check("playing",1);expectText(0,16,"MIDI IN");
   const inject=b=>{write(0xff01,b);write(0xff0f,read(0xff0f)|8);frames(3)};
   inject(144);inject(36);inject(90);frames(19);inject(128);inject(36);inject(0);frames(6);
   const p=projectAddress,notes=Array.from({length:16},(_,i)=>read(p+32+i)),k=notes.indexOf(13);
   assert(k>=0);assert(read(p+544+k)>1);expectText(4,3,"13");snap("midiTake");press("B");check("playing",0);
   write(0x4000,4);assert.equal(read(0xa020+k),12);write(0x4000,3);
   console.log("PASS MIDI note, length, velocity, CH1 to bass",k,read(p+544+k));return;
 }
 if(process.argv.includes("recordTake")){
   press("down");press("A");press("A");finishSetup();press("right");press("A");check("page",1);
   press("select",65);expectText(0,16,"START:REC");press("start",5);check("playing",1);expectText(1,0,"REC / LIVE");
   press("right",5);expectText(11,3,"1/8");const lag=[];
   for(let i=0;i<3;i++){
     if(i)press("up",5);
     M._set_joyp_A(e,1);let f=0;do{frames(1);f++;}while(!(read(0xff26)&1)&&f<12);lag.push(f);
     M._set_joyp_A(e,0);frames(24);
   }
   snap("recordTake");press("B");check("playing",0);check("page",1);
   const notes=Array.from({length:16},(_,i)=>read(projectAddress+i));assert(notes.some(Boolean));assert(notes.every((v,i)=>!v||!(i&1)));
   press("select",65);press("left");for(let i=0;i<16;i++)assert.equal(read(projectAddress+i),0);
   console.log("PASS quantized take, undo, frames",lag,notes.join(","));return;
 }
 if(process.argv.includes("bassPair")){
   press("down");press("A");press("A");finishSetup();
   for(let ch=0;ch<2;ch++){
     if(ch)press("down");
     bar(1);go("up",3-ch);snap("bassPair"+ch);press("A");check("staff",ch);
     press("B");press("B");press("B");expectText(2,4+ch*3,"BASS");
   }
   snap("pulseBassRack");bar(3);expectText(0,5,"BAS");expectText(0,7,"BAS");snap("pulseBassList");
   console.log("PASS dual bass presets and labels");return;
 }
 if(process.argv.includes("pulseReturn")){
   press("down");press("A");press("A");finishSetup();
   for(let ch=0;ch<2;ch++){
     if(ch)press("down");
     for(const [preset,role] of [[12,"KICK"],[2,ch?"MELODY":"HARMONY"],[16,"BASS"],[2,ch?"MELODY":"HARMONY"]]){
       bar(1);
       const curr=Number(text(15,2,2))-1;
       assert(curr>=0&&curr<19,"browser position "+text(0,2,20));
       if(curr!==preset)go(curr<preset?"down":"up",Math.abs(curr-preset));
       press("A");press("B");if(state("nav")===7)press("B");if(state("nav")===1)press("B");
       expectText(2,4+ch*3,role);if(preset===2)expectText(10,4+ch*3,"PLUCK");
       if(!dmg)assert.equal(read(symbols._attributes+82+ch*60),8+(preset===2?ch+2:preset===12?4:5));
     }
   }
   console.log("PASS Kick and bass to Pluck on both pulse strips");return;
 }
 if(process.argv.includes("multiBrush")){
   const ch=Number(process.argv[4]||0),p=projectAddress+ch*16;
   press("down");press("A");press("A");finishSetup();go("down",ch);bar(2);
   press("A");hold();press("up");check("choice",11);go("left",7);
   expectText(8,15,"KICK DEEP");expectText(6,17,"A:TRY");
   press("up");check("choice",10);press("A");expectText(8,13,"KICK DEEP");
   press("B");go("right",2);expectText(0,2,"P13");press("A");expectText(0,2,"I13");
   hold();go("up",2);press("A");expectText(8,13,"OFF");press("B");
   go("right",2);press("A");hold();go("up",3);check("choice",9);
   expectText(2,11,"USED");expectText(10,11,"02");snap("used"+ch);
   press("right");press("left");press("A");expectText(8,13,"KICK DEEP");press("B");
   bar(0);expectText(2,4+ch*3,"MULTI");bar(3);expectText(0,5+2*ch,"MIX");
   snap("multiPlaylist"+ch);bar(4);expectText(4+4*ch,3,"MIX");snap("multiMixer"+ch);
   press("start");check("playing",1);frames(120);press("start");check("playing",0);
   assert(read(p)&&read(p+2)&&read(p+4));
   console.log("PASS mixed pulse brush, used sounds, rack, playlist, mixer and play",ch);return;
 }
 if(process.argv.includes("pulseNote")){
   const ch=Number(process.argv[4]||0),p=projectAddress+ch*16;
   press("down");press("A");press("A");finishSetup();go("down",ch);bar(2);
   check("track",ch);check("page",1);
   const get=(x)=>{write(0x4000,1);const a=0xa510+ch*10;
     const v=((read(a+(x>>1))>>(4*(x&1)))&15)+16*((read(a+8+(x>>3))>>(x&7))&1);
     write(0x4000,3);return v;};
   for(const [x,id,name] of [[0,17,"BASS SUB"],[2,13,"KICK DEEP"],[4,3,"PLUCK"]]){
     if(x)go("right",2);
     press("A");assert(read(p+x));hold();check("nav",8);press("up");check("choice",11);
     const prior=x===2?17:x===4?13:0;
     assert.equal(get(x),prior,"paint retains the previous instrument");
     const delta=(id+20-prior)%20;
     go(delta>10?"left":"right",Math.min(delta,20-delta));assert.equal(get(x),id);
     expectText(8,15,name);if(x===2)snap("pulseNote"+ch);
     press("B");check("nav",0);expectText(0,2,"I"+String(id).padStart(2,"0"));
   }
   press("right");snap("pulseColors"+ch);
   if(!dmg)for(const [x,ink] of [[0,5],[2,4],[4,ch+2]]){
     const y=15+state("floor_note")-read(p+x);
     assert.equal(read(symbols._attributes+20*y+x+4),ink,"note color "+x);
   }
   press("left");hold();press("A");press("B");assert.equal(get(5),3,"duplicate");
   bar(0);expectText(2,4+ch*3,"MULTI");expectText(10,4+ch*3,"03 SOUNDS");snap("pulseRack"+ch);
   if(!dmg)for(const [x,ink] of [[0,5],[2,4],[4,ch+2]])assert.equal(read(symbols._attributes+103+60*ch+x),ink,"rack "+x);
   bar(5);press("down");press("A");check("message",1);
   write(0x4000,1);write(0xa510+ch*10,0);write(0x4000,3);
   press("down");press("A");press("A");check("message",2);assert.equal(get(0),17);
   if(state("nav")===19)finishSetup();bar(5);go("down",2);
   write(0x4000,5);write(0xbe26,read(0xbe26)^1);write(0x4000,3);
   press("A");press("A");check("message",2);assert.equal(get(0),0);
   console.log("PASS pulse note locks, colors, duplication, save and corrupt fallback",ch);return;
 }
 if(process.argv.includes("voiceKeys")){
   press("down");press("A");press("A");finishSetup();go("down",2);bar(1);press("A");
   press("up");go("left",2);expectText(0,2,"SPEECH");press("down");check("focus",0);
   const samples=new Set();
   for(let i=0;i<36;i++){
     press(i?"right":"A");assert(audioFrames>0,"voice silent "+i);
     const bank=read(symbols._pcm_bank+2),slot=symbols._chop_slot;
     const offset=read(slot)+256*read(slot+1),size=read(slot+2)+256*read(slot+3);
     assert.equal(bank,27+Math.floor(i/12));assert.equal(size,dmg?384:768);
     assert.equal(offset,512+1152*(i%12)+(dmg?768:0));samples.add(bank+":"+offset);
     if(i===14){
       expectText(1,8,"TE");expectText(16,8,"MO");
       expectText(2,9,"UNIT");expectText(8,9,"15/36");expectText(15,9,"BI");
       expectText(3,15,"RELEASE");snap("voiceKeys");
     }
   }
   assert.equal(samples.size,36);go("B",3);expectText(2,10,"SPEECH");bar(2);check("track",2);
   press("A");expectText(0,16,"A:NOTE HOLD A:EDIT");expectText(0,17,"SPEECH");snap("voiceRoll");press("start");check("playing",1);press("start");
   console.log("PASS voice bank, 36 playable units and piano roll");return;
 }
 if(process.argv.includes("slicer")){
   const p=projectAddress,u16=a=>read(a)+256*read(a+1);
   press("down");press("A");press("A");finishSetup();go("down",2);bar(1);press("A");
   press("up");check("focus",7);press("right");expectText(0,2,"ENG:WAV");
   press("right");expectText(0,2,"SPEECH");go("right",2);
   for(const count of [4,8,12]){
     write(0x4000,4);write(0xa000+2178,15|(count<<2));write(0x4000,3);press("A");expectText(0,2,"SMP");expectText(4,2,String(count).padStart(2,"0"));
     press("A");assert(u16(symbols._chop_slot+2)>0);snap("chops"+count);
   }
   press("B");press("B");press("B");expectText(2,10,"SAMPLER");snap("samplerRack");
   bar(2);check("page",1);check("track",2);
   const cut=()=>String(1+(state("floor_note")+10-state("row"))%12).padStart(2,"0");
   expectText(0,2,"C"+cut());
   write(symbols._scale,1);write(symbols._guide_off,0);
   const cuts=new Set();
   for(let j=0;j<12;j++){
     press("up");expectText(0,2,"C"+cut());cuts.add(cut());
   }
   snap("cutIndex");
   assert.equal(cuts.size,12,"scale guide must leave every slice accessible");
   write(symbols._scale,0);
   const addr=symbols._chop_slot;
   for(let i=0;i<12;i++){write(p+32+i,25+i);write(p+544+i,1);}
   bar(3);expectText(0,9,"SMP");snap("samplerPlaylist");
   const positions=new Set();let heard=false;
   M._set_joyp_start(e,1);
   for(let f=0;f<250;f++){
     if(f===8)M._set_joyp_start(e,0);frames(1);
     if(read(0xff26)&4)heard=true;
     if(u16(symbols._pcm_index+4)===addr)positions.add(u16(addr));
   }
   assert(heard);assert.equal(positions.size,12);press("start");
   bar(5);press("down");press("A");check("message",1);
   write(0x4000,4);write(0xa000+2178,15);write(0x4000,3);
   press("down");press("A");check("nav",22);press("A");check("message",2);
   write(0x4000,4);assert.equal(read(0xa000+2178)&48,48);write(0x4000,3);
   console.log("PASS sampler 4/8/12, 12 offsets, WAV, playlist and save");return;
 }
 if(process.argv.includes("patchTails")){
   const p=projectAddress,u16=a=>read(a)+256*read(a+1);
   press("down");press("A");press("A");finishSetup();
   const put=(bank,a,n)=>{write(0x4000,bank);write(a,n);write(0x4000,3);};
   const patch=id=>{put(4,0xa000+212,(id&7)<<5);put(4,0xa000+213,(id>>3)<<5);};
   const play=sample=>{
     M._set_joyp_start(e,1);
     for(let f=0;f<100;f++){
       if(f===5)M._set_joyp_start(e,0);
       frames(1);if(state("playing"))sample(state("play_step"));
     }
     press("start");check("playing",0);
   };
   // Start on a sample lock. The second onset inherits REESE and rolls.
   // A snare then borrows WAV for one step of the held REESE.
   for(let j=0;j<20;j++)write(p+1119+j,0);
   write(p+1057,90);write(p+1035,3);write(p+32,25);write(p+544,1);
   write(p+34,25);write(p+546,7);write(p+1121,16);
   put(4,0xa000+2176+26+4,0);put(4,0xa000+2178,15|64);
   put(4,0xa000+34,64);put(2,0xbb00,1);patch(14);write(0xbf49,1);
   let first=false,rolled=false,borrowed=false,resumed=false,wrong=false;
   play(step=>{
     const pcm=read(symbols._pcm_active+2),wave=read(0xff26)&4;
     if(!step&&pcm&&wave)first=true;
     if(step===2&&state("roll_triggered"))rolled=true;
     if(step>=2&&step<9&&pcm)wrong=true;
     if(step===4&&state("native_hold")&&read(symbols._pcm_active+3))borrowed=true;
     if(step>=6&&step<9&&wave&&!pcm&&!read(symbols._pcm_active+3))resumed=true;
   });
   assert(first&&rolled&&!wrong&&borrowed&&resumed,JSON.stringify({first,rolled,wrong,borrowed,resumed}));
   assert.equal(read(0xbf49),1,"playing bass changed zoom");assert.equal(read(p+1035),3);
   // Reverse the override. A rolled PCM note should restart and remain
   // PCM after the drum, even when the channel defaults to native WAV.
   write(p+1035,0);write(p+32,1);write(p+544,9);write(p+34,0);write(p+1121,4);
   put(4,0xa000+32,64);put(4,0xa000+34,0);patch(1);
   let prev=0,restart=false,duck=false,restored=false;
   play(step=>{
     const pos=u16(symbols._pcm_position+4),pcm=read(symbols._pcm_active+2);
     if(!step&&pcm){if(pos<prev)restart=true;prev=pos;}
     if(step===2&&state("cross_mix")&&pcm)duck=true;
     if(step>=4&&step<=6&&!state("cross_mix")&&pcm&&(read(0xff26)&4))restored=true;
   });
   assert(restart&&duck&&restored,JSON.stringify({restart,duck,restored}));
   assert.equal(read(p+1035),0);
   console.log("PASS sample lock, native and PCM rolls, drum handoff and zoom");return;
 }

 if(process.argv.includes("saveGuard")){
   const p=projectAddress;
   function block(b,a,n){
     write(0x4000,b);
     try{return Buffer.from(Array.from({length:n},(_,i)=>read(a+i)))}
     finally{write(0x4000,3)}
   }
   function put(b,a,v){write(0x4000,b);write(a,v);write(0x4000,3)}
   const saved=()=>[block(0,0xa000,1151),block(1,0xa000,1284),block(5,0xa000,2432),block(2,0xb504,72)];
   const active=()=>[Buffer.from(Array.from({length:1399},(_,i)=>read(p+i))),
                     block(3,0xa000,1284),block(4,0xa000,2432),block(2,0xbb00,64)];
   function overwrite(){press("A");check("confirm_action",1);press("down");check("confirm_yes",1)}
   press("down");press("A");press("A");finishSetup();bar(5);press("down");
   write(p,37);put(2,0xbb00,3);press("A");check("message",1);check("project_dirty",0);
   const before=saved();
   // Refuse malformed working data before overwriting an occupied song.
   write(symbols._project_dirty,1);write(p+512,0);overwrite();press("A");
   check("message",3);check("project_dirty",1);assert.deepEqual(saved(),before,"bad length replaced saved song");
   write(p+512,16);put(2,0xbb00,0xe3);overwrite();press("A");
   check("message",3);check("project_dirty",1);assert.deepEqual(saved(),before,"reserved sample ID erased locks");
   put(2,0xbb00,5);write(p,41);put(4,0xa000+2176,9);overwrite();
   // Disturb the first note during the core copy. Stop as soon as the
   // changed note appears under the uncommitted header, before readback.
   M._set_joyp_A(e,1);
   let hit=false;
   for(let i=0;i<10000;i++){
     const target=M._emulator_get_ticks_f64(e)+512;
     while(M._emulator_get_ticks_f64(e)<target)assert(!(M._emulator_run_until_f64(e,target)&24));
     if(!read(0xa000)&&read(0xa001)===68&&read(0xa002)===65&&read(0xa003)===9&&read(0xa008)===41){
       write(0xa008,42);hit=true;break;
     }
   }
   M._set_joyp_A(e,0);assert(hit,"uncommitted write window");frames(70);
   check("message",3);check("project_dirty",1);assert.equal(read(p),41);
   const partial=saved();assert.equal(partial[0][0],0);assert.deepEqual(partial.slice(1),before.slice(1));
   overwrite();press("A");check("message",1);check("project_dirty",0);
   const [core,side,mix,locks]=saved();
   assert.equal(core.toString("ascii",0,3),"PDA");assert.equal(core[8],41);assert.equal(core[520]&15,15);
   assert.equal(mix[2176],9);assert.equal(locks[8],5);
   assert.equal(core.readUInt16LE(4),checksum(core.subarray(8))^checksum(side)^checksum(mix.subarray(0,2314)));
   // Invalid side data, then an invalid key with a matching checksum.
   // Both must leave the edited project, its locks and dirty state intact.
   write(p,55);put(2,0xbb00,7);write(symbols._project_dirty,1);const edited=active();
   function reject(){
     press("A");check("nav",22);press("A");check("confirm_action",2);press("down");press("A");
     check("message",3);check("project_dirty",1);assert.deepEqual(active(),edited,"failed load changed project");
   }
   put(1,0xa000,side[0]^1);press("down");reject();put(1,0xa000,side[0]);
   const key=mix[2218];mix[2218]=12;put(5,0xa000+2218,12);
   const sum=checksum(core.subarray(8))^checksum(side)^checksum(mix.subarray(0,2314));
   put(0,0xa004,sum&255);put(0,0xa005,sum>>8);reject();
   put(5,0xa000+2218,key);put(0,0xa004,core[4]);put(0,0xa005,core[5]);
   press("A");press("A");check("confirm_action",2);press("down");press("A");check("message",2);
   assert.equal(read(p),41);assert.equal(read(p+512),16);assert.equal(block(2,0xbb00,1)[0],5);
   console.log("PASS preflight, SRAM write fault, retry, invalid load and v9 recall");return;
 }

 if(process.argv.includes("takeSample")||process.argv.includes("midiSample")){
   const p=projectAddress,u16=a=>read(a)+256*read(a+1);
   const midi=process.argv.includes("midiSample");
   if(midi){press("up");press("A");go("down",6);press("right");check("linkmode",1);press("B");press("down");}
   press("down");press("A");press("A");finishSetup();
   go("down",2);press("right");press("A");check("track",2);check("page",1);
   const put=(bank,a,n)=>{write(0x4000,bank);write(a,n);write(0x4000,3);};
   write(p+1035,3);write(p+1048,1);write(p+1057,90);
   put(4,0xa000+2178,15|64);
   const pat=process.argv.includes("pat");
   if(pat)put(4,0xa000+212,1<<5);
   else put(2,0xbbc8,1);
   press("select",65);press("start",5);check("playing",1);expectText(1,0,"REC / LIVE");
   const inject=b=>{write(0xff01,b);write(0xff0f,read(0xff0f)|8);frames(3)};
   if(midi){inject(144);inject(36);inject(90);}
   else M._set_joyp_A(e,1);
   const heard=new Set();
   for(let f=0;f<18;f++){
     if(!midi&&f===5)M._set_joyp_A(e,0);
     frames(1);
     if(read(symbols._pcm_active+2)&&(read(0xff26)&4)){
       heard.add(read(symbols._pcm_bank+2)+":"+u16(symbols._pcm_index+4));
     }
   }
   if(midi){inject(128);inject(36);inject(0);}
   press("B");check("playing",0);
   const notes=Array.from({length:16},(_,i)=>read(p+32+i)),k=notes.findIndex(Boolean);
   assert(k>=0);assert.equal(read(p+1048),1);
   write(0x4000,2);const lock=(read(0xbb00+(k>>1))>>((k&1)*4))&15;write(0x4000,3);
   assert.equal(lock,pat?0:1);
   assert.deepEqual([...heard],["2:"+(0x4008+(dmg?42:0))],"only sample 01 during the take");
   console.log("PASS live sample monitor",midi?"MIDI":"A",pat?"PAT SOUND":"PAINT LOCK");
   return;
 }


 if(process.argv.includes("sampleLock")){
   const p=projectAddress,u16=a=>read(a)+256*read(a+1);
   const bytes=(a,n)=>Buffer.from(Array.from({length:n},(_,i)=>read(a+i)));
   function bank(b,fn){write(0x4000,b);try{return fn()}finally{write(0x4000,3)}}
   const active=()=>bank(2,()=>bytes(0xbb00,64));
   const melo=()=>bank(4,()=>read(0xa000+2178)&64);
   const expected=Buffer.alloc(64);
   function editSample(){
     hold();check("nav",8);
     if(state("choice")===0)go("down",9);
     check("choice",9);
   }
   press("down");press("A");press("A");finishSetup();go("down",2);bar(1);press("A");
   press("up");check("focus",7);write(0x4000,4);write(0xa000+2178,79);write(0x4000,3);press("A");assert(melo(),"SMP MELO engine");snap("smpMelo");
   go("B",3);bar(2);check("page",1);check("track",2);check("cursor",0);
   const source=read(p+1048);
   assert.equal(source,1,"empty song defaults to sample 02");
   press("A");const pitch=read(p+32);assert(pitch);assert.deepEqual(active(),expected);
   editSample();press("right");expected[0]=1;assert.deepEqual(active(),expected);
   if(!dmg)assert.equal(read(symbols._attributes+61),2,"slot 01 waveform");
   snap("sampleNote");press("down");check("choice",10);press("A");snap("paintLock");press("B");
   // Paint an odd step with slot 01, turn the brush off, then change only that note.
   go("right",5);check("cursor",5);press("A");expected[2]=0x10;assert.deepEqual(active(),expected);
   editSample();press("down");check("choice",10);press("A");press("up");check("choice",9);
   go("right",2);expected[2]=0x30;assert.deepEqual(active(),expected);press("B");
   go("right",5);check("cursor",10);press("A");assert.deepEqual(active(),expected,"paint lock off");
   const notes=bytes(p,512);for(const step of [0,5,10])assert.equal(notes[32+step],pitch);
   assert.equal(read(p+1048),source);snap("sampleRoll");
   const colorAt=x=>read(symbols._attributes+20*(15+state("floor_note")-pitch)+4+x)&7;
   if(!dmg)assert.deepEqual([0,5,10].map(colorAt),[2,3,1],"two locks and cursor");
   press("right");snap("sampleColors");
   if(!dmg)assert.deepEqual([0,5,10].map(colorAt),[2,3,5],"unique sample colors");
   press("left");
   // Observe actual live WAV descriptors, including AUTO returning to slot 02.
   const heard=new Set();
   M._set_joyp_start(e,1);
   for(let f=0;f<250;f++){
     if(f===8)M._set_joyp_start(e,0);frames(1);
     if(state("playing")&&read(symbols._pcm_active+2)&&(read(0xff26)&4))
       heard.add(read(symbols._pcm_bank+2)+":"+u16(symbols._pcm_index+4));
   }
   press("start");check("playing",0);
   for(const [b,index] of [[2,0x4008+(dmg?42:0)],[3,0x4180+36+(dmg?72:0)],[3,0x4180+(dmg?72:0)]])
     assert(heard.has(b+":"+index),"missing PCM "+b+":"+index+" in "+[...heard]);
   assert.equal(read(p+1048),source);assert.deepEqual(bytes(p,512),notes);
   go("left",5);check("cursor",5);
   combo(["B","select"]);check("tools_open",1);press("right");check("tools_open",0);
   if(!dmg)assert.deepEqual([0,1,10,11].map(colorAt),[2,2,1,3],"zoom colors");
   combo(["B","select"]);press("left");
   editSample();go("down",4);check("choice",0);press("A");press("B");
   const dup=state("cursor");assert(dup>5&&dup<10,"duplicate location");
   const copy=Buffer.from(expected);copy[dup>>1]|=3<<((dup&1)*4);
   assert.deepEqual(active(),copy,"duplicate keeps sample");
   const history=dir=>{press("select",65);press(dir)};
   history("left");assert.deepEqual(active(),expected,"undo locks");
   history("right");assert.deepEqual(active(),copy,"redo locks");
   history("left");assert.deepEqual(active(),expected);assert.deepEqual(bytes(p,512),notes);
   bar(5);check("save_slot",0);press("down");press("A");check("message",1);
   const header=bank(0,()=>bytes(0xa000,8)),record=bank(2,()=>bytes(0xb504,72));
   assert.equal(header[3],9);assert.equal(record.toString("ascii",0,4),"SML1");
   assert.equal(record.readUInt16LE(4),header.readUInt16LE(4));
   assert.equal(record.readUInt16LE(6),checksum(expected));assert.deepEqual(record.subarray(8),expected);
   // Force a real restore: clear the working state without touching the saved record.
   bank(2,()=>{for(let i=0;i<64;i++)write(0xbb00+i,0)});
   bank(4,()=>write(0xa000+2178,15));write(p+32,0);
   press("down");press("A");check("nav",22);press("A");check("message",2);
   assert(melo());assert.deepEqual(active(),expected);assert.deepEqual(bytes(p,512),notes);
   assert.equal(read(p+1048),source);finishSetup();
   // Damaging only the optional extension must keep the original v9 notes readable.
   bank(2,()=>write(0xb50c,record[8]^1));
   bar(5);go("down",2);press("A");check("nav",22);press("A");check("message",2);
   assert.deepEqual(active(),Buffer.alloc(64));assert.deepEqual(bytes(p,512),notes);
   console.log("PASS SMP MELO per-note samples, paint, PCM, SML1 recall and corrupt fallback");return;
 }
 if(["oneSound","browserAll"].includes(process.argv[3])){
   const ch=Number(process.argv[4]),bass=ch===2,p=projectAddress;
   assert([0,1,2].includes(ch));
   const bank=(n,fn)=>{write(0x4000,n);try{return fn()}finally{write(0x4000,3)}};
   const bytes=(a,n)=>Buffer.from(Array.from({length:n},(_,i)=>read(a+i)));
   const snapshot=()=>({
     score:bytes(p,1024),instruments:bytes(p+1024,32),
     mix:bank(4,()=>bytes(0xa000,2179)),pulse:bank(1,()=>bytes(0xa510,160)),
     sample:bank(2,()=>bytes(0xbb00,64))
   });
   const same=(ref,msg)=>{
     for(const [key,value] of Object.entries(snapshot())){
       const i=value.findIndex((v,i)=>v!==ref[key][i]);
       assert.equal(i,-1,msg+" "+key+"["+i+"]: "+value[i]+" vs "+ref[key][i]);
     }
   };
   press("down");press("A");press("A");finishSetup();go("down",ch);
   check("track",ch);check("pattern",0);check("cursor",0);
   // Mixed locks on both halves of every PU lane, plus legacy melodic samples.
   // The PAT sound shares two automation bytes with five bits of volume each.
   for(let pat=0;pat<8;pat++){
     for(let t=0;t<3;t++){
       for(const x of [0,5,9])write(p+64*pat+16*t+x,25+pat+x);
       write(p+512+64*pat+16*t,3);
       bank(4,()=>{
         const a=0xa000+272*pat+208+2*t,id=pat+t+1;
         write(a,((id&7)<<5)+pat+1);write(a+1,((id>>3)<<5)+16-pat);
         write(a+12,5+t);
       });
       if(t<2)bank(1,()=>{
         const a=0xa510+20*pat+10*t;
         write(a,1);write(a+2,0xd0);write(a+4,0x30);write(a+8,1);write(a+9,2);
       });
     }
     bank(2,()=>{write(0xbb00+8*pat,13);write(0xbb04+8*pat,0x40)});
   }
   bank(4,()=>write(0xa000+2178,79));
   const brushes=()=>[read(0xbf5c),read(0xbf5d),bank(2,()=>read(0xbbc8))];
   write(0xbf5c,17);write(0xbf5d,13);bank(2,()=>write(0xbbc8,6));
   const painted=brushes(),clean=painted.slice();clean[ch]=0;
   const before=snapshot(),one=snapshot(),all=snapshot();
   function expected(ref,pat,id){
     const a=272*pat+208+2*ch;
     ref.mix[a]=(ref.mix[a]&31)|((id&7)<<5);ref.mix[a+1]=(ref.mix[a+1]&31)|((id>>3)<<5);
     if(bass)ref.sample.fill(0,8*pat,8*pat+8);
     else ref.pulse.fill(0,20*pat+10*ch,20*pat+10*ch+10);
   }
   expected(one,0,bass?14:18);
   for(let pat=0;pat<8;pat++)expected(all,pat,0);
   const history=(dir,ref)=>{press("select",65);press(dir);same(ref,dir)};
   if(process.argv[3]==="browserAll"){
     const option=label=>{
       check("nav",7);expectText(1,2,"APPLY SOUND");
       const rows=Array.from({length:12},(_,i)=>text(0,i+3,20));
       assert(rows.some(s=>s.includes(">")&&s.includes(label)),label+" not selected:\n"+rows.join("\n"));
     };
     const studio=()=>{check("studio",1);check("tab",12);check("staff",ch)};
     const backToRack=()=>{
       press("B");check("nav",7);press("B");
       if(state("nav")===1)press("B");
       check("nav",0);check("page",0);
     };
     const choose=n=>{
       const current=Number(text(15,2,2));
       assert(current>0);go(current<n?"down":"up",Math.abs(n-current));
       expectText(15,2,String(n).padStart(2,"0"));
     };
     // Reach PU2 from PU1 to check that the highlighted bank, rather than the
     // rack row where browsing started, owns both the voice and its locks.
     if(ch===1)press("up");
     bar(1);if(ch===1)press("right");choose(bass?3:4);
     const title=text(3,2,9),pos=text(15,2,2);
     press("A");option("KEEP LOCKS");press("down");option("FOR ALL");press("B");
     check("nav",7);expectText(3,2,title);expectText(15,2,pos);
     same(before,"cancel bank change");assert.deepEqual(brushes(),painted);
     // Keep the existing note overrides and PAT SOUND choices, but use the
     // new global voice for notes which do not have an override.
     const keep=snapshot();
     if(bass)keep.instruments[24]=2; // 808 slot 03
     else keep.instruments.set([12,2,0,0],4*ch); // square
     press("A");option("KEEP LOCKS");press("A");studio();same(keep,"keep locks");
     assert.deepEqual(brushes(),painted);
     press("B");check("nav",7);
     if(bass){press("right");expectText(3,2,"BASS WAV");}
     choose(bass?4:3); // sine or pluck
     if(bass)snap("browserAll");
     press("A");option("KEEP LOCKS");press("down");option("FOR ALL");
     check("footer_line",127);expectText(0,17,"B:CANCEL  START:PLAY");
     if(bass)snap("browserForAll");
     same(keep,"before confirmation");press("A");studio();
     all.instruments.set(keep.instruments);
     if(bass)all.instruments[11]=10;
     else all.instruments.set([12,1,2,0],4*ch);
     same(all,"apply to whole channel");assert.deepEqual(brushes(),clean);
     backToRack();history("left",keep);history("right",all);
     // Only a distant PAT SOUND (high bits in the second byte) on this voice.
     // No note locks or brush on the target channel should be needed to prompt.
     const last=0xa000+7*272+209+2*ch;
     bank(4,()=>write(last,read(last)|32));
     if(ch===1&&state("track")===0)press("down");
     bar(1);press("A");option("KEEP LOCKS");press("B");
     bank(4,()=>write(last,read(last)&31));
     if(!bass){
       // A lone patch 16 is encoded exclusively in the upper bit mask.
       const mask=0xa510+7*20+10*ch+9;
       bank(1,()=>write(mask,2));press("A");option("KEEP LOCKS");
       press("B");bank(1,()=>write(mask,0));
     }
     // Other voices still have overrides. Only an explicit A+Down should
     // prompt on this one now, and the shortcut should preselect FOR ALL.
     combo(["A","down"]);option("FOR ALL");press("B");check("nav",7);
     press("A");studio();expectText(3,9,bass?"SHAPE":"DUTY");
     const addr=p+1024+4*ch+(bass?3:1),v=read(addr);
     press("right");assert.notEqual(read(addr),v,"designer edits selected voice");
     console.log("PASS browser channel",ch,"keep, replace, cancel, undo/redo, shortcut and sound design");return;
   }
   // Enter through the visible last Instrument row, cancel and use its shortcut.
   press("A");check("nav",5);press("up");check("choice",bass?13:14);expectText(3,14,"ONE SOUND");
   press("A");expectText(1,2,"ONE SOUND");expectText(4,6,bass?"808 13":"BASS SUB");
   press("B");check("nav",5);check("choice",bass?13:14);go("down",2);check("choice",1);
   press("right");expectText(1,2,"ONE SOUND");expectText(3,9,"THIS PATTERN");
   expectText(15,3,"03");press("right");expectText(4,6,bass?"REESE":"BASS BITE");
   if(bass)snap("oneSound");
   M._set_joyp_select(e,1);let heard=false;
   for(let f=0;f<45;f++){
     if(f===9)M._set_joyp_select(e,0);frames(1);
     // Reese is native WAV rather than PCM. Bass Bite uses duty 0.
     if((read(0xff26)&(1<<ch))&&(bass?!read(symbols._pcm_active+2):!(read(ch?0xff16:0xff11)&192)))heard=true;
   }
   assert(heard,"preview the chosen bank on the selected APU voice");
   press("A");expectText(1,13,"REPLACE SOUNDS?");press("B");
   expectText(0,15,"A:REVIEW");same(before,"preview and cancel");assert.deepEqual(brushes(),painted);
   press("A");press("A");check("choice",1);check("nav",5);press("B");
   check("nav",0);same(one,"this pattern");assert.deepEqual(brushes(),clean);
   expectText(10,4+ch*3,bass?"REESE":"BASS BITE");
   // Applying the same patch twice must not consume a second undo slot.
   press("A");press("down");press("right");go("A",2);press("B");
   history("left",before);history("right",one);
   press("A");press("down");press("right");expectText(4,6,bass?"REESE":"BASS BITE");
   go(bass?"left":"right",bass?14:2);expectText(4,6,"CHANNEL");press("down");
   expectText(3,10,"ALL 8 PATTERNS");expectText(1,10,">");expectText(15,3,"24");press("A");
   expectText(1,13,"REPLACE SOUNDS?");expectText(1,14,"ONE UNDO STEP");
   expectText(0,16,"A:APPLY  B:CANCEL");expectText(0,17,"START:PLAY / STOP");
   check("footer_line",127);if(bass)snap("oneReview");
   same(one,"review");press("A");check("choice",1);press("B");
   same(all,"whole song");history("left",one);history("right",all);
   // Save the nonzero patch with seven untouched patterns, then disturb the
   // active buffers, proving that Load restored the locks and automation.
   history("left",one);bar(5);press("down");press("A");check("message",1);
   bank(4,()=>write(0xa000+208+2*ch,0));bank(1,()=>write(0xa510+28,0));
   bank(2,()=>write(0xbb08,0));write(p+32,0);
   press("down");press("A");check("nav",22);press("A");check("message",2);
   same(one,"reload");finishSetup();
   console.log("PASS ONE SOUND",ch,"preview, cancel, pattern, song, packed locks, undo/redo and reload");return;
 }
 if(process.argv.includes("patternSound")){
   const p=projectAddress;
   press("down");press("A");press("A");finishSetup();go("down",2);
   function open(){bar(1);combo(["A","right"]);expectText(1,2,"PAT SOUND");}
   function close(){press("A");press("B");if(state("nav")===1)press("B");}
   open();press("down");snap("pat808");close();expectText(10,10,"808");
   press("right");go("right",16);check("pattern",1);press("B");
   open();go("right",3);press("up");snap("patReese");close();expectText(10,10,"REESE");
   press("up");open();go("down",3);snap("patPluck");close();expectText(10,7,"PLUCK");
   press("up");open();go("down",2);close();expectText(10,4,"LEAD");snap("patBand");
   write(p+32,25);write(p+544,4);write(p+96,25);write(p+608,4);
   write(p+1056,2);write(symbols._song_mode,1);
   write(p+1091,1);
   const sound=read(p+1035);let pcm=false,wav=false;
   M._set_joyp_start(e,1);
   for(let f=0;f<320;f++){
     if(f===7)M._set_joyp_start(e,0);frames(1);
     if((read(0xff26)&4)&&state("play_step")<4){
       if(!state("song_pos")&&read(symbols._pcm_active+2))pcm=true;
       if(state("song_pos")===1&&!read(symbols._pcm_active+2))wav=true;
     }
   }
   press("start");assert.equal(read(p+1035),sound);assert(pcm&&wav,"808 and Reese "+pcm+"/"+wav);
   bar(5);press("down");press("A");check("message",1);
   const a=0xa000+272+208+4;
   write(0x4000,4);write(a,0);write(a+1,0);write(0x4000,3);
   press("down");press("A");check("nav",22);press("A");check("message",2);
   write(0x4000,4);assert.equal((read(a)>>5)|((read(a+1)>>5)<<3),14);write(0x4000,3);
   console.log("PASS pattern instruments, pulse overrides, 808 to Reese and recall");return;
 }
 if(process.argv.includes("pulseDrums")){
   press("down");press("A");press("A");finishSetup();
   for(let ch=0;ch<2;ch++){
     if(ch)press("down");
     check("track",ch);bar(1);go("up",ch?5:7);
     snap("pulseKit"+ch);press("A");check("tab",12);check("staff",ch);
     write(0x4000,4);assert.equal(read(0xa000+2176+ch)>>4,ch?3:1);write(0x4000,3);
     press("B");if(state("nav")===7)press("B");if(state("nav")===1)press("B");
     expectText(2,4+ch*3,ch?"SNARE":"KICK");
   }
   snap("pulseDrums");bar(3);check("page",2);
   expectText(0,5,"KIK");expectText(0,7,"SNR");snap("pulsePlaylist");
   press("start");expectText(0,5,"KIK");expectText(0,7,"SNR");press("start");
   bar(5);press("down");press("A");check("message",1);
   write(0x4000,4);write(0xa000+2176,15);write(0xa000+2177,15);write(0x4000,3);
   press("down");press("A");check("nav",22);press("A");check("message",2);
   write(0x4000,4);assert.equal(read(0xa000+2176)>>4,1);assert.equal(read(0xa000+2177)>>4,3);write(0x4000,3);
   for(let ch=0;ch<2;ch++){
     write(projectAddress+ch*16+ch*4,37);write(projectAddress+512+ch*16+ch*4,4);
   }
   press("start");check("playing",1);
   let heard=0;for(let i=0;i<200;i++){frames(1);heard|=read(0xff26)&3;}
   assert.equal(heard,3);press("start");
   console.log("PASS pulse kick and snare rack and playlist labels");return;
 }
 if(process.argv.includes("airNoise")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
   press("down");press("A");press("down");press("A");press("down");press("A");check("nav",28);
   go("down",5);
   for(const name of ["VINYL CRACKLE","WIND","OFF"]){
     press("right");expectText(6,13,name);snap(name==="WIND"?"windNoise":name==="OFF"?"airOff":"vinylNoise");
     if(name!=="OFF"){
       const codes=new Set();M._set_joyp_A(e,1);
       for(let j=0;j<42;j++){frames(1);if(j===6)M._set_joyp_A(e,0);if(read(0xff26)&8)codes.add(read(0xff22));}
       assert(codes.size>1,name+" modulation");frames(70);
     }
   }
   console.log("PASS vinyl and wind noise modulation");return;
 }
 if(process.argv.includes("about")){
   press("down");press("A");press("A");finishSetup();bar(7);check("nav",12);snap("settings");
   press("up");check("choice",7);expectText(3,15,"ABOUT");snap("aboutMenu");
   const headerPixels=()=>{const ptr=M._get_frame_buffer_ptr(e);return Buffer.from(M.HEAPU8.slice(ptr,ptr+160*8*4))};
   const barPixels=headerPixels();
   press("A");expectText(5,1,"POCKET DAW");expectText(8,2,"V1.0");snap("about");assert(headerPixels().equals(barPixels),"About changed transport colors");
   if(process.argv.includes("wink")){
     const eye=()=>{readable();return read(0x9800+3*32+11);};
     for(const [id,name] of [[160,"creditBlink"],[133,"creditOpen"]]){
       let left=215;while(eye()!==id&&--left)frames(1);
       assert(left,name);frames(2);capture(name);
     }
   }
   const before=text(0,8,20);frames(145);assert.notEqual(text(0,8,20),before);
   press("A");expectText(3,15,"ABOUT");assert(headerPixels().equals(barPixels),"About did not restore colors");press("start");check("playing",1);
   press("A");frames(125);check("playing",1);press("B");expectText(3,15,"ABOUT");check("playing",1);
   console.log("PASS About, credits, A/B and transport");return;
 }
 if(process.argv.includes("identity")){
   snap("welcome");press("A");snap("rack");
   const corner=name=>fs.readFileSync(path.join(process.env.POCKET_PREVIEWS||path.join(root,"previews"),name+".rgba"));
   if(!dmg)assert.deepEqual(corner("emulated-start").slice(0,3),corner("rack").slice(4*160*23,4*160*23+3));
   bar(1);go("up",11);expectText(3,11,"SOFT PAD");snap("pulsePad");press("A");check("tab",12);
   write(0x4000,4);assert.deepEqual(Array.from({length:5},(_,i)=>read(0xa000+2222+i)),[1,8,8,11,12]);write(0x4000,3);
   press("B");bar(1);expectText(3,11,"SOFT PAD");press("down");press("B");
   write(0x4000,4);assert.equal(read(0xa000+2223),8);write(0x4000,3);
   console.log("PASS identity, pulse envelope, last patch, preview isolation");return;
 }
 if(process.argv.includes("tapAttack")){
   press("down");press("A");press("A");finishSetup();press("right");press("A");check("page",1);
   const p=projectAddress;
   for(let j=0;j<4;j++){
     if(j)press("right");
     assert.equal(read(p+j),0);
     press("A",1);assert(read(p+j)>0);check("nav",0);
   }
   const before=Array.from({length:16},(_,i)=>read(p+i));
   press("right");combo(["select","A"]);frames(32);
   assert.deepEqual(Array.from({length:16},(_,i)=>read(p+i)),before,"shortcut painted an extra note");
   console.log("PASS single-frame taps and Select+A");return;
 }
 if(process.argv.includes("moveBurst")){
   press("down");press("A");press("A");finishSetup();press("right");press("A");check("page",1);
   press("start");check("playing",1);
   const times=[];let last=0;
   for(let f=0;f<160;f++){
     if(f<48)M._set_joyp_right(e,f%4<2?1:0);
     frames(1);
     if(last!==state("cursor")){const cur=state("cursor");assert(cur>last&&cur<=12);while(last<cur)times.push(f+1-4*last++);}
   }
   check("cursor",12);check("playing",1);
   assert.equal(times.length,12);assert(Math.max(...times)<=(dmg?20:14));
   console.log("PASS burst delays",process.argv[2],JSON.stringify(times));return;
 }
 if(process.argv[3]==="liveBeat"){
   press("down");press("A");press("A");finishSetup();bar(2);
   const p=projectAddress,guard=symbols.s__HEAP;
   check("page",1);check("pattern",0);check("track",0);
   // Original 150 BPM loop. Seed PU2, PCM bass and noise before Play.
   // Only joypad input changes the melody once the clock starts.
   write(p+1057,150);write(p+1035,3);
   write(p+1024,10);write(p+1028,6);
   for(const [x,n] of [[0,49],[2,56],[3,52],[6,56],[8,44],[10,51],[12,47],[15,51]]){
     write(p+16+x,n);write(p+528+x,1);
   }
   for(const [x,n] of [[0,25],[4,25],[8,20],[12,23]]){
     write(p+32+x,n);write(p+544+x,4);
   }
   for(const [k,mask] of [[4,0x1041],[6,0xc414],[7,0x0100]]){
     write(p+1119+2*k,mask&255);write(p+1120+2*k,mask>>8);
   }
   write(0x4000,4);write(0xa000+2211,0);write(0xa000+2212,0);write(0x4000,3);
   for(let j=0;j<32;j++)write(guard+j,0xa5);
   const edits=[],events=new Map(),taps=[],gaps=[],times=[],sounds=[0,0,0,0];
   let at=12,x=0,rowPitch=0;
   function tap(b){events.set(at,[b,1]);events.set(at+5,[b,0]);at+=22;}
   for(const [pos,pitch] of [[0,0],[3,3],[6,7],[8,3],[11,2],[14,0]]){
     while(x<pos){tap("right");x++;}
     while(rowPitch!==pitch){const d=pitch>rowPitch?1:-1;tap(d>0?"up":"down");rowPitch+=d;}
     edits.push([at,pos]);tap("A");at+=24;
   }
   const capture=process.env.POCKET_NAV_AUDIO?[]:null;
   press("start");check("playing",1);
   let prev=state("play_step"),last=0,skips=0,active=0;
   for(let f=0;f<1440;f++){
     if(events.has(f)){const [b,v]=events.get(f);M["_set_joyp_"+b](e,v);}
     const goal=M._emulator_get_ticks_f64(e)+70224;
     while(M._emulator_get_ticks_f64(e)<goal){
       const ev=M._emulator_run_until_f64(e,goal);assert(!(ev&24));
       if(capture&&(ev&2)){
         const a=M._get_audio_buffer_ptr(e);capture.push(Buffer.from(M.HEAPU8.subarray(a,a+4096)));
       }
     }
     for(let i=0;i<4;i++)if(read(0xff26)&(1<<i))sounds[i]++;
     if(read(symbols._pcm_active+2))active++;
     const step=state("play_step");
     if(step<16&&step!==prev){
       if(last)gaps.push(f-last);
       skips+=((step-prev+16)%16)-1;prev=step;last=f;
     }
     const next=edits[times.length];
     if(next&&read(p+next[1])){times.push(f-next[0]+1);taps.push(read(p+next[1]));}
   }
   if(capture)fs.writeFileSync(process.env.POCKET_NAV_AUDIO,Buffer.concat(capture));
   const report=JSON.stringify({times,taps,sounds,active,steps:gaps.length+1,skips,max:Math.max(...gaps)});
   console.log(report);
   assert.deepEqual(taps.map(v=>v-taps[0]),[0,3,7,3,2,0]);
   assert(active>100&&sounds.every(n=>n>0));assert(times.every(n=>n>0));
   assert.equal(skips,0);assert(Math.abs(gaps.length+1-241)<=2);
   check("nav",0);check("playing",1);press("start");check("playing",0);
   for(let j=0;j<32;j++)assert.equal(read(guard+j),0xa5,"live stack "+j);
   console.log("PASS live beat",report);return;
 }
 if(process.argv[3]==="liveFeedback"){
   press("down");press("A");press("A");finishSetup();bar(2);
   press("start");check("playing",1);
   const writes=[],tiles=[];
   for(let j=0;j<8;j++){
     if(j)press("right");
     check("cursor",j);
     const tile=0x9800+(4+state("row"))*32+4+j;
     blanking();assert.equal(read(tile),98,"expected empty focus");
     M._set_joyp_A(e,1);
     for(let k=1;k<=25;k++){
       frames(1);if(k===5)M._set_joyp_A(e,0);
       if(!writes[j]&&read(projectAddress+j))writes[j]=k;
       blanking();if(!tiles[j]&&read(tile)===104)tiles[j]=k;
     }
     assert(writes[j]&&tiles[j],"missing note or highlight "+j);
     assert.equal(read(tile),104,"highlight changed after redraw");
   }
   press("start");check("playing",0);
   const report=JSON.stringify({writes,tiles});
   console.log(report);
   assert(Math.max(...tiles)<=(dmg?4:3),"late focus "+report);
   console.log("PASS live feedback",report);return;
 }
 if(process.argv[3]==="liveCellUndo"){
   const ch=Number(process.argv[4]),drums=ch>=3,x=1;
   press("down");press("A");press("A");finishSetup();
   if(drums){press("up");press("right");press("A");if(ch===4)combo(["B","A"]);}
   else{go("down",ch);bar(2);}
   press("right");check("cursor",x);
   // Seed non-default packed neighbours, roll, slide and a stale length
   // while the editor is stopped. Compare every byte, including untouched lanes.
   const poke=(bank,addr,v)=>{write(0x4000,bank);write(addr,v);write(0x4000,3);};
   const bytes=(a,n)=>Buffer.from(Array.from({length:n},(_,i)=>read(a+i)));
   function snapshot(){
     const blocks=[bytes(projectAddress,1399)];
     for(const [bank,a,n] of [[3,0xa000,1284],[4,0xa000,2432],[1,0xa510,160],[2,0xbb00,64]]){
       write(0x4000,bank);blocks.push(bytes(a,n));
     }
     write(0x4000,3);return Buffer.concat(blocks);
   }
   if(!drums){
     write(projectAddress+512+ch*16+x,7);
     poke(4,0xa000+16*ch+x,0x45);write(0xbf84+ch,2);
     if(ch<2){
       poke(4,0xa000+2399+2*ch,6);poke(1,0xa510+10*ch,0x32);
       poke(1,0xa518+10*ch,2);write(0xbf5c+ch,5);
     }else{
       write(projectAddress+1281,6);poke(2,0xbb00,0x53);
     }
   }else{write(0xa000+16*4+x,0x59);write(symbols._drum_brush,2);}
   const before=snapshot(),guard=symbols.s__HEAP;
   for(let i=0;i<32;i++)write(guard+i,0xa5);
   press("start");press("A");frames(50);press("start");check("playing",0);
   const after=snapshot();
   assert(drums?(after[1127]&2):after[ch*16+x],"onset missing");
   if(!drums)assert.equal(after[1399+1284+16*ch+x],0x85);
   function verify(dir,reference){
     press("select",65);press(dir);
     const actual=snapshot();
     assert(actual.equals(reference),dir+" mismatch at "+actual.findIndex((v,i)=>v!==reference[i]));
   }
   verify("left",before);verify("right",after);
   for(let i=0;i<32;i++)assert.equal(read(guard+i),0xa5,"stack guard "+i);
   console.log("PASS live cell undo and redo",ch,before.length);return;
 }
 if(process.argv[3]==="rapidDrum"){
   const piano=process.argv[4]==="piano",holdFrames=3,period=8;
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");
   check("page",7);check("pattern",0);check("cursor",0);check("rack_row",4);check("track",2);
   if(piano){combo(["B","A"]);check("drum_piano",1);check("drum_kind",4);}
   // Observe project.hits in WRAM. SRAM and the VRAM tile map are not safe
   // to sample every frame. This measures edit commit latency, not DAC onset.
   const base=projectAddress+1119,line=base+2*4,mask=()=>read(line)|(read(line+1)<<8);
   const hits=()=>Array.from({length:160},(_,i)=>read(base+i)),before=hits();
   assert.equal(mask(),0);press("start");check("playing",1);
   frames(Number(process.argv[5]||0)); // optional start phase in video frames
   let t=0,last=0,step=state("play_step"),skips=0,bits=0,x=0;
   const commands=[],observed=[],gaps=[];
   function tick(){
     frames(1);t++;
     const next=state("play_step");
     if(next<16&&next!==step){
       if(last)gaps.push(t-last);
       skips+=((next-step+16)%16)-1;step=next;last=t;
     }
     const h=mask(),c=state("cursor");
     if(h!==bits){observed.push([t,"A",h]);bits=h;}
     if(c!==x){observed.push([t,c>x?"right":"left",c]);x=c;}
   }
   function tap(b,expected){
     commands.push([t,b,expected]);
     M["_set_joyp_"+b](e,1);
     for(let i=0;i<period;i++){if(i===holdFrames)M["_set_joyp_"+b](e,0);tick();}
   }
   // Paint eight hits, then erase in reverse. No waits for UI completion.
   for(let j=0;j<8;j++){if(j)tap("right",j);tap("A",(2<<j)-1);}
   for(let j=7;j>=0;j--){if(j<7)tap("left",j);tap("A",(1<<j)-1);}
   for(let i=0;i<30;i++)tick();
   const delays={paint:[],erase:[],move:[]};
   for(const [name,match] of [["hit",a=>a[1]==="A"],["move",a=>a[1]!=="A"]]){
     const expected=commands.filter(match),actual=observed.filter(match);
     assert.deepEqual(actual.map(a=>a.slice(1)),expected.map(a=>a.slice(1)),name+" sequence");
     actual.forEach(([at],i)=>{
       const dt=at-expected[i][0];assert(dt>0,"edit before input");
       delays[name==="move"?name:i<8?"paint":"erase"].push(dt);
     });
   }
   assert.deepEqual(hits(),before,"unchanged drum masks after erasing");
   check("playing",1);check("nav",0);check("page",piano?1:7);check("pattern",0);check("cursor",0);
   const stats={paint:Math.max(...delays.paint),erase:Math.max(...delays.erase),
     move:Math.max(...delays.move),gap:Math.max(...gaps),skips,steps:gaps.length+1};
   const report=JSON.stringify(stats);
   // RC5 maxima over offsets 0..7, plus one frame for sampling jitter.
   const limit=dmg?(piano?[20,23,14,13]:[13,14,7,15]):(piano?[14,15,11,11]:[9,9,5,12]);
   assert.equal(skips,0,"step missing at frame resolution "+report);
   assert(stats.steps>=34&&stats.steps<=38,"transport drift "+report);
   assert(stats.paint<=limit[0]&&stats.erase<=limit[1]&&stats.move<=limit[2]&&stats.gap<=limit[3],"drum latency regression "+report);
   console.log("PASS rapidDrum",report);return;
 }

 if(process.argv.includes("rapidPaint")){
   press("down");press("A");press("A");finishSetup();bar(2);
   // Never poke cartridge RAM mid-frame. The editor can be copying a
   // different bank at the exact moment the harness samples a frame.
   const times=[],lane=0xa000+1270;write(lane,40);press("start");
   let frame=0,last=0,step=state("play_step"),skips=0;
   const gaps=[],moves=[];
   function tick(){
     frames(1);frame++;
     const next=state("play_step");
     if(next<16&&next!==step){
       if(last)gaps.push(frame-last);
       skips+=((next-step+16)%16)-1;step=next;last=frame;
     }
   }
   for(let j=0;j<8;j++){
     if(j){
       M._set_joyp_right(e,1);
       for(let k=1;k<=12;k++){
         tick();if(k===4)M._set_joyp_right(e,0);
         if(moves.length<j&&state("cursor")===j)moves.push(k);
       }
     }
     M._set_joyp_A(e,1);let f=0;
     for(let k=1;k<=21;k++){
       tick();if(k===5)M._set_joyp_A(e,0);
       if(moves.length<j&&state("cursor")===j)moves.push(12+k);
       if(!f&&read(projectAddress+j))f=k;
     }
     assert(f,"note "+j+" times "+times);check("cursor",j);times.push(f);check("playing",1);
   }
   console.log(JSON.stringify({times,moves,gaps,skips}));
   assert.equal(moves.length,7);assert(gaps.length>10);
   assert.equal(skips,0,"step missing at frame resolution during painting");
   assert(Math.max(...times)<=(dmg?10:4),"live note latency regression");
   assert(Math.max(...moves)<=4,"live cursor latency regression");
   assert(Math.max(...gaps)<=13,"transport starved during Piano Roll redraw");
   frames(60);press("start");
   for(let j=7;j>=0;j--){
     press("select",65);press("left");
     assert.equal(read(projectAddress+j),0);assert.equal(read(lane),40);
     if(j)assert(read(projectAddress+j-1));
   }
   for(let j=0;j<8;j++){press("select",65);press("right");assert(read(projectAddress+j));}
   console.log("PASS rapid edits, eight undo/redo",times.join(","));return;
 }
 if(process.argv.includes("livePaintPulse")){
   press("down");press("A");press("A");finishSetup();bar(2);
   const times=[],guard=symbols.s__HEAP;
   for(let i=0;i<32;i++)write(guard+i,0xa5);
   press("start");check("playing",1);
   for(let j=0;j<8;j++){
     if(j)press("right");check("cursor",j);
     M._set_joyp_A(e,1);let f=0;
     for(let k=1;k<=36;k++){
       frames(1);if(k===10)M._set_joyp_A(e,0);
       if(!f&&read(projectAddress+j))f=k;
     }
     frames(44);times.push(f);check("playing",1);
   }
   hold();press("up");check("choice",11);go("left",7);press("B");bar(0);
   expectText(2,4,"MULTI");bar(3);bar(4);check("playing",1);
   for(let i=0;i<32;i++)assert.equal(read(guard+i),0xa5,"stack guard "+i);
   console.log("live frames",times);assert(times.every(f=>f>0));
   press("start");check("playing",0);
   console.log("PASS live note writes, preset edit, stack guard",times.join(","));return;
 }
 if(process.argv.includes("latency")){
   press("down");press("A");press("A");finishSetup();press("right");press("A");check("page",1);
   const times=[];
   for(let j=0;j<5;j++){
     if(j)press("right");const addr=projectAddress+j;
     let heard=0,painted=0;
     M._set_joyp_A(e,1);
     for(let f=1;f<=24;f++){
       frames(1);if(f===10)M._set_joyp_A(e,0);
       if(!heard&&(read(0xff26)&1))heard=f;
       if(!painted&&read(addr))painted=f;
     }
     frames(55);times.push([painted,heard]);
   }
   assert(times.every(([painted,heard])=>heard>0&&heard<=(dmg?2:1)&&painted>0&&painted<=(dmg?8:4)),"input latency regression");
   console.log("PASS latency frames [note,pulse]",JSON.stringify(times));return;
 }
 if(process.argv.includes("fullLive")){
   press("down");press("A");press("A");finishSetup();bar(2);
   const area=(bank,fill)=>{
     write(0x4000,bank);
     if(fill){
       // Protect both full and incomplete slot signatures.
       write(0xb300,bank%2?80:0);write(0xb301,68);write(0xb302,65);
       for(const off of [0xa980,0xac30,0xb308,0xb900,0xbe10])write(off,bank+30);
     }
     const bytes=Buffer.from(Array.from({length:0x1491},(_,i)=>read(0xa980+i)));
     write(0x4000,3);return bytes;
   };
   const before=Array.from({length:10},(_,i)=>area(5+i,true));
   press("start");press("A");frames(90);press("right");press("A");frames(90);press("start");
   for(let i=0;i<10;i++)assert(before[i].equals(area(5+i,false)),"occupied SRAM bank "+(i+5));
   press("select",65);press("left");assert(read(projectAddress));assert.equal(read(projectAddress+1),0);
   console.log("PASS full SRAM, partial headers and latest undo");return;
 }
 if(process.argv.includes("liveHistory")){
   press("down");press("A");press("A");finishSetup();bar(2);press("start");
   const lane=0xa000+1270;
   for(let i=0;i<4;i++){
     write(lane,30+i);press("A");frames(60);assert(read(projectAddress+i));press("right");
   }
   press("start");check("playing",0);
   for(let i=3;i>=0;i--){
      press("select",65);press("left");assert.equal(read(projectAddress+i),0);
      assert.equal(read(lane),30+i,"side data at "+i);
   }
   for(let i=0;i<4;i++){
      press("select",65);press("right");assert(read(projectAddress+i));
   }
   console.log("PASS four live notes, lane snapshots, undo and redo");return;
 }
 if(process.argv.includes("pulseQuick")){
   press("down");press("A");press("A");finishSetup();bar(2);press("A");
   for(let i=0;i<3;i++){
     press("select",65);expectText(3,9,"NOTE SOUND");expectText(3,10,"PAINT SOUND");expectText(3,11,"USED SOUNDS");
     go("up",5-i);expectText(0,16,["CHANGE THIS NOTE","BRUSH FOR NEW NOTES","REUSE PATTERN SOUND"][i]);snap("instrumentQuick"+i);press("A");check("nav",8);check("choice",11-i);press("B");check("nav",0);
   }
   console.log("PASS quick pulse instrument, brush and used list");return;
 }
 if(process.argv.includes("history")){
   press("down");press("A");press("A");finishSetup();press("right");press("A");check("page",1);
   for(let i=0;i<3;i++){press("A");assert(read(projectAddress+i));press("right");}
   for(let i=2;i>=0;i--){
      press("select",65);press("left");assert.equal(read(projectAddress+i),0);
      if(i)assert(read(projectAddress+i-1));
   }
   press("select",65);press("right");assert(read(projectAddress));console.log("PASS three undos and redo");return;
 }
 if(process.argv.includes("quickBack")){
   go("down",3);press("right");press("A");go("down",3);const r=state("rack_row"),t=state("track");
   press("B");check("page",0);press("A");check("page",7);check("rack_row",r);check("track",t);
   const p=projectAddress+1119+2*(r+(t===3?6:0)),old=read(p);
   press("right");press("A");assert.notEqual(read(p),old);press("select",65);expectText(0,17,"\u2190:UNDO");press("left");assert.equal(read(p),old);
   press("select",65);expectText(0,17,"\u2192:REDO");press("right");assert.notEqual(read(p),old);console.log("PASS row recall and local undo/redo");return;
 }
 if(process.argv.includes("contextHelp")){
   function help(label){
     const vars=["nav","page","choice","track","cursor","focus","playing","pattern","tab","studio"];
     const before=vars.map(state),notes=Array.from({length:1024},(_,i)=>read(projectAddress+i));
     press("select",65);expectText(1,0,label==="Snare"?"QUICK EDIT":"MORE / SHORTCUTS");snap("help"+label);press("B");
     assert.deepEqual(vars.map(state),before,label);
     assert.deepEqual(Array.from({length:1024},(_,i)=>read(projectAddress+i)),notes);
   }
   help("Home");press("A");help("Rack");go("down",2);bar(1);press("A");press("down");help("Bass");press("B");check("nav",7);press("B");check("nav",1);press("B");
   press("down");press("right");press("A");check("page",7);press("down");press("right");press("start");check("playing",1);
   help("Snare");press("start");check("playing",0);bar(3);check("page",2);help("Playlist");bar(7);help("Settings");
   console.log("PASS local help preserves notes, cursor, selection, transport");return;
 }
 if(process.argv.includes("auditGuides")){
   press("A");press("select");press("select");check("nav",29);
   const titles=new Set();let screens=0;
   for(let j=0;j<33;j++){
     check("nav",29);
     const topic=text(13,0,2),title=text(1,2,14).trim();
     assert(!titles.has(topic)&&title);titles.add(topic);
     const pages=read(0xbf01);
     assert(pages>=1&&pages<=4,"help count "+pages);
     for(let k=0;k<pages;k++){
       if(k)press("down");
       snap("topic"+topic+"_"+k);screens++;
       for(let row=4;row<=14;row+=2){
         const key=text(1,row,9).trim();
         if(title!=="POCKET WORM"&&key){
           assert.strictEqual(text(key.length+1,row,1)," ",title+" no gap after "+key);
           assert(text(10,row,10).trim(),title+" missing action for "+key);
           if(key==="SEL+START")expectText(11,row,title==="PLAYLIST"?"ALL":"WINDOWS");
         }
         assert(!/(^|[+ ])(LEFT|RIGHT|UP|DOWN|U\/D|L\/R)([+ ]|$)/.test(key),title+" "+key);
       }
     }
     press("right");
   }
   press("B");check("nav",1);press("B");check("nav",0);
   console.log("PASS shortcut audit",titles.size,"topics",screens,"pages");return;
 }
 if(process.argv.includes("scopeCard")){
   press("down");press("A");press("A");finishSetup();bar(7);press("up");check("choice",7);press("right");frames(30);check("nav",15);snap("scopeCard");press("B");check("nav",12);console.log("PASS scope card");return;
 }
 if(process.argv.includes("wormScope")){
   press("down");press("A");press("A");finishSetup();
   const keys=["up","up","down","down","left","left","right","right"];
   for(const exit of ["A","B"]){
     keys.forEach(b=>press(b,dmg?12:6));frames(28);check("nav",15);const song=String.fromCharCode(...Array.from({length:12},(_,i)=>read(projectAddress+1107+i))).split("\0")[0];
     assert(song.length);expectText((20-song.length)>>1,1,song);
     ["PU1","PU2","WAV","NOI"].forEach((label,i)=>expectText(0,3+2*i,label));
     for(let x=0;x<20;x++){
       assert.equal(read(symbols._screen+340+x),0);
       if(!dmg)assert.equal(read(symbols._attributes+340+x),0);
     }
     if(!state("playing"))press("start");
     let shut=false,open=false,fruit=[2,5,15,18].map(()=>new Set()),steps=new Set(),last=state("play_step");
     for(let i=0;i<320;i++){
       frames(1);
       // During mode 3 the LCD owns VRAM and reads return 0xff.
       readable();
       const e=read(0x9800+13*32+11);if(e===160)shut=true;if(e===133)open=true;
       [2,5,15,18].forEach((x,id)=>{
         for(let r=11;r<=13;r++)if(read(0x9800+32*r+x)===166){
            fruit[id].add(r);if(!dmg)assert.equal(read(symbols._attributes+20*r+x),2+id);
         }
       });
       const step=state("play_step");
       if(last!==step)assert.equal(step,(last+1)%16,"scope skipped a step");
       last=step;steps.add(step);
       if(i===90)capture("wormScope");
     }
     assert(shut&&open&&fruit.every(f=>f.size===3)&&steps.size===16,JSON.stringify([shut,open,fruit.map(f=>f.size),steps.size]));
     press(exit);assert.notEqual(state("nav"),15);check("playing",1);
   }
   console.log("PASS worm scope exits and animation");return;
 }
 if(process.argv.includes("wormMenu")){
   press("A");const origin=state("nav");
   wormKeys.forEach(b=>press(b,dmg?12:5));check("nav",15);
   expectText(4,0,"POCKET WORM");expectText(3,8,"START GAME");press("up");assert.equal(read(symbols._wave_plot+492),1);press("down");snap("wormHome");
   press("down");press("A");expectText(6,1,"OPTIONS");
   press("right");expectText(13,8,"ON");press("down");press("right");expectText(13,10,"FAST");
   press("down");press("right");expectText(12,12,"LINES");snap("wormOptions");
   press("B");expectText(3,10,"OPTIONS");press("up");press("A");press("A");
   expectText(1,0,"PAUSED");snap("wormPause");press("A");press("B");expectText(3,8,"START GAME");press("B");check("nav",origin);
   console.log("PASS wormMenu");return;
 }
 if(process.argv.includes("wormShortcut")){
   press("A");press("select");press("select");check("nav",29);
   for(let i=0;i<33&&text(1,2,11)!=="POCKET WORM";i++)press("left");
   expectText(13,0,"33/33");expectText(1,4,"\u2191 \u2191 \u2193 \u2193 \u2190 \u2192 \u2190 \u2192");
   expectText(1,6,"FOLLOW IN ORDER");snap("wormShortcut");
   press("right");expectText(13,0,"01/33");press("left");
   wormKeys.forEach(b=>press(b,dmg?12:5));check("nav",15);press("B");
   console.log("PASS Pocket Worm shortcut and launch");return;
 }
 if(process.argv.includes("shortcutPages")){
   press("A");bar(7);press("select",65);expectText(1,2,"SETTINGS");
   snap("newShortcuts");press("B");check("nav",12);
   press("B");check("nav",1);press("select");check("nav",29);
   for(let i=0;i<32&&text(1,2,8)!=="SETTINGS";i++)press("right");
   expectText(1,2,"SETTINGS");snap("moreSettings");
   expectText(1,8,",");expectText(1,16,"=:CHANGE TOPIC");
   console.log("PASS D-pad icons on Settings");return;
 }
 if(process.argv.includes("learnGuide")){
   press("A");bar(7);go("down",3);press("left");expectText(10,9,"BEGINNER");
   press("B");press("B");press("select");press("left");check("icon",8);
   press("down");check("nav",46);expectText(2,14,"YOUR PATTERN");snap("beatLive");
   press("B");check("nav",1);check("icon",8);press("A");check("nav",29);
   expectText(0,15,"PICK A SOUND FIRST");snap("learnTip");
   press("B");check("nav",1);check("icon",8);press("B");check("nav",0);
   const kick=projectAddress+1119+2*4;
   write(kick,1);write(kick+1,1);
   press("select");press("left");check("icon",8);press("down");check("nav",46);
   expectText(1,4,"ADD A SNARE");press("left");expectText(1,4,"ADD A KICK");
   assert.equal(read(symbols._screen+302),97);assert.equal(read(symbols._screen+310),97);
   assert.equal(read(symbols._screen+303),96);snap("beatLive");
   press("select");expectText(2,14,"EXAMPLE");press("select");expectText(2,14,"YOUR PATTERN");
   press("right");press("select");expectText(2,14,"EXAMPLE");assert.equal(read(symbols._screen+306),97);
   press("B");check("nav",1);assert.equal(read(kick),1);assert.equal(read(kick+1),1);
   console.log("PASS beginner pattern guide, return and contextual hint");return;
 }
 if(process.argv.includes("splitCheck")){
   press("A");bar(3);const p=projectAddress,a=p+1075;
   const clips=()=>[0,8,16,24].map(offset=>read(a+offset)>>4);
   const split=(mode=2)=>{
     hold();check("nav",10);go("down",mode);check("choice",mode);
     expectText(2,5,"PAINT TRACK");expectText(2,6,"PAINT ALL");expectText(2,7,"PAINT ACTIVE");
     if(mode===2)snap("paintActive");
     press("A");check("nav",0);
   };
   write(symbols._track,0);write(symbols._cursor,0);write(symbols._pattern,1);
   for(let i=0;i<64;i++)write(p+i,0);
   for(let i=0;i<20;i++)write(p+1119+i,0);
   write(p,37);write(p+32,37);write(p+1119,1);
   for(let i=0;i<4;i++)write(a+i*8,[15,47,63,255][i]);
   split();assert.deepEqual(clips(),[0,2,0,0]);snap("splitMixed");
   write(p+32,0);write(p+1119,0);
   for(let i=0;i<4;i++)write(a+i*8,[15,255,255,255][i]);
   split();assert.deepEqual(clips(),[0,15,15,15]);snap("splitSingle");
   write(symbols._pattern,1);split(0);assert.deepEqual(clips(),[1,15,15,15]);
   split(1);assert.deepEqual(clips(),[1,1,1,1]);
   console.log("PASS Paint Track, All and Active including existing clips and drums");return;
 }
 if(process.argv.includes("transformDrum")){
   press("A");go("down",3);press("right");press("A");check("page",7);
   const p=projectAddress,k=state("rack_row")+(state("track")===2?0:6);
   write(p+1119+2*k,1);write(symbols._cursor,0);
   const open=()=>{combo(["B","select"]);check("tools_open",1);press("up");press("A");check("tools_open",2)};
   open();expectText(2,5,"CONDITION");press("right");press("right");press("A");
   write(0x4000,4);assert.equal(read(0xa000+16*(3+k))&63,48);write(0x4000,3);
   press("start");for(let j=0;j<3;j++){for(let i=0;i<200&&state("cycle_no")<=j;i++)frames(1);frames(1);
      check("cycle_no",j+1);assert.equal(read(symbols._levels+3+k)>0,j===2)}
   press("start");open();press("start");expectText(15,13,"01");snap("conditionDelay");press("A");check("condition_delay",1);
   M._set_joyp_start(e,1);frames(3);M._set_joyp_start(e,0);frames(1);check("play_step",0);
   assert(read(symbols._levels+3+k)>0);press("start");
   console.log("PASS conditional kick on fourth bar and shifted first bar");return;
 }
 if(process.argv.includes("transformOps")){
   press("A");bar(2);check("page",1);
   const p=projectAddress, open=n=>{combo(["B","select"]);press("up");press("A");check("tools_open",2);go("down",n)};
   const set=()=>{for(let x=0;x<16;x++){write(p+x,x===0?37:x===4?42:0);write(p+512+x,x===0?4:1)}};
   set();open(1);press("A");assert.equal(read(p+2),37);assert.equal(read(p+512),2);
   set();open(2);press("A");assert.equal(read(p),42);assert.equal(read(p+4),37);
   set();open(3);press("A");assert.equal(read(p+8),42);assert.equal(read(p+512),8);
   set();open(4);press("left");press("A");assert.equal(read(p),36);
   set();open(5);press("left");press("A");write(0x4000,4);assert.equal(read(0xa000)&63,15);write(0x4000,3);
   set();open(3);press("right");write(p+1,36);press("A");expectText(1,14,"NO ROOM");assert.equal(read(p+1),36);press("B");press("B");
   console.log("PASS Chop, Flip, Stretch, Transpose, Scale Levels and collision guard");return;
 }
 if(process.argv.includes("transform35")){
   press("A");bar(2);check("page",1);
   const p=projectAddress, open=()=>{combo(["B","select"]);check("tools_open",1);press("up");check("tool_choice",13);press("A");check("tools_open",2)};
   const hist=n=>{combo(["B","select"]);go("down",n);press("A");frames(40)};
   const vel=()=>{write(0x4000,4);let v=read(0xa000);write(0x4000,3);return v};
   for(let x=0;x<16;x++){write(p+x,x===0?37:x===4?42:0);write(p+512+x,1)}
   open();expectText(2,5,"LEGATO");snap("transformRoll");press("A");assert.equal(read(p+512),4);
   hist(0);assert.equal(read(p+512),1);hist(1);assert.equal(read(p+512),4);
   open();press("up");expectText(2,5,"CONDITION");press("right");snap("transformCondition");press("A");assert.equal(vel()&63,32);
   M._set_joyp_start(e,1);frames(3);M._set_joyp_start(e,0);frames(1);check("play_step",0);assert.equal(state("levels"),0);for(let n=0;n<200&&!state("cycle_no");n++)frames(1);
   check("cycle_no",1);frames(2);assert(state("levels")>0);press("start");
   hist(0);assert.notEqual(vel()&63,32);
   bar(3);check("page",2);write(p+1056,4);write(symbols._track,0);write(symbols._cursor,0);
   open();expectText(2,5,"CLIP TRANSPOSE");press("right");snap("transformClip");press("A");
   assert.equal(read(p),37);
   open();expectText(8,9,"+02");press("down");press("right");snap("transformLoop");press("A");check("loop_out",2);
   write(symbols._song_mode,1);M._set_joyp_start(e,1);frames(4);M._set_joyp_start(e,0);frames(1);
   check("arpnote",39);
   let seen=0;for(let i=0;i<320;i++){frames(1);const pos=state("song_pos");assert(pos<2);seen|=1<<pos}
   assert.equal(seen,3);press("start");
   hist(0);open();expectText(8,9,"+00");press("B");press("B");
   hist(1);open();expectText(8,9,"+02");press("B");press("B");
   bar(2);write(symbols._cursor,0);open();press("up");press("right");press("A");
   assert.equal(vel()&63,32);
   bar(5);press("down");press("A");check("message",1);
   write(0x4000,4);write(0xa000,0);write(0xa000+272*3+48,0);write(0x4000,3);
   press("down");press("A");press("A");check("message",2);finishSetup();
   assert.equal(vel()&63,32);check("loop_out",0);
   bar(3);write(symbols._track,0);write(symbols._cursor,0);open();expectText(8,9,"+02");
   console.log("PASS Transform, history, condition playback, clip, loop and reload");return;
 }
 if(process.argv.includes("engineerBoot")){
   bar(7);go("down",3);expectText(10,9,"ENGINEER");expectText(0,17," ".repeat(20));
   press("left");expectText(10,9,"EXPERT");expectText(1,17,"COMPACT");
   console.log("PASS engineer boot");return;
 }
 if(process.argv.includes("engineer")){
   const blank=()=>{for(const y of [16,17])expectText(0,y," ".repeat(20))};
   bar(7);go("down",3);go("right",2);expectText(10,9,"ENGINEER");snap("engineerSettings");blank();
   press("right");expectText(10,9,"BEGINNER");press("left");expectText(10,9,"ENGINEER");
   press("B");press("B");snap("engineerRack");blank();
   press("start");check("playing",1);
   const travel=name=>{const seen=new Set();let full=false;
   for(let f=0;f<195;f++){
     frames(1);const line=Array.from({length:20},(_,x)=>read(symbols._screen+340+x));
     if(!dmg)for(let j=2;j<7;j++){
       const addr=symbols._shadow_OAM+4*j;
       if(read(addr)===152){
         assert.equal(read(addr+3),7);
         line[(read(addr+1)>>3)-1]=read(addr+2);
       }
     }
     const head=line.indexOf(229);seen.add(head);
     if(head===8&&!full&&line[11]===232){assert.deepEqual(line.slice(8,12),[229,230,231,232]);frames(1);capture(name);full=true;}
   }
   assert(full&&seen.size===21,name+JSON.stringify([...seen]));};travel("rackCrawl");press("select");travel("windowsCrawl");press("B");
   press("start");check("playing",0);blank();
   for(let i=0;i<3;i++){press("down");blank();}press("right");press("A");check("page",7);snap("engineerDrums");expectText(3,14,"HI-HATS");blank();
   bar(2);check("page",1);blank();bar(0);go("up",3);bar(2);check("page",1);check("track",0);snap("engineerPiano");blank();
   press("start");travel("pianoCrawl");bar(3);travel("playlistCrawl");
   bar(0);go("down",3);press("right");press("A");check("page",7);travel("drumsCrawl");
   press("start");blank();
   console.log("PASS engineer");return;
 }
 if(process.argv.includes("guideMode")){
   bar(7);go("down",3);expectText(10,9,"STANDARD");press("left");expectText(10,9,"BEGINNER");snap("guideBeginner");
   press("down");press("right");press("left");press("up");expectText(10,9,"BEGINNER");
   press("right");expectText(10,9,"STANDARD");press("A");expectText(10,9,"EXPERT");snap("guideBasic");
   press("B");press("B");go("down",3);press("right");press("A");check("page",7);expectText(3,14,"HI-HATS");snap("basicRows");
   press("select");press("left");check("icon",8);press("A");check("nav",29);expectText(1,2,"KICK");press("B");check("page",7);
   console.log("PASS three guide modes, theme and More");return;
 }
 if(process.argv.includes("channels")){
   press("A");go("down",3);press("right");press("A");check("page",7);restoreLanes();press("right");press("left");
   const names=["KICK","SNARE","CLAP","PERC","CRASH","HI-HATS"];
   names.slice(0,5).forEach((v,i)=>expectText(3,4+2*i,v));snap("drumOrder");
   expectText(0,14,"A:HIT  HOLD A:FX");expectText(0,15,"SEL+A:INST B+A:PIANO");
   frames(340);expectText(7,2,"SEL+B:LAB");frames(420);expectText(7,2,"SEL+B:LAB");expectText(0,14,"A:HIT");
   press("select");check("nav",1);snap("windowsMore");press("select");check("nav",29);expectText(1,2,"KICK");snap("moreKick");
   press("right");expectText(1,2,"DRUMS");snap("moreDrums");press("down");expectText(16,2,"2/2");snap("moreRows");press("right");expectText(1,2,"PIANO ROLL");press("up");expectText(16,2,"3/3");snap("morePiano");press("B");check("nav",1);press("B");check("nav",0);check("page",7);
   go("down",5);expectText(3,12,"HI-HATS");snap("drumScroll");go("up",5);
   press("up");check("nav",17);expectText(14,4,"FIXED");
   for(let i=1;i<9;i++){press("down");press("A");expectText(14,4+i,"OFF");}
   snap("drumManage");press("B");check("rack_row",4);expectText(3,4,"KICK");snap("onlyKick");
   press("up");check("nav",17);press("down");press("A");press("B");check("rack_row",1);
   expectText(3,6,"SNARE");combo(["select","down"]);check("nav",17);
   press("B");press("B");check("page",0);
   bar(5);press("down");press("A");check("message",1);
   write(0x4000,4);const mute=0xa000+272*8+26;
   assert.equal(read(mute+4),0);assert.equal(read(mute+5),2);write(mute+5,0);write(0x4000,3);
   press("down");press("A");check("nav",22);press("A");check("message",2);write(0x4000,4);assert.equal(read(mute+5),2);write(0x4000,3);
   console.log("PASS protected kick, remove eight channels and restore snare");return;
 }
 if(process.argv.includes("toneColors")){
   const ch=Number(process.argv[4]||0);
   press("down");press("A");press("A");finishSetup();go("down",ch);
   press("A");go("down",2);press("A");go("select",2);check("staff",ch);expectText(3,9,"TONE");
   const seen=new Set();
   for(let i=0;i<16;i++){
     press("right");
     const name=text(11,9,7).trim();seen.add(name);
     for(const [key,palette] of [["down",3],["up",9]]){
       press(key);expectText(11,9,name);
       if(!dmg)for(let x=0;x<name.length;x++)assert.equal(read(symbols._attributes+191+x),palette,name+" column "+x);
       if(name==="SOFT"&&key==="down")snap("softTone"+ch);
     }
   }
   assert.equal(seen.size,16);console.log("PASS 16 tone colors",ch);return;
 }
 if(process.argv.includes("tones")){
   press("A");press("A");go("down",2);press("A");go("select",2);expectText(3,9,"TONE");
   const inst=()=>Array.from({length:12},(_,i)=>read(projectAddress+1028+i));
   const initial=inst();
   for(let name of ["SOFT","HOLLOW","PLUCK","BELL","ORGAN","LEAD","PAD","SUB","TICK","ACID","MIN ARP","MAJ ARP","GLASS","BRASS","WOBBLE","CLEAN"]){
     press("right");expectText(11,9,name);assert.deepEqual(inst(),initial);
     if(name==="LEAD")snap("pulseLab");
   }
   press("down");go("right",7);expectText(15,11,"07");press("down");press("left");expectText(14,13,"-01");
   M._set_joyp_A(e,1);let duty=new Set();for(let i=0;i<60;i++){if(i===10)M._set_joyp_A(e,0);frames(1);duty.add(read(0xff11)>>6)}assert(duty.size>1);
   snap("pulseTune");
   press("B");press("B");press("B");bar(5);press("down");press("A");check("message",1);
   write(0x4000,4);const mod=0xa000+272*8+39+7+15;
   assert.equal(read(mod)>>4,7);assert.equal(read(mod+1)>>4,14);write(mod,0);write(0x4000,3);
   press("down");press("A");check("nav",22);press("A");check("message",2);write(0x4000,4);assert.equal(read(mod)>>4,7);write(0x4000,3);
   console.log("PASS 16 tones, PWM and detune");return;
 }
 if(process.argv.includes("auditionFX")){
   press("down");press("A");press("A");finishSetup();write(projectAddress,37);write(projectAddress+512,1);
   press("A");go("down",3);press("right");press("down");check("nav",30);
   press("select");check("playing",1);assert.equal(read(projectAddress+2),37);snap("wet");
   press("select");assert.equal(read(projectAddress+2),0);snap("dry");
   press("select");press("B");check("playing",0);check("nav",5);assert.equal(read(projectAddress+2),0);
   press("right");press("down");press("select");press("A");assert.equal(read(projectAddress+2),37);
   console.log("PASS preview toggle, cancel, commit");return;
 }
 if(process.argv.includes("scopeStart")){
   press("down");press("A");press("A");finishSetup();
   const ch=Number(process.argv[4]||0);
   go("down",ch===4?2:ch);bar(1);check("nav",7);
   if(ch===4){press("right");expectText(3,2,"BASS WAV");}
   const upper=()=>{const p=M._get_frame_buffer_ptr(e);return Buffer.from(M.HEAPU8.subarray(p+640*24,p+640*72));};
   function cycle(label){
     const ref=upper();
     for(const run of [1,0]){
       for(let f=0;f<54;f++){
         if(f===0||f===6)M._set_joyp_start(e,+!f);
         frames(1);
         if(!ref.equals(upper())){
           snap("scopeStartGlitch"+ch);
           assert.fail(label+" changed the scope at frame "+f+" on "+(run?"START":"STOP"));
         }
       }
       check("playing",run);
     }
   }
   cycle("browser");
   if(ch!==3){
     press("A");check("tab",12);check("studio",1);
     cycle("OSC");
     const before=upper();
     press("down");snap("scopeIdle"+ch);press("start");snap("scopePlaying"+ch);press("left");frames(48);
     const adjusted=upper();
     assert(!before.equals(adjusted),"live level must update the waveform");
     press("start");assert(adjusted.equals(upper()),"live and stopped traces differ");
   }else{
     check("rack_plus",1);press("A");check("nav",7);cycle("added sample");
   }
   console.log("PASS stable full resolution waveform across START/STOP",ch);return;
 }
 if(process.argv.includes("oscClean")){
   press("down");press("A");press("A");finishSetup();go("down",2);
   write(projectAddress+1035,0);write(projectAddress+32,25);write(projectAddress+544,8);
   press("left");check("tab",12);expectText(0,2,"ENG:WAV");
   const scopeRow=()=>{
     blanking();
     return Array.from({length:16},(_,i)=>read(0x9800+32*8+2+i));
   };
   const idleRow=scopeRow();assert.equal(idleRow[0],219);press("start");check("playing",1);
   // START preserves the exact same 144x48 waveform and map.
   const row=scopeRow();assert.deepEqual(row,idleRow);
   const steps=new Set();
   for(let i=0;i<42;i++){frames(4);steps.add(state("play_step"));assert.deepEqual(scopeRow(),row);}
   assert(steps.size>=10);snap("oscClean");press("start");check("playing",0);assert.deepEqual(scopeRow(),idleRow);
   console.log("PASS uninterrupted waveform during playback across",steps.size,"steps");return;
 }
 if(process.argv.includes("quickHints")){
   press("down");press("A");press("A");finishSetup();
   write(symbols._options,state("options")|128);
   const help=(label,shot)=>{
     const before=["nav","cursor","choice","focus","track","pattern"].map(state);
     press("select",65);expectText(0,15,label);if(shot==="helpGate"){expectText(6,2,"GATE");expectText(10,5,"CHANGE");}if(shot)snap(shot);press("B");
     assert.deepEqual(["nav","cursor","choice","focus","track","pattern"].map(state),before);
   };
   if(process.argv.includes("env")){
     press("left");check("tab",12);press("select");check("mod_page",4);
     for(const label of ["SHAPE NOTE VOLUME","TIME TO PEAK","FALL TO HOLD LEVEL","LEVEL WHILE HELD","FADE AFTER KEY UP"]){
       help(label,label==="TIME TO PEAK"?"helpAttack":null);press("down");
     }
   }else{
     write(projectAddress+1035,3);go("down",2);press("A");go("down",3);press("A");check("nav",6);
     for(const label of ["ADD GRIT TO SOUND","PLAY BACKWARDS","SKIP SAMPLE INTRO","TRIM SAMPLE END","SOFTEN THE START","SOFTEN THE END","SHAPE NOTE VOLUME","SHORTEN THE TAIL","SLIDE BETWEEN NOTES","DIP BASS ON KICK","BLEND TRANSITIONS"]){
       help(label,label==="TRIM SAMPLE END"?"helpGate":null);press("down");
     }
   }
   console.log("PASS selected parameter hints and cursor restoration");return;
 }
 if(process.argv.includes("quickEdit")){
   const open=()=>{press("select",65);expectText(0,15,"SEL:ALL SHORTCUTS");};
   const ink=(x,y,palette)=>{
     if(!dmg)assert.equal(read(symbols._attributes+y*20+x),palette,"Quick Edit palette at "+x+","+y);
   };
   press("down");press("A");press("A");finishSetup();
   if(process.argv.includes("kit")){
     press("up");press("right");press("A");check("page",7);
     open();expectText(3,4,"RENAME");expectText(3,5,"PIANO ROLL");snap("quickPad");press("down");
     press("A");check("drum_piano",1);
     press("B");check("page",7);press("A");
     open();expectText(3,4,"RENAME");expectText(3,5,"ROLL");expectText(15,7,"AUTO");press("down");expectText(0,16,"REPEAT THIS HIT");
     press("down");expectText(0,16,"LEVEL OF ONE NOTE");
     press("down");expectText(0,16,"PAN THIS HIT L/C/R");expectText(3,8,"PITCH");expectText(3,10,"PIANO ROLL");
     ink(1,0,8);ink(14,0,9);ink(1,2,0);ink(13,2,3);
     for(const y of [4,5,6,8,10,11,12,13])ink(3,y,0);
     for(const y of [5,6,8])ink(17,y,3);
     for(let x=0;x<20;x++)ink(x,7,9);
     snap("quickKit");press("A");
     check("nav",11);check("choice",6);press("right");press("B");check("page",7);check("nav",0);
     open();go("down",5);press("A");check("drum_piano",1);
     open();expectText(3,4,"ROLL");expectText(3,5,"VELOCITY");expectText(3,6,"PAN");expectText(3,7,"PITCH");snap("quickDrum");press("A");check("nav",11);check("choice",5);
     press("B");check("drum_piano",1);press("B");check("page",7);
     press("right");open();go("down",2);press("A");check("nav",24);press("B");check("page",7);check("cursor",1);
     console.log("PASS quick rack, per-hit pan, drum piano, roll and lab");return;
   }
   const ch=Number(process.argv[4]||0);
   go("down",ch);press("right");press("A");check("page",1);
   open();expectText(3,4,"ZOOM TO 08");snap("quickEmpty");press("A");check("page",1);
   open();expectText(3,4,"ZOOM TO 16");press("A");
   const p=projectAddress+ch*16;write(p,25);write(p+512,4);go("right",2);
   open();expectText(3,4,"LENGTH / DUP");expectText(17,4,"04");expectText(15,6," OFF");expectText(16,ch<2?1:13,"01");go("down",2);ink(14,0,[10,11,13][ch]);ink(3,4,0);ink(17,4,3);ink(3,6,9);snap("quickNote"+ch);
   expectText(0,16,"GLIDE TO NEXT NOTE");
   press("select");expectText(1,0,"MORE / SHORTCUTS");press("down");snap("quickKeys");press("B");
   expectText(1,6,">");press("A");check("nav",8);check("choice",2);check("cursor",0);
   press("A");press("B");check("cursor",2);check("nav",0);expectText(0,16,"SEL+A:SLIDE ON");
   open();expectText(16,6," ON");go("down",3);press("A");check("choice",3);press("A");press("B");check("cursor",2);assert.equal(read(p),25);
   press("select");check("nav",1);press("B");check("nav",0);
   open();press("up");press("A");check("tools_open",1);press("B");check("tools_open",0);check("cursor",2);
   console.log("PASS quick zoom, slide, roll, shortcuts, step restore and tools",ch);return;
 }
 if(process.argv.includes("zoomRoll")){
   press("down");press("A");press("A");finishSetup();bar(2);
   const p=projectAddress;write(p,25);write(p+512,2);write(p+8,27);write(p+520,1);
   combo(["B","select"]);check("tools_open",1);press("right");check("tools_open",0);
   snap("zoomLeft");go("right",8);check("cursor",8);snap("zoomRight");
   combo(["B","select"]);press("left");check("cursor",8);snap("zoomFull");
   hold();check("nav",8);go("down",2);press("A");press("right");snap("rate11");
   expectText(15,17,"FAST");press("right");expectText(15,17,"SLOW");press("right");expectText(15,17,"NORM");
   assert.equal(read(p+8),27);console.log("PASS zoom halves and slide rate cycle");return;
 }
 if(process.argv.includes("duplicateNote")){
   press("down");press("A");press("A");finishSetup();
   const n=projectAddress+32;
   go("down",2);write(n,32);write(n+512,3);write(n+6,30);write(n+518,2);
   write(0x4000,4);write(0xa020,137);write(0xa0f0,0xa0);write(0xa0f3,9);write(0x4000,3);
   press("right");press("A");combo(["select","A"]);hold();check("nav",8);check("choice",0);
   expectText(0,17,"=:LEN A:DUP");snap("copyReady");press("A");check("cursor",3);assert.equal(read(n+3),32);
   assert.equal(read(n+515),3);assert.equal(read(projectAddress+1281)&9,9);
   write(0x4000,4);assert.equal(read(0xa023),137);assert.equal(read(0xa0f3),0xa9);write(0x4000,3);
   press("A");check("cursor",3);assert.equal(read(n+6),30);snap("copyBlocked");
   press("B");snap("copyDone");press("select",65);press("left");assert.equal(read(n+3),0);
   assert.equal(read(n),32);assert.equal(read(n+6),30);
   console.log("PASS duplicate note with length, roll, slide, PCM FX, protected target and undo");return;
 }
 if(process.argv.includes("tryNote")){
   press("down");press("A");press("A");finishSetup();go("down",2);press("right");press("A");check("page",1);
   const p=projectAddress+32;
   write(symbols._options,1);press("up");assert(audioFrames>0);assert.equal(read(p),0);snap("pitch11");
   write(symbols._options,0);press("up");assert.equal(audioFrames,0);assert.equal(read(p),0);
   press("A");assert(read(p));console.log("PASS bass preview without writing, off and commit");return;
 }
 if(process.argv.includes("automationMenu")){
   press("down");press("A");press("A");finishSetup();
   press("select");expectText(1,13,"START WITH A SOUND");go("right",3);expectText(1,13,"ARRANGE YOUR SONG");snap("windows11");press("B");
   press("A");go("down",7);press("A");check("nav",31);
   expectText(1,1,"AUTOMATION");expectText(3,6,"VOLUME CURVE");snap("auto11");
   const addr=0xa000+208;
   const lane=()=>{write(0x4000,4);let v=read(addr);write(0x4000,3);return v;};
   write(0x4000,4);write(addr,0xa4);write(addr+16,7);write(addr+272,8);write(0x4000,3);
   press("A");expectText(1,1,"VOLUME CURVE");press("up");assert.equal(lane(),0xa5);
   press("B");expectText(1,1,"AUTOMATION");press("down");press("A");check("tab",9);press("right");press("B");
   check("nav",31);check("cursor",0);press("down");press("A");expectText(1,1,"LFO");press("B");
   press("down");press("A");expectText(3,7,"RESET VOLUME?");snap("confirm11");press("B");assert.equal(lane(),0xa5);
   press("A");press("A");assert.equal(lane(),0xa0);
   write(0x4000,4);assert.equal(read(addr+16),7);assert.equal(read(addr+272),8);write(0x4000,3);
   press("B");check("nav",5);check("choice",7);press("right");expectText(1,1,"VOLUME CURVE");press("B");check("nav",5);
   combo(["select","A"]);check("tab",9);press("B");check("nav",5);
   console.log("PASS Automation hub, step and curve shortcuts, scoped reset, cancel and Back");return;
 }
 if(process.argv.includes("previewCurve")){
   press("down");press("A");press("A");finishSetup();press("A");go("down",7);press("right");check("nav",31);
   const get=x=>{write(0x4000,4);const v=read(0xa0d0+x);write(0x4000,3);return v;};
   go("down",10);press("A");go("right",12);press("select");expectText(10,2,"PREVIEW");snap("curvePreview");
   assert.equal(get(6)&31,0);press("B");check("nav",31);assert.equal(get(6)&31,0);
   press("A");go("left",12);press("A");assert.equal(get(6)&31,9);snap("curveSaved");
   console.log("PASS pin preview, cancel, backwards ease-in and join");return;
 }
 if(process.argv.includes("notePolish")){
   press("down");press("A");press("A");finishSetup();
   const ch=Number(process.argv[4]||0);
   go("down",ch);write(projectAddress+ch*16,37);write(projectAddress+512+ch*16,4);write(projectAddress+ch*16+4,40);
   press("right");go("right",2);press("A");check("cursor",2);hold();check("nav",8);check("cursor",0);
   go("down",2);expectText(2,13,"SLIDE");press("A");snap("polishSlide"+ch);
   press("down");press("A");press("A");snap("polishRoll"+ch);
   write(0x4000,4);assert.equal(read(0xa000+ch*16)>>6,2);if(ch<2)assert.equal(read(0xa000+2399+ch*2)&1,1);else assert.equal(read(projectAddress+1281)&1,1);write(0x4000,3);
   press("B");check("cursor",2);check("page",1);check("nav",0);
   console.log("PASS long notes, slide and triplet on ch",ch);return;
 }
 if(process.argv.includes("drumPolish")){
   press("down");press("A");press("A");finishSetup();
   press("up");press("A");check("nav",5);snap("polishKit");press("right");check("nav",7);check("rack_plus",1);
   press("A");check("rack_plus",0);check("rack_row",1);press("B");check("nav",5);
   press("A");check("page",7);check("rack_row",1);press("A");go("right",4);press("A");go("right",4);press("A");go("left",8);expectText(3,6,"SNARE");expectText(13,6,"WAV");snap("drumsTagged");hold();check("nav",11);check("choice",5);
   press("down");snap("polishHit");press("A");check("nav",18);expectText(1,2,"PAN");snap("polishPan");
   press("B");check("nav",11);go("up",2);press("A");expectText(1,2,"VELOCITY");snap("polishVelocity");
   console.log("PASS rack add, last drum and pan/velocity lanes");return;
 }
 if(process.argv.includes("arrowRack")){
   press("down");press("A");press("A");finishSetup();
   for(let i=0;i<4;i++){
     expectText(0,15," ".repeat(20));
     expectText(0,16,i===3?"A:INST   SEL+A:DRUMS":"A:INST   SEL+A:PIANO");
     expectText(0,17,"\u2190:SOUND  \u2192:GRID");
     if(!i)snap("arrowRack");
     press("right");check("zone",1);expectText(0,17,"=:STEP B:CHANNEL");
     press("B");check("zone",0);press("down");
   }
   press("select",65);expectText(1,2,"CHANNEL RACK");snap("arrowHelp");
   expectText(1,8,"\u2190");expectText(1,10,"\u2192");
   press("B");check("nav",0);press("left");check("tab",12);
   console.log("PASS rack arrows, empty help row, grid, back, context help and sound editor");return;
 }
 if(process.argv.includes("rackPolish")){
   press("down");press("A");press("A");finishSetup();
   press("A");check("nav",5);snap("polishHome");press("right");check("nav",7);press("down");press("A");check("tab",12);press("B");check("nav",7);press("B");check("nav",5);
   press("left");check("choice",5);go("down",2);snap("polishInstrument");press("right");check("nav",31);
   press("select",65);expectText(1,2,"VOLUME CURVE");snap("polishHelp");press("B");press("B");check("nav",5);press("B");
   press("up");press("A");go("down",4);press("A");check("staff",7);check("tab",8);press("B");press("B");
   press("right");press("A");combo(["select","A"]);check("nav",5);go("down",6);check("choice",6);press("A");press("down");press("A");check("tab",9);check("staff",3);
   const vol=ch=>{write(0x4000,4);let v=read(0xa000+208+16*ch);write(0x4000,3);return v;};
   const bass=vol(2),kit=vol(3);press("down");assert.notEqual(vol(3),kit);assert.equal(vol(2),bass);
   console.log("PASS rack, presets, quick page, help and isolated drum automation");return;
 }
 if(process.argv.includes("showcase")){
   const n=Number(process.argv[4]);
   go("down",2);press("A");check("nav",22);write(symbols._field,n);press("A");frames(220);finishSetup();
   check("save_slot",n);assert.equal(read(projectAddress+1057),[146,112,162][n]);
   assert.equal(read(projectAddress+1056),16);bar(3);press("start");frames(160);check("playing",1);
   assert(read(0xff26)&15);snap("demo"+n);
   if(process.argv.includes("demoAudio")){
     const chunks=[];
     while(chunks.length<264){
       const flag=M._emulator_run_until_f64(e,M._emulator_get_ticks_f64(e)+70224);
       assert(!(flag&24));
       if(flag&2){const ptr=M._get_audio_buffer_ptr(e);chunks.push(Buffer.from(M.HEAPU8.subarray(ptr,ptr+4096)));}
     }
     fs.writeFileSync(path.join(root,"build/demo"+n+".raw"),Buffer.concat(chunks));
   }
console.log("PASS demo",n);return;
 }
 if(process.argv.includes("migrated38")){
   check("media38",1);
   const raw=fs.readFileSync(process.env.ORIGINAL38||path.join(root,"Pocket-DAW-Playlist.sav"));
   let opened=0;
   for(let n=0;n<20;n++){
     const base=(n<7?n*1152:n<17?(n-2)*8192+0x1300:15*8192+0x300+(n-17)*0x990)+8;
     if(raw.toString("ascii",base-8,base-5)!=="PDA")continue;
     if(!opened)go("down",2);else{bar(5);go("down",2);}
     press("A");check("nav",22);write(symbols._field,n);press("A");frames(220);finishSetup();
     check("save_slot",n);
     for(let j=0;j<1024;j++)assert.equal(read(projectAddress+j),j<512?raw[base+j]:1+(raw[base+j]&15),"migrated note/length "+n+"/"+j);
     opened++;
   }
   assert(opened);console.log("PASS migrated v9 open via song list",opened);return;
 }
 function checkFormTiles(){
   for(let i=0;i<16;i++){
     if(!dmg)assert.equal(read(symbols._attributes+22+i)&8,0,"Song Form timeline must use graphics bank zero");
     assert([96,97,104].includes(read(symbols._screen+22+i)),"unexpected timeline cell");
   }
 }
 if(process.argv.includes("first44")){
   check("nav",3);press("right");check("nav",46);expectText(1,0,"FIRST BEAT");snap("first44");
   press("right");expectText(1,4,"ADD A KICK");expectText(2,14,"EXAMPLE");snap("beatKick");go("right",6);expectText(1,4,"SAVE YOUR SONG");press("A");check("nav",3);
   press("A");press("select");check("nav",1);press("left");check("icon",8);press("down");check("nav",46);press("B");check("nav",1);check("icon",8);press("B");check("nav",0);
   console.log("PASS first44");return;
 }
 if(process.argv.includes("banks38")){
   check("media38",1);
   press("down");press("A");press("A");finishSetup();
   const p=projectAddress;
   if(process.argv.includes("blank45")){
     bar(5);press("down");press("A");frames(400);
     const data=Buffer.alloc(131072);
     for(let b=0;b<16;b++){write(0x4000,b);for(let j=0;j<8192;j++)data[b*8192+j]=read(0xa000+j);}
     assert.equal(data[0],184);fs.writeFileSync(path.join(root,"build/blank45.sav"),data);return;
   }
   const pick=()=>{press("select");check("nav",1);while(state("icon"))press("left");go("up",3);check("field",2);};
   pick();
   if(process.argv.includes("quick16")){
     press("left");check("bank38",1);check("pattern",7);press("B");
     press("right");press("A");check("page",1);press("select",65);
     expectText(12,2,"P16");snap("quick16");press("B");
     check("bank38",1);check("pattern",7);check("page",1);
     console.log("PASS Quick Edit P16 and return");return;
   }

   for(let i=0;i<16;i++){
     check("pattern",i%8);check("bank38",i>>3);
     if(i===8||i===15){expectText(17,0,String(i+1).padStart(2,"0"));snap("editor38-"+(i+1));}
     if(process.argv.includes("chain39")){
        write(p+1056,8);write(p+1057,process.argv.includes("fast39")?240:180);
        for(let t=0;t<4;t++){
          for(let x=0;x<8;x+=2)write(p+1075+8*t+(x>>1),((x+t)%8)*16+(x+t+1)%8);
          write(p+64*(i%8)+16*t,32+i+t);
        }
     }
     write(p+64*(i%8),32+i);write(p+512+64*(i%8),4);
     press("right");
   }
   check("bank38",0);check("pattern",0);
   press("B");bar(5);press("down");press("A");for(let i=0;i<500&&!state("message");i++)frames(1);check("message",1);frames(40);
   write(p,11);press("down");press("A");press("A");for(let i=0;i<500&&state("message")!==2;i++)frames(1);check("message",2);frames(40);
   press("B");pick();
   for(let i=0;i<16;i++){
      check("bank38",i>>3);check("pattern",i%8);
      assert.equal(read(p+64*(i%8)),32+i,"wrong note P"+(i+1));
      press("right");
   }
   if(process.argv.includes("chain39")){
      press("B");bar(3);check("page",2);snap("launch39");
      const save=()=>Buffer.from(Array.from({length:1407},(_,i)=>read(p+i)));
      const orig=save();
      combo(["select","start"]);check("nav",45);check("playing",1);
      const bpm=read(p+1057),ts=()=>M._emulator_get_ticks_f64(e);
      let curr=-1,seen=0,prev=state("play_step"),last,periods=[];
      const tick39=()=>{
        const goal=ts()+70224;
        while(ts()<goal){
          const result=M._emulator_run_until_f64(e,Math.min(goal,ts()+1024));
          assert(!(result&24),"CPU stopped");
          const step=state("play_step");
          if(step===16||step===prev)continue;
          assert.equal(step,(prev+1)%16,"skipped sequencer step");
          prev=step;
          if(last!==undefined)periods.push((ts()-last)*1000/4194304);
          last=ts();
        }
      };
      const target45=process.argv.includes("long45")?1801:17;
      for(let f=0;f<150*target45&&seen<target45;f++){
        tick39();const set=state("song_pos");
        if(set===curr||state("play_step")!==8)continue;
        curr=set;const index=seen%16;
        if(seen===8)capture("cross39");
        for(let t=0;t<4;t++)assert.equal(read(p+64*(4*set+t)+16*t),32+(index&8)+(index+t)%8+t,"bar "+index+" track "+t);
        seen++;
      }
      assert.equal(seen,target45);
      const mean=periods.reduce((a,b)=>a+b)/periods.length;
      console.log({bpm,steps:periods.length,mean,max:Math.max(...periods),min:Math.min(...periods)});
      assert(Math.abs(mean-15000/bpm)<1);
      press("B");check("playing",0);check("nav",0);check("page",2);
      assert(save().equals(orig),"playback must restore the edited page");
      // Two passes on the opening bar. Leave the first drum clip empty.
      write(0x4000,4);write(0xa030,(read(0xa030)&63)|64);write(0x4000,3);
      write(p+1075+24,read(p+1075+24)|240);
      const repeated=save();
      combo(["select","start"]);check("nav",45);
      assert.equal(read(p+1075+24)>>4,15);
      let wraps=0,old=state("play_step");
      for(let f=0;f<250&&wraps<2;f++){
        frames(1);const next=state("play_step");
        if(old===15&&next===0){wraps++;frames(1);check("song_pos",wraps===1?0:1);}
        old=next;
      }
      assert.equal(wraps,2);press("start");check("playing",0);check("nav",0);
      assert(save().equals(repeated),"START must restore the edited page");
      if(process.argv.includes("grid40")){
        combo(["select","start"]);press("A");check("playing",0);check("nav",45);
        snap("grid40");
        combo(["A","left"]);combo(["A","left"]); // P01 -> rest -> P16
        press("down");combo(["A","right"]); // P02 -> P03
        press("start");check("playing",1);
        assert.equal(read(p),47);assert.equal(read(p+64+16),35);
        press("B");check("nav",0);
        bar(5);press("down");write(symbols._save_slot,1);write(symbols._message,0);press("A");for(let f=0;f<500&&!state("message");f++)frames(1);check("message",1);frames(40);
        press("down");press("A");press("A");for(let f=0;f<500&&state("message")!==2;f++)frames(1);check("message",2);frames(40);press("B");
        bar(3);combo(["select","start"]);check("nav",45);
        assert.equal(read(p),47);assert.equal(read(p+80),35);press("start");
        selectThenB();check("nav",26);snap("form43chain");checkFormTiles();
        press("B");console.log("PASS P16 and P03 in one bar after save and reload");
      }
      console.log("PASS repeated bar, empty drum clip, START stop");
      console.log("PASS continuous 16 bars, four independent sources, loop, return to editor");
   }
   if(process.argv.includes("listen38")){
     press("left");check("bank38",1);check("pattern",7);press("B");
     press("start");check("playing",1);frames(120);press("start");check("playing",0);
     bar(3);check("page",2);snap("list38");
   }
   if(process.argv.includes("slots38")){
     press("B");bar(5);press("down");
     for(let id=1;id<20;id++){
       write(symbols._save_slot,id);write(p,32+id);write(symbols._message,0);
       press("A");for(let f=0;f<450&&!state("message");f++)frames(1);
       check("message",1);frames(40);
     }
     press("down");press("A");check("nav",22);
     for(let id=19;id>=0;id--){
       write(symbols._field,id);write(symbols._message,0);
       press("A");for(let f=0;f<450&&state("message")!==2;f++)frames(1);
       check("message",2);frames(40);check("save_slot",id);
       assert.equal(read(p),32+id);assert.equal(read(p+448),39);
       if(id){press("B");bar(5);go("down",2);press("A");check("nav",22);}
     }
     console.log("PASS 20 ROM saves and reloads");
   }
   console.log("PASS 16 editable patterns through header, save and reload");
   return;
 }
 if(process.argv.includes("guard37")){
   press("down");press("A");press("A");finishSetup();bar(3);
   const p=projectAddress,arr=p+1075;
   selectThenB();press("select");press("up");press("A");expectText(0,13,"NO NOTES IN SOURCE");
   press("B");press("B");press("B");
   write(p,37);write(p+512,1);write(arr+1,0x2f);
   selectThenB();press("select");press("up");press("A");expectText(0,13,"HIDDEN BARS - EXTEND");snap("blocked37");
   assert.equal(read(arr+1),0x2f);assert.equal(read(p+1056),1);press("B");press("B");press("B");
   write(arr+1,255);
   selectThenB();press("select");press("down");press("right");expectText(11,3,"12");
   press("up");press("up");press("A");press("A");assert.equal(read(p+1056),12);
   bar(5);press("down");press("A");check("message",1);
   write(arr,255);write(p+1056,1);
   press("down");press("A");press("A");check("message",2);assert.equal(read(p+1056),12);assert.equal(read(arr),0);
   press("B");bar(3);combo(["select","down"]);check("cursor",2);expectText(10,2,"VERSE");
   combo(["select","down"]);check("cursor",6);combo(["select","down"]);check("cursor",9);expectText(10,2,"BREAK");
   press("start");check("playing",1);frames(120);check("playing",1);press("start");
   console.log("PASS empty source, hidden clips protected, 12 bars, save reload, labels and play");return;
 }
 if(process.argv.includes("build37")){
   press("down");press("A");press("A");finishSetup();
   const p=projectAddress,clip=(ch,i)=>(read(p+1075+8*ch+(i>>1))>>(i&1?0:4))&15;
   const song=()=>Buffer.from(Array.from({length:1399},(_,i)=>read(p+i)));
   for(let c=0;c<4;c++){write(p+c*16,37);write(p+512+c*16,3);}
   bar(3);const original=song();selectThenB();check("nav",26);snap("form37");checkFormTiles();
   press("select");check("choice",10);expectText(1,0,"BUILD SONG");snap("plan37");
   expectText(2,10,"BREAK");press("up");check("choice",18);press("A");snap("review37");expectText(2,12,"REPLACE PLAYLIST?");
   assert(original.equals(song()));press("B");press("B");check("choice",0);assert(original.equals(song()));
   press("select");go("down",3);press("right");press("A");go("down",5);press("A");press("A");check("nav",0);
   check("page",2);check("song_mode",1);assert.equal(read(p+1056),8);assert.equal(clip(1,0),0);
   assert.equal(clip(1,1),15);assert.equal(clip(1,4),0);assert.equal(clip(3,7),15);snap("intro37");
   combo(["select","down"]);check("cursor",1);press("right");expectText(10,2,"VERSE");
   combo(["select","down"]);check("cursor",4);expectText(10,2,"HOOK");snap("hook37");
   combo(["select","down"]);check("cursor",6);expectText(10,2,"BREAK");snap("break38");
   combo(["select","up"]);check("cursor",4);
   combo(["select","up"]);check("cursor",1);
   selectThenB();go("up",2);check("choice",8);press("A");assert(original.equals(song()),"undo builder");
   press("down");press("A");assert.equal(read(p+1056),8);press("B");
   selectThenB();press("select");press("up");press("A");press("A");assert.equal(read(p+1056),16);
   selectThenB();press("select");press("up");press("A");expectText(0,13,"NOT ENOUGH BARS");assert.equal(read(p+1056),16);
   console.log("PASS preview, cancel, toggle, sections, undo, redo, append, capacity");return;
 }
 if(process.argv.includes("barPolish")){
   press("down");press("A");press("A");finishSetup();bar(3);press("A");
   for(let c=1;c<4;c++){press("down");combo(["B","right"]);press("A");}
   expectText(10,13,"SEL+\u2192:+BAR");snap("polishBefore");
   selectThenB();press("down");press("right");press("down");press("right");press("B");
   combo(["select","right"]);check("cursor",1);assert.equal(read(projectAddress+1056),2);for(let c=0;c<4;c++)assert.equal(read(projectAddress+1075+8*c),c*17);
   snap("polishAppend");expectText(10,2,"INTRO");expectText(18,2,"X2");
   combo(["B","down"]);press("left");expectText(10,13,"B+\u2191:SHOW");combo(["select","right"]);assert.equal(read(projectAddress+1056),1);
   console.log("PASS append bar with section and repeat, preserve hidden clips");return;
 }
 if(process.argv.includes("rackHistory")){
   press("down");press("A");press("A");finishSetup();bar(5);press("down");press("A");check("message",1);check("project_dirty",0);
   press("B");if(state("nav")===1)press("B");check("page",0);
   press("right");press("A");press("A");press("right");press("A");
   press("B");check("page",0);press("select",65);expectText(0,17,"\u2190:UNDO");press("left");
   assert.equal(read(projectAddress+1),0);assert(read(projectAddress));
   press("select",65);expectText(0,17,"\u2190:UNDO \u2192:REDO");snap("polishHistory");press("right");
   assert(read(projectAddress+1));bar(5);press("right");press("down");press("A");check("message",1);check("project_dirty",0);
   press("B");if(state("nav")===1)press("B");
   for(let j=0;j<2;j++){press("select",65);press("left");check("project_dirty",1);}
   assert.equal(read(projectAddress),0);console.log("PASS rack history and saved-state guard");return;
 }
 if(process.argv.includes("panShapes")){
 press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");check("page",7);
 press("A");combo(["select","A"]);go("down",2);press("right");check("nav",31);
 press("right");expectText(10,10,"PAN");go("down",3);go("right",3);
 for(let j=0;j<3;j++){
   snap("newPan"+j);press("A");expectText(1,2,"APPLIED");
   write(0x4000,4);let pans=Array.from({length:16},(_,i)=>read(0xa000+7*16+i)>>6);write(0x4000,3);
   assert(new Set(pans).size===3);press("right");
 }
 console.log("PASS pan on drum row for three waveforms");return;
 }
 if(process.argv.includes("extraLfo")){
   press("down");press("A");press("A");finishSetup();press("A");go("down",2);press("right");check("nav",31);
   go("down",3);go("right",3);
   const shapes=[[8,10,13,14,15,14,13,10,7,5,2,1,0,1,2,5],Array.from({length:16},(_,i)=>15-i),[4,13,7,15,2,10,0,9].flatMap(x=>[x,x])];
   for(let j=0;j<3;j++){
     expectText(10,13,["SINE","SAW DOWN","S+H"][j]);snap("extraLfo"+j);press("A");
     write(0x4000,4);
     for(let i=0;i<16;i++)assert.equal(read(0xa000+208+i)&31,16-Math.floor(((15-shapes[j][i])*4+3)/7));
     write(0x4000,3);press("right");
   }
   expectText(10,13,"TRIANGLE");press("left");expectText(10,13,"S+H");
   console.log("PASS stepped LFO shapes, 48 automation values and wrap");return;
 }
 if(process.argv.includes("workflow")){
   press("down");press("A");press("A");finishSetup();press("left");check("tab",12);press("B");check("page",0);
   press("A");go("down",2);press("right");check("nav",31);snap("modLFO");
   const value=x=>{write(0x4000,4);let v=read(0xa000+208+x);write(0x4000,3);return v;};
   press("A");assert(value(0)<value(8));press("B");check("nav",5);check("choice",2);
   go("down",5);press("right");check("nav",31);press("A");go("right",8);press("select");press("A");snap("modCurve");assert(value(4)<13);
   console.log("PASS sound shortcut, volume LFO, point curve");return;
 }
 if(process.argv.includes("fullHistory")){
   press("down");press("A");press("A");finishSetup();
   for(let b=5;b<=14;b++){write(0x4000,b);write(0xb300,80);}
   write(0x4000,3);
   const banks=()=>{let data=[];for(let b=5;b<=14;b++){write(0x4000,b);for(let i=0xa000;i<0xc000;i++)data.push(read(i));}write(0x4000,3);return data;};
   const before=banks();press("right");press("A");press("A");press("right");press("A");
   press("select",65);press("left");check("undo_valid",0);assert(read(projectAddress));assert.equal(read(projectAddress+1),0);
   assert.deepEqual(banks(),before);console.log("PASS full cart fallback");return;
 }
 if(process.argv.includes("modRoutes")){
   press("down");press("A");press("A");finishSetup();
   press("up");press("left");check("nav",28);press("B");check("track",3);check("page",0);
   press("down");press("A");go("down",2);press("right");press("left");expectText(10,10,"DUTY");press("A");
   const mod=()=>{write(0x4000,4);let v=read(0xa000+272*8+39+7+15);write(0x4000,3);return v;};
   assert.equal(mod()>>4,8);press("left");expectText(10,10,"PITCH");press("A");assert.equal(mod(),132);
   console.log("PASS native pitch plus PWM, drum engine back");return;
 }
 if(process.argv.includes("redoStorage")){
   press("down");press("A");press("A");finishSetup();press("right");press("A");
   // Check complete projects and the two regions around the bank-3 scratch.
   const bytes=(a,size)=>Buffer.from(Array.from({length:size},(_,i)=>read(a+i)));
   const guards=()=>{write(0x4000,3);return Buffer.concat([bytes(0xb120,224),bytes(0xb777,0x6e9)])};
   const snapshot=()=>bytes(projectAddress,1399);
   const before=guards(),images=[snapshot()];
   for(let j=0;j<7;j++){
     press("A");press("right");images.push(snapshot());
   }
   for(const direction of ["left","right"]){
     for(let j=0;j<7;j++){
       press("select",65);press(direction);
       assert(snapshot().equals(images[direction==="left"?6-j:j+1]),direction+" snapshot "+j);
       assert(guards().equals(before),"redo crossed scratch boundaries");
     }
   }
   console.log("PASS full 1399-byte project x 14 changes and intact SRAM guards");return;
 }
 if(process.argv.includes("deepHistory")){
   press("down");press("A");press("A");finishSetup();press("right");press("A");
   for(let j=0;j<7;j++){press("A");press("right");}
   for(let j=6;j>=0;j--){assert(read(projectAddress+j));press("select",65);press("left");assert.equal(read(projectAddress+j),0);}
   for(let j=0;j<7;j++){press("select",65);press("right");assert(read(projectAddress+j));}
   console.log("PASS 7 undo and 7 redo");return;
 }
 if(process.argv.includes("produceFx")){
   const drum=process.argv.includes("drumsFX");
   press("down");press("A");press("A");finishSetup();
   if(drum){press("up");press("right");press("A");selectThenB();press("select");press("right");press("B");press("B");combo(["select","A"]);}
   else{write(projectAddress,37);write(projectAddress+512,1);press("A");}
   if(drum){go("up",state("choice")===0&&text(16,3,2)==="13"?3:2);expectText(3,text(16,3,2)==="13"?10:12,"PRODUCE FX");}else go("down",3);
   const fromChoice=state("choice");
   press(drum?"A":"right");check("nav",30);expectText(1,1,"RANGE FX");snap("produce"+Number(drum));
   let list=[];
   for(let i=0;i<16;i++){
     const v=state("choice");if(list.includes(v))break;list.push(v);
     if(v===3){press("A");expectText(1,14,"NEED EMPTY STEPS");press("down");continue;}
     press("A");check("nav",30);
     if(v===1&&!drum)assert.equal(read(projectAddress+2),37);
     press("down");
   }
   assert(list.length>9);press("B");check("nav",5);check("choice",fromChoice);if(drum)expectText(3,text(16,3,2)==="13"?10:12,"PRODUCE FX");
   console.log("PASS producer stamps",list.join(","));return;
 }
 if(process.argv.includes("cutTail")){
   press("down");press("A");press("A");finishSetup();
   const p=projectAddress,active=symbols._pcm_active+2,block=symbols._pcm_blocks+32;
   write(p+1035,3);write(p+1048,5);write(p+1057,63);
   go("down",2);press("A");go("down",3);press("A");go("down",3);
   M._set_joyp_A(e,1);
   const waitFor=fn=>{for(let i=0;i<12000;i++){if(fn())return;M._emulator_run_until_f64(e,M._emulator_get_ticks_f64(e)+32);}throw Error("PCM transition timed out");};
   waitFor(()=>read(active)&&read(symbols._pcm_was_active)&&(read(0xff1a)&128)&&Math.abs((read(block+15)&15)-8)>1);
   const last=read(block+15)&15;
   if(process.argv.includes("repeatEdge")){
     // Model a same-voice retrigger before the next timer block.
     write(symbols._pcm_position+4,0);write(symbols._pcm_position+5,0);
     write(symbols._pcm_fraction+2,0);
     waitFor(()=>!(read(0xff1a)&128));waitFor(()=>read(0xff1a)&128);
     const first=read(block)>>4;
     assert(Math.abs(first-last)<=2);
     assert(read(active));console.log("PASS PCM retrigger boundary",last,first);return;
   }
   write(active,0);
   waitFor(()=>!(read(0xff1a)&128));waitFor(()=>read(0xff1a)&128);
   write(0xff1a,0);
   const bytes=Array.from({length:16},(_,i)=>read(0xff30+i));
   const ramp=bytes.flatMap(a=>[a>>4,a&15]);
   assert.equal(ramp[0],last);assert(ramp.slice(4).every(x=>x===8));
   for(let i=1;i<5;i++)assert(Math.abs(ramp[i]-8)<=Math.abs(ramp[i-1]-8));
   frames(4);assert(!read(symbols._pcm_was_active));
   console.log("PASS forced PCM release",ramp.slice(0,5));return;
 }
 if(process.argv.includes("gateLength")){
   press("down");press("A");press("A");finishSetup();
   const p=projectAddress,active=symbols._pcm_active+2,position=symbols._pcm_position+4;
   write(p+1035,3);write(p+1048,5);write(p+1057,63);
   go("down",2);press("A");go("down",3);press("A");go("down",3);
   expectText(1,2,"SQUARE");expectText(3,15,"GATE");
   const length=()=>{
     let sound=0;
     M._set_joyp_A(e,1);
     for(let i=0;i<200;i++){
       if(i===5)M._set_joyp_A(e,0);
       frames(1);
       if(read(active)){if(read(0xff26)&4)sound++;}
       else if(sound)break;
     }
     assert(!read(active)&&sound>0);
     const bytes=read(position)+256*read(position+1);frames(24);
     return [bytes,sound];
   };
   const endAt=x=>{
     const a=symbols._wave_plot+(x>>3)*16,mask=128>>(x&7);
     for(let y=0;y<48;y++){
       const off=a+(y>>3)*288+(y&7)*2;
       assert((read(off)&read(off+1)&mask)!==0,"missing gate edge at "+x+","+y);
     }
   };
   const test=(label,x)=>{
     expectText(14,15,label+"%");endAt(x);
     for(let i=1;i<x;i++){
       const a=symbols._wave_plot+(i>>3)*16, mask=128>>(i&7);
       assert(read(a)&read(a+1)&mask,"missing horizontal guide");
       for(let y=1;y<48;y++){
         const off=a+(y>>3)*288+(y&7)*2;
         assert(!(read(off)&read(off+1)&mask),"second guide inside waveform");
       }
     }
     snap("gate"+label.trim());return length();
   };
   const dirtyBefore=state("project_dirty");press("right");check("project_dirty",dirtyBefore);
   const full=test("100",143);
   press("left");const half=test(" 50",71);
   press("left");const quarter=test(" 25",35);
   assert(Math.abs(half[0]*2-full[0])<=32&&Math.abs(quarter[0]*4-full[0])<=64);
   assert(full[1]>half[1]*1.7&&half[1]>quarter[1]*1.7);
   press("left");expectText(14,15," 25%");
   press("up");press("right");press("up");press("right");go("down",2);
   endAt(9);endAt(35);
   const trimmed=length();
   assert(Math.abs(trimmed[0]-full[0]*3/16)<=32);
   press("right");expectText(14,15," 50%");press("right");expectText(14,15,"100%");
   console.log("PASS SQUARE PCM bytes and active audio frames at 100/50/25 plus reverse and start",JSON.stringify([full,half,quarter,trimmed]));return;
 }
 if(process.argv.includes("pcmEffects")){
   // Reference rasterizer for all 108 tiles. Compare the LCD data, not
   // the renderer scratch buffer that other panels are allowed to reuse.
   function verifyWave(drive,reverse,start,gate){
     frames(60);
     const expected=Buffer.alloc(1728),base=symbols._wave_plot+1728;
     for(let x=0;x<144;x++){
       const value=read(base+(reverse?143-x:x));
       const height=Math.min(21,Math.floor(Math.abs((value>>4)+(value&15)-16)*(drive+2)*3/4));
       const active=x>=9*start&&x<(144>>gate);
       for(let y=0;y<48;y++){
         const at=288*(y>>3)+16*(x>>3)+2*(y&7),bit=128>>(x&7);
         if(y>=23-height&&y<=24+height)expected[at+Number(active)]|=bit;
         if(active&&(y===0||x===start*9||x===(144>>gate)-1)){
           expected[at]|=bit;expected[at+1]|=bit;
         }
       }
     }
     blanking();
     for(let i=0;i<expected.length;i++)assert.equal(read(0x8800+i),expected[i],"PCM tile byte "+i);
   }
   const drums=process.argv.includes("drumsFX"),ch=drums?3:2;
   press("down");press("A");press("A");finishSetup();
   if(drums){press("up");press("right");press("A");check("page",7);selectThenB();press("select");press("right");expectText(14,8,"WAV");press("B");press("B");combo(["select","A"]);}
   else{write(projectAddress+1035,3);go("down",2);press("A");}
   check("nav",5);go("down",3);expectText(3,8,drums?"DRUM FX":"BASS FX");press("A");
   if(process.argv.includes("liveFx")){
     press("start");check("playing",1);
     press("right");expectText(15,9,"01");press("left");expectText(15,9,"00");
     go("down",2);press("right");expectText(16,13,"01");
     press("down");press("left");expectText(14,15," 50%");
     press("left");expectText(14,15," 25%");check("playing",1);
     press("start");frames(90);check("playing",0);expectText(14,15," 25%");
     press("A");assert.equal(read(symbols._trim_start+ch),1);assert.equal(read(symbols._gate_shift+ch),2);
     console.log("PASS live PCM drive, offset, gate and stopped audition",ch);return;
   }
   expectText(3,9,"DRIVE");verifyWave(0,false,0,0);
   press("right");press("down");expectText(3,11,"REVERSE");
   press("right");press("A");assert.equal(read(symbols._reversed+ch),128);
   snap("reverseChannel"+ch);
   press("down");press("right");press("down");press("left");expectText(14,15," 50%");press("A");
   assert.equal(read(symbols._trim_start+ch),1);assert.equal(read(symbols._gate_shift+ch),1);
   verifyWave(1,true,1,1);snap("trimFx"+ch);
   if(drums){press("down");expectText(3,15,"FADE IN");press("right");press("A");assert.equal(state("drum_fades"),1);
     press("down");expectText(3,15,"FADE OUT");press("right");press("A");assert.equal(state("drum_fades"),3);
     snap("drumFades");press("left");press("up");press("left");press("A");assert.equal(state("drum_fades"),0);
     go("down",2);expectText(3,15,"CUT BY");press("right");press("A");assert.equal(read(symbols._cut_id),1);snap("cutBy");
   }
   press("B");check("nav",5);press("B");
   if(!drums){press("A");press("A");check("page",1);press("A");}
   hold();check("nav",drums?11:8);
   assert(state("choice")<10);go("down",Math.max(0,(drums?9:7)-state("choice")));press("right");press("A");
   assert.equal(read(symbols._reversed+ch),0);
   press("down");press("right");press("A");snap("reverseNote"+ch);
   assert.equal(state(drums?"drum_sat":"drive"),3);
   write(0x4000,4);const addr=0xa000+208+ch*16+state("cursor");
   assert.equal(read(addr)&224,160);assert.equal(read(addr+1)&224,0);write(0x4000,3);
   console.log("PASS isolated reverse and drive",ch);return;
 }
 if(process.argv.includes("bassFades")){
   press("down");press("A");press("A");finishSetup();write(projectAddress+1035,3);
   go("down",2);press("A");go("down",3);press("A");go("down",9);expectText(3,15,"FADE IN");
   press("right");press("down");expectText(3,15,"FADE OUT");press("right");snap("fade12");
   const env=0xa000+272*8+39+7+10;
   write(0x4000,4);assert(read(env)&1);assert.equal(read(env+1)&15,1);assert.equal(read(env+4)&15,4);write(0x4000,3);
   press("A");assert(audioFrames>0);press("B");check("nav",5);console.log("PASS bass envelope fades and audition");return;
 }
 if(process.argv.includes("bassFx")){
   const w=Number(process.argv[4]);
   press("down");press("A");press("A");finishSetup();write(projectAddress+1035,w);
   go("down",w===30?1:2);press("A");go("down",3);expectText(3,8,"BASS FX");
   snap("bassEntry"+w);press("A");expectText(1,1,"BASS FX");expectText(3,9,w===30?"DUTY":"DRIVE");
   press("right");press("A");snap("bassFx"+w);
   press("B");check("nav",5);check("choice",3);
   press("A");press("select");check("page",8);console.log("PASS bass FX",w);return;
 }
 if(process.argv.includes("envGraph")){
   press("down");press("A");press("A");finishSetup();press("A");go("down",2);press("A");press("select");check("mod_page",4);
   for(let i=1;i<=4;i++){
     press("down");press("right");expectText(15,9,"ON");
     snap("envStage"+i);press("left");
   }
   press("A");press("B");check("mod_page",0);console.log("PASS ENV four stages, audition and back");return;
 }
 if(process.argv.includes("designer")){
   const ch=Number(process.argv[4]||0),pcm=ch===2&&process.argv.includes("pcm");
   const id=pcm?"PCM":String(ch);
   press("down");press("A");press("A");finishSetup();
   if(ch===2)write(projectAddress+1035,pcm?3:0);
   go("down",ch);press("A");go("down",2);press("A");
   check("staff",ch);check("tab",12);snap("designOsc"+id);
   press("select");check("mod_page",4);expectText(11,2,"ENVELOPE");
   press("down");press("right");snap("designEnv"+id);
   press("select");check("mod_page",1);snap("designMod"+id);
   press("select");
   if(pcm){check("mod_page",0);console.log("PASS sample tabs");return;}
   check("mod_page",5);press("right");expectText(13,9,"ON");
   press("down");press("right");expectText(13,10,"02");
   if(process.argv.includes("grid")){
     press("A");check("mod_page",8);expectText(10,2,"MOD TABLE");
     check("focus",8);press("A");expectText(6,7,"50");press("down");press("A");expectText(6,8,"L");
     press("down");press("A");if(ch===2)expectText(5,9,"SINE");
     press("down");press("A");expectText(5,10,"+03");expectText(12,14,"MINOR");
     press("right");press("A");press("A");expectText(10,10,"+07");
     press("right");go("A",3);expectText(15,10,"+12");
     press("right");press("A");expectText(0,10,"+00");
     go("down",3);press("A");expectText(12,14,"MAJOR");expectText(5,10,"+04");
     press("left");expectText(12,14,"MINOR");press("up");press("right");
     press("up");press("A");expectText(12,12,"OFF");press("A");expectText(12,12,"ON");
     press("up");press("right");snap("modGrid"+id);
     press("select");check("mod_page",8);press("start");check("playing",1);
     press("right");check("focus",19);press("start");check("playing",0);
     press("B");check("mod_page",5);check("focus",17);
     press("A");check("mod_page",8);expectText(10,10,"+07");
     press("B");go("B",3);bar(5);press("down");press("A");check("message",1);
     const env=0xa000+272*8+39+7+5*ch;
     write(0x4000,4);const saved=Array.from({length:27},(_,i)=>read(env+i));write(env,0);write(0x4000,3);
     press("down");press("A");check("nav",22);press("A");check("message",2);
     write(0x4000,4);assert.deepEqual(Array.from({length:27},(_,i)=>read(env+i)),saved);write(0x4000,3);
     console.log("PASS modulation grid, pitch offsets, pan, transport, return and recall",id);return;
   }
   go("down",2);press("left");expectText(13,12,"HALF");
   press("down");press("right");expectText(13,13,"LEFT");
   press("down");press("right");
   if(ch===2)expectText(13,14,"SINE");
   snap("designSeq"+id);
   if(ch===2){
     const waves=new Set();
     M._set_joyp_A(e,1);
     for(let i=0;i<36;i++){
       if(i===6)M._set_joyp_A(e,0);
       frames(1);
       // DMG masks wave RAM reads while CH3 is running. Pause the DAC
       // between frames for inspection, then restart with the ROM's pitch.
       if(dmg){
         if(!(read(0xff26)&4))continue;
         write(0xff1a,0);
         waves.add(read(0xff30));
         write(0xff1a,128);write(0xff1e,state("wave_hi")|128);
       }else waves.add(read(0xff30));
     }
     assert(waves.size>1,"expected wave changes "+[...waves]);
   }
   press("select",65);expectText(1,2,"MOTION SEQ");press("B");check("mod_page",5);
   press("select");check("mod_page",6);press("A");snap("designFx"+id);
   const routes=new Set();
   M._set_joyp_A(e,1);
   for(let i=0;i<38;i++){
     if(i===6)M._set_joyp_A(e,0);
     frames(1);routes.add((read(0xff25)>>ch)&17);
   }
   assert(routes.has(1)&&routes.has(16),"pan "+[...routes]);
   press("B");check("mod_page",0);go("select",3);check("mod_page",5);
   go("down",4);expectText(13,13,"LEFT");
   press("B");go("select",2);go("up",2);press("A");expectText(1,17,"SAVED");
   press("select");press("right");expectText(13,9,"OFF");press("B");
   go("select",2);press("up");press("A");expectText(1,17,"LOADED");
   press("select");expectText(13,9,"ON");
   press("B");press("B");press("B");bar(5);press("down");press("A");check("message",1);
   const env=0xa000+272*8+39+7+5*ch;
   write(0x4000,4);const saved=Array.from({length:5},(_,i)=>read(env+i));assert(saved[0]&2);write(env,0);write(0x4000,3);
   press("down");press("A");check("nav",22);press("A");check("message",2);
   write(0x4000,4);assert.deepEqual(Array.from({length:5},(_,i)=>read(env+i)),saved);write(0x4000,3);
   write(projectAddress+16*ch,ch===2?25:37);write(projectAddress+512+16*ch,12);
   routes.clear();press("start");check("playing",1);
   for(let i=0;i<36;i++){frames(1);routes.add((read(0xff25)>>ch)&17);}
   assert(routes.has(1)&&routes.has(16),"song pan "+[...routes]);
   press("start");check("playing",0);
   console.log("PASS motion, stereo playback, preset and song recall",id);return;
 }
 if(process.argv.includes("arpTable")){
   const ch=Number(process.argv[4]||0);
   press("down");press("A");press("A");finishSetup();
   if(ch===2)write(projectAddress+1027+ch*4,0);
   go("down",ch);press("A");go("down",2);press("A");expectText(1,1,"OSC");
   go("select",2);go("down",ch===2?2:5);
   press("left");snap("arpMenu"+ch);expectText(15,13,"TBL");
   press("A");check("mod_page",3);expectText(1,1,"ARP TABLE");
   snap("arpEditor"+ch);
   if(process.argv.includes("hearArp")){
     combo(["A","start"]);check("playing",1);check("mod_page",3);press("right");check("playing",1);press("start");check("playing",0);
     console.log("PASS arpeggio loop and editing");return;
   }
   press("right");expectText(12,9,"MAJOR");
   press("down");press("right");expectText(12,10,"1/16S");
   go("down",2);press("left");snap("arpCustom"+ch);
   expectText(12,12,"+04");press("A");press("B");check("mod_page",1);
   go("down",4);press("A");expectText(1,17,"SAVED");
   press("up");press("A");go("down",2);press("A");expectText(1,17,"LOADED");
   go("up",5);press("A");expectText(12,12,"+04");expectText(12,10,"1/16S");
   console.log("PASS arp edit and preset recall",ch);return;
 }
 if(process.argv.includes("drawIntegrity")){
   const p=projectAddress;
   press("down");press("A");press("A");finishSetup();
   for(let j=0;j<128;j++){write(p+j,25+j%8);write(p+512+j,1);}
   const notes=()=>Buffer.from(Array.from({length:1024},(_,j)=>read(p+j)));
   const before=notes();
   go("down",2);bar(1);press("right");expectText(3,2,"BASS WAV");press("A");expectText(3,9,"SHAPE");
   combo(["select","A"]);expectText(1,1,"WAV DESIGN");
   const kind=Number(process.argv[4]||0);
   if(kind<=6)go("right",kind);else go("left",13-kind);
   check("focus",kind);
   press("A");check("page",5);frames(40);
   function validate(){
     assert(notes().equals(before),"DRAW WAVE changed notes or lengths");
     blanking();
     const cursor=state("wave_cursor");
     for(let c=0;c<16;c++){
       const packed=read(p+1059+c);
       for(let y=0;y<64;y++){
         const grid=y%16===15?1:0;
         const l=y>=63-(packed>>4)*4?(cursor===2*c?3:2):grid;
         const r=y>=63-(packed&15)*4?(cursor===2*c+1?3:2):grid;
         const dest=0x8800+((y>>3)*16+c)*16+2*(y&7);
         for(let b=0;b<2;b++)assert.equal(read(dest+b),(l&(1<<b)?240:0)|(r&(1<<b)?15:0),"wave pixels "+dest);
       }
     }
   }
   validate();press("right");press((read(p+1059)&15)===15?"down":"up");validate();
   press("B");check("page",0);
   assert(notes().equals(before),"notes after exit");
   bar(5);press("down");press("A");check("message",1);
   write(p,0);press("down");press("A");check("nav",22);press("A");check("message",2);
   assert(notes().equals(before),"notes after reload");
   console.log("PASS DRAW WAVE shape",kind,"draw, edit, all 2048 tile bytes, note integrity and save/load");return;
 }
 if(process.argv.includes("wavebank")){
   press("A");press("A");go("down",2);press("A");expectText(1,1,"OSC");
   go("select",2);check("mod_page",1);expectText(9,1,"MOD");snap("modNew");
   go("down",9);expectText(3,13,"SAVE PRESET");snap("modSave");press("A");expectText(1,17,"SAVED");
   press("down");press("A");expectText(1,17,"LOADED");press("B");
   const inst=()=>Array.from({length:16},(_,i)=>read(projectAddress+1024+i));
   const initial=inst();
   combo(["select","A"]);expectText(1,1,"WAV DESIGN");press("right");expectText(4,9,"TRIANGLE");snap("waveTri");
   press("B");expectText(1,1,"OSC");assert.deepEqual(inst(),initial);
   combo(["select","A"]);go("right",5);expectText(4,9,"SINE");snap("waveSine");
   press("A");check("page",5);check("track",2);assert.equal(inst()[11],9);assert.deepEqual(inst().slice(0,8),initial.slice(0,8));
   snap("waveEdit");console.log("PASS modulation, preset, wave bank, cancel, edit and pulse preservation");return;
 }
 if(process.argv.includes("instruments")){
   press("A");go("down",3);press("A");go("down",2);expectText(3,8,"DRUM ENGINE");snap("simpleNoise");
   go("down",8);expectText(3,12,"PATTERN BARS");snap("simpleBottom");
   press("B");press("up");press("A");go("down",2);press("A");
   expectText(1,1,"OSC");snap("simpleBass");
   press("B");press("B");bar(1);press("right");press("up");press("A");expectText(13,9,"DRAW");snap("simpleDraw");assert.equal(read(symbols._screen+199),0);assert.equal(read(symbols._screen+60),0);
   go("down",6);expectText(3,15,"RELEASE");snap("simpleRelease");
   press("right");check("focus",6);go("select",2);check("mod_page",1);
   press("B");expectText(1,1,"OSC");combo(["select","A"]);check("page",5);
   console.log("PASS instrument scrolling, oscillator, ADSR, modulation and wave drawing");return;
 }
 if(process.argv.includes("pitchRhythm")){
   const p=projectAddress,kind=Number(process.argv[5]);
   bar(6);press("down");press("down");write(p+1058,kind===9?7:kind===8?11:3);
   write(p+1035,kind===3?3:0);
   if(kind===9)for(let pat=0;pat<8;pat++)for(let k=0;k<12;k++)write(p+1119+20*pat+k,0);
   assert.equal(read(p+1058),kind===9?7:kind===8?11:3);
   press("start");
   let noi=0,bass=0,pcm=0,best=0;
   for(let j=0;j<320;j++){
     frames(1);
     const v=i=>read(symbols._wave_plot+i);
     const sum=Array.from({length:12},(_,k)=>v(k)).reduce((a,b)=>a+b,0);
     if(v(15))noi++;if(sum)bass++;if(v(14))pcm++;
     if(j%5===0){
       const visible=Array.from({length:100},(_,k)=>read(0x9840+(k%20)+32*Math.floor(k/20))).filter(id=>id===165||id===164).length;
       if(visible>best){best=visible;capture("bassNoise"+kind);}
     }
   }
   console.log({kind,noi,bass,pcm});
   if(kind!==8)assert(noi>0);assert(bass>0&&best>0);if(kind===3)assert(pcm>0);
   press("start");frames(12);assert.equal(read(symbols._wave_plot+15),0);
   console.log("PASS rhythm RTA");return;
 }
 if(process.argv.includes("pitchBands")){
   bar(6);check("nav",16);press("down");press("down");expectText(1,1,"PITCH RTA");expectText(11,1,"125");expectText(0,9,"L");
   press("start");check("playing",1);
   const plot=()=>Buffer.from(Array.from({length:12},(_,i)=>read(symbols._wave_plot+i)));
   let peak=0,best=0,gap=0,last=state("play_step"),skips=0;
   for(let i=0;i<240;i++){
     frames(1);gap++;
     const next=state("play_step");
     if(next!==last){if(next!==((last+1)%16))skips++;last=next;peak=Math.max(gap,peak);gap=0;}
     if(i%6===0){const power=plot().reduce((a,b)=>a+b,0);if(power>best){best=power;capture("pitchBands");}}
   }
   console.log({peak,best,skips});assert(best>0);assert(peak<=12);assert.equal(skips,0);
   const cleanBands=(start,end)=>{
     for(let x=4;x<16;x++){
       let filled=false;
       for(let y=start;y<end;y++){
         const id=read(symbols._screen+20*y+x);
         assert(filled?id===164:id===0||id===165,"unexpected RTA grid or discontinuity");
         filled=filled||id===165;
       }
     }
   };
   // Inspect the completed graph between uploads, not midway through a row.
   for(let j=0;j<20&&!read(symbols._wave_plot+13);j++)frames(1);
   assert(read(symbols._wave_plot+13)>0);cleanBands(2,7);
   expectText(3,7,"32 125 800  5K");
   for(let x=0;x<20;x++)assert.equal(read(0x9800+8*32+x),0);
   snap("pitchMini");press("A");expectText(0,14,"PCM");expectText(10,14,"NOI");expectText(10,12,"125");frames(40);snap("pitchFull");press("A");expectText(11,1,"HOLD");frames(12);cleanBands(3,11);const held=plot(),flags=()=>[14,15].map(i=>read(symbols._wave_plot+i)).join(","),savedFlags=flags();
   expectText(11,1,"HOLD");frames(50);assert.deepEqual(plot(),held);assert.equal(flags(),savedFlags);
   for(const hz of ["200","315","500","800","1250","2000","3150","5000","32","50","80","125"]){
      press("right");expectText(10,12,hz);assert.deepEqual(plot(),held);assert.equal(flags(),savedFlags);
   }
   press("A");press("B");check("nav",16);expectText(0,9,"L");press("up");expectText(0,3,"L");press("up");expectText(3,3,"L");press("start");
   console.log("PASS pitch bands, hold, playback and return");return;
 }
 if(process.argv.includes("monitor")){
   press("select");press("up");check("nav",2);press("down");go("down",3);check("icon",3);expectText(4,7,"PLAYLIST");press("down");expectText(4,8,"MIXER");press("up");check("icon",3);go("down",4);check("icon",7);snap("windowList");press("A");check("nav",12);press("B");check("nav",1);press("left");check("icon",6);snap("monitorBar");press("A");
   check("nav",16);expectText(1,1,"SCOPE");expectText(10,1,"MIX");snap("monitorOff");
   const trace=()=>Buffer.from(Array.from({length:576},(_,i)=>read(symbols._wave_plot+i)));
   const stopped=trace();press("start");check("playing",1);
   const steps=new Set(), meters=new Set();let best=0,lastStep=-1,lastChange=0,maxGap=0;
   for(let i=0;i<180;i++){
     frames(2);steps.add(state("play_step"));
     if(state("play_step")!==lastStep){
       lastStep=state("play_step");maxGap=Math.max(maxGap,2*(i-lastChange));lastChange=i;
     }
     const m=[9,12].map(y=>Array.from({length:16},(_,x)=>read(symbols._screen+y*20+2+x)).filter(t=>t===162).length);
     meters.add(m.join(","));
     let score=m.reduce((n,x)=>n+(x?15+x:0),0);
     if(i>55&&score>best){best=score;capture("monitor");}
   }
   console.log("Monitor",steps.size,meters.size,best,text(16,1,3),"max step gap",maxGap);
   assert(maxGap<=12,"monitor blocked playback");assert(steps.size===16 && meters.size>3 && best>0);assert.notDeepEqual(trace(),stopped);
   press("A");frames(40);expectText(1,17,"A:HOLD");expectText(1,1,"XY");
   const path=()=>Array.from({length:144},(_,i)=>read(symbols._wave_plot+1630+i));
   const initial=path();let gap=0,peakGap=0,prevStep=state("play_step");
   for(let f=0;f<180;f++){
     frames(1);gap++;
     if(state("play_step")!==prevStep){peakGap=Math.max(peakGap,gap);gap=0;prevStep=state("play_step");}
   }
   console.log("Fullscreen gap",peakGap);assert(peakGap<=12);assert.notDeepEqual(initial,path());assert(path().every(x=>x<28),JSON.stringify(path()));
   snap("diamondFull");press("A");expectText(3,17,"LIVE");frames(30);let frozen=Buffer.from(Array.from({length:144},(_,i)=>read(symbols._wave_plot+1630+i))),step=state("play_step");
   frames(44);assert.deepEqual(Buffer.from(Array.from({length:144},(_,i)=>read(symbols._wave_plot+1630+i))),frozen);check("playing",1);assert.notEqual(state("play_step"),step);press("B");check("nav",16);expectText(1,17,"A:FULL");
   for(let name of ["PU1","PU2","WAV","NOI","MIX"]){press("right");expectText(10,1,name);expectText(1,1,"SCOPE");expectText(0,9,"L");expectText(0,12,"R");expectText(9,10,"RMS");expectText(2,13,"PK");frames(40);snap("xy"+name);}
   press("down");expectText(0,3,"L");expectText(0,6,"R");frames(40);snap("stereo");
   if(process.argv.includes("scopeZoom")){
     expectText(1,17,"A:FULL");press("A");check("nav",16);
     expectText(0,5,"L");expectText(0,12,"R");expectText(1,17,"A:HOLD");
     for(let i=280;i<320;i++)assert.equal(read(symbols._screen+i),0,"tips covered scope");
     const sweep=()=>{blanking();return Buffer.from(Array.from({length:14*18},(_,i)=>read(0x9800+(2+Math.floor(i/18))*32+1+i%18))).toString("hex")};
     let framesSeen=new Set(),gap=0,worst=0,last=state("play_step");
     for(let k=0;k<180;k++){
       frames(1);framesSeen.add(sweep());gap++;
       if(last!==state("play_step")){last=state("play_step");worst=Math.max(worst,gap);gap=0;}
     }
     assert(framesSeen.size>10);assert(worst<=12,"stereo timing "+worst);snap("scopeFull");
     press("A");expectText(3,17,"LIVE");const phase=sweep();frames(37);assert.equal(sweep(),phase);
     press("A");expectText(3,17,"HOLD");press("right");expectText(10,1,"PU1");press("left");
     press("B");check("nav",16);expectText(9,10,"RMS");check("playing",1);
     console.log("PASS zoom stereo, hold, source, transport, return, step gap",worst);return;
   }
   press("up");
   press("start");expectText(1,17,"A:FULL");check("playing",0);frames(40);assert.deepEqual(trace(),stopped);press("select");check("nav",1);press("B");check("nav",0);
   const runningSwitch=process.argv.includes("runningSwitch")||process.argv.includes("cgb");if(runningSwitch)press("start");bar(4);check("nav",6);if(!runningSwitch)press("start");frames(24);check("strip",1);snap("strip");
   const position=()=>Array.from({length:8},(_,i)=>read(symbols._screen+85+20*i)).join(",");
   let prev=position();press("down");assert.notEqual(position(),prev);press("up");assert.equal(position(),prev);
   press("B");check("playing",1);check("nav",1);press("B");press("start");bar(6);press("B");check("nav",1);press("B");check("nav",0);
   console.log("PASS monitor cycling, hold, transport, meters and fader steps");return;
 }
 if(process.argv[3]==="automationReturn"){
   const ch=Number(process.argv[4]);
   press("down");press("A");press("A");finishSetup();go("down",ch);bar(4);check("strip",ch+1);
   hold();check("mixpage",1);
   for(let j=0;j<12&&read(symbols._scope_cursor+ch)!==[8,8,8,3][ch];j++)press("down");
   expectText(3,15,"AUTOMATION");
   const upper=()=>{const p=M._get_frame_buffer_ptr(e);return Buffer.from(M.HEAPU8.subarray(p+640*24,p+640*72));};
   frames(20);const before=upper();
   for(const playing of [0,1]){
     if(playing)press("start");
     for(let i=0;i<2;i++){
       press("A");check("studio",1);check("tab",9);
       if(i)press("right");frames(15);press("B");frames(20);
       check("nav",6);check("mixpage",1);check("playing",playing);
       expectText(3,15,"AUTOMATION");snap("automationBack"+ch+"play"+playing);
       assert(upper().equals(before),"Mixer scope changed after automation");
     }
   }
   console.log("PASS mixer scope restored stopped and playing",ch);return;
 }
 if(process.argv[3]==="transportPanel"){
   press("A");bar(3);check("page",2);press("select");check("nav",1);
   while(state("icon"))press("up");
   press("up");check("nav",2);
   for(let i=0;i<3;i++){
     frames(12);check("field",i);snap("transport"+i);
     for(const row of [4,6,7,9,10,12,14])for(let x=0;x<20;x++)assert.equal(read(0x9800+32*row+x),0);
     press("up");
   }
   press("down");check("nav",1);press("B");check("page",2);snap("playlistRestored");console.log("PASS transport from Windows");return;
 }
 if(process.argv[3]==="settingsRail"){
   press("A");bar(7);check("nav",12);
   for(const [i,y] of [3,5,6,8,9,11,12,14].entries()){
     check("choice",[0,1,2,4,5,6,3,7][i]);
     frames(12);readable();
     for(let r=3;r<=15;r++)assert.equal(read(0x9800+r*32+19),r===y?246:r===y+1?247:r===3?248:r===15?249:245);
     if([0,2,7].includes(i))snap("prefsRail"+i);
     press("down");
   }
   check("choice",0);press("up");check("choice",7);press("A");press("B");check("nav",12);
   snap("prefsBack");console.log("PASS settings rail");return;
 }
 if(process.argv.includes("scope")){
   press("A");go("down",2);bar(4);check("nav",6);check("strip",3);
   press("A");check("field",1);hold();check("mixpage",1);
   const screenRow=y=>text(0,y,20);
   const view=()=>Array.from({length:6},(_,i)=>screenRow(i+3)).join("");
   const graph=()=>{
     // The DMG can return an entirely inaccessible VRAM window during LCD transfer.
     for(let i=0;i<4;i++){
       readable();const b=Buffer.from(Array.from({length:108*16},(_,j)=>read(0x8800+j)));
       if(b.some(v=>v!==255))return b;
       frames(1);
     }
     throw Error("Scope VRAM remained unreadable");
   };
   expectText(1,1,"808 MIXER");expectText(3,9,"VOLUME");snap("scope808");
   const at=(x,y)=>{readable();return read(0x9800+y*32+x)};
   assert.equal(at(14,10),240);assert.equal(at(19,9),246);assert.equal(at(19,10),247);
   const before=graph(),tiles=view();assert(before.some(v=>v>128));
   go("down",5);expectText(3,15,"CROSSFADE");snap("scopeScroll");
   assert.equal(at(19,12),246);assert.equal(view(),tiles);assert.deepEqual(graph(),before);
   press("left");check("instant_duck",1);press("right");check("instant_duck",0);
   press("up");press("left");check("bypass_duck",1);press("right");check("bypass_duck",0);
   go("down",2);press("A");check("tab",9);check("studio",1);
   press("B");check("nav",6);check("mixpage",1);expectText(3,15,"AUTOMATION");
   go("down",2);press("right");check("mixpage",1);expectText(3,15,"SAMPLE");
   assert.equal(read(projectAddress+1048),2);expectText(1,2,"DMG BUZZ");frames(5);assert.notDeepEqual(graph(),before);snap("scopeSample");
   go("up",8);press("left");assert.equal(read(projectAddress+1032),11);expectText(15,9,"11");frames(5);assert.equal(at(13,10),240);
   press("A");assert(audioFrames>0,"808 audition");press("start");check("playing",1);
   const fixed=graph();go("down",5);assert.deepEqual(graph(),fixed);
   for(let y=3;y<=8;y++)assert.equal(screenRow(y),tiles.slice((y-3)*20,(y-2)*20));
   press("start");press("B");check("mixpage",0);check("strip",3);
   hold();expectText(3,15,"CROSSFADE");press("B");
   press("left");hold();expectText(1,1,"PU2 MIXER");snap("scopePulse");press("B");
   go("right",2);hold();expectText(1,1,"DRUM MIXER");snap("scopeDrums");
   press("B");press("B");check("nav",1);press("B");check("nav",0);
   write(projectAddress+1035,0);bar(4);hold();expectText(1,1,"WAV MIXER");
   snap("scopeWav");press("B");press("B");check("nav",1);press("B");
   press("down");press("right");press("A");check("page",7);press("down");press("A");check("nav",17);press("down");press("A");press("down");press("A");check("nav",28);press("B");press("B");check("track",3);
   bar(4);hold();expectText(16,2,"NOI");snap("scopeNoise");
   console.log("PASS mixer scope, scroll, settings, automation, playback, recall, pulse and drums");return;
 }
 if(process.argv.includes("library")){
   const index=Number(process.argv[process.argv.indexOf("library")+1]);
   go("down",2);press("A");press("select");go("down",index);press("A");finishSetup();
   bar(5);press("down");press("A");check("message",1);
   const get=(bank,at,len)=>{
      write(0x4000,bank);
      return Buffer.from(Array.from({length:len},(_,j)=>read(0xa000+at+j)));
   };
   const song=Buffer.concat([get(0,0,1151),get(1,0,1284),get(5,0,2314)]);
   assert.equal(song.readUInt16LE(4),checksum(song.slice(8,1151))^checksum(song.slice(1151,2435))^checksum(song.slice(2435)));
   const name=["Mask-Off","Dior","Despacito","NY-State-of-Mind","Montagem-Coral","Gassed-Up","Shine-N-Peace","Amen-Cuts","Choppa-Dark","Bongologie","Lavanda-RKT"][index];
   fs.writeFileSync(path.join(root,"build",name+".pdaw"),song);
   console.log("PASS extracted",name);return;
 }
 if(process.argv.includes("repeatpaint")){
   press("down");press("A");press("A");finishSetup();bar(2);
   M._set_joyp_A(e,1);frames(10);M._set_joyp_right(e,1);
   for(let j=0;j<600&&state('pattern')<2;j++)frames(1);
   M._set_joyp_right(e,0);M._set_joyp_A(e,0);frames(80);
   assert(state("pattern")>=2);check("nav",0);
   for(let j=0;j<=32;j++)assert(read(projectAddress+(j>>4)*64+(j&15))>0,"gap "+j);
   console.log("PASS held right with A crossed two boundaries");return;
 }
 if(process.argv.includes("paint")){
   const p=projectAddress;
   const set=(k,v)=>M['_set_joyp_'+k](e,+v);
   const from=(x)=>write(symbols._cursor,x);
   const step=(k)=>{set(k,true);frames(7);set(k,false);frames(15)};
   const pat=(i,x)=>{check("pattern",i);check("cursor",x);expectText(14,0,"PAT0"+(i+1))};
   press("down");press("A");press("A");finishSetup();bar(2);check("page",1);
   press("left");pat(0,0);
   from(14);set("A",true);frames(14);step("right");pat(0,15);snap("pat01");
   step("right");pat(1,0);snap("pat02");
   step("right");pat(1,1);set("A",false);frames(24);
   const pitch=read(p+14);assert(pitch>0);
   for(const i of [15,64,65])assert.equal(read(p+i),pitch,"missing step "+i);
   check("baridx",1);assert.equal(read(p+1327),17);
   press("left");press("left");pat(0,15);
   press("right");pat(1,0);
   write(p+15,0);write(p+14,0);write(p+64,46);
   set("A",true);frames(5);step("left");pat(0,15);step("left");pat(0,14);set("A",false);frames(24);
   assert.equal(read(p+64),46);assert.equal(read(p+15),pitch);assert.equal(read(p+14),pitch);
   write(p+14,0);write(p+15,0);write(p+12,49);write(p+512+12,4);from(12);
   go("right",3);pat(0,15);press("right");pat(1,0);press("left");pat(0,15);
   from(15);write(p+128,44);press("right");from(15);combo(["A","right"]);pat(2,0);
   assert.equal(read(p+128),44);press("left");pat(1,15);
   write(symbols._baridx,0);write(symbols._pattern,7);from(15);
   combo(["A","right"]);pat(7,15);assert.equal(read(p+7*64+15),0);
   console.log("PASS bidirectional paint, active PAT label, legato, occupied notes and bounds");return;
 }
 if(process.argv.includes("drumpaint")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");check("page",7);
   hold();go("up",3);press("A");check("drum_piano",1);
   const k=state("drum_kind"),line=projectAddress+1119+k*2;
   write(symbols._cursor,15);M._set_joyp_A(e,1);frames(12);press("right",6);M._set_joyp_A(e,0);frames(18);
   check("pattern",1);check("cursor",0);assert(read(line+1)&128);assert(read(line+20)&1);
   press("left");check("pattern",0);check("cursor",15);
   console.log("PASS sample piano paint across patterns");return;
 }
 if(process.argv.includes("breaks")){
   go("down",2);press("A");press("select");snap("covers");
   for(let i=0;i<4;i++){
     if(i){bar(5);go("down",5);press("A");press("up");press("A");}
     go("down",i?1:7);check("field",7+i);snap(["amenPick","technoPick","bongoPick","lavandaPick"][i]);
     press("A");if(state("nav")==13){press("down");press("A");}
     finishSetup();check("song_mode",1);check("nav",0);
     const p=projectAddress;
     if(!i){assert.equal(read(p+1035),30);go("down",2);press("right");press("A");snap("amenDrums");press("B");}
     assert.equal(read(p+1057),[174,155,150,96][i]);
     for(let pat=0;pat<8;pat++){
       const mask=k=>read(p+1119+20*pat+2*k)|(read(p+1120+20*pat+2*k)<<8);
       assert(mask(4)&&mask(6)&&mask(7));
       assert.equal(mask(6)&(mask(7)|mask(9)),0);
       for(let ch=0;ch<3;ch++){
         let end=0;
         for(let t=0;t<16;t++){
           const addr=p+64*pat+ch*16+t;
           if(!read(addr))continue;
           assert(t>=end);end=t+read(addr+512);assert(end<=16&&end>t);
           if(ch==2)for(let s=t;s<end;s++)assert(!(mask(4)&(1<<s)));
         }
       }
     }
     press("start");const positions=new Set();let wrapped=false;
     for(let j=0;j<800&&!wrapped;j++){
       frames(5);const pos=state("song_pos");positions.add(pos);wrapped=positions.has(15)&&pos===0;
     }
     assert(wrapped&&positions.size===16);press("start");
     console.log("PASS full loop",["Amen Cuts","Choppa Dark","Bongologie","Lavanda RKT"][i]);
   }
   return;
 }
 if(process.argv.includes("covers")){
   go("down",2);press("A");press("select");snap("covers");
   expectText(4,10,"GASSED UP");expectText(4,11,"SHINE N PEACE");
   for(let i=0;i<7;i++){
     if(i){bar(5);go("down",5);press("A");press("up");press("A");}
     go("down",i);
     if(i>=5){expectText(1,14,i===5?"PLUGG":"JERK");snap(i===5?"plugg":"jerk");}
     press("A");if(state("nav")==13){press("down");press("A");}
     finishSetup();check("nav",0);check("song_mode",1);assert.equal(read(projectAddress+1056),16);
     assert.equal(read(projectAddress+1057),[150,142,89,84,133,149,162][i]);
     if(i>=5){
       let p=projectAddress;
       const name=()=>String.fromCharCode(...Array.from({length:12},(_,x)=>read(p+1107+x))).split("\0")[0];
       assert.equal(name(),i===5?"GASSED UP":"SHINE N PCE");
       check("scale",1);check("root",i===5?7:0);
       for(let pat=0;pat<8;pat++){
         for(let tr=0;tr<3;tr++){
           const addr=p+64*pat+16*tr;
           let end=0;
           for(let s=0;s<16;s++)if(read(addr+s)){
             const n=read(addr+s),len=read(addr+512+s);
             assert(n>=(tr<2?13:1)&&n<=96&&len>0&&s>=end&&s+len<=16);
             assert(0x5ad&(1<<((n+11-state("root"))%12)));
             end=s+len;
           }
           assert(end);
         }
         const mask=k=>read(p+1119+20*pat+2*k)|(read(p+1120+20*pat+2*k)<<8);
         assert(mask(6)&&mask(i===5?7:8));assert.equal(mask(6)&(mask(7)|mask(8)),0);
       }
     }
     press("start");check("playing",1);
     if(i<5){frames(158);assert(state("song_pos")>=1);snap("cover"+i);}
     if(i>=5){
       const bars=new Set([state("song_pos")]);let wrapped=false;
       for(let k=0;k<700&&!wrapped;k++){
         frames(5);let b=state("song_pos");if(b===3&&!bars.has(3))snap("cover"+i);bars.add(b);wrapped=bars.has(15)&&b===0;
       }
       assert(wrapped&&bars.size===16,"complete loop: "+Array.from(bars));check("playing",1);
     }
     press("start");check("playing",0);
     console.log("PASS cover",i);
   }
   bar(5);go("down",5);press("A");expectText(2,4,"EMPTY");
   press("A");check("nav",13);press("down");press("A");check("nav",19);check("choice",0);check("song_mode",0);
   console.log("PASS custom tempo after templates");return;
 }
 if(process.argv.includes("lsdj")){
   const data=fs.readFileSync(path.join(root,"build/lsdj.sav"));press("A");
   for(const bank of [0,1,5,15]){
     write(0x4000,bank);
     for(let j=0;j<8192;j++)write(0xa000+j,data[8192*bank+j]);
   }
   write(0x4000,3);bar(5);go("down",2);press("A");check("nav",22);press("A");check("message",2);
   assert.equal(read(projectAddress+1057),88);
   assert(Array.from({length:512},(_,i)=>read(projectAddress+i)).some(v=>v>0));
   press("start");check("playing",1);frames(160);console.log("PASS LSDj conversion loaded in emulator");return;
 }
 if(process.argv.includes("memory")){
   press("up");press("A");press("select");expectText(2,3,"MEMORY");snap("memory");press("B");press("B");
   press("A");bar(5);press("up");press("A");combo(["up","select"]);check("launch_grid",1);
   combo(["up","select"]);check("launch_grid",2);press("start");press("right");press("A");frames(50);
   check("pattern",1);console.log("PASS memory view and quarter-bar cue");return;
 }
 if(process.argv.includes("unique")){
   press("down");press("A");press("A");finishSetup();
   write(projectAddress,37);bar(3);press("A");hold();check("nav",10);press("up");snap("unique");press("A");check("nav",0);
   const id=state("pattern");assert(id>0&&id<8);assert.equal(read(projectAddress+64*id),37);
   assert.equal(read(projectAddress+1075)>>4,id);write(projectAddress+64*id,42);assert.equal(read(projectAddress),37);
   console.log("PASS independent clip",id);return;
 }
 const tool=n=>{combo(["B","select"]);check("tools_open",1);const pos=[0,1,2,3,4,5,6,7,8,10,11,12,9].indexOf(n);if(pos>6)go("up",13-pos);else go("down",pos);check("tool_choice",n);press("A");};
 if(process.argv[3]==="rollAudio"){
   const c=Number(process.argv[4]),voice=Math.min(c,2),p=projectAddress;
   press("down");press("A");press("A");finishSetup();
   write(p+16*voice,37);write(p+512+16*voice,1);
   write(p+1024+4*voice,15);write(p+1027+4*voice,c===2?1:c===3?3:0);
   write(p+1057,68);
   for(const direction of [1,-1]){
     write(0x4000,4);write(0xa000+voice*16,128|(direction===1?32:48)|(direction===1?5:13));
     write(0xa000+2222+5*voice,0);write(0x4000,3);
     const amp=()=>c===3?read(symbols._pcm_gain+2)>>4:c===2?4-((read(0xff1c)&96)>>5):read(c?0xff17:0xff12)>>4;
     const at=state("roll_triggered"),values=[];
     M._set_joyp_start(e,1);
     for(let i=0;i<32;i++){
       if(i===6)M._set_joyp_start(e,0);
       frames(1);
       if(state("playing")&&state("play_step")===0&&state("roll_triggered")===at+values.length&&read(symbols._reps+voice)===2-values.length&&amp())values.push(amp());
     }
     assert.equal(values.length,3,JSON.stringify(values));
     assert(direction*(values[2]-values[0])>0,"contour did not change gain "+values);
     console.log("Trigger levels",c,direction,values);press("start");
   }
   console.log("PASS rising and falling retriggers on voice",c);return;
 }
 if(process.argv[3]==="customPatch"){
   const ch=Number(process.argv[4]||0),inst=projectAddress+1024+4*ch;
   press("down");press("A");press("A");finishSetup();
   if(ch===2)write(inst+3,9);
   go("down",ch);press("A");go("down",2);press("A");check("tab",12);
   function bank(){combo(["select","down"]);check("mod_page",9);expectText(1,1,"MY SOUNDS");}
   const current=read(inst);
   bank();press("A");press("left");press("up");press("A");expectText(10,2,"PATCH 02");
   press("B");check("mod_page",0);press("down");press("left");
   const other=read(inst);assert.notEqual(current,other);
   bank();expectText(10,2,"PATCH 02");press("down");press("A");
   assert.equal(read(inst),current);press("select");assert.equal(read(inst),other);
   press("select");assert.equal(read(inst),current);
   press("right");expectText(10,2,"EMPTY");press("A");expectText(0,15,"EMPTY SLOT");
   press("left");expectText(10,2,"PATCH 02");
   const p=projectAddress+ch*16,vol=0xa000+208+ch*16,vel=0xa000+16*ch;
   for(const off of [0,2,64]){write(p+off,37);write(p+512+off,1);}
   write(0x4000,4);write(vol,32);write(vel,9);write(0x4000,3);
   go("down",4);press("left");press("A");expectText(0,15,"APPLIED");
   write(0x4000,4);assert.equal(read(vol),32+other);assert.equal(read(vol+2),0);write(0x4000,3);
   press("up");press("right");press("down");press("A");
   write(0x4000,4);assert.equal(read(vol+2),other);assert.equal(read(vol+272),0);write(0x4000,3);
   press("up");press("right");go("down",2);press("right");press("A");
   write(0x4000,4);assert.equal(read(vel),73);assert.equal(read(vel+272),64);write(0x4000,3);
   press("down");press("right");press("A");expectText(0,15,"APPLIED");
   write(0x4000,4);
   const slide=ch===2?projectAddress+1281:0xa000+2399+2*ch;
   assert.equal(read(slide)&5,5);write(0x4000,3);
   press("down");press("right");press("A");assert.equal(read(p),38);assert.equal(read(p+64),38);
   press("down");press("right");press("A");expectText(0,15,"APPLIED");
   write(0x4000,4);assert.equal(read(0xa000+2222+5*ch)&2,2);write(0x4000,3);
   snap("customPatch"+ch);
   const patchLock=0xa000+208+2*ch;
   const lane=ch===2?0xbb00:0xa510+10*ch;
   const bankID=ch===2?2:1;
   write(0x4000,4);write(patchLock,0xa5);write(0x4000,bankID);write(lane,3);write(0x4000,3);
   function verifyLocks(v,pick){
     write(0x4000,4);assert.equal(read(patchLock),v);
     write(0x4000,bankID);assert.equal(read(lane),pick);write(0x4000,3);
   }
   go("down",3);press("A");expectText(0,15,"A:CLEAR ALL LOCKS?");
   verifyLocks(0xa5,3);
   press("A");expectText(0,15,"APPLIED");verifyLocks(5,0);
   press("B");check("mod_page",0);
   for(let back=0;back<4&&(state('studio')||state('nav'));back++)press('B');
   check("nav",0);
   press("select",65);press("left");verifyLocks(0xa5,3);
   press("select",65);press("right");verifyLocks(5,0);   console.log("PASS custom patches, A/B, scoped controls, motion",ch);return;
 }
 if(process.argv.includes("motionBrush")){
   press("down");press("A");press("A");finishSetup();
   const c=Number(process.argv[4]||0),drum=c===3;
   const mix=x=>{write(0x4000,4);let v=read(0xa000+x);write(0x4000,3);return v;};
   const vel=x=>mix((drum?7:c)*16+x);
   const note=x=>drum?read(0xa040+x)&63:read(projectAddress+c*16+x);
   const open=()=>{
     M._set_joyp_B(e,1);frames(7);M._set_joyp_select(e,1);frames(10);
     M._set_joyp_B(e,0);M._set_joyp_select(e,0);frames(26);
     check("tools_open",1);press("select");expectText(1,2,"NOTE BRUSH");
   };
   if(drum){press("up");press("right");press("A");combo(["B","A"]);check("drum_piano",1);}
   else{go("down",c);bar(2);check("track",c);}
   open();press("B");check("tools_open",1);press("select");
   if(!drum){press("right");expectText(15,4,"ON");press("down");}
   go("right",2);press("down");press(c===1?"left":"right");
   press("down");press(c===1?"left":"right");press("down");press("right");expectText(15,8,"RAMP");
   if(!c)snap("motionBrush");press("A");check("nav",0);
   M._set_joyp_A(e,1);frames(10);M._set_joyp_right(e,1);
   for(let j=0;j<90&&state("cursor")<3;j++)frames(1);
   M._set_joyp_right(e,0);M._set_joyp_A(e,0);frames(48);
   assert(state("cursor")>=3,"brush failed to drag");
   for(let i=0;i<4;i++){
     assert(note(i)>0,"missing note "+i);
     assert.equal(vel(i)&15,6+Math.round(9*i/15),"ramp step "+i);
     assert.equal((vel(i)>>4)&3,c===1?3:2,"contour step "+i);
     assert.equal((drum?read(0xa040+i):vel(i))>>6,2,"roll step "+i);
     if(i)assert(c===1?note(i)<note(i-1):note(i)>note(i-1),"pitch walk step "+i);
   }
   if(!drum)assert.equal((c<2?mix(2399+c*2):read(projectAddress+1281))&15,15,"slide mask");
   press("start");frames(40);check("playing",1);press("start");
   open();go("down",drum?6:7);go("right",3);expectText(15,11,"03");press("A");
   go("right",3);const x=state("cursor");press("A");assert(note(x)>0);
   assert(Math.abs((vel(x)&15)-(6+Math.round(9*x/15)))<=3);
   open();press("up");press("A");press("B");press("B");check("nav",0);
   assert.equal(read(0xbf60+c),0);assert.equal(read(0xbf64+c),0);
   console.log("PASS motion brush",c);return;
 }
 if(process.argv.includes("compose36")){
   press("down");press("A");press("A");finishSetup();bar(2);
   const p=projectAddress;
   write(p,25);write(p+512,3);write(p+3,28);write(p+515,1);
   press("right");combo(["select","A"]);snap("slide36");
   expectText(15,16,"04");go("right",2);combo(["select","A"]);snap("missing36");
   expectText(14,16,">--");combo(["select","A"]);
   tool(2);go("left",3);snap("range36");expectText(0,2,"SELECT 01-04 LEN 04 ");
   press("up");check("phrase_place",1);check("cursor",4);
   const jump=(k,x)=>{combo(["select",k]);check("phrase_place",1);check("cursor",x)};
   jump("right",8);press("up");snap("ghost36");expectText(0,2,"GHOST S09-12");expectText(18,2,"04");expectText(9,17,"+01  B:BACK");
   jump("right",12);jump("right",12);jump("left",8);
   press("B");assert.equal(read(p+8),0);assert.equal(read(p),25);
   tool(4);jump("left",4);jump("left",0);jump("left",0);jump("right",4);
   press("A");assert.equal(read(p+4),25);assert.equal(read(p+516),3);assert.equal(read(p+7),28);
   console.log("PASS slide target, reverse selection, phrase jumps, bounds, cancel and paste");return;
 }
 if(process.argv.includes("pasteGhost")){
   press("down");press("A");press("A");finishSetup();bar(2);
   const p=projectAddress,cell=(x,n)=>{blanking();return read(0x9800+32*(15+state("floor_note")-n)+4+x);};
   write(p,25);write(p+512,3);write(p+3,28);write(p+515,1);
   tool(2);go("right",3);press("up");check("phrase_place",1);check("cursor",4);
   expectText(0,2,"GHOST S05-08");
   assert.deepEqual([cell(4,25),cell(5,25),cell(6,25),cell(7,28)],[178,179,180,177]);
   snap("pasteGhost");press("right");press("up");expectText(0,2,"GHOST S06-09");
   assert.equal(cell(5,26),178);assert.equal(cell(8,29),177);assert.equal(read(p+5),0);
   press("B");check("phrase_place",0);assert.equal(read(p+5),0);assert.equal(read(p),25);
   tool(4);press("up");check("cursor",5);assert.equal(cell(5,26),178);press("A");
   check("phrase_place",0);assert.equal(read(p+5),26);assert.equal(read(p+517),3);assert.equal(read(p+8),29);
   console.log("PASS pre-paste duration, destination, transpose, cancel and commit");return;
 }
 if(process.argv.includes("pasteGhostKick")){
   press("down");press("A");press("A");finishSetup();
   press("up");press("right");press("A");check("page",7);check("rack_row",4);
   press("A");tool(2);check("drum_piano",1);check("drum_kind",4);
   press("up");check("phrase_place",1);check("cursor",1);
   expectText(0,2,"GHOST S02-02");blanking();assert.equal(read(0x9800+9*32+5),177);
   const hits=projectAddress+1127;assert.equal(read(hits),1);
   press("up");press("A");check("phrase_place",0);assert.equal(read(hits),3);assert.equal(read(0xa041)&63,26);
   console.log("PASS kick ghost and transposed copy");return;
 }

 if(process.argv.includes("patterncopy")){
   const p=projectAddress;press("down");press("A");press("A");finishSetup();
   press("up");press("right");press("A");check("page",7);
   M._set_joyp_A(e,1);frames(7);M._set_joyp_right(e,1);frames(9);
   M._set_joyp_right(e,0);M._set_joyp_A(e,0);frames(40);
   assert.equal(read(p+1127)&3,3);check("cursor",1);
   hold();go("up",2);expectText(2,11,"PITCH");press("right");press("B");assert.equal(read(0xa041)&63,26);
   combo(["B","A"]);check("row",5);check("floor_note",20);press("B");check("page",7);
   write(p,37);write(p+32,1);write(p+544,4);write(0xa041,154);
   write(0x4000,4);write(0xa95f,1);write(0x4000,3);
   // Protect the pulse phrase on the left and the following song on the right.
   const bank1=()=>{write(0x4000,1);const b=Buffer.from(Array.from({length:0x1000},(_,i)=>read(0xa000+i)));write(0x4000,3);return b;};
   const bankBefore=bank1();
   tool(6);
   const bankAfter=bank1();
   assert(bankAfter.subarray(0x704,0x714).equals(bankBefore.subarray(0x704,0x714)));
   assert(bankAfter.subarray(0x7b7).equals(bankBefore.subarray(0x7b7)));
   assert(bankAfter.subarray(0,1284).equals(bankBefore.subarray(0,1284)));
   combo(["B","right"]);check("pattern",1);tool(7);assert.equal(read(p+64),37);
   write(0x4000,4);assert.equal(read(0xa963),1);assert.equal(read(0xbd94),1);write(0x4000,3);
   assert.equal(read(p+96),1);assert.equal(read(p+1147),3);assert.equal(read(0xa0e1),154);
   tool(0);assert.equal(read(p+64),0);assert.equal(read(0xa0e1),0);
   tool(7);write(0x4000,4);assert.equal(read(0xa963),1);write(0x4000,3);tool(0);
   combo(["B","left"]);check("pattern",0);restoreLanes();tool(3);go("down",2);check("rack_row",3);tool(4);check("phrase_place",1);
   press("A");check("paste_error",3);assert.equal(read(p+1125),0);press("B");
   console.log("PASS rack drag, per-hit pitch, pattern copy, undo, blocked same-voice paste");return;
 }
 if(process.argv.includes("clipboard")){
   press("down");press("A");press("A");finishSetup();bar(2);
   const p=projectAddress;write(p,25);write(p+512,2);write(p+2,29);
   tool(2);check("selecting",1);go("right",3);snap("selection");press("A");check("phrase_count",4);
   press("B");check("nav",1);press("B");check("page",0);press("down");bar(2);check("track",1);
   tool(4);check("phrase_place",1);go("right",3);press("up");snap("paste");press("A");
   assert.equal(read(p+19),26);assert.equal(read(p+21),30);assert.equal(read(p+531),2);
   tool(0);assert.equal(read(p+19),0);tool(1);assert.equal(read(p+19),26);
   press("B");check("nav",1);press("B");go("down",2);press("right");press("A");check("page",7);check("rack_row",4);
   press("A");hold();check("choice",5);press("A");press("A");expectText(10,15,"TRI");snap("triplet");press("B");
   combo(["B","A"]);check("drum_piano",1);press("up");press("A");snap("percpiano");
   assert.equal(read(0xa040),154);press("B");check("page",7);check("rack_row",4);check("cursor",0);
   useSampleKick();restoreLanes();tool(3);check("phrase_count",16);go("down",6);check("track",3);check("rack_row",0);
   tool(4);press("A");assert.equal(read(0xa060),154);assert(read(p+1131)&1);
   press("B");check("page",7);snap("combined");tool(11);
   combo(["B","right"]);check("pattern",1);tool(12);check("confirm_action",5);press("down");press("A");
   assert.equal(read(0xa100),154);assert.equal(read(0xa0e0),154);assert.equal(read(p+96),0);
   tool(0);assert.equal(read(0xa100),0);
   console.log("PASS phrase, transpose, undo/redo, drum triplets, retune, return, copy lane and full rack");return;
 }
 if(process.argv.includes("pulseBass")){
   const p=projectAddress;press("down");press("A");press("A");finishSetup();write(p,37);write(p+512,5);
   go("down",2);bar(1);press("A");press("up");go("left",2);expectText(0,2,"ENG:PU1");snap("pulseBass");
   press("down");press("right");expectText(3,9,"DUTY");snap("pulseDuty");press("B");check("nav",7);press("B");check("nav",1);press("B");expectText(2,4,"HARMONY LOCKED");snap("harmonyLock");check("track",2);
   if(process.argv.includes("unlock")){
     press("up");check("track",1);expectText(2,5,"PU1 USED BY BASS");snap("lockMelody");
     press("down");bar(1);press("A");press("up");press("right");press("B");press("B");press("B");
     press("up");press("up");check("track",0);assert.equal(read(p),37);snap("unlockHarmony");
     console.log("PASS unlocked PU1 with original note");return;
   }
   press("up");check("track",1);press("up");check("track",3);press("right");press("A");check("page",7);press("up");press("A");press("right");expectText(14,8,"WAV");press("B");check("nav",17);press("B");press("A");assert.equal(read(p+1127),1);
   press("B");press("up");check("track",2);press("right");press("A");check("page",1);if(state("cursor"))press("left");press("A");assert(read(p+32)>0);assert.equal(read(p),37);
   let together=false;M._set_joyp_start(e,1);for(let f=0;f<145;f++){frames(1);if(f===10)M._set_joyp_start(e,0);if((read(0xff26)&5)===5)together=true;}assert(together,"PU1 and WAV simultaneously");press("start");
   bar(5);press("down");press("A");check("message",1);press("down");press("A");press("A");check("message",2);assert.equal(read(p+1035),30);assert.equal(read(p),37);
   console.log("PASS pulse bass, lock and persistence");return;
 }
 if(process.argv.includes("backtest")){
   press("A");
   for(const i of [3,4,5,6,7,2,1]){
     bar(i);if(i===3){check("page",2);press("right");}
     press("B");check("nav",1);check("icon",i);press("B");check("nav",0);check("page",0);
   }
   for(let i=0;i<3;i++){
     press("A");check("nav",5);press("down");press("A");check("nav",7);
     if(i===2)press("right");
     press("down");press("A");check("studio",1);press("A");press("B");
     check("nav",7);expectText(15,2,"02");press("B");check("nav",5);check("choice",1);
     press("B");check("nav",0);check("track",i);press("down");
   }
   console.log("PASS window history, sound browsers and instrument actions");return;
 }
 if(process.argv.includes("fastClip")){
   press("down");press("A");press("A");finishSetup();write(projectAddress,37);write(projectAddress+512,3);
   bar(3);press("A");combo(["select","A"]);check("cursor",1);check("pattern",1);
   assert.equal(read(projectAddress+64),37);assert.equal(read(projectAddress+576),3);
   snap("fastClip");press("left");combo(["select","A"]);check("cursor",2);check("pattern",2);
   console.log("PASS independent copies skip occupied clips");return;
 }
 if(process.argv.includes("ghostToggle")){
   press("A");bar(7);go("down",5);check("choice",6);expectText(3,13,"GHOST NOTES");
   press("A");expectText(15,13,"OFF");snap("ghostSetting");press("A");expectText(15,13,"ON");
   console.log("PASS ghost toggle");return;
 }
 if(process.argv.includes("curve")){
   press("down");press("A");press("A");finishSetup();press("A");go("down",7);combo(["select","A"]);check("tab",9);
   combo(["select","A"]);expectText(0,15,"SEL+A:IN");combo(["A","down"]);snap("curveIn");
   write(0x4000,4);const a=0xa000+13*16;
   assert.equal(read(a),16);assert.equal(read(a+15),1);assert(read(a+8)>8);write(0x4000,3);
   combo(["select","A"]);combo(["A","down"]);snap("curveOut");
   write(0x4000,4);assert(read(a+8)<8);write(0x4000,3);
   console.log("PASS nonlinear ramps");return;
 }
 if(process.argv.includes("newPatch")){
   press("down");press("A");press("A");finishSetup();press("A");go("down",2);press("A");combo(["select","up"]);press("up");
   check("focus",6);press("right");press("right");expectText(11,15,"CHIP");press("A");snap("labPatch");
   write(0x4000,4);assert.equal(read(0xa000+272*8+39+7),111);write(0x4000,3);console.log("PASS chip patch");return;
 }
 if(process.argv.includes("paintRamp")){
   press("down");press("A");press("A");finishSetup();press("A");go("down",7);combo(["select","A"]);check("tab",9);
   combo(["A","down"]);snap("autoRamp");
   write(0x4000,4);const a=0xa000+13*16;
   for(let j=0;j<16;j++)assert.equal(read(a+j),16-j);
   write(0x4000,3);press("B");check("nav",5);check("choice",7);
   console.log("PASS pattern automation ramp");return;
 }
 if(process.argv.includes("rollPaint")){
   press("down");press("A");press("A");finishSetup();bar(2);expectText(11,17,"X1");selectThenB();expectText(11,17,"X2");selectThenB();
   expectText(11,17,"X3");snap("rollBrushEmpty");
   press("A");press("right");press("A");snap("rollPaint");write(0x4000,4);
   assert.equal(read(0xa000)>>6,2);assert.equal(read(0xa001)>>6,2);write(0x4000,3);
   console.log("PASS melodic triplet brush");return;
 }
 if(process.argv.includes("chainPhrase")){
   press("down");press("A");press("A");finishSetup();bar(2);
   const p=projectAddress;write(p,25);write(p+512,1);
   tool(2);press("right");press("up");check("cursor",2);
   combo(["select","A"]);assert.equal(read(p+2),25);check("cursor",4);check("phrase_place",1);snap("chain11");
   write(p+5,28);write(p+517,1);combo(["select","A"]);check("paste_error",3);
   assert.equal(read(p+5),28);assert.equal(read(p+4),0);press("B");check("phrase_place",0);
   console.log("PASS chain paste and protected rest");return;
 }
 if(process.argv.includes("fastPhrase")){
   press("down");press("A");press("A");finishSetup();bar(2);
   const p=projectAddress;write(p,25);write(p+512,1);
   tool(2);press("right");press("up");check("phrase_place",1);check("cursor",2);press("A");
   assert.equal(read(p+2),25);assert.equal(read(p),25);
   tool(2);press("down");check("phrase_move",1);press("right");press("A");
   assert.equal(read(p+2),0);assert.equal(read(p+3),25);
   console.log("PASS duplicate and move from selection");return;
 }
 if(process.argv.includes("stamps")){
   press("down");press("A");press("A");finishSetup();go("down",2);bar(1);press("right");press("A");
   go("select",4);check("mod_page",6);go("down",5);
   for(const [name,w] of [["ACID BASS",1],["PLUGG KEY",0],["TRAP SUB",10]]){
     expectText(3,13,name);press("A");assert.equal(read(projectAddress+1035),w);snap("preset"+w);press("down");
   }
   console.log("PASS Acid, Plugg and Trap motion presets");return;
 }
 if(process.argv.includes("wavStress")){
   const p=projectAddress;
   if(process.argv.includes("empty")){press("down");press("A");press("A");finishSetup();}else press("A");
   go("down",2);bar(1);press("right");expectText(3,2,"BASS WAV");
   if(process.argv.includes("play"))press("start");
   const notes=()=>Buffer.from(Array.from({length:1024},(_,j)=>read(p+j)));
   const original=notes();
   const guard=symbols.s__HEAP;
   for(let i=0;i<32;i++)write(guard+i,0xa5);
   for(let j=0;j<24;j++){
     expectText(15,2,String(j+1).padStart(2,"0"));
     press("A");check("tab",12);check("staff",2);check("studio",1);
     expectText(1,1,"OSC");expectText(3,9,"SHAPE");
     press("A");frames(24);check("tab",12);expectText(1,1,"OSC");expectText(0,2,"ENG:WAV");
     for(let i=0;i<32;i++)assert.equal(read(guard+i),0xa5,"stack margin at wave "+j);
     assert.equal(read(symbols.__map_tile_offset),0);
     assert(original.equals(notes()),"note mutation at "+j);
     if(!j||j===3||j===23)snap("stressWav"+j);
     press("B");check("nav",7);expectText(3,2,"BASS WAV");press("down");
   }
   console.log("PASS 24 WAV selections, A previews and note integrity");return;
 }
 if(process.argv.includes("bassWaves")){
   const p=projectAddress;
   press("down");press("A");press("A");finishSetup();go("down",2);bar(1);press("right");expectText(3,2,"BASS WAV");expectText(18,2,"24");snap("basswav");
   const graphs=new Set(),draw=()=>Array.from({length:16},(_,i)=>read(p+1059+i));
   const previous=draw();
   for(let j=0;j<24;j++){
     expectText(15,2,String(j+1).padStart(2,"0"));
     graphs.add(Array.from({length:1728},(_,i)=>read(symbols._wave_plot+i)).join(","));
     if(j===3){expectText(3,11,"SINE");snap("bassSine");}
     if(j===13)snap("bassAcid");
     if(j===23){expectText(3,15,"DRAW WAVE");snap("bassDrawList");}
     press("down");
   }
   assert(graphs.size>=23);assert.deepEqual(draw(),previous);go("down",3);press("A");check("tab",12);expectText(10,9,"SINE");snap("sineOsc");
   assert.equal(read(p+1035),10);press("right");expectText(10,9,"DEEP SUB");press("left");press("B");
   bar(5);press("down");press("A");check("message",1);press("down");press("A");press("A");check("message",2);
   assert.equal(read(p+1035),10);assert.deepEqual(draw(),previous);console.log("PASS 24 waves, Sine, oscillator and reload");return;
 }
 if(process.argv.includes("helpPanel")){
   snap("welcome");press("A");snap("rack");press("select");check("nav",1);snap("windows");
   for(const [j,label] of ["\x2c =:CHOOSE","\u2191 FROM 1:TEMPO","A:OPEN","SELECT:MORE"].entries()){
     expectText(1,14+j,label);
     assert.equal(read(0x9800+(14+j)*32),process.argv.includes("cgb")?160:0);
   }
   go("down",3);press("A");snap("playlist");press("B");press("B");press("up");press("right");press("A");snap("panelDrums");
   console.log("PASS four-line help panel and transitions");return;
 }
 if(process.argv.includes("homeCursor")){
   for(let i=0;i<5;i++){
     check("choice",i);
     for(let j=0;j<5;j++){
       const base=0x9800+(5+2*j)*32;
       assert.equal(read(base+1),i===j?30:0);
       assert.equal(read(base+2),228+j);
       assert.equal(read(base+17),0);
     }
     if(process.argv.includes("cgb"))snap("homeCursor"+i);
     press("down");
   }
   check("choice",0);console.log("PASS left cursor on all five home rows");return;
 }
 if(process.argv.includes("emptySav")){
   go("down",2);press("A");check("nav",22);expectText(2,7,"NO SAVED SONGS");
   for(const b of ["left","right","up","down","select"])press(b);
   check("nav",22);expectText(1,16,"A:NEW SONG");expectText(1,17,"B:BACK");
   if(process.argv.includes("cgb"))for(let y of [16,17])assert.equal(read(0x9800+y*32),160);
   snap("emptySongs");press("B");check("nav",3);press("A");press("A");finishSetup();
   console.log("PASS empty SAV safe");return;
 }
 if(process.argv.includes("songList")){
   snap("newHome");go("down",2);press("A");check("nav",22);expectText(14,1,"01/11");snap("mySongs");
   for(const [i,bpm] of [150,142,89,84,133,149,162,174,155,150,96].entries()){
     if(i){bar(5);go("down",2);press("A");press("down");}
     check("field",i);if(i===9)snap("songCopy");
     press("A");check("nav",19);assert.equal(read(projectAddress+1057),bpm);
     if(!i)snap("savedSetup");finishSetup();check("song_mode",1);check("page",0);
   }
   console.log("PASS all 11 SAV songs through setup in Song mode");return;
 }
 if(process.argv.includes("drumLanes")){
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");restoreLanes();
   for(let j=0;j<9;j++){
     combo(["B","A"]);check("drum_piano",1);const step=state("cursor"),id=state("drum_kind");
     selectThenB();check("nav",18);expectText(1,2,"VELOCITY");if(!j)snap("directVel");
     if(!dmg)for(let x=2;x<18;x++){
       assert(!(read(symbols._attributes+60+x)&8),"drum grid using toolbar graphics");
       assert.equal(read(symbols._screen+60+x),read(0x9860+x));
     }
     press("select");expectText(1,2,"PAN");
     if(!j){press("A");check("playing",1);press("A");check("playing",0);}
     press("B");check("nav",0);check("drum_piano",1);check("cursor",step);check("drum_kind",id);
     press("B");check("page",7);if(j<8)press("down");
   }
   console.log("PASS all nine drum piano lane shortcuts");return;
 }
 if(process.argv.includes("addPulse")){
   press("down");press("A");press("A");finishSetup();press("up");combo(["select","A"]);
   press("down");press("A");expectText(1,2,"ADD DRUM");press("up");expectText(3,8,"PULSE ENGINE");snap("addEngine");
   press("A");expectText(1,2,"PULSE ENGINE");press("down");snap("choosePulse");press("A");check("nav",28);check("rack_row",1);expectText(14,8,"PU1");snap("newSnare");
   press("right");expectText(14,8,"PU2");console.log("PASS add pulse");return;
 }
 if(process.argv.includes("rackPulseUI")){
   press("down");press("A");press("A");finishSetup();
   for(let ch=0;ch<3;ch++){
     check("track",ch);press("right");hold();check("nav",5);press("B");check("nav",0);
     if(state("zone"))press("B");press("down");
   }
   check("track",3);press("A");check("nav",5);press("down");press("A");check("nav",17);check("choice",9);
   expectText(1,2,"ADD DRUM");snap("rackAdd");check("rack_plus",1);press("A");expectText(2,1,"SAMPLE LIBRARY");
   console.log("PASS rack hold and add");return;
 }
 if(process.argv.includes("rackSnare")){
   press("down");press("A");press("A");finishSetup();press("up");combo(["select","A"]);
   press("down");check("rack_plus",1);press("A");press("A");check("nav",7);
   press("left");press("down");press("A");expectText(3,2,"SNARE");press("A");check("rack_row",1);press("B");
   combo(["select","A"]);check("nav",5);for(let n=0;n<12&&state("choice")!==2;n++)press("down");press("A");check("nav",28);
   press("left");expectText(14,8,"PU2");press("down");press("right");expectText(11,9,"POP");snap("snarePu");
   press("B");press("B");press("A");snap("snareRack");
   bar(5);press("down");press("A");check("message",1);press("down");press("A");press("A");check("message",2);
   write(0x4000,4);assert.equal(read(0xa000+8*272+26+1)&240,144);write(0x4000,3);
   console.log("PASS snare pulse settings survive save");return;
 }
 if(process.argv.includes("rackPulseHit")){
   const p=projectAddress;
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");check("page",7);
   press("up");press("A");check("nav",28);
   press("right");expectText(14,8,"WAV");press("right");expectText(14,8,"PU1");
   press("down");press("right");expectText(11,9,"PUNCH");snap("pulseKick");
   press("B");press("B");press("A");assert(read(p+1127)&1);snap("pulseKit");
   press("B");bar(0);while(state("track"))press("up");bar(2);check("page",1);
   press("A");assert.equal(read(p),0,"pulse should be blocked");snap("pulseBlocked");
   press("right");press("A");assert(read(p+1),"adjacent step should be free");
   console.log("PASS pulse drum engine and collision");return;
 }
 if(process.argv.includes("rackPU2")){
   const p=projectAddress;
   press("down");press("A");press("A");finishSetup();go("down",2);bar(1);press("A");press("up");press("left");
   expectText(0,2,"ENG:PU2");assert.equal(read(p+1035),31);press("A");snap("pu2Bass");
   press("B");press("B");press("B");expectText(2,7,"MELODY LOCKED");snap("pu2Locked");press("up");check("track",0);
   bar(5);press("down");press("A");check("message",1);press("down");press("A");press("A");check("message",2);assert.equal(read(p+1035),31);
   console.log("PASS PU2 bass, lock and save");return;
 }
 if(process.argv.includes("kickFirst")){
   const p=projectAddress;
   press("down");press("A");press("A");finishSetup();press("up");press("right");press("A");check("page",7);
   press("A");assert.equal(read(p+1127),1);
   press("up");check("nav",17);snap("fixedKick");press("A");check("nav",28);
   expectText(14,8,"NOI");press("down");press("right");press("down");press("right");press("down");press("right");press("down");press("right");
   expectText(14,12,"01");press("B");check("nav",17);press("B");press("B");check("page",0);
   press("up");check("track",2);press("right");press("A");check("page",1);
   if(state("cursor"))press("left");
   press("A");assert(read(p+32)>0,"Kick cannot block bass in NOI");snap("bassOverKick");
   let together=false;M._set_joyp_start(e,1);
   for(let f=0;f<145;f++){frames(1);if(f===10)M._set_joyp_start(e,0);if((read(0xff26)&12)===12)together=true;}
   assert(together,"NOI and WAV must sound together");
   console.log("PASS kick first, engine, simultaneous hardware voices");return;
 }
 if(process.argv.includes("cycleBass")){
   press("down");press("A");press("A");finishSetup();go("down",2);bar(1);press("A");press("up");
   for(const key of ["left","right"])for(let i=0;i<5;i++){
     press(key);const eng=["ENG:PCM","ENG:WAV","SPEECH","ENG:PU1","ENG:PU2"][key==="left"?4-i:(i+1)%5];
     expectText(0,2,eng);press("A");expectText(0,2,eng);
   }
   press("down");
   for(let i=0;i<13;i++){press("right");expectText(0,2,"ENG:PCM");assert(audioFrames>0);}
   console.log("PASS engine cycling and sample audition");return;
 }
 if(process.argv.includes("engines")){
   const p=projectAddress;
   press("down");press("A");press("A");finishSetup();go("down",2);bar(1);press("A");
   expectText(0,2,"ENG:PCM");press("up");check("focus",7);press("right");expectText(0,2,"ENG:WAV");snap("nativeEngine");
   press("left");assert.equal(read(p+1035),3);snap("sampleEngine");expectText(0,2,"ENG:PCM");press("A");assert(audioFrames>0);expectText(0,2,"ENG:PCM");press("B");
   check("nav",7);press("B");check("nav",1);press("B");write(p+32,25);write(p+544,8);press("down");press("right");press("A");check("page",7);
   expectText(13,4,"NOI");press("A");assert.equal(read(p+1127),1);write(0xa040,153);
   selectThenB();check("nav",24);press("select");check("nav",28);
   expectText(14,8,"NOI");snap("kickNoise");press("right");expectText(14,8,"WAV");snap("kickWav");
   press("left");go("down",4);press("right");expectText(14,12,"01");snap("kickDecay");
   press("B");check("nav",24);press("B");check("nav",0);assert.equal(read(0xa040),153);assert.equal(read(p+1127),1);
   press("down");press("left");check("track",3);selectThenB();press("select");check("nav",28);
   expectText(1,0,"NOISE OSC");press("right");press("down");press("right");snap("noiseDesign");press("B");check("nav",24);press("B");
   bar(5);press("down");press("A");check("message",1);press("down");press("A");press("A");check("message",2);press("B");
   assert.equal(read(p+1127),1);assert.equal(read(0xa040),153);
   bar(0);go("down",3-state("track"));press("right");press("A");check("page",7);for(let i=0;i<10&&!state("nav");i++)press("up");check("nav",17);press("A");
   expectText(14,8,"NOI");expectText(14,12,"01");
   console.log("PASS engines, kick on bass, noise editor, persistence");return;
 }
 if(process.argv.includes("bassEditor")){
   press("down");press("A");press("A");finishSetup();go("down",2);bar(1);
   expectText(3,2,"808S");snap("bass808");press("A");check("studio",1);check("tab",12);
   expectText(0,2,"ENG:PCM");expectText(3,11,"ADSR");snap("edit808");expectText(10,2,"SEL+A:WAVE");
   if(process.argv.includes("shortcuts")){
     expectText(0,17,"\u2191:ENGINE");frames(185);expectText(0,17,",:ROW");snap("oscKeys");
     frames(185);expectText(0,17,"SEL+=:CHANNEL");snap("oscChannel");frames(185);expectText(0,17,"SEL+A:WAVE");snap("oscWaveKeys");
     press("down");expectText(0,17,"SEL:FX");combo(["select","A"]);expectText(1,1,"WAV DESIGN");
     console.log("PASS shortcuts and WAV design");return;
   }
   go("down",3);go("right",12);expectText(3,12,"ATTACK");
   const amp=[];M._set_joyp_A(e,1);
   for(let i=0;i<36;i++){frames(1);if(read(symbols._pcm_active+2))amp.push(read(symbols._pcm_gain+2));}
   M._set_joyp_A(e,0);frames(40);
   assert(new Set(amp).size>=3,"expected real 808 gain ramp "+amp);
   go("down",3);expectText(3,15,"RELEASE");snap("env808");press("B");check("studio",0);
   check("nav",7);press("right");snap("basswav");press("A");check("studio",1);
   expectText(3,9,"SHAPE");snap("editBassWav");combo(["select","A"]);expectText(1,1,"WAV DESIGN");
   console.log("PASS direct 808 ADSR, audible gain ramp, WAV picker");return;
 }
 if(process.argv.includes("bass")){
   const p=projectAddress;press("down");press("A");press("A");finishSetup();
   write(p+32,1);write(p+544,8);go("down",2);bar(1);expectText(3,2,"808S");snap("bass808");
   press("right");expectText(3,2,"BASS WAV");snap("basswav");press("A");check("tab",12);assert(read(p+1035)<3);press("B");
   if(!process.argv.includes("native")){check("nav",7);press("left");press("A");assert.equal(read(p+1035),3);press("B");}
   check("nav",7);press("B");check("nav",1);press("B");assert.equal(read(p+32),1);press("down");press("right");press("A");check("rack_row",4);
   useSampleKick();go("right",2);hold();press("down");snap("resume");press("A");assert.equal(read(p+544),8);assert.equal(read(p+1127),4);
   M._set_joyp_start(e,1);frames(4);M._set_joyp_start(e,0);
   let dip=false,resumed=false,ended=false,trace=[];
   for(let j=0;j<110;j++){
      frames(1);const step=state("play_step"),mix=state("cross_mix"),hold=state("native_hold"),active=read(symbols._pcm_active+2),wave=read(0xff26)&4;
      if(process.argv.includes("debug"))trace.push([step,mix,hold,active,wave,read(symbols._remaining+2)].join(""));
      if(step===2&&(process.argv.includes("native")?hold:mix))dip=true;
      if(dip&&step>=3&&step<7&&!mix&&!hold&&wave&&(process.argv.includes("native")||active))resumed=true;
      if(step>=9&&!hold&&!mix&&!active&&!wave)ended=true;
   }
   if(trace.length)console.log(trace.join(" "));
   assert(dip&&resumed&&ended,JSON.stringify({dip,resumed,ended}));
   console.log("PASS bass source, protected notes, drum priority, resume and stop");return;
 }
 if(process.argv.includes("conflict")){
   press("down");press("A");press("A");finishSetup();write(projectAddress+32,25);write(projectAddress+544,8);
   press("up");press("right");press("A");check("page",7);check("track",2);
   restoreLanes();go("right",4);press("down");check("rack_row",1);check("cursor",4);press("A");assert.equal(read(projectAddress+1121),0);
   hold();expectText(2,4,"WAVE CONFLICT");snap("conflict");go("down",2);press("A");
   assert.equal(read(projectAddress+544),4);assert.equal(read(projectAddress+1121),16);
   go("down",4);check("rack_row",2);hold();go("down",3);press("A");assert.equal(read(projectAddress+1121),0);assert.equal(read(projectAddress+1123),16);
   console.log("PASS blocked WAV, cut 808, replace hit");return;
 }
 if(process.argv.includes("visual")){
   press("A");bar(5);press("up");press("A");combo(["down","select"]);check("nav",14);expectText(2,4,"BAR");
   press("right");press("start");press("A");frames(130);check("song_mode",1);check("dj_next",0);snap("scene");
   for(const b of ["up","up","down","down","left","right","left","right"])press(b,5);
   check("nav",15);press("select");expectText(0,17,"SEL:PLAY");frames(450);
   check("playing",1);assert.notEqual(text(6,1,3),"000");snap("visual");
   press("B");check("nav",14);check("playing",1);console.log("PASS scene and automatic worm");return;
 }
 if(process.argv.includes("degrees")){
   press("down");press("A");press("A");finishSetup();
   const p=projectAddress;
   write(p,40);write(p+16,45);write(p+32,35);write(p+48,40);write(p+1119,1);write(0xa000,128+28);
   press("A");go("down",7);press("A");go("down",2);press("right");check("scale",1);
   press("A");press("right");check("degree_preview",1);snap("degrees");press("B");check("degree_preview",0);
   assert.equal(read(p),40);press("A");press("right");press("A");check("scale",2);
   assert.deepEqual([0,16,32,48].map(i=>read(p+i)),[41,46,36,40]);assert.equal(read(0xa000),157);
   console.log("PASS degree mapping minor to major and 808");return;
 }
 if(process.argv.includes("transpose")){
   press("down");press("A");press("A");finishSetup();check("nav",0);
   const p=projectAddress, rack=0xa000;
   const values=()=>[0,16,32,48,448].map(i=>read(p+i));
   const initial=[37,41,25,30,44];
   [0,16,32,48,448].forEach((i,j)=>write(p+i,initial[j]));
   write(p+1027,0);write(p+1031,0);write(p+1035,3);
   write(p+1119,3);write(rack,128);write(rack+1,60);write(rack+16,31);
   press("A");go("down",8);press("A");check("tab",6);
   go("down",3);press("A");expectText(3,3,"TRANSPOSE ALL");
   go("right",2);check("key_preview",2);capture("transpose");
   press("start");check("playing",1);press("start");
   assert.deepEqual(values(),initial);press("B");check("key_preview",0);check("root",0);
   press("A");go("right",4);expectText(3,11,"OUT OF RANGE");press("A");
   check("key_preview",0);assert.deepEqual(values(),initial);check("root",0);
   go("left",2);press("A");check("root",2);check("key_preview",0);
   assert.deepEqual(values(),[39,43,27,30,46]);
   assert.equal(read(rack),155);assert.equal(read(rack+1),62);assert.equal(read(rack+16),31);
   press("B");press("B");press("A");go("down",9);press("A");check("tools_open",1);
   press("A");check("root",0);assert.deepEqual(values(),initial);assert.equal(read(rack),128);
   console.log("PASS preview, cancel, range, transpose, percussion, rolls, undo");return;
 }
 if(process.argv.includes("scales")){
   press("down");press("A");press("A");finishSetup();check("nav",0);
   press("A");go("down",8);press("A");check("tab",6);
   go("down",2);press("right");check("scale",1);
   press("B");press("B");bar(2);check("page",1);
   const set=(name,v)=>write(symbols['_'+name],v);
   const note=()=>state("floor_note")+11-state("row");
   const place=(base,r)=>{set("floor_note",base);set("row",r);};
   set("root",0);set("scale",1);place(37,11);
   press("up");assert.equal(note(),39);press("down");assert.equal(note(),37);
   press("A");assert.equal(read(projectAddress),37);
   press("right");place(37,10);press("A");assert.equal(read(projectAddress+1),0);
   press("up");assert.equal(note(),39);press("A");assert.equal(read(projectAddress+1),39);
   capture("scale20");
   assert.equal(read(symbols._screen+14*20+10),0,"dark C sharp");
   place(1,11);press("down");assert.equal(note(),1);
   place(85,1);press("up");assert.equal(note(),95);
   const intervals=[[0,1,2,3,4,5,6,7,8,9,10,11],[0,2,3,5,7,8,10],[0,2,4,5,7,9,11],[0,3,5,7,10],[0,2,3,5,7,8,11],[0,1,3,5,7,8,10],[0,1,4,5,7,8,10]];
   for(let mode=0;mode<7;mode++){
     set("scale",mode);set("root",6);place(43,11);
     for(const delta of [...intervals[mode].slice(1),12]){
       press("up");assert.equal(note(),43+delta,"F# mode "+mode);
     }
   }
   console.log("PASS 7 scales, root, dark rows, blocked input, note values, bounds");return;
 }
 if(process.argv.includes("import")){
   const data=fs.readFileSync(path.join(root,"build/import.sav"));
   press("A");
   for(const bank of [0,1,5,15]){
     write(0x4000,bank);
     for(let j=0;j<8192;j++)write(0xa000+j,data[8192*bank+j]);
   }
   write(0x4000,3);bar(5);go("down",2);press("A");check("nav",22);press("A");check("message",2);
   assert.equal(read(projectAddress+1057),140);
   assert.equal(read(projectAddress),data[8]);
   console.log("PASS MIDI to SAV to ROM");return;
 }
 if(process.argv.includes("template-save")){
   const projectBytes=()=>Buffer.from(Array.from({length:1375},(_,i)=>read(projectAddress+i)));
   for(let i=0;i<10;i++){
     if(!i){go("down",4);press("A");}
     else{press("B");bar(5);go("down",5);press("A");press("up");press("A");}
     go("down",i);press("A");finishSetup();check("song_mode",1);check("nav",0);
     const original=projectBytes();bar(5);if(i)press("right");check("save_slot",i);
     press("down");press("A");check("message",1);
     write(projectAddress+1057,60);write(projectAddress,1);
     press("down");press("A");check("nav",22);press("A");check("message",2);
     assert.deepEqual(projectBytes(),original);console.log("PASS template round trip",i+1);
   }
   return;
 }
 if(process.argv.includes("readPlaylist")){
   go("down",2);press("A");check("nav",22);
   expectText(14,1,"11/11");go("up",10);expectText(14,1,"01/11");expectText(6,5,"LAVANDA RKT");snap("orderedSongs");
   press("A");check("message",2);finishSetup();check("song_mode",1);assert.equal(read(projectAddress+1057),96);
   bar(3);snap("orderedPlaylist");
   console.log("PASS Studio playlist order loaded in ROM");return;
 }
 if(process.argv.includes("slots")){
   // binjgb starts with random SRAM. Seed only the song headers, leaving
   // the running project's scratch banks intact. Exercise both partial
   // signatures that the ROM protects with an overwrite confirmation.
   const count=process.argv.includes("shared20")?20:17;
   const offset=i=>i<7?1152*i:i<17?(i-2)*8192+0x1300:15*8192+0x300+(i-17)*0x990;
   for(let i=0;i<count;i++){
     const pos=offset(i),addr=0xa000+(pos%8192);
     write(0x4000,pos>>13);
     write(addr,i===14?80:0);write(addr+1,i===15?68:0);write(addr+2,i===15?65:0);
   }
   write(0x4000,3);
   press("A");bar(5);
   // Give Studio's export/import fixtures a real note, even on an empty cartridge.
   if(process.argv.includes("fixture")){write(projectAddress,37);write(projectAddress+512,3);}
   if(process.argv.includes("copy30")){
     const label=(n)=>{const a=offset(n);write(0x4000,a>>13);const value=read(0xa000+a%8192+1065);write(0x4000,3);return value;};
     write(projectAddress+1057,137);press("down");press("A");check("message",1);
     write(projectAddress+1057,151);go("down",2);check("choice",10);snap("saveAsMenu");press("A");
     expectText(1,1,"SAVE AS");expectText(13,7,"02");snap("saveAs");press("B");check("save_slot",0);
     press("A");press("A");check("save_slot",1);check("message",1);assert.equal(label(0),137);assert.equal(label(1),151);
     go("down",2);check("choice",2);press("A");press("up");check("field",0);press("select");expectText(1,1,"USE AS TEMPLATE");
     expectText(13,7,"03");snap("asTemplate");press("B");check("nav",22);check("field",0);check("save_slot",1);
     press("select");press("A");finishSetup();check("save_slot",2);check("project_dirty",1);
     assert.equal(read(projectAddress+1057),137);write(projectAddress+1057,162);
     bar(5);press("down");press("A");check("message",1);assert.equal(label(0),137);assert.equal(label(2),162);
     for(let j=3;j<20;j++){const a=offset(j);write(0x4000,a>>13);write(0xa000+a%8192,80);}write(0x4000,3);
     go("down",2);press("A");expectText(2,7,"NO FREE SLOT");snap("noFreeSlot");press("A");check("nav",22);press("B");
     press("up");press("A");press("select");expectText(2,7,"NO FREE SLOT");press("A");check("save_slot",2);press("B");check("nav",22);
     assert.equal(label(0),137);assert.equal(label(1),151);assert.equal(label(2),162);
     console.log("PASS Save As, template copy, cancel, full, partial slots, original preserved");return;
   }
   for(let i=0;i<count;i++){
     if(i){press("up");press("right");}
     check("save_slot",i);
     write(projectAddress+1057,140+i);
     press("down");press("A");
     if(i===14||i===15){
       check("confirm_action",1);check("confirm_target",i);
       press("down");press("A");
     }
     check("confirm_action",0);check("message",1);
     if(i>=17){
       check("project_dirty",0);
       press("A");check("confirm_action",1);check("confirm_target",i);
       snap("sharedConfirm"+i);press("B");check("confirm_action",0);
     }
   }
   // Opening a song now goes through Song Setup and back to the rack.
   press("down");press("A");
   for(let i=count-1;i>=0;i--){
     if(i<count-1){bar(5);press("A");press("up");}
     check("nav",22);check("field",i);if(i===19)snap("sharedSongs");
     write(projectAddress+1057,90);
     press("A");check("message",2);check("save_slot",i);assert.equal(read(projectAddress+1057),140+i);
     finishSetup();
   }
   if(process.argv.includes("reuseSong")){
     bar(5);check("choice",0);press("right");check("save_slot",1);
     write(projectAddress+1057,171);press("down");press("A");check("confirm_target",1);check("confirm_action",1);
     press("down");press("A");check("message",1);
     press("down");press("A");press("A");finishSetup();assert.equal(read(projectAddress+1057),171);
     bar(5);press("A");press("up");press("A");finishSetup();assert.equal(read(projectAddress+1057),140);
     const saved=()=>{
       const bytes=[];
       for(const bank of [0,5,6,7,8,9,10,11,12,13,14,15]){
         write(0x4000,bank);
         for(let a=bank===15?0xa300:0xa000;a<0xc000;a++)bytes.push(read(a));
       }
       write(0x4000,3);return Buffer.from(bytes);
     };
     const intact=saved();
     press("right");press("A");check("page",1);
     press("A");press("right");press("A");assert(read(projectAddress+1));
     press("select",65);press("left");assert.equal(read(projectAddress+1),0);assert(read(projectAddress));
     assert(saved().equals(intact),"undo changed a song");
     press("select",65);press("right");assert(read(projectAddress+1));
     assert(saved().equals(intact),"redo changed a song");
     console.log("PASS independent undo and redo with all 20 slots full");
     console.log("PASS use song 01 as template for song 02, source intact");
   }
   if(process.argv.includes("fixture")){
     const data=Buffer.alloc(131072);
     for(let bank=0;bank<16;bank++){
       write(0x4000,bank);
       for(let j=0;j<8192;j++)data[8192*bank+j]=read(0xa000+j);
     }
     write(0x4000,3);
     for(let i=0;i<count;i++){
       assert.equal(data.toString("ascii",offset(i),offset(i)+3),"PDA");
       assert.equal(data[offset(i)+1065],140+i,"fixture BPM in slot "+(i+1));
     }
     fs.writeFileSync(path.join(root,"build/fixture.sav"),data);
   }
   console.log(count+" distinct songs saved and reloaded");return;
 }
 if(process.argv.includes("link")){
    press("up");press("A");check("nav",12);go("down",6);press("right");check("linkmode",1);snap("midi");
    const inject=b=>{write(0xff01,b);write(0xff0f,read(0xff0f)|8);frames(3)};
    inject(144);inject(60);inject(100);frames(12);check("heldmidi",60);assert(read(0xff26)&1);
    inject(128);inject(60);inject(0);frames(10);check("heldmidi",0);
    press("right");check("linkmode",2);M._set_joyp_start(e,1);frames(5);M._set_joyp_start(e,0);frames(6);check("playing",1);
    assert.equal(read(0xff01),253);assert(state("linkwrite")>1);console.log("OUT queue",Array.from({length:state("linkwrite")},(_,i)=>read(symbols._linkbuf+i)));press("start");
    press("right");check("linkmode",3);inject(0);check("playing",1);for(let i=0;i<6;i++)inject(0);frames(13);check("play_step",1);frames(60);check("playing",0);
    console.log("Serial IRQ and note on/off, output queue and sync passed");return;
 }
 if(process.argv.includes("pair")){
    const host=e;
    press("up");press("A");go("down",6);go("right",4);check("linkmode",4);press("B");press("A");
    const trace=[];const partFrame=()=>{let goal=M._emulator_get_ticks_f64(e)+8778;while(M._emulator_get_ticks_f64(e)<goal){const event=M._emulator_run_until_f64(e,goal);assert(!(event&24))}};
    for(let i=0;i<720;i++){
      serial.length=0;
      if(i==0||i==570)M._set_joyp_start(e,1);
      if(i==10||i==580)M._set_joyp_start(e,0);
      for(let f=0;f<8;f++){serial.length=0;partFrame();trace.push([...serial])}
    }
    e=M._emulator_new_simple(p,rom.length,44100,2048);
    const joy=M._joypad_new();M._emulator_set_default_joypad_callback(e,joy);
    frames(130);press("start");frames(90);press("up");press("A");go("down",6);press("left");check("linkmode",5);press("B");press("A");frames(70);
    let bytes=0,steps=0,prev=0;
    for(const events of trace){
      for(let b of events){assert.equal(b,bytes===0?0:255);bytes++;write(0xff01,b);write(0xff0f,read(0xff0f)|8)}
      partFrame();if(state("playing")&&state("play_step")!=prev){steps+=(state("play_step")-prev+16)%16;prev=state("play_step")}
    }
    console.log("Pair",bytes,"pulses,",steps,"steps, expected",Math.floor((bytes-1)/6));assert(bytes>470&&bytes<610);assert(Math.abs(steps-Math.floor((bytes-1)/6))<=1);check("playing",0);return;
 }
 if(process.argv.includes("wormGlobal")){
   function openWorm(){
     const from=state("nav");
     if(dmg)assert.equal(read(symbols.__shadow_OAM_base),0,"unused sprite DMA");
     wormKeys.forEach(b=>press(b,dmg?12:5));check("nav",15);expectText(4,0,"POCKET WORM");
     if(!dmg)for(let i=320;i<360;i++)assert(read(symbols._screen+i)>=160);
     if(dmg)assert(read(symbols.__shadow_OAM_base),"missing sprite DMA for the eyes");
     snap("wormCream");
     press("B");for(let f=0;f<120&&state("nav")===15;f++)frames(1);check("nav",from);
     if(dmg)assert.equal(read(symbols.__shadow_OAM_base),0,"DMA still active outside Worm");
   }
   openWorm();press("A");openWorm();snap("wormBack");
   console.log("PASS welcome and rack shortcut");return;
 }
 if(process.argv.includes("wormRank")){
   const base=symbols._wave_plot,w=i=>read(base+i),from=state("nav"),rankBase=0xbe80;
   const over=()=>w(504),paused=()=>w(505),head=()=>w(0);
   function until(done,what){
     for(let f=0;f<450;f++){if(done())return;frames(1);}
     assert.fail(what+" at head "+head()+", over "+over()+", paused "+paused());
   }
   // Only the emulator's own SRAM is used. Seed one pre-leaderboard classic best.
   function bank(n,fn){write(0x4000,n);try{return fn()}finally{write(0x4000,3)}}
   const table=(n=0)=>bank(2,()=>Buffer.from(Array.from({length:64},(_,i)=>read(rankBase+n*64+i))));
   const scores=t=>Array.from({length:5},(_,i)=>t[4+12*i]);
   const moves=(t,i)=>t.readUInt16LE(5+12*i);
   bank(2,()=>{for(let i=0;i<6*64;i++)write(rankBase+i,0)});
   bank(15,()=>{write(0xa200,83);write(0xa201,11)});
   function enter(){
     wormKeys.slice(0,-1).forEach(b=>press(b,dmg?12:5));
     M._set_joyp_right(e,1);until(()=>state("nav")===15,"shortcut");M._set_joyp_right(e,0);
     press("A");until(paused,"pause");check("playing",1);
   }
   function top(){
     press("up");expectText(14,0,"TOP 5");
     for(let i=0;i<5;i++)expectText(1,4+i*2,String(i+1));
   }
   function legacy(){expectText(3,4,"LEGACY");expectText(16,4,"011");}
   function exit(){
     press("B");check("nav",15);press("B");until(()=>state("nav")===from,"return");check("playing",1);
   }
   // Resume or retry, eat the initial fruit, then control only where fruit appears.
   // The game counts every move and records the result on a real wall collision.
   function play(points,turnDown=false){
     M._set_joyp_A(e,1);until(()=>!paused()&&!over()&&head()<=116,"start run");M._set_joyp_A(e,0);
     for(let i=1;i<=points;i++){
       until(()=>head()===116+i&&w(503)!==head(),"fruit "+i);
       assert.equal(w(500),4+i);write(base+503,i===points?0:head()+1);
     }
     if(turnDown){
       const h=head();M._set_joyp_down(e,1);until(()=>head()!==h,"turn down");M._set_joyp_down(e,0);
       assert.equal(head(),h+18);
     }
     until(()=>over()===1,"wall collision");frames(12);
     if(w(472)===3){
       frames(8);expectText(4,1,"YOU MADE IT");if(points===5){
         snap("wormCongrats");const phase=w(494);
         until(()=>w(494)!==phase&&!(w(494)&7),"wink");frames(4);capture("wormWink");check("playing",1);
       }
       press("A");assert.equal(w(472),2);press("B");expectText(14,0,"TOP 5");
     }else top();
     check("playing",1);
   }
   enter();expectText(1,15,"SEL:SETTINGS");press("select");expectText(6,1,"SETTINGS");snap("wormSettings");
   press("A");assert(w(481));press("left");assert(!w(481));press("down");press("right");assert.equal(w(484),2);press("left");assert.equal(w(484),1);
   press("down");press("A");expectText(14,0,"TOP 5");press("B");expectText(6,1,"SETTINGS");press("B");assert(paused());
   top();legacy();press("B");assert(paused());
   play(5);legacy();expectText(3,6,"PLAYER");expectText(16,6,"005");
   const original=table();
   assert.deepEqual(scores(original),[11,5,0,0,0]);assert(moves(original,1)>0);
   press("A");press("up");press("B");expectText(14,0,"TOP 5");
   assert.deepEqual(table(),original,"cancel changed the saved name");expectText(3,6,"PLAYER");
   const alphabet=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-",name="ACE-BEAT-808";
   function sign(player,y){
     press("A");
     for(let i=0;i<player.length;i++){
       if(i)press("right");
       const n=alphabet.indexOf(player[i]),back=alphabet.length-n;
       go(n<=back?"up":"down",Math.min(n,back));
     }
     if(player.length===12)snap("wormName");
     press("A");expectText(14,0,"TOP 5");expectText(3,y,player);
   }
   sign(name,6);
   assert(!table().subarray(19,28).equals(original.subarray(19,28)),"name bytes unchanged");
   // Each new visit lets another player sign their own result.
   exit();enter();play(1);press("B");play(2);press("B");play(4);sign("ADA",8);
   exit();enter();play(3);sign("BEA",10);
   assert.deepEqual(scores(table()),[11,5,4,3,2]);
   const slow=moves(table(),3);
   exit();enter();play(3,true);sign("DAX",10);
   const classic=table();assert.deepEqual(scores(classic),[11,5,4,3,3]);
   assert(moves(classic,3)<slow,"shorter tie should rank first");assert.equal(moves(classic,4),slow);
   expectText(3,6,name);expectText(3,8,"ADA");expectText(3,12,"BEA");snap("wormRank");
   press("B");press("right");until(()=>w(499)===1&&paused(),"challenge map");
   play(1);expectText(16,4,"001");assert.deepEqual(scores(table(1)),[1,0,0,0,0]);
   assert.deepEqual(table(),classic,"map score changed classic");exit();
   enter();top();legacy();expectText(3,6,name);expectText(16,6,"005");exit();
   // Damage one packed name byte. A bad table must fall back to the old best.
   bank(2,()=>write(rankBase+19,classic[19]^1));
   enter();top();legacy();assert.notEqual(text(16,6,3),"005","accepted corrupt classic table");
   assert.equal(table(1)[4],1,"damaged neighboring board");exit();
   console.log("PASS TOP 5 ranking, move tiebreak, 12-character name, map isolation, legacy and corrupt fallback");return;
 }
 if(process.argv.includes("wormMotion")){
   const base=symbols._wave_plot,w=i=>read(base+i),head=()=>w(0);
   function until(done,action){
     for(let f=0;f<360;f++){if(done())return;frames(1);}
     assert.fail(action+" timed out at cell "+head());
   }
   function move(){
     const before=head();
     until(()=>head()!==before||w(504),"move");
     assert.equal(w(504),0,"unexpected collision");
     return M._emulator_get_ticks_f64(e);
   }
   function tap(b){
     const key=M["_set_joyp_"+b];
     key(e,1);frames(2);key(e,0);frames(1);
   }
   wormKeys.slice(0,-1).forEach(b=>press(b,dmg?12:5));
   M._set_joyp_right(e,1);until(()=>state("nav")===15,"shortcut");M._set_joyp_right(e,0);
   press("A");until(()=>w(505),"pause");check("playing",1);
   press("down");assert(w(481),"No Walls disabled");
   // Four unobstructed laps at the initial speed. Put fruit off the route.
   write(base+503,0);
   M._set_joyp_A(e,1);until(()=>!w(505),"resume");M._set_joyp_A(e,0);
   const start=move(),cell=head();capture("wormDMGPlay");
   for(let i=0;i<71;i++)move();
   const mean=(move()-start)*1000/(4194304*72);
   assert.equal(head(),cell);assert.equal(w(500),4);check("playing",1);
   // One frame of observation error at either endpoint plus audio jitter.
   assert(Math.abs(mean-60000/256)<1,"movement drift, mean "+mean+" ms");
   // Three taps within one cell. The third must never replace a queued turn.
   tap("up");tap("left");tap("right");
   move();assert.equal(head(),cell-18);
   move();assert.equal(head(),cell-19);
   console.log("PASS Pocket Worm 72 moves, mean "+mean.toFixed(2)+" ms, two buffered turns");return;
 }

 if(process.argv.includes("wormColors")){
   const base=symbols._wave_plot,w=i=>read(base+i);
   function waitFor(fn){
     for(let i=0;i<2400;i++){if(fn())return;frames(1)}
     assert.fail("Waiting for the next fruit");
   }
   wormKeys.slice(0,-1).forEach(b=>press(b,dmg?12:5));
   M._set_joyp_right(e,1);waitFor(()=>state("nav")===15);M._set_joyp_right(e,0);
   M._set_joyp_select(e,1);waitFor(()=>w(508)===1);M._set_joyp_select(e,0);
   const vram=(i,b)=>{
     const bank=read(0xff4f)&1;
     write(0xff4f,b);
     const value=M._emulator_read_mem(e,0x9800+32*(3+Math.floor(i/18))+1+i%18);
     write(0xff4f,bank);return value;
   };
   for(let j=0;j<4;j++){
     waitFor(()=>!state("dirty")&&w(500)===4+j&&w(503)!==w(0));frames(2);
     blanking();const food=w(503);
     assert.equal(vram(food,0),135,"fruit art");
     if(!dmg){
       assert.equal(vram(food,1)&7,[2,3,5,4][j],"channel palette "+j);
       assert.equal(vram(w(0),1)&7,6,"cream worm");
     }
     capture("wormFruit"+j);
   }
   check("playing",1);console.log("PASS four successive fruits with music",process.argv[2]);return;
 }
 if(process.argv.includes("wormRandom")){
   const base=symbols._wave_plot,w=i=>read(base+i),cells=Array.from({length:216},(_,i)=>i);
   const walls=()=>cells.filter(i=>w(256+i)===149);
   const level=()=>w(499),paused=()=>w(505),over=()=>w(504);
   function until(fn,msg){
     for(let f=0;f<360;f++){if(fn())return;frames(1);}
     assert.fail(msg+" at level "+level()+", pause "+paused()+", over "+over()+", head "+w(0));
   }
   // Pre-progressive challenge ranks. A real legacy 11-fruit clear on each
   // board still gives access to all five, without setting the unlock flag.
   write(0x4000,2);
   for(let n=1;n<5;n++){
     const r=Buffer.alloc(64);r[0]=87;r[1]=16+n;r[4]=11;r[5]=20;
     let sum=0x5752+n;
     for(const b of r.subarray(4))sum=(((sum<<1)|(sum>>>15))^b)&65535;
     r.writeUInt16LE(sum,2);r.forEach((v,i)=>write(0xbe80+64*n+i,v));
   }
   write(0x4000,3);
   wormKeys.slice(0,-1).forEach(b=>press(b,dmg?12:5));
   M._set_joyp_right(e,1);until(()=>state("nav")===15,"shortcut");M._set_joyp_right(e,0);
   press("A");until(paused,"pause classic");assert.equal(w(478),5,"legacy unlocks");
   function inspect(n){
     assert.equal(level(),n);assert(paused()&&!over());
     expectText(16,1,"/"+n+"0");
     const blocked=new Set(walls());
     assert(blocked.size>0,"empty map "+n);
     for(const i of blocked){
       const x=i%18,y=Math.floor(i/18);
       assert(x>0&&x<17&&y>0&&y<11,"blocked perimeter "+i);
       assert(y!==6||x<3||x>9,"blocked starting corridor "+i);
     }
     // Four-neighbor connectivity with no wraps or portals. Body cells count
     // as floor, so every possible future fruit position is reachable.
     const reached=new Set([114]);
     for(const i of reached)for(const j of [i-1,i+1,i-18,i+18])
       if(j>=0&&j<216&&Math.abs(i%18-j%18)<=1&&!blocked.has(j))reached.add(j);
     assert.equal(reached.size,216-blocked.size,"isolated floor on map "+n);
     return Array.from(blocked).join(",");
   }
   function startRun(){
     M._set_joyp_A(e,1);until(()=>!paused()&&!over(),"start");M._set_joyp_A(e,0);
     until(()=>!state("dirty")&&w(256+114)!==0,"board ready");frames(4);
   }
   const totals=[];
   for(let n=1;n<=5;n++){
     const selected=new Set(),retries=new Set();
     let changedOnRetry=false;
     for(let attempt=0;attempt<4;attempt++){
       if(attempt)press("left");
       press("right");const map=inspect(n);selected.add(map);
       assert.deepEqual([w(0),w(1),w(2),w(3),w(503)],[114,113,112,111,117]);
       for(const open of [1,0]){
         press("down");assert.equal(w(481),open);
         assert.equal(inspect(n),map,"No Walls changed the board");
       }
       startRun();press("A");assert.equal(inspect(n),map,"pause rerolled the board");
       startRun();
       // Hit a real obstacle or the top edge, never a left/right portal.
       M._set_joyp_up(e,1);until(()=>w(502)===3||over(),"turn");M._set_joyp_up(e,0);
       until(over,"expected collision");frames(15);
       assert.equal(over(),1);assert.equal(walls().join(","),map);
       startRun();press("A");const retry=inspect(n);
       if(retry!==map)changedOnRetry=true;
       retries.add(retry);check("playing",1);
     }
     assert(selected.size>1,"static reselection on map "+n);
     assert(changedOnRetry&&retries.size>1,"static retries on map "+n);
     totals.push(selected.size+"/"+retries.size);
   }
   console.log("PASS random Worm selection/retry diversity, reachability, borders, pause, No Walls and legacy ranks",totals.join(" "));return;
 }
 if(["wormLevels","wormGold"].includes(process.argv[3])){
   const base=symbols._wave_plot,w=i=>read(base+i),used=i=>w(256+i);
   const from=state("nav");
   const head=()=>w(0),level=()=>w(499),food=()=>w(503),over=()=>w(504),paused=()=>w(505);
   const cells=Array.from({length:216},(_,i)=>i),walls=()=>cells.filter(i=>used(i)===149);
   function until(done,what){
     for(let f=0;f<360;f++){if(done())return;frames(1);}
     assert.fail(what+" at level "+level()+", head "+head()+", over "+over()+", paused "+paused());
   }
   function ready(n){
     until(()=>level()===n&&paused()&&!over()&&!state("dirty"),"map selection "+n);
     assert.deepEqual([w(0),w(1),w(2),w(3),w(500),food(),w(508)],[114,113,112,111,4,117,0]);
     assert.deepEqual(cells.filter(i=>used(i)&&used(i)!==149),[111,112,113,114]);
     for(const i of [115,116,117])assert.equal(used(i),0,"blocked starting lane");
   }
   const neighbors=i=>[i+1,i+18,i-1,i-18].filter(j=>j>=0&&j<216&&Math.abs(i%18-j%18)<=1);
   function paths(start,free){
     const routes=new Map([[start,[]]]);
     for(const [i,path] of routes)for(const j of neighbors(i))
       if(!routes.has(j)&&free(j))routes.set(j,path.concat(j));
     return routes;
   }
   function route(count){
     const ring=[];
     for(let x=0;x<18;x++)ring.push(x);
     for(let y=1;y<12;y++)ring.push(y*18+17);
     for(let x=16;x>=0;x--)ring.push(198+x);
     for(let y=10;y>0;y--)ring.push(y*18);
     const exit=[...paths(head(),i=>!used(i))].find(([i])=>ring.includes(i));
     assert(exit,"no path to perimeter on map "+level());
     const path=exit[1].slice(0,count);
     let pos=ring.indexOf(exit[0]);
     while(path.length<count){
       pos=(pos+1)%ring.length;const next=ring[pos];
       assert(!used(next)&&!path.includes(next),"blocked perimeter "+next);path.push(next);
     }
     return path;
   }
   function resume(){
     M._set_joyp_A(e,1);until(()=>!paused(),"resume");M._set_joyp_A(e,0);
   }
   function step(to){
     const from=head(),dir=[1,18,-1,-18].indexOf(to-from);
     if(w(502)!==dir){
       const steer=M["_set_joyp_"+["right","down","left","up"][dir]];
       steer(e,1);until(()=>w(502)===dir||head()!==from||over(),"turn");steer(e,0);
     }
     until(()=>head()!==from||over(),"move to "+to);
     if(used(to)===149){assert.equal(over(),1);assert.equal(head(),from);}
     else assert.equal(head(),to);
   }
   function enter(){
     wormKeys.slice(0,-1).forEach(b=>press(b,dmg?12:5));
     M._set_joyp_right(e,1);until(()=>state("nav")===15,"shortcut");M._set_joyp_right(e,0);
     press("A");until(paused,"pause classic");check("playing",1);
     assert.equal(level(),0);assert.equal(w(508),0);assert.equal(walls().length,0);
   }
   function leave(){
     press("B");until(()=>state("nav")===from,"return from Pocket Worm");check("playing",1);
   }
   function locked(){
     frames(12);if(w(472)===3){press("B");press("B");}
     const board=()=>[level(),paused(),over(),head(),w(500),food()];
     const before=board();
     press("right");expectText(1,0,"LOCKED");
     assert.deepEqual(board(),before,"locked map changed this run");
   }
   // Only position subsequent fruit. The game handles all movement and scoring.
   function grow(points){
     step(116);step(117);until(()=>food()!==head()||over(),"first fruit");
     for(const next of route(points-1)){
       until(()=>food()!==head()||over(),"new fruit");
       assert.equal(over(),0);assert(food()<216&&!used(food()),"fruit on a wall or body");
       if(w(500)===11&&points===10){
         frames(3);blanking();
         const cell=0x9800+32*(3+Math.floor(food()/18))+1+food()%18;
         assert.equal(read(cell),150,"eighth fruit needs its crown");

       }
       write(base+503,next);step(next);
     }
     assert.equal(w(500),4+points);
   }
   if(process.argv[3]==="wormGold"){
     // Play by steering only, keeping every spawned fruit in its original position.
     enter();press("left");ready(1);resume();
     for(let target=5;target<=11;target++){
       until(()=>food()!==head()||over(),"natural respawn");
       const moves=paths(head(),i=>!used(i)).get(food());
       assert(moves,"blocked fruit "+target);
       for(const next of moves)step(next);
       assert.equal(w(500),target);assert.equal(over(),0);
     }
     until(()=>food()!==head(),"golden fruit");frames(4);blanking();
     assert.equal(read(0x9800+32*(3+Math.floor(food()/18))+1+food()%18),150);
     capture("wormGold");check("playing",1);
     console.log("PASS seven natural fruit, golden crown and playback");return;
   }
   enter();press("left");ready(1);locked();snap("wormLocked");
   const lap=()=>w(486)+256*w(487),pb=()=>w(490)+256*w(491);
   const times=new Map();
   assert.equal(w(484),1);
   press("up");expectText(11,15,"NORMAL");press("left");expectText(11,15,"SLOW");
   assert.equal(w(484),0);press("left");expectText(11,15,"FAST");assert.equal(w(484),2);
   press("right");press("right");assert.equal(w(484),1);press("B");ready(1);
   assert.equal(lap(),0,"pause and rank must not time the run");
   press("left");ready(0);press("right");ready(1);
   press("start");check("playing",0);ready(1);press("start");check("playing",1);ready(1);
   // Steer into a real interior wall, then switch maps from the game-over screen.
   const hit=[...paths(head(),i=>!used(i))].find(([i])=>neighbors(i).some(j=>used(j)===149));
   assert(hit,"no reachable wall");resume();
   for(const to of hit[1])step(to);
   step(neighbors(hit[0]).find(i=>used(i)===149));assert.equal(over(),1);
   locked();press("left");ready(0);press("right");ready(1);
   // SELECT opens settings while paused, auto play while moving.
   resume();
   press("select");assert.equal(w(508),1);assert.equal(walls().length,0);
   until(()=>w(500)>4,"automatic growth");assert.equal(over(),0);check("playing",1);
   press("select");assert.equal(w(508),0);assert.equal(level(),0);assert.equal(walls().length,0);
   press("A");until(paused,"pause classic");press("right");ready(1);
   // Stop one fruit short, keep the next fruit out of the way, and hit a wall.
   const short=10-1;
   resume();step(115);grow(short);until(()=>food()!==head()||over(),"last respawn");
   assert.equal(over(),0);
   write(base+503,cells.find(i=>!used(i)&&i%18!==head()%18&&Math.floor(i/18)!==Math.floor(head()/18)));
   until(over,"one short");assert.equal(over(),1);assert.equal(w(500),4+short);
   locked();press("up");expectText(14,0,"TOP 5");expectText(16,4,String(short).padStart(3,"0"));
   expectText(4,14,"010"); // 9 fruit including one golden. Map 2 stays locked.
   assert.equal(pb(),0,"failed run saved a time");
   press("B");leave();enter();press("left");ready(1);locked();
   const maps=new Set();
   for(let n=1;n<=5;n++){
     ready(n);
     const goal=n*10;
     if(n===2){
       // Eleven is a valid legacy clear but must not unlock map 3 in a new run.
       resume();step(115);grow(11);until(()=>food()!==head()||over(),"level 2 respawn");
       assert.equal(over(),0);
       write(base+503,cells.find(i=>!used(i)&&i%18!==head()%18&&Math.floor(i/18)!==Math.floor(head()/18)));
       until(over,"level 2 collision");assert.equal(over(),1);assert.equal(w(500),15);
       locked();leave();enter();press("left");ready(2);locked();
       press("up");expectText(14,0,"TOP 5");expectText(16,4,"011");press("B");ready(2);
     }
     const wall=walls(),best=w(506);
     expectText(16,0,n+"/5");expectText(14,1,"00/"+goal);
     assert(wall.every(i=>i>17&&i<198&&i%18!==0&&i%18!==17),"blocked edge");
     assert(wall.length,"empty map "+n);maps.add(wall.join(","));
     assert.equal(paths(head(),i=>used(i)!==149).size,216-wall.length,"disconnected map "+n);
     resume();step(115);frames(2);capture("wormMap"+n);
     blanking();
     for(const i of wall)assert.equal(read(0x9800+32*(3+Math.floor(i/18))+1+i%18),149,"invisible wall "+i);
     for(let r=0;r<12;r++){
       const gap=n===4?(r===5||r===6):n===5&&(r<2||r>=10);
       for(const x of [0,19])assert.equal(read(symbols._screen+(r+3)*20+x),gap?0:129,"side opening");
     }
     grow(goal);until(over,"level clear");assert.equal(over(),n===5?4:3);
     frames(12);const celebration=w(472)===3;
     if(celebration){frames(8);expectText(4,1,"YOU MADE IT");press("B");expectText(14,0,"TOP 5");}
     // Count the delay from leaving the ranking, including the release frames.
     const clearedAt=M._emulator_get_ticks_f64(e);
     if(celebration)press("B");
     expectText(1,0,n===5?"ALL CLEAR":"LEVEL CLEAR");
     assert(lap()>0&&pb()===lap(),"best time missing");
     times.set(n,pb());expectText(10,1,String(goal+(goal>>3)));
     if(n===1)snap("wormUnlocked");
     assert.deepEqual(walls(),wall);assert.equal(w(506),best,"challenge changed classic best");
     check("playing",1);
     if(n===5){
       frames(180);assert.equal(level(),5);assert.equal(over(),4);
       assert.equal(lap(),times.get(5),"victory charged as play time");
       const phase=w(485);until(()=>w(485)!==phase,"victory animation");
       frames(3);capture("wormVictory");check("playing",1);
       press("A");ready(1);break;
     }
     if(n===2){
       // Stay on the leaderboard longer than the normal level-clear delay.
       press("up");expectText(14,0,"TOP 5");expectText(16,4,"020");frames(180);
       assert.equal(level(),n);assert.equal(over(),3);expectText(14,0,"TOP 5");press("B");
     }else if(n===3){
       press("A");assert.equal(level(),n+1,"A should skip the clear delay");
     }
     until(()=>level()===n+1&&!over(),"advance from map "+n);
     if(n===1||n===4){
       const seconds=(M._emulator_get_ticks_f64(e)-clearedAt)/4194304;
       assert(seconds>1.8&&seconds<3.5,"automatic transition took "+seconds+" seconds");
     }
     assert.equal(paused(),0,"next map should start running");
     press("A");until(paused,"pause next map");assert.equal(level(),n+1);
     // Reselect a fresh board before planning a route from the spawn point.
     if(n===1){leave();enter();press("left");ready(2);locked();}
     else{press("left");ready(n);press("right");ready(n+1);}
   }
   assert.equal(maps.size,5,"repeated layout");leave();enter();
   for(let n=1;n<=5;n++){
     press("right");ready(n);assert.equal(pb(),times.get(n),"reloaded time for map "+n);
   }
   press("up");expectText(10,1,"BEST");snap("wormTimes");press("B");
   press("right");ready(0);
   write(0x4000,2);write(0xbab7,read(0xbab7)^1);write(0x4000,3);
   press("left");ready(5);assert.equal(pb(),0,"corrupt time accepted");
   press("left");ready(4);assert.equal(pb(),times.get(4));press("right");ready(5);press("right");ready(0);
   press("left");ready(5);press("right");ready(0);
   // Put a short worm at the boundary, then let the live game choose
   // the destination and redraw the body. Never write the expected wrap.
   function edge(start,dir,end){
     assert(paused()&&!over());
     for(const i of cells)if(used(i)!==149)write(base+256+i,0);
     const delta=(dir&1)?(start%18<9?-1:1):(start<108?-18:18);
     for(let i=0;i<4;i++){
       const k=start-i*delta;assert(!used(k)&&k>=0&&k<216,"bad starting cell");
       write(base+i,k);write(base+256+k,134);
     }
     write(base+500,4);write(base+501,dir);write(base+502,dir);write(base+510,255);write(base+503,114);
     resume();until(()=>head()!==start||over(),"edge crossing");
     if(end===null){assert.equal(over(),1);assert.equal(head(),start);return;}
     assert.equal(over(),0);assert.equal(head(),end);assert.equal(w(1),start);
     press("A");until(paused,"pause after crossing");
   }
   press("down");expectText(6,2,"NO WALLS");snap("wormOpen");
   resume();until(()=>!state("dirty"),"open board");
   for(let y=2;y<=15;y++)for(let x=0;x<20;x++)
     if(!x||x===19||y===2||y===15)assert.equal(read(symbols._screen+20*y+x),0,"No Walls border");
   frames(6);capture("wormOpenPlay");press("A");until(paused,"pause open board");
   edge(17,0,0);edge(0,2,17);edge(203,1,5);edge(5,3,203);
   press("down");expectText(6,2,"WALLS");edge(17,0,null);
   press("left");ready(5);expectText(6,2,"SIDE DOORS");snap("wormDoors");
   edge(35,0,18);edge(180,2,197);edge(125,0,null);
   press("left");ready(4);edge(108,2,125);edge(107,0,90);edge(17,0,null);
   press("left");ready(3);
   const blocks=walls();press("down");expectText(6,2,"NO WALLS");
   assert.deepEqual(walls(),blocks,"mode must preserve interior");
   edge(125,0,108);check("playing",1);leave();
   console.log("PASS progressive 10-50 fruit maps, locks, automatic advance, Top 5, side doors and four open edges");return;
 }
 if(process.argv.includes("fruit")){
   press("A");bar(5);press("up");press("A");check("nav",14);
   for(const b of ["up","up","down","down","left","right","left","right"])press(b,5);
   check("nav",15);check("playing",1);check("song_mode",1);
   for(let j=0;j<180&&text(6,1,3)!="001";j++)frames(1);
   expectText(6,1,"001");frames(dmg?15:9);capture("fruit");press("A",5);expectText(7,10,"PAUSED");snap("pause");
   press("start");check("playing",0);expectText(4,16,"START:PLAY");expectText(7,10,"PAUSED");
   press("start");check("playing",1);expectText(4,16,"START:STOP");expectText(7,10,"PAUSED");
   press("A",5);frames(265);if(dmg)frames(600);expectText(6,10,"GAME OVER");check("playing",1);press("A",5);press("B");for(let f=0;f<(dmg?480:160)&&state("nav")==15;f++)frames(1);check("nav",14);check("playing",1);frames(65);snap("return");
   console.log("PASS fruit, growth, pause, collision, retry, DJ return during playback");return;
 }
 if(process.argv.includes("dj")){
   press("up");press("A");go("down",6);go("right",4);check("linkmode",4);snap("host");press("B");check("nav",3);press("down");press("A");
   bar(5);press("up");press("A");check("nav",14);
   const from=serial.length;press("start");check("playing",1);
   console.log("Host first bytes",serial.slice(from,from+8));const b=serial.length;frames(120);console.log("Clock bytes over 120 frames",serial.length-b);
   assert(serial.slice(from).includes(0));assert(serial.slice(from).includes(255));
   press("right");press("A");snap("dj");frames(150);check("pattern",1);
   press("down");check("dj_track",1);press("A");frames(dmg?125:30);assert(read(projectAddress+1058)&1);press("start");press("select");press("right");check("linkmode",5);
   const inject=b=>{write(0xff01,b);write(0xff0f,read(0xff0f)|8);frames(3)};
   inject(0);check("playing",1);for(let i=0;i<6;i++)inject(255);frames(9);check("play_step",1);frames(65);check("playing",0);
   console.log("PASS direct host, DJ queue and mute, follower and stop");return;
 }
 if(process.argv.includes("demo")){
   press("A");snap("demo");press("right");press("A");snap("melody");bar(3);snap("arrangement");return;
 }
 check("nav",3);snap("welcome");press("down");press("A");check("nav",4);snap("templates");press("A");finishSetup();check("nav",0);
 snap("rack");press("A");check("nav",5);snap("instrument");go("down",2);press("A");check("tab",12);snap("osc");go("select",2);check("mod_page",1);press("right");snap("mod");go("down",6);press("A");press("down");press("A");press("B");press("B");press("B");
 bar(1);check("nav",7);press("right");press("A");check("staff",1);check("tab",12);check("studio",1);press("B");check("nav",7);press("left");press("down");snap("browser");hold();check("nav",7);press("A");check("nav",0);check("studio",1);check("tab",12);check("staff",0);press("B");check("studio",0);
 bar(2);check("page",1);press("A");assert(read(projectAddress)>0);hold();check("nav",8);press("right");snap("properties");press("B");snap("piano");
 go("right",15);press("right");check("baridx",1);press("A");assert(read(projectAddress+1391)&128);snap("long");
 press("B");check("page",0);
 bar(3);check("page",2);hold();check("nav",10);snap("clips");go("up",3);press("right");press("down");press("right");go("down",3);press("A");snap("playlist");assert.equal(read(projectAddress+1099),1);
 bar(5);check("nav",9);press("down");press("A");check("message",1);check("sound_events",2);press("down");press("A");check("nav",22);press("A");check("message",2);check("sound_events",3);press("B");
 bar(5);go("down",5);press("A");press("up");press("A");finishSetup();check("page",0);press("start");check("playing",1);
 bar(4);check("nav",6);snap("mixer");let v=new Set;for(let i=0;i<90;i++){frames(2);v.add(state("play_step"))}assert(v.size>8);press("start");press("B");check("nav",1);press("B");
 press("up");press("right");press("A");check("page",7);snap("drums");hold();check("nav",11);snap("hits");press("B");press("B");
 press("select");snap("navbar");press("up");press("right");snap("tempo");press("B");
 console.log("PASS menus, template, synth, favorite, piano, note, extension, clips, save/load, drums, running mixer",v.size);
})().catch(err=>{console.error(err);process.exitCode=1;});








