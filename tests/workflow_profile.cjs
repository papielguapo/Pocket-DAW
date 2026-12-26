// Sample guest PC without changing emulator stepping. Bounds are for W6-W9.
module.exports=function(M,e,state,symbols,rom){
 const halted=new Set();
 for(let i=symbols._main;i<symbols.__divsuchar;i++)if(rom[i]===118&&rom[i+1]===0){halted.add(i);halted.add(i+1)}
 const now=()=>M._emulator_get_ticks_f64(e);
 let hot,buckets,first,last,prev,irq,build,tx,stall,begin;
 function reset(){hot={};buckets={wait:0,poll:0,synth:0,curve:0,controls:0,layout:0,follow:0,audio:0,other:0,transfer:0,bank:0,format:0};first=last=irq=now();prev=state('ticks');build=tx=stall=begin=0;}
 function sample(){
   const t=now(),pc=M._emulator_get_PC(e),tick=state('ticks');
   if(tick!==prev){stall=Math.max(stall,t-irq);prev=tick;irq=t;}
   const copy=(pc>=symbols._draw-75&&pc<symbols._draw)||(pc>=symbols._set_bkg_tiles&&pc<symbols.gsinit)||(pc>=symbols._set_vram_byte&&pc<symbols._memcpy);
   const b=state('bus'), fixed=b===1||pc<0x4000||pc>=symbols._set_vram_byte;
   const inRange=(start,end)=>pc>=start&&pc<end;
   let bucket='other';
   if(fixed&&(inRange(symbols._vsync,symbols._remove_VBL)||halted.has(pc)))bucket='wait';
   else if(fixed&&(inRange(symbols._sample_input,0xc57)||inRange(symbols._joypad,symbols._waitpad)))bucket='poll';
   else if(fixed&&(inRange(0xc57,symbols._bars)||inRange(symbols._retrigger,symbols._clock_read)||inRange(symbols._event_sound,symbols._transport))||!fixed&&[10,12].includes(b))bucket='synth';
   else if(b===31&&inRange(0x5b25,symbols._live_edit===0x1f763a?0x650e:0x6580))bucket='curve';
   else if(b===14&&(inRange(0x4357,0x4850)||inRange(0x4932,0x512d)||inRange(0x5a62,0x5f16)))bucket='controls';
   else if(fixed&&inRange(symbols._set_tile_data,symbols._memcmp))bucket='transfer';
   else if(copy&&fixed)bucket='transfer';
   else if(fixed&&(inRange(symbols._clip_get,symbols._clip_set)||inRange(symbols._source_pat,symbols._retrigger))||
     b===21&&inRange(0x6de5,0x704b)||b===30&&symbols._wave_pro===0x1e7794&&inRange(0x73e0,0x7794))bucket='follow';
   else if(fixed&&(inRange(symbols._sample_input,symbols._source_pat)||inRange(symbols._retrigger,symbols._tile)||inRange(symbols._silence,symbols._transport)||inRange(symbols._draw-0x36f,symbols._draw-75)||inRange(symbols._main,symbols._set_vram_byte))||!fixed&&[10,12].includes(b))bucket='audio';
   else if(fixed&&inRange(symbols._run,symbols._clip_get))bucket='bank';
   else if(fixed&&inRange(symbols._tile,symbols._silence))bucket='format';
   else if(fixed&&inRange(symbols._draw,symbols._drum_edit)||!fixed&&[9,13,16,18,21,22,24,25,26,30,35].includes(b))bucket='layout';
   if(bucket==="synth"){let id=(fixed?0:b)+"-"+(pc>>7<<7).toString(16);hot[id]=(hot[id]||0)+t-last;}
   buckets[bucket]+=t-last;
   if(!begin&&(state("dirty")||copy||state('proedges')))begin=t;
   if(bucket==="transfer")tx+=t-last;else if(begin)build+=t-last;
   last=t;
 }
 function end(label){
   let ms=v=>+(v/4194.304).toFixed(3);
   console.log("PHASE "+JSON.stringify({hot,model:process.argv[2],case:process.argv[3],label,pinned:process.argv.includes('--pinned'),total_ms:ms(now()-first),rack_layout_build_ms:ms(buckets.layout+buckets.format),format_ms:ms(buckets.format),song_follow_sync_ms:ms(buckets.follow),input_and_audio_overhead_ms:ms(buckets.audio+buckets.synth+buckets.wait+buckets.poll),scheduler_other_ms:ms(buckets.audio),bank_dispatch_ms:ms(buckets.bank),other_ms:ms(buckets.other),vram_transfer_ms:ms(buckets.transfer),vblank_wait_ms:ms(buckets.wait),input_poll_ms:ms(buckets.poll),synth_pump_ms:ms(buckets.synth),curve_ms:ms(buckets.curve),controls_ms:ms(buckets.controls),build_ms:ms(build),transfer_ms:ms(tx),remaining_ms:ms(now()-first-build-tx),timer_gap_ms:ms(stall)}));
 }
 return {reset,sample,end}
}
