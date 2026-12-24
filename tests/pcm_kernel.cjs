// Exercise the actual SM83 routines with known inputs. Only the test
// process's ROM buffer changes. No song, kit or cartridge file is written.
const path = require("path"), fs = require("fs"), assert = require("assert");
module.exports = function prepare(root, rom, symbols, decode) {
  const listing = fs.readFileSync(path.join(root,"build/main.lst"), "utf8");
  function offset(name) {
    const m=listing.match(new RegExp("^\\s*([0-9A-Fa-f]{6,8})\\s+\\d+ _"+name+":", "m"));
    assert(m, "Rebuild main.o and main.lst to run PCM tests");
    return parseInt(m[1],16);
  }
  const addr = name => symbols._pcm_tick - offset("pcm_tick") + offset(name);
  // Start the probe with interrupts disabled. Direct writes use WRAM only.
  rom.set([0xc3,0x50,0x01],0x100);
  if (!decode) {
    const mix=addr("pcm_mix");
    rom.set([0xf3,0x31,0xfc,0xdf,0xaf,0xe0,0x1a,0xcd,mix&255,mix>>8,0x18,0xfb],0x150);
    return (read,write,frames) => {
      const start=symbols._pcm_blocks;
      const sum=(v,k)=>Math.max(0,Math.min(15,v.reduce((r,x)=>r+((x>>k)&15),-24)));
      for(let j=0;j<64;j++){
        const pack=Array.from({length:64},(_,i)=>j<16?j*17:(j*73+i*17+i*j*5)&255);
        pack.forEach((v,i)=>write(start+i,v));
        frames(1);
        for(let i=0;i<16;i++){
          const v=[pack[i],pack[16+i],pack[32+i],pack[48+i]];
          assert.equal(read(0xff30+i),sum(v,4)*16+sum(v,0),"mix "+j+" byte "+i);
        }
      }
      console.log("PASS 1024 PCM mix bytes, centering and saturation");
    };
  }
  const fn=addr("pcm_decode");
  const cases=Array.from({length:64},(_,i)=>({
    pos:i%3===0?0:3, step:[128,242,256,304,512,1024,65,161][i>>1&7],
    frac:(i*17)&255, size:[5,27,73,137][i>>4], rev:i&1
  }));
  // Check either side of the forward block shortcut, including odd nibbles.
  for(const step of [1023,1024])for(const size of [66,67])
    cases.push({pos:3,step,frac:255,size,rev:0});
  const src=Array.from({length:160},(_,i)=>(i*31+73)%256);
  const lut=Array.from({length:16},(_,i)=>i===8?8:Math.min(15,Math.round((i+1)*.86)));
  let pc=0x150;
  rom[pc++]=0xf3;
  for(const i of cases.keys()){
    // The test supplies each stack frame including all SDCC ABI arguments.
    const sp=0xc100+16*i;
    rom.set([0x31,sp&255,sp>>8,0xcd,fn&255,fn>>8],pc);
    pc+=6;
  }
  rom.set([0x18,0xfe],pc);
  assert(pc+2<=fn&&fn<0x4000);
  return (read,write,frames) => {
    src.forEach((v,i)=>write(0xc600+i,v));
    lut.forEach((v,i)=>write(0xc6f8+i,v));
    for(const [i,t] of cases.entries()){
      const sp=0xc100+16*i,base=t.rev?0xc600+t.size-1:0xc600;
      const args=[base,0xc800+i*16,0xc6f8,t.size,t.pos,t.step,t.frac+256*t.rev];
      for(const [j,v] of args.entries()){
        write(sp+j*2,v&255);write(sp+j*2+1,v>>8);
      }
    }
    frames(18);
    for(const [i,t] of cases.entries())for(let x=0;x<16;x++){
      const pos=t.pos+((x*t.step+t.frac)>>8);
      const sample=k=>{
        const i=((x*t.step+t.frac)>>7)+2*t.pos+k;
        if(i>=2*t.size)return 8;
        const j=t.rev?2*t.size-1-i:i;
        return lut[(src[j>>1]>>(j&1?0:4))&15];
      };
      assert.equal(read(0xc800+i*16+x),sample(0)*16+sample(1),"decode "+i+" byte "+x);
    }
    console.log("PASS "+cases.length*16+" PCM decode bytes, reverse, short tails and fractional strides");
  };
};
