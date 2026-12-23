'use strict';
const $=id=>document.getElementById(id), ctx=document.querySelector('canvas').getContext('2d',{alpha:false});
const storageKey='pocket.daw.v10.rc2', bytes=async url=>new Uint8Array(await (await fetch(url)).arrayBuffer());
let M,e,jp,rom,stock,ac,filter,at=0,last=0,stopped=false,backup='',lsd;
window.emulator={serialCallback(){}};
const statusText=t=>$('msg').textContent=t, notice=t=>$('notice').textContent=t;
function check(ok,msg='Archivo incompatible'){if(!ok)throw Error(msg)}
function sound(){
 if(!ac){ac=new (window.AudioContext||window.webkitAudioContext)();filter=ac.createBiquadFilter();filter.type='highpass';filter.frequency.value=18;filter.connect(ac.destination)}
 if(ac.state!=='running')ac.resume().catch(()=>statusText('Press a control for sound'));
}
function audio(){
 if(!ac||ac.state!=='running')return;
 const samples=M.HEAPU8.subarray(M._get_audio_buffer_ptr(e),M._get_audio_buffer_ptr(e)+2048);
 const buf=ac.createBuffer(2,1024,44100);
 for(let c=0;c<2;c++){let a=buf.getChannelData(c);for(let i=0;i<1024;i++)a[i]=samples[2*i+c]/255}
 const src=ac.createBufferSource();src.buffer=buf;src.connect(filter);
 if(at<ac.currentTime||at>ac.currentTime+.25)at=ac.currentTime+.045;
 src.start(at);at+=buf.duration;
}
function ram(data){
 const f=M._ext_ram_file_data_new(e);
 try{
 const b=new Uint8Array(M.HEAPU8.buffer,M._get_file_data_ptr(f),M._get_file_data_size(f));
 check(b.length===131072,'ROM sin SRAM compatible');
 if(data){check(data.length===b.length);b.set(data);M._emulator_read_ext_ram(e,f)}
 else{M._emulator_write_ext_ram(e,f);return b.slice()}
 }finally{M._file_data_delete(f)}
}
function persist(){
 if(!e)return;
 try{const b=ram();let s='';for(let i=0;i<b.length;i+=8192)s+=String.fromCharCode(...b.subarray(i,i+8192));
 const value=btoa(s);if(value!==backup){localStorage.setItem(storageKey,value);backup=value}}
 catch{statusText('Storage full. Download your SAV')}
}
function boot(bytes,data){
 check(bytes.length===1048576,'Invalid cartridge');
 const ptr=M._malloc(bytes.length);M.HEAPU8.set(bytes,ptr);
 const next=M._emulator_new_simple(ptr,bytes.length,44100,1024);
 check(next,'Error de ROM');
 if(e){M._emulator_delete(e);M._joypad_delete(jp)}
 rom=bytes;e=next;jp=M._joypad_new();M._emulator_set_default_joypad_callback(e,jp);
 if(data)ram(data);
 last=at=0;statusText('Press START to open Pocket DAW');
}
function frame(time){
 if(e&&!stopped&&!document.hidden){
 const target=M._emulator_get_ticks_f64(e)+Math.min(.075,last?(time-last)/1000:1/60)*4194304;
 last=time;
 for(let i=0;i<30;i++){
 const event=M._emulator_run_until_f64(e,target);
 if(event&2)audio();
 if(event&24){stopped=true;statusText('Stopped. Reload the player');break}
 if(event&4)break;
 }
 ctx.putImageData(new ImageData(new Uint8ClampedArray(M.HEAPU8.buffer,M._get_frame_buffer_ptr(e),160*144*4),160,144),0,0);
 }else last=0;
 requestAnimationFrame(frame);
}
const keys={},held=new Set();
function press(k,v){
 if(!e){if(v)launchGame();return;}
 if(v){if(stopped)return;sound();held.add(k)}else held.delete(k);
 M['_set_joyp_'+k](e,+v);keys[k].classList.toggle('pressed',v);
 if(v)statusText('Pocket DAW · Game Boy Color');
}
function release(){for(const k of held)press(k,false)}
for(const btn of document.querySelectorAll('[data-key]')){
 const k=btn.dataset.key;keys[k]=btn;let began=0,up;
 btn.onpointerdown=ev=>{ev.preventDefault();clearTimeout(up);began=performance.now();btn.setPointerCapture(ev.pointerId);press(k,true)};
 btn.onlostpointercapture=btn.onpointercancel=btn.onpointerup=()=>{clearTimeout(up);up=setTimeout(()=>press(k,false),Math.max(0,66-performance.now()+began))};
 btn.oncontextmenu=ev=>ev.preventDefault();
}
