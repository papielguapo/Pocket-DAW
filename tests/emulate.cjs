/* Headless tests against the locally installed GB Studio binjgb WASM core. */
const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert');
const root=path.resolve(__dirname,'..');
const config=JSON.parse(fs.readFileSync(path.join(root,'tools/local.json'),'utf8').replace(/^\uFEFF/,''));
if(!config.binjgb)throw Error('Set binjgb in tools/local.json to a directory with binjgb.js and binjgb.wasm');
vm.runInThisContext(fs.readFileSync(path.join(config.binjgb,'binjgb.js'),'utf8'));
(async()=>{
 const M=await Binjgb({wasmBinary:fs.readFileSync(path.join(config.binjgb,'binjgb.wasm'))});
 const rom=fs.readFileSync(path.join(root,'build/pocket-daw.gb'));
 const dmg=process.argv[2]==='dmg';
 if(dmg){rom[0x143]=0;let h=0;for(let a=0x134;a<0x14d;a++)h=(h-rom[a]-1)&255;rom[0x14d]=h;rom[0x14e]=rom[0x14f]=0;let sum=rom.reduce((a,b)=>a+b,0)&65535;rom.writeUInt16BE(sum,0x14e);}
 const p=M._malloc(rom.length);M.HEAPU8.set(rom,p);
 const e=M._emulator_new_simple(p,rom.length,44100,2048);assert(e,'Emulator creation');
 const joypad=M._joypad_new();M._emulator_set_default_joypad_callback(e,joypad);
 const symbols=Object.fromEntries([...fs.readFileSync(path.join(root,'build/pocket-daw.noi'),'utf8').matchAll(/^DEF (\S+) (0x[0-9A-Fa-f]+)$/gm)].map(m=>[m[1],Number(m[2])]));
 const read=a=>{
   if(a>=0x8000&&a<0xA000){let bank=M._emulator_read_mem(e,0xFF4F)&1;M._emulator_write_mem(e,0xFF4F,0);let value=M._emulator_read_mem(e,a);M._emulator_write_mem(e,0xFF4F,bank);return value;}
   return M._emulator_read_mem(e,a);
 };
 function frames(n){for(let i=0;i<n;i++){let target=M._emulator_get_ticks_f64(e)+70224;let guard=0;while(M._emulator_get_ticks_f64(e)<target){let result=M._emulator_run_until_f64(e,target);assert(!(result&24),'Emulator stopped at PC '+M._emulator_get_PC(e).toString(16));if(++guard>100)throw Error('Emulator stalled');}}}
 function press(button,n=12){M['_set_joyp_'+button](e,1);frames(n);M['_set_joyp_'+button](e,0);frames(55);}
 function combo(buttons){buttons.forEach(b=>M['_set_joyp_'+b](e,1));frames(12);buttons.forEach(b=>M['_set_joyp_'+b](e,0));frames(24);}
 function readable(){let guard=0;while((read(0xFF41)&3)===3){M._emulator_run_until_f64(e,M._emulator_get_ticks_f64(e)+64);assert(++guard<100,'VRAM wait');}}
 function text(x,y,n){readable();return Array.from({length:n},(_,i)=>String.fromCharCode(read(0x9800+y*32+x+i)+32)).join('');}
 function expectText(x,y,expected){for(let i=0;i<150;i++){if(text(x,y,expected.length)===expected)return;frames(3);}assert.equal(text(x,y,expected.length),expected);}
 function capture(name){let ptr=M._get_frame_buffer_ptr(e),size=M._get_frame_buffer_size(e);fs.writeFileSync(path.join(root,'previews',name+(dmg?'-dmg':'')+'.rgba'),M.HEAPU8.slice(ptr,ptr+size));}
 const projectAddress=symbols._project;
 function state(name){return read(symbols['_'+name]);}
 function back(){press('B');expectText(0,1,'CHANNEL RACK');}
 function checksum(data){let sum=0x1234;for(const value of data)sum=(((sum<<1)|(sum>>>15))^value)&65535;return sum;}
 frames(90);capture("emulated-start");press("start");frames(100);expectText(0,0,'POCKET DAW');expectText(0,1,'CHANNEL RACK');
 expectText(2,4,'PU1');expectText(2,7,'PU2');expectText(2,10,'WAV');expectText(2,13,'NOI');capture('emulated-rack');
 // The first WAV choice is the named 808. Selecting it opens the piano directly.
 press('down');press('down');press('A');expectText(3,4,'808 BASS');press('start');assert.equal(state('playing'),1);press('start');assert.equal(state('playing'),0,'Transport works while choosing a sound');capture('emulated-browser');
 press('A');expectText(0,1,'PIANO ROLL');expectText(0,3,'808');capture('emulated-piano');
 assert.equal(read(projectAddress+1024+2*4+3),3,'WAV channel selects the actual PCM 808');
 press('up');press('A');combo(['B','up']);
 assert.equal(read(projectAddress+512+2*16),5,'The 808 note must support editable length');
 const painted=state('floor_note')+11-state('row');combo(['A','right']);
 assert.equal(read(projectAddress+2*16+1),painted,'Holding A and moving paints notes');
 back();
 press('up');press('up');press('B');capture('emulated-keys');
 const before=state('floor_note');
 for(let i=0;i<7;i++)press('up');
 assert.equal(state('floor_note'),before+2);
 combo(['select','down']);assert.equal(state('floor_note'),before-10);
 combo(['B','select']);capture('emulated-tools');press('B');
 function tool(n){combo(['B','select']);for(let i=0;i<n;i++)press('down');press('A');}
 tool(2);press('right');press('A');tool(5);press('right');press('up');capture('emulated-phrase');press('A');
 assert.equal(read(projectAddress),0);assert.equal(read(projectAddress+2),26);
 tool(0);assert.equal(read(projectAddress),25);assert.equal(read(projectAddress+2),27);
 tool(1);assert.equal(read(projectAddress+2),26);tool(0);
 tool(8);press('down');press('A');assert.equal(state('pattern'),1);assert.equal(read(projectAddress+64),25);
 tool(0);combo(['B','left']);back();press('down');press('down');
 // Native PU1/PU2 and NOI each expose named preset choices.
 press('up');press('up');press('A');expectText(3,4,'BASS');press('down');press('down');press('A');
 expectText(0,1,'PIANO ROLL');assert.equal(read(projectAddress+1024+1),1,'PLUCK changes the pulse duty');back();
 press('down');press('A');press('down');press('down');press('down');press('A');
 assert.equal(read(projectAddress+1024+4),10,'SOFT is applied to PU2');back();
 press('down');press('down');press('A');expectText(3,4,'CLOSED HAT');press('A');
 assert.equal(read(projectAddress+1024+3*4+2),1,'NOI hat uses a short envelope');back();
 // Real wave editor, with point changes and the native hardware wave output.
 press('up');press('A');for(let i=0;i<6;i++)press('down');expectText(3,4,'DRAW YOUR WAVE');press('A');
 expectText(0,1,'DRAW WAVE');press('up');assert.equal(read(projectAddress+1059),0x10,'First user wave point is edited');
 M._set_joyp_A(e,1);frames(6);assert(read(0xFF26)&4,'Custom waveform must activate the native wave channel');M._set_joyp_A(e,0);frames(55);capture('emulated-wave');back();
 // Sound settings are still available through the named browser action.
 press('A');press('up');press('A');expectText(0,1,'SOUND SETTINGS');capture('emulated-instruments');back();
 press('select');expectText(0,1,'SONG ARRANGE');capture('emulated-song');combo(['B','A']);assert.equal(read(projectAddress+1075+16)>>4,15);press('A');assert.equal(read(projectAddress+1075+16)>>4,0);
 press('select');expectText(0,1,'PROJECT');capture('emulated-project');
 press('down');press('A');expectText(0,15,'SAVED');
 press('A');capture('emulated-confirm');press('B');
 combo(['B','select']);press('up');press('up');press('A');capture('emulated-name');press('B');
 M._emulator_write_mem(e,0,10);assert.equal(read(0xA003),4);assert.equal(read(0xA008+1059),0x10,'Custom wave is stored in the song slot');M._emulator_write_mem(e,0,0);
 press('down');press('A');expectText(0,15,'LOADED');assert.equal(read(projectAddress+1059),0x10);
 press('up');press('up');press('right');press('down');press('A');expectText(0,15,'SAVED');
 M._emulator_write_mem(e,0,10);assert.equal(read(0xA000+1152),80);M._emulator_write_mem(e,0,0);
 // Import a genuine previous-version payload into slot 3; opening it must preserve notes.
 const legacy=Uint8Array.from({length:1059},(_,i)=>read(projectAddress+i));legacy[1035]=0;
 const sum=checksum(legacy),base=0xA000+2*1152,head=[80,68,65,2,sum&255,sum>>>8,1059&255,1059>>>8];
 M._emulator_write_mem(e,0,10);head.forEach((v,i)=>M._emulator_write_mem(e,base+i,v));legacy.forEach((v,i)=>M._emulator_write_mem(e,base+8+i,v));M._emulator_write_mem(e,0,0);
 press('up');press('right');press('down');press('down');press('A');expectText(0,15,'LOADED');
 assert.equal(read(projectAddress+2*16+1),painted,'Old songs retain their notes');assert.equal(read(projectAddress+1059),0,'Old songs initialize the new waveform field');
 // A checksum-valid but out-of-range pattern must be rejected without losing the current song.
 legacy[1040]=8;const badSum=checksum(legacy);
 M._emulator_write_mem(e,0,10);M._emulator_write_mem(e,base+4,badSum&255);M._emulator_write_mem(e,base+5,badSum>>>8);legacy.forEach((v,i)=>M._emulator_write_mem(e,base+8+i,v));M._emulator_write_mem(e,0,0);
 press('A');expectText(0,15,'EMPTY / INVALID SLOT');assert.equal(read(projectAddress+2*16+1),painted,'Rejected loads preserve the current song');

 // Trap preset routes the 808 to WAV and exercises the software PCM mixer.
 for(let i=0;i<3;i++)press('down');combo(['B','A']);press('down');press('A');expectText(4,2,'140');
 assert.equal(read(projectAddress+1024+2*4+3),3,'The trap 808 belongs to WAV');
 press('select');press('start');expectText(15,0,'PLAY');
 let active=false,logicalSteps=new Set();const tickStart=read(symbols._ticks)|(read(symbols._ticks+1)<<8);
 for(let i=0;i<120;i++){frames(1);logicalSteps.add(read(symbols._play_step));if(read(0xFF26)&15)active=true;}
 const tickDelta=((read(symbols._ticks)|(read(symbols._ticks+1)<<8))-tickStart)&65535;
 assert(active);assert(logicalSteps.size>=8);assert(tickDelta>=450&&tickDelta<=600,'PCM must preserve musical timing');
 const audio=M.HEAPU8.slice(M._get_audio_buffer_ptr(e),M._get_audio_buffer_ptr(e)+M._get_audio_buffer_capacity(e));
 assert(Math.max(...audio)-Math.min(...audio)>10,'The trap kit must produce audio');
 press('start');expectText(15,0,'STOP');assert.equal(read(0xFF26)&15,0);
 console.log('PASS v0.3: four channel windows, named presets, WAV 808, direct piano, painting, lengths, wave editor, hardware audition, waveform save/load, old song migration, two slots, trap PCM and timer.');
 M._joypad_delete(joypad);M._emulator_delete(e);
 
 console.log(dmg?'DMG path tested by clearing the CGB flag in an in-memory ROM copy.':'CGB path tested from the original dual-compatible ROM.');
 console.log('Physical hardware and listening tests remain.');
})().catch(err=>{console.error(err);process.exitCode=1;});

