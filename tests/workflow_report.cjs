const fs=require('fs'),p='../outputs/Workflow9/', report={
status:'EXPERIMENTAL',target_ms:{cgb:30,dmg:60},units:"ms",
method:{primary:"Maximum input to settled display for menu/rack. Edits stop at visible digits, browser uses browserClock. Emulator only.",
phases:"Independent PC sampling with unchanged harness stepping (~0.122 ms menus, ~0.244 ms edits). Estimates at worst observed input. transfer_ms counts draw_rows and GBDK tile map routines. build_ms includes processing from dirty or input signal excluding sampled map writes, including audio, input, interrupts and other GPU work. remaining_ms is before detection. Not isolated CPU times. The additive fields rack_layout_build_ms (includes format_ms), song_follow_sync_ms, input_and_audio_overhead_ms (includes input waiting, synthesis and sequencer), bank_dispatch_ms, other_ms and vram_transfer_ms are estimates by PC range and active ROM bank, not exclusive function trace times. Layout includes non-Rack UI for other operations. Bank dispatch excludes direct SRAM register writes. Other includes unclassified helpers. OAM has no dedicated measurement.",
audio_stall_max:"Longest flat PCM stretch (flatMs) in navStress7/navAudio. Proxy only, includes natural signal and is not proof of an audio underrun. timer_gap_ms is observed timer counter update gap, not an audio dropout.",
layout:"Static heap start checked against Workflow 6. 2 banks x 8 editable patterns. Song slots, history and SAV storage code unchanged."},versions:{}};
for(let v of [6,7,8,9]){
const dir='../outputs/Workflow'+v+'/',read=n=>fs.readFileSync(dir+n+'.jsonl','utf8').trim().split(/\r?\n/).map(x=>JSON.parse(x)),checks=read('checks'),edits=read('edit'),clock=read('clock'),phases=JSON.parse(fs.readFileSync(p+'phases'+v+'.json')),rom=dir+'Pocket-DAW-Workflow-'+v,bytes=fs.readFileSync(rom+'.gb'),data=report.versions[v]={bytes:bytes.length,sha256:require('crypto').createHash('sha256').update(bytes).digest('hex'),heap:fs.readFileSync(rom+'.noi','utf8').match(/DEF s__HEAP (\w+)/)[1],passed:checks.filter(c=>c.ok).length,failed:checks.filter(c=>!c.ok).map(c=>c.case),steps:0,skips:0,edits:edits.reduce((n,x)=>n+x.edits,0),editSkips:edits.reduce((n,x)=>n+x.skipped,0),clock:clock.length,clockSkips:clock.reduce((n,x)=>n+x.skipped,0),models:{}};
for(let m of ['cgb','dmg']){
const rows=checks.filter(c=>c.model==m&&c.ok),nav=rows.filter(c=>c.case.startsWith('nav')).map(c=>JSON.parse(c.results[0].slice(c.results[0].indexOf('{')))),obj=data.models[m]={max_flat_pcm_ms:Math.max(...nav.map(x=>x.flatMs)),audio_stall_max:Math.max(...nav.map(x=>x.flatMs)),metrics:{},aboveTarget:[]};
for(let r of nav){data.steps+=r.steps;data.skips+=r.skips}
function add(k,t){
const a=phases.filter(r=>r.model===m&&r.label+(r.pinned?'Pinned':'')===k).sort((a,b)=>b.total_ms-a.total_ms)[0];
obj.metrics[k]={max_ms:t,vblank_wait_ms:a?.vblank_wait_ms,synth_pump_ms:a?.synth_pump_ms,input_poll_ms:a?.input_poll_ms,curve_ms:a?.curve_ms,controls_ms:a?.controls_ms,scheduler_other_ms:a?.scheduler_other_ms,rack_layout_build_ms:a?.rack_layout_build_ms,song_follow_sync_ms:a?.song_follow_sync_ms,input_and_audio_overhead_ms:a?.input_and_audio_overhead_ms,vram_transfer_ms:a?.vram_transfer_ms,bank_dispatch_ms:a?.bank_dispatch_ms,format_ms:a?.format_ms,other_ms:a?.other_ms,build_ms:a?.build_ms??null,transfer_ms:a?.transfer_ms??null,remaining_ms:a?.remaining_ms??null,sampled_ms:a?.total_ms??null,timer_gap_ms:a?.timer_gap_ms??null};
if(t>report.target_ms[m])obj.aboveTarget.push(k)
}
for(let c of rows.filter(c=>c.case.includes('Clock')))for(let line of c.results){
let match=line.match(/ (\w+)-settled max ([\d.]+)/);if(match)add(match[1]+(c.case.includes('pinned')?'Pinned':''),+match[2]);
if(line.includes("browserClock"))add("browser",+line.split(' ').pop())}
for(let k of ['oscLevel','adsr','bassDrive'])add(k,Math.max(...edits.filter(r=>r.model===m&&r.mode===k).map(r=>r.max)));
}}
const s=report.versions[9],names=fs.readdirSync('../outputs/Workflow6/').filter(n=>/^(delta-|map-)/.test(n));
report.visual={compared:names.length,different:names.filter(n=>!fs.existsSync(p+n)||!fs.readFileSync(p+n).equals(fs.readFileSync('../outputs/Workflow6/'+n)))};
report.vsWorkflow7=names.filter(n=>!fs.readFileSync(p+n).equals(fs.readFileSync('../outputs/Workflow7/'+n)));
report.vsWorkflow8=names.filter(n=>!fs.readFileSync(p+n).equals(fs.readFileSync('../outputs/Workflow8/'+n)));
report.ramDelta=parseInt(s.heap)-parseInt(report.versions[8].heap);
report.crossBar={};
for(const m of ['dmg','cgb']){
const match=fs.readFileSync(p+'cross-'+m+'.log','utf8').match(/PASS cross-bar (\d+) (\d+) (\d+)/);
report.crossBar[m]=match?{prepared:+match[1],restored:+match[2],compared:+match[3]}:null;
}
report.earlyReturn={};
for(const m of ['dmg','cgb']){
const match=fs.readFileSync(p+'early-'+m+'.log','utf8').match(/PASS cross-bar (\d+) (\d+) (\d+)/);
report.earlyReturn[m]=match?{prepared:+match[1],restored:+match[2],compared:+match[3]}:null;
}
report.method.sampling="PC samples, zero means no observations. Wait covers vsync/HALT. Pump includes sequencer, interrupts and PCM. Controls and curves are recognized code ranges only. Phase estimates correspond to sampled_ms, not necessarily max_ms.";
for (const [m,d] of Object.entries(s.models)) for(const k of d.aboveTarget){
 const x=d.metrics[k];x.over_ms=+(x.max_ms-report.target_ms[m]).toFixed(3);
 x.largest_sampled_phase=['synth_pump_ms','input_poll_ms','vblank_wait_ms','scheduler_other_ms','vram_transfer_ms','rack_layout_build_ms','bank_dispatch_ms','other_ms','song_follow_sync_ms','curve_ms','controls_ms'].sort((a,b)=>x[b]-x[a])[0]
}
report.accepted=s.models.dmg.max_flat_pcm_ms<=24&&!report.vsWorkflow8.length&&Object.values(report.earlyReturn).every(x=>x&&x.compared===8)&&Object.values(report.crossBar).every(x=>x&&x.compared===8)&&!report.vsWorkflow7.length&&!report.ramDelta&&s.passed===74&&s.steps===5110&&!s.skips&&s.edits===576&&!s.editSkips&&!s.clockSkips&&report.visual.compared===84&&!report.visual.different.length&&s.bytes===1048576&&s.heap===report.versions[6].heap&&Object.values(s.models).every(m=>!m.aboveTarget.length);
console.log({...s,models:undefined},report.visual);for(let m of ['cgb','dmg']){console.log(m,s.models[m].audio_stall_max);for(let [k,x] of Object.entries(s.models[m].metrics))console.log(k,x.max_ms,x.build_ms,x.transfer_ms,x.remaining_ms)}
fs.writeFileSync(p+'Report.json',JSON.stringify(report,null,2));
