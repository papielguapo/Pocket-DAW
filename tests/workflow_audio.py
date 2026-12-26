"""Run playback and navigation checks without touching any user save."""
import json, subprocess, tempfile
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import os,sys
root=Path(__file__).resolve().parents[1]
rom=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else root/'build/pocket-daw.gb'
def run(job):
    model,case=job
    with tempfile.TemporaryDirectory() as output:
        env=dict(os.environ,POCKET_PREVIEWS=output,POCKET_TEST_ROM=str(rom),POCKET_TEST_NOI=str(rom.with_suffix('.noi')))
        p=subprocess.run(['node','tests/emulate.cjs',model,*case.split()],cwd=root,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,errors='replace',timeout=160)
        passed=p.returncode==0 and 'PASS' in p.stdout
        return dict(model=model,case=case,ok=passed,results=[x for x in p.stdout.splitlines() if x.startswith(('PASS','{"model"'))] if passed else p.stdout[-700:])
cases='mapCheck backCache rackClock rackDelta browserClock menuClock helpSettings quickEdit rackPulseUI wormScope quickBack saveGuard redoStorage pcmReject hatReject monitor addPulse rackPulseHit rackSnare rackPU2 follow engineer'.split()
cases+=['backCache --paused','menuClock --pinned']
cases+=[f'loadStay {ch}' for ch in range(3)]
cases+=['navStress7 route 150','navStress7 route 240']
cases+=['navAudio '+m+' --loop' for m in 'windows switch bassFxOpen env browser playlist piano drums'.split()]
with ThreadPoolExecutor(max_workers=3) as pool:
    results=list(pool.map(run,[(m,c) for m in ('cgb','dmg') for c in cases]))
for r in results:print(json.dumps(r))
sys.exit(int(any(not r['ok'] for r in results)))
