'use strict';
const $=id=>document.getElementById(id), ctx=document.querySelector('canvas').getContext('2d',{alpha:false});
const storageKey='pocket.v9.ram', bytes=async url=>new Uint8Array(await (await fetch(url)).arrayBuffer());
let M,e,jp,rom,stock,ac,filter,at=0,last=0,stopped=false,backup='',lsd;
window.emulator={serialCallback(){}};
const statusText=t=>$('msg').textContent=t, notice=t=>$('notice').textContent=t;
function check(ok,msg='Archivo incompatible'){if(!ok)throw Error(msg)}
function sound(){
 if(!ac){ac=new (window.AudioContext||window.webkitAudioContext)();filter=ac.createBiquadFilter();filter.type='highpass';filter.frequency.value=18;filter.connect(ac.destination)}
 if(ac.state!=='running')ac.resume().catch(()=>statusText('Toca otro control para activar el sonido'));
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
 catch{statusText('Sin almacenamiento local · Descarga tu .sav')}
}
// Both layouts use bank 12. Writing to the wrong table can overwrite code.
function thumbnailBase(bytes){
 const tag=String.fromCharCode(...bytes.subarray(0x21ff0,0x21ff8));
 const offset=tag==='PDWAVE11'?0x2400:tag==='PDWAVE12'?0x36e0:0;
 check([262144,524288].includes(bytes.length)&&offset&&
       String.fromCharCode(...bytes.subarray(32768,32776))==='PDAW0301','Elige la ROM de Pocket DAW 2.0');
 return 12*16384+offset;
}
function boot(bytes,data){
 thumbnailBase(bytes);
 const ptr=M._malloc(bytes.length);M.HEAPU8.set(bytes,ptr);
 const next=M._emulator_new_simple(ptr,bytes.length,44100,1024);
 check(next,'Error de ROM');
 if(e){M._emulator_delete(e);M._joypad_delete(jp)}
 rom=bytes;e=next;jp=M._joypad_new();M._emulator_set_default_joypad_callback(e,jp);
 if(data)ram(data);
 last=at=0;statusText('Pulsa START · Select abre el menú');
}
function frame(time){
 if(e&&!stopped&&!$('panel').open&&!document.hidden){
 const target=M._emulator_get_ticks_f64(e)+Math.min(.075,last?(time-last)/1000:1/60)*4194304;
 last=time;
 for(let i=0;i<30;i++){
 const event=M._emulator_run_until_f64(e,target);
 if(event&2)audio();
 if(event&24){stopped=true;statusText('ROM detenida · Abre Proyectos');break}
 if(event&4)break;
 }
 ctx.putImageData(new ImageData(new Uint8ClampedArray(M.HEAPU8.buffer,M._get_frame_buffer_ptr(e),160*144*4),160,144),0,0);
 }else last=0;
 requestAnimationFrame(frame);
}
const keys={},held=new Set();
function press(k,v){
 if(!e)return;
 if(v){sound();held.add(k)}else held.delete(k);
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
const keyboard={ArrowUp:'up',ArrowDown:'down',ArrowLeft:'left',ArrowRight:'right',KeyX:'A',KeyZ:'B',ShiftRight:'select',ShiftLeft:'select',Enter:'start'};
for(const ev of ['keydown','keyup'])addEventListener(ev,a=>{const k=keyboard[a.code];if(k&&!$('panel').open&&!a.repeat){a.preventDefault();press(k,ev==='keydown')}});
addEventListener('blur',release);addEventListener('pagehide',persist);
document.addEventListener('visibilitychange',()=>{release();if(document.hidden)persist();last=0});
setInterval(()=>{if(e&&M._emulator_was_ext_ram_updated(e))persist()},3500);
function download(name,b){
 const a=document.createElement('a'),url=URL.createObjectURL(new Blob([b],{type:'application/octet-stream'}));
 a.download=name;a.href=url;document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),60000);
}
function action(id,fn){$(id).onclick=async()=>{try{notice('');await fn()}catch(err){notice(err.message)}}}
function file(id,fn){$(id).onchange=async ev=>{try{
 const f=ev.target.files[0];if(!f)return;check(f.size<=16000000,'Máximo 16 MB');notice('');await fn(new Uint8Array(await f.arrayBuffer()))
 }catch(err){notice(err.message)}finally{ev.target.value=''}}}
function offsets(i){const b=8192*(i<7?i+5:i-2);return i<7?[1152*i,8192*(1+(i>>2))+2048*(i%4),b]:[b+4864,b+6016,b+2432]}
function hash(p){let v=0x1234;for(const x of p)v=(((v<<1)|(v>>15))^x)&65535;return v}
function sum(p){return hash(p.slice(8,1151))^hash(p.slice(1151,2435))^hash(p.slice(2435))}
function validate(p){check(p.length===4749&&p[0]===80&&p[1]===68&&p[2]===65&&p[3]===9&&sum(p)===p[4]+256*p[5]&&p[1064]>0&&p[1064]<=16&&p[1065]>=40&&p[1065]<=240,'Proyecto v9 vacío o incompatible');return p}
function extract(s,i){
 const [a,b,c]=offsets(i),p=new Uint8Array(4749);
 p.set(s.subarray(a,a+1151));p.set(s.subarray(b,b+1284),1151);p.set(s.subarray(c,c+2314),2435);return validate(p)
}
function projectName(p){return String.fromCharCode(...p.slice(1115,1126)).split('\0')[0].replace(/[^a-z0-9 -]/ig,'').trim()||'Pocket'}
function slots(i=0){
 const s=ram();$('slot').replaceChildren();
 for(let n=0;n<17;n++){let label='Disponible';try{let p=extract(s,n);label=projectName(p)+' · '+p[1065]+' BPM'}catch{if(s[offsets(n)[0]]===80)label='Revisar formato'}
 $('slot').add(new Option(String(n+1).padStart(2,'0')+'   '+label,n))}
 $('slot').selectedIndex=i;
}
function replace(p){
 validate(p);const i=$('slot').selectedIndex,s=ram(),[a,b,c]=offsets(i);
 if(!confirm('¿Introducir '+projectName(p)+' en la ranura '+(i+1)+' y reiniciar? Se sustituye su contenido y se perderán cambios sin guardar.'))return;
 s.set(p.slice(0,1151),a);s.set(p.slice(1151,2435),b);s.set(p.slice(2435),c);
 s[122880]=81;s[122881]=i;s[122940+i]=p[4748]+1;
 boot(rom,s);persist();slots(i);notice('Proyecto cargado. Cierra y elige Continue.');
}
for(const [id,panel,name] of [['files','projects','Proyectos'],['samples','kit','Samples'],['help','guide','Guía rápida']]){
 action(id,()=>{if(!e&&id!=='help')return;release();persist();for(const k of ['projects','kit','guide'])$(k).hidden=k!==panel;
 $('heading').textContent=name;if(id==='files')slots();$('panel').showModal()})
}
action('pause',()=>{sound();stopped=!stopped;$('pause').textContent=stopped?'▶':'Ⅱ';statusText(stopped?'Pausa':'En marcha')});
action('close',()=>{$('panel').close();last=0});
action('save',()=>download('Pocket-DAW.sav',ram()));
file('load',s=>{check(s.length===131072&&Array.from({length:17},(_,i)=>offsets(i)[0]).some(a=>String.fromCharCode(...s.slice(a,a+3))==='PDA'),'Elige un .sav de Pocket DAW con canciones');
 if(confirm('¿Sustituir la memoria local y reiniciar? Guarda una copia antes.')){boot(rom,s);persist();slots();notice('Guardado cargado.')}})
file('rom',b=>{if(confirm('¿Reiniciar con esta ROM? Solo se conservará lo guardado.')){boot(b,ram());notice('ROM local abierta.')}})
action('stock',()=>{if(confirm('¿Volver a la ROM pública? Se perderán cambios sin guardar.'))boot(stock.slice(),ram())});
action('out',()=>{const p=extract(ram(),$('slot').selectedIndex);download(projectName(p)+'.pdaw',p)});
file('song',replace);action('downloadRom',()=>download('Pocket-DAW.gb',rom));
file('wav',async b=>{
 sound();const data=await ac.decodeAudioData(b.buffer),a=data.getChannelData(0),idx=$('sound').selectedIndex;
 let l=0,r=a.length-1,peak=0;for(const v of a)peak=Math.max(peak,Math.abs(v));check(peak>.0001,'Audio vacío');
 while(l<r&&Math.abs(a[l])<peak*.008)l++;while(r>l&&Math.abs(a[r])<peak*.008)r--;
 const next=rom.slice(),view=new DataView(next.buffer),table=thumbnailBase(next);
 const caps=[3648,384,224,416,320,768,3072];
 check(idx>=0&&idx<caps.length);
 for(let d=0;d<2;d++){
 const entry=32776+6*(idx+d*7),base=32768+view.getUint16(entry,true),cap=view.getUint16(entry+4,true),ratio=data.sampleRate/(4096>>d);
 const expected=33280+(d?caps.reduce((a,b)=>a+b,0):0)+caps.slice(0,idx).reduce((a,b)=>a+(b>>d),0);
 check(base===expected&&cap===(caps[idx]>>d));
 const n=Math.max(1,Math.min(cap,Math.ceil((r-l+1)/(2*ratio))));
 if(!d&&!confirm('¿Parchear '+(n/2048).toFixed(2)+' s y reiniciar la ROM? Guarda tu trabajo antes.'))return;
 next.fill(136,base,base+cap);view.setUint16(entry+2,n,true);
 for(let j=0;j<2*n;j++){let v=0,i=l+Math.floor(j*ratio),end=Math.min(r+1,l+Math.floor((j+1)*ratio)),len=end-i;
 for(;i<end;i++)v+=a[i];const t=len>0?Math.round(v*7/(peak*len))+8:8;
 if(j%2)next[base+(j>>1)]|=t;else next[base+(j>>1)]=t<<4}
 // Mobile patches variant 0. The startup cue has no thumbnail.
 if(!d&&idx!==6)for(let j=0;j<16;j++)next[table+idx*208+j]=next[base+Math.floor(j*Math.min(n,96)/16)]>>4;
 }
 next[334]=next[335]=0;view.setUint16(334,next.reduce((v,x)=>v+x,0)&65535);boot(next,ram());notice('Listo. Descarga el .gb para conservar el cambio.');
});
(async()=>{
 try{
 [M,stock]=await Promise.all([Binjgb({wasmBinary:await bytes('binjgb.wasm')}),bytes('pocket-daw.gb')]);
 let data;try{const saved=localStorage.getItem(storageKey);if(saved)data=Uint8Array.from(atob(saved),c=>c.charCodeAt(0))}catch{}
 boot(stock.slice(),data);requestAnimationFrame(frame);
 if('serviceWorker' in navigator)navigator.serviceWorker.register('./sw.js').catch(()=>statusText('Modo en línea'));
 }catch(err){statusText('Error de inicio · '+err.message)}
})();
action('mid',()=>{
 const p=extract(ram(),$('slot').selectedIndex),events=[];
 const form=[];
 for(let i=0;i<p[1064];i++)for(let r=0;r<=(p[2483+i]>>6);r++)form.push(i);
 for(let pos=0;pos<form.length;pos++)for(let ch=0;ch<4;ch++){
 const bar=form[pos];
 const pair=p[1083+8*ch+(bar>>1)],id=bar%2?pair&15:pair>>4;if(id>7)continue;
 for(let t=0;t<16;t++){
 const tick=(pos*16+t)*120,i=id*64+ch*16+t;
 const note=(start,chan,pitch,len)=>events.push([start,144+chan,pitch,100],[start+len,128+chan,pitch,0]);
 if(p[8+i])note(tick,ch,p[8+i]+23,120*Math.min(16-t,1+(p[520+i]&15)));
 if(ch!==3)continue;
 for(let k=0;k<10;k++){
 if(!(p[520+id*40+k*4+(t>>2)]&(16<<(t&3))))continue;
 const mod=p[1151+id*160+k*16+t],count=1+(mod>>6);
 for(let j=0;j<count;j++)note(tick+j*120/count,k?9:4,k?[36,38,42,39,45,49,44,40,46,57][k]:23+((mod&63)||25),Math.floor(90/count))
 }
 }}
 const tempo=Math.round(6e7/p[1065]),body=[0,255,81,3,tempo>>16,tempo>>8,tempo];let last=0;
 function delta(v){let seq=[v&127];while(v>>=7)seq.unshift(128|(v&127));body.push(...seq)}
 for(const [t,b,c,d] of events.sort((x,y)=>x[0]-y[0]||x[1]-y[1])){delta(t-last);last=t;body.push(b,c,d)}
 delta(form.length*1920-last);body.push(255,47,0);
 download(projectName(p)+'.mid',new Uint8Array([77,84,104,100,0,0,0,6,0,0,0,1,1,224,77,84,114,107,0,body.length>>16,body.length>>8,body.length,...body]));
});
function lName(b,pos){return String.fromCharCode(...b.slice(pos,pos+8)).replace(/[^A-Z0-9 ]/gi,'').trim()||'LSDJ'}
file('lsd',b=>{
 const sel=$('entry');sel.replaceChildren();$('lsdSongs').hidden=true;
 if(b.length===131072){
 check(b[0x813e]===106&&b[0x813f]===107,'SAV de LSDj no reconocido');
 sel.add(new Option('WORK RAM',-1));for(let i=0;i<32;i++)if(b.subarray(0x8141,0x8200).includes(i))sel.add(new Option((i+1)+' · '+lName(b,0x8000+i*8),i));
 }else{check(b.length>=521&&b.length<100000&&(b.length-9)%512===0);sel.add(new Option(lName(b,0),-2))}
 lsd=b;$('lsdSongs').hidden=false;
});
action('convert',()=>{
 const id=Number($('entry').value),b=lsd,p=new Uint8Array(4749),s=new Uint8Array(32768);
 let size=0;
 if(id===-1){s.set(b.slice(0,32768));size=s.length}
 else{
 let block=id===-2?0:b.subarray(0x8141,0x8200).indexOf(id);const seen=new Set();
 for(;;){
 check(block>=0&&block<191&&!seen.has(block)&&(id<0||b[0x8141+block]===id));seen.add(block);
 let i=(id===-2?9:0x8200)+512*block,end=i+512,next=0;check(end<=b.length);
 while(i<end){
 let v=b[i++],n=1;
 if(v===192||v===224){
 check(i<end);const tag=b[i++];
 if(tag!==v){if(v===224&&tag!==240&&tag!==241){next=tag;break}
 check(i<end);n=b[i++];if(v===224){n*=16;v=0}else v=tag}
 }
 check(size+n<=32768);s.fill(v,size,size+n);size+=n;
 }
 if(next===255)break;check(next>0);block=id===-2?block+1:next-1;
 }
 }
 check(size===32768&&s[0x3e80]===114&&s[0x3e81]===98);
 p.set([80,68,65,9,0,0,119,4]);p[1065]=s[0x3fb4]<40?240:Math.min(240,s[0x3fb4]);
 p.fill(255,1083,1115);p.set(new TextEncoder().encode(id===-1?'LSDJ WORK':lName(b,id===-2?0:0x8000+8*id)),1115);
 p.fill(15,4611,4624);p[4748]=15;
 for(let i=0;i<16;i++)p[1067+i]=34*Math.min(i,15-i);
 let notes=0;const signed=n=>n>127?n-256:n;
 for(let ch=0;ch<4;ch++){
 p.set([11,ch===1?1:2,3,0],1032+4*ch);
 let n=0;
 for(let r=0;r<256&&n<8;r++){
 const chain=s[0x1290+4*r+ch];if(chain>=128)continue;
 for(let j=0;j<16&&n<8;j++){
 const ix=chain*16+j,phrase=s[0x2080+ix];if(phrase===255)break;
 const a=1083+8*ch+(n>>1);p[a]=n%2?(p[a]&240)+n:n*16+15;p[1048+n]=n;
 for(let t=0;t<16;t++){
 const addr=16*phrase+t,v=s[addr];if(!v||v>=128)continue;
 let x=v+12+signed(s[0x2880+ix])+signed(s[0x3fb5]);while(x>96)x-=12;while(x<(ch<2?13:1))x+=12;
 const at=n*64+ch*16+t;p[8+at]=x;notes++;
 let len=1;while(ch!==3&&len<4&&len+t<16&&!s[addr+len])len++;p[520+at]=len-1;
 }n++
 }}
 p[1064]=Math.max(p[1064],n)
 }
 check(notes,'Sin notas en las primeras ocho frases');const h=sum(p);p[4]=h;p[5]=h>>8;replace(p)
});
