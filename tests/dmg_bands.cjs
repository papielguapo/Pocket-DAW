// A stable DMG screen must not alternate between white and gray while
// playing. Test the actual background pixels, including the split edges.
const assert=require("assert");
module.exports=function testBands({M,e,press,frames,read,write,state,check,finishSetup,projectAddress,symbols}){
 const all=[],framesPer=process.argv.includes("--long")?128:16;
 const bpm=Number((process.argv.find(s=>s.startsWith("--bpm="))||"--bpm=150").slice(6));
 assert(Number.isInteger(bpm)&&bpm>=40&&bpm<=240);
 press("down");press("A");press("A");finishSetup();
 const addr=projectAddress;
 write(addr+1035,3);write(addr+1048,0);write(addr+1056,1);write(addr+1057,bpm);write(symbols._song_mode,1);
 for(let c=0;c<4;c++)write(addr+1075+8*c,0);
 for(const j of [0,4,8,12])for(let ch=0;ch<3;ch++){
   write(addr+16*ch+j,ch===2?13:37+ch*7);write(addr+512+16*ch+j,4);
 }
 function tap(key,n=1,period=18){
   while(n--){
     M["_set_joyp_"+key](e,1);frames(5);M["_set_joyp_"+key](e,0);frames(period-5);
   }
 }
 function settled(){
   // Allow queued input and full redraws on both hardware speeds. Verify
   // multiple complete LCD frames after the final input, never a single dot.
   for(let i=0,quiet=0;i<420;i++){
     frames(1);
     // A local fader update can leave a deferred envelope or a partial
     // tile transfer even while the full-screen dirty flag is clear.
     if(!state("dirty")&&!state("osc_pending")&&!state("osc_tail")&&
        state("input_read")===state("input_write"))quiet++;else quiet=0;
     if(quiet>=12)return;
   }
   throw new Error("display did not settle");
 }
 function nextVBlank(){
   const target=M._emulator_get_ticks_f64(e)+140448;
   while(M._emulator_get_ticks_f64(e)<target){
     const result=M._emulator_run_until_f64(e,target);
     assert(!(result&24),"CPU stopped");
     if(result&1)return;
   }
   throw new Error("no LCD refresh");
 }
 function snapEnv(id,channel,focus,adsr,playing){
   settled();check("mod_page",4);check("staff",channel);check("focus",focus);check("playing",playing);
   nextVBlank();const rb=(a,n)=>Buffer.from(Array.from({length:n},(_,i)=>read(a+i)));
   const tiles=rb(0x8800,1440),map=Buffer.concat(Array.from({length:15},(_,j)=>rb(0x9820+32*j,20)));
   const at=(x,y)=>map[(y-1)*20+x];
   const chars=(x,y,n)=>Array.from({length:n},(_,j)=>String.fromCharCode(32+at(x+j,y))).join("");
   assert.equal(chars(11,2,8),"ENVELOPE");
   assert.equal(chars(1,2,[3,3,7][channel]),["PU1","PU2","808 PCM"][channel]);
   assert.equal(chars(15,9,2),id==="default"?"OF":"ON");
   assert.equal(at(0,9+focus),30);
   for(let k=0;k<4;k++){
     assert.equal(chars(16,10+k,2),('0'+adsr[k]).slice(-2),id+" ADSR "+k);
     const pos=2+Math.floor(adsr[k]*7/3);
     for(let i=0;i<5;i++)assert.equal(at(10+i,10+k),i<(pos>>3)?217:i===(pos>>3)?208+(pos&7):216);
   }
   for(let y=3;y<=7;y++)for(let x=0;x<20;x++)
     assert.equal(at(x,y),x<2||x>=18?0:128+(y-3)*16+x-2,id+" graphic or margin "+x+"/"+y);
   // Verify all four handles match the current ADSR, not a stale but
   // steady plot. Selected handles have a coloured three-pixel radius.
   const attack=7+2*adsr[0], sustain=34-2*adsr[2];
   const handles=[[attack,3],[attack+6+2*adsr[1],sustain],[119-2*adsr[3],sustain],[124,36]];
   for(const [index,[x,y]] of handles.entries()){
     const radius=focus===index+1?3:2;
     const pixel=(a,b)=>{
       const pos=((b>>3)*16+(a>>3))*16+2*(b&7),bit=128>>(a&7);
       return (tiles[pos]&bit?1:0)+(tiles[pos+1]&bit?2:0);
     };
     assert.equal(pixel(x,y-radius),3,id+" envelope handle "+index+" outline");
     assert.equal(pixel(x,y),radius===3?2:0,id+" envelope handle "+index+" fill");
   }
   const name=channel+"-"+id;
   const ptr=M._get_frame_buffer_ptr(e);

   // Build a mask of editor background pixels from tile bitplanes.
   // Gray pixels in a slider or graph are legitimate. Only classify the
   // palette in an actual color-zero background pixel. Changes anywhere
   // within a settled panel still contribute to the flicker total.
   const mask=new Uint8Array(160*144);
   for(let ty=1;ty<18;ty++)for(let tx=0;tx<20;tx++){
     const code=read(0x9800+ty*32+tx),start=0x9000+(code<128?code:code-256)*16;
     for(let k=0;k<8;k++){
       const low=read(start+k*2),high=read(start+k*2+1);
       for(let bit=0;bit<8;bit++){
         const value=(low|high)&(128>>bit);
         if(!value)mask[(8*ty+k)*160+8*tx+bit]=1;
       }
     }
   }
   let previous;
   for(let frame=0;frame<framesPer;frame++){
     nextVBlank();
     const cur=Buffer.from(M.HEAPU8.subarray(ptr,ptr+160*144*4));
     let header=0,body=0,footer=0,changed=0;
     for(let i=160*8;i<160*144;i++){
       const y=Math.floor(i/160),v=cur[4*i];
       if(previous&&previous[4*i]!==v)changed++;
       if(!mask[i])continue;
       if(y<16){if(v!==170)header++;}
       else if(y>=128){if(v!==170)footer++;}
       else if(v!==255)body++;
     }
     if(header||body||footer){
       const diff=[];for(let i=8*160;i<160*144;i++)if(mask[i]&&cur[4*i]!==((i<2560||i>=20480)?170:255))diff.push(i);
       console.log("split",name,frame,diff.length,diff[0],diff.at(-1));
     }
     all.push({name,header,body,footer,changed,pcm:playing&&read(symbols._pcm_active+2)});
     previous=cur;
   }
   assert(tiles.equals(rb(0x8800,1440)),name+" unstable graph");
   assert(map.equals(Buffer.concat(Array.from({length:15},(_,j)=>rb(0x9820+32*j,20)))),name+" unstable rows");
 }
 for(let ch=0;ch<3;ch++){
   if(ch)press("down");
   press("left");check("tab",12);press("select");
   snapEnv("default",ch,0,[0,3,10,3],0);
   tap("down");tap("left");snapEnv("attack15",ch,1,[15,3,10,3],0);
   tap("down");tap("left",3);snapEnv("decay0",ch,2,[15,0,10,3],0);
   tap("down");tap("right",5);snapEnv("sustain15",ch,3,[15,0,15,3],0);
   press("start");snapEnv("play15",ch,3,[15,0,15,3],1);
   tap("right");snapEnv("play0",ch,3,[15,0,0,3],1);
   tap("left");snapEnv("live15",ch,3,[15,0,15,3],1);
   tap("down");tap("right",4);snapEnv("release7",ch,4,[15,0,15,7],1);
   tap("down",2);tap("right",3);snapEnv("attack2",ch,1,[2,0,15,7],1);
   tap("down");tap("right",3);snapEnv("decay3",ch,2,[2,3,15,7],1);
   press("start");snapEnv("stop",ch,2,[2,3,15,7],0);
   press("B");press("B");check("nav",0);
 }

 const counts={};
 for(const k of ["header","body","footer","changed","pcm"])counts[k]=all.filter(o=>o[k]).length;
 console.log(JSON.stringify({bpm,frames:all.length,...counts}));
 assert.equal(all.length,33*framesPer);
 assert(counts.pcm>15*framesPer,"not enough live PCM frames");
 assert.equal(counts.header+counts.body+counts.footer+counts.changed,0,"unstable DMG palette");
 console.log("PASS DMG bands over",all.length,"frames in 33 editor states at",bpm,"BPM");
};
