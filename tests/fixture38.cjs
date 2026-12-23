const assert = require("node:assert/strict");
module.exports=function setup38({write,read,symbols,projectAddress,model}){
    write(symbols._song_mode,1);
    write(projectAddress+1056,16);
    for(let i=0;i<32;i++)write(projectAddress+1075+i,0x67);
    const raw=require("fs").readFileSync(require("path").join(__dirname,"..","build","stream-"+model+".bin"));
    assert.equal(raw.length,10240);
    for(let i=0;i<16;i++){
      write(0x4000,5+(i>>3));
      const a=0xa000+640*(i&7);
      assert.equal(raw[640*i],37+i);
      for(let j=0;j<640;j++)write(a+j,raw[640*i+j]);
    }
    for(let i=0;i<2;i++){
      const row=6+i;
      for(let j=0;j<64;j++){
        write(projectAddress+64*row+j,raw[640*i+j]);
        write(projectAddress+512+64*row+j,raw[640*i+64+j]);
      }
      for(let j=0;j<20;j++)write(projectAddress+1119+20*row+j,raw[640*i+128+j]);
      write(0x4000,4);
      for(let j=0;j<272;j++)write(0xa000+272*row+j,raw[640*i+323+j]);
      write(0x4000,3);
      for(let j=0;j<160;j++)write(0xa000+160*row+j,raw[640*i+163+j]);
    }
    write(0x4000,3);
    return function verifyPages(){
      for(let b=5;b<=6;b++){
        write(0x4000,b);
        for(let j=0;j<5120;j++)assert.equal(read(0xa000+j),raw[(b-5)*5120+j],"SRAM overwrite "+b+"/"+j);
      }
      write(0x4000,3);
    };
}
