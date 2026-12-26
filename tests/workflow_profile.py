"""Guest-side phase samples. Run from Pocket-RC after building."""
import json, os, subprocess, tempfile,sys
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
out=Path('../outputs/Workflow9')
def run(job):
    v,m,case=job
    rom=(Path('build/pocket-daw.gb') if v==9 else Path(f'../outputs/Workflow{v}/Pocket-DAW-Workflow-{v}.gb')).resolve()
    with tempfile.TemporaryDirectory() as d:
        env=dict(os.environ,POCKET_PHASES='1',POCKET_PREVIEWS=d,POCKET_TEST_ROM=str(rom),POCKET_TEST_NOI=str(rom.with_suffix('.noi')))
        p=subprocess.run(['node','tests/emulate.cjs',m,*case.split()],env=env,capture_output=True,text=True,errors='replace',timeout=160)
        if p.returncode: raise RuntimeError(str(job)+p.stderr[-400:])
        data=[json.loads(line[6:]) for line in p.stdout.splitlines() if line.startswith("PHASE ")]
        assert data,job
        for r in data:r['run']=case
        return data
for v in map(int,sys.argv[1:]):
    cases=['browserClock','menuClock','menuClock --pinned','rackClock']+[f'editClock {c} {i} --tiles' for c in ('oscLevel','adsr','bassDrive') for i in (16,24,32)]
    with ThreadPoolExecutor(3) as pool:
        a=[r for rows in pool.map(run,[(v,m,c) for m in ['dmg','cgb'] for c in cases]) for r in rows]
    print(v,len(a),flush=True)
    (out/f'phases{v}.json').write_text(json.dumps(a))
