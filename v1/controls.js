const preview=new Image(),player=$('player'),audioEl=$('audio'),tracks=[...document.querySelectorAll('.track')];
preview.onload=()=>{if(!e)ctx.drawImage(preview,0,0,160,144)};preview.src='cover.png';
let loading=false;
function pauseGame(p){release();stopped=p;$('pause').textContent=p?'Resume':'Pause';if(p)persist();else sound();statusText(p?'Paused':'Pocket DAW · Game Boy Color')}
function resetTracks(){tracks.forEach(t=>{t.classList.remove('active');t.firstChild.textContent='▶'})}
audioEl.onended=resetTracks;
function stopPreview(){audioEl.pause();resetTracks()}
tracks.forEach(t=>t.onclick=async()=>{
 const was=t.classList.contains('active');stopPreview();if(was)return;
 if(e)pauseGame(true);t.classList.add('active');t.firstChild.textContent='Ⅱ';
 audioEl.src='track'+t.dataset.song+'.wav';
 try{await audioEl.play()}catch(err){resetTracks();statusText('Audio unavailable')}
});
async function launchGame(){
 stopPreview();sound();player.scrollIntoView({block:'center'});
 if(e){pauseGame(false);return}
 if(loading)return;loading=true;statusText('Loading cartridge...');
 try{
 const saved=localStorage.getItem(storageKey);
 const data=saved?Uint8Array.from(atob(saved),c=>c.charCodeAt(0)):await bytes('demo.sav');
 check(data.length===131072,'Invalid save. Your stored file has been kept.');
 [M,stock]=await Promise.all([Binjgb({wasmBinary:await bytes('../binjgb.wasm')}),bytes('quick.gb?v=13e')]);
 boot(stock,data);$('launch').textContent='Return to player';$('save').disabled=$('pause').disabled=false;
 requestAnimationFrame(frame);setInterval(()=>{if(e&&!stopped&&!document.hidden)persist()},10000)
 }catch(err){statusText(err.message);loading=false}
}
$('launch').onclick=launchGame;
$('pause').onclick=()=>{stopPreview();pauseGame(!stopped)};
$('save').onclick=()=>{
 persist();const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([ram()]));a.download='Pocket-DAW.sav';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),3000)
};
const keymap={ArrowUp:'up',ArrowDown:'down',ArrowLeft:'left',ArrowRight:'right',KeyX:'A',KeyZ:'B',ShiftRight:'select',ShiftLeft:'select',Enter:'start'};
for(const ev of ['keydown','keyup'])addEventListener(ev,a=>{
 const k=keymap[a.code];if(!k||!e||stopped||a.ctrlKey||a.metaKey||a.altKey)return;
 if(a.code==='Enter'&&a.target.closest('a,button')&&!player.contains(a.target)&&a.target!==$('launch'))return;
 a.preventDefault();if(!a.repeat)press(k,ev==='keydown')
});
addEventListener('blur',release);addEventListener('pagehide',persist);
document.addEventListener('visibilitychange',()=>{release();if(document.hidden)persist();last=0});