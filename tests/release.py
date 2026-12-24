"""Run headless CGB and DMG checks without writing over the guide captures."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import hashlib
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CASES = """
identity
about
drawIntegrity 0
drawIntegrity 1
drawIntegrity 2
drawIntegrity 3
drawIntegrity 4
drawIntegrity 5
drawIntegrity 6
drawIntegrity 7
drawIntegrity 8
drawIntegrity 9
drawIntegrity 10
drawIntegrity 11
drawIntegrity 12
pulseDrums
patternSound
oneSound 0
oneSound 1
oneSound 2
browserAll 0
browserAll 1
browserAll 2
patchSlide
stepClock rack
stepClock loop
stepClock bassFxOpen
stepClock playlist
stepClock piano
stepClock adsr
editClock adsr 24 --tiles --check-redraw
stepClock idle
stepClock monitor
stepClock monitorXY
sampleLock
patchTails
takeSample
takeSample pat
midiSample
midiSample pat
saveGuard
nativeSlide 0
nativeSlide 1
nativeSlide 2
wavStress empty play
wavStress empty
bassPair
slicer
pulseReturn
multiBrush 0
multiBrush 1
pulseNote 0
pulseNote 1
voiceKeys
airNoise
workflow
phaseThree
phaseFour
phaseFive
oscTiming
pcmDecode
pcmMix
pcmReject
hatReject
editTiming 90
editTiming 140
editTiming 150
editTiming 180
editTiming 220
extraLfo
panShapes
rackHistory
viewRecall
duplicateNote
chainPhrase
zoomRoll
quickEdit 0
quickEdit 1
quickEdit 2
quickEdit kit
envGraph
bassFades
designer 0
designer 1
designer 2
designer 2 pcm
designer 0 grid
designer 1 grid
designer 2 grid
fastPhrase
previewCurve
automationMenu
tryNote
oscClean
scopeStart 0
scopeStart 1
scopeStart 2
scopeStart 3
scopeStart 4
instruments
quickRack 3
timedBeat holds
follow playlist
clipReadout
notePolish 0
notePolish 1
notePolish 2
rackPolish
arrowRack
compose35
compose36
build37
guard37
slideLane shortDest
auditGuides
shortcutPages
wormShortcut
wormScope monitor
helpPanel
drumPolish
barPolish
auditionFX
deepHistory
redoStorage
fullHistory
modRoutes
produceFx
produceFx drumsFX
bassFx 0
bassFx 30
gateLength
cutTail
cutTail repeatEdge
sampleEnd
pcmEffects
pcmEffects drumsFX
pcmEffects liveFx
pcmEffects liveFx drumsFX
moveBurst
fastClip
ghostToggle
curve
newPatch
instrumentSlide 2 pcm
arpTable 0
lab
toneBank 0
toneBank 1
toneBank 2
hearEdit
main
latency
livePaintPulse
rapidPaint
liveFeedback
liveBeat
liveCellUndo 0
liveCellUndo 1
liveCellUndo 2
liveCellUndo 3
liveCellUndo 4
rapidDrum rack
rapidDrum piano
menuOrder
scopeMenus
transportPanel
settingsRail
automationReturn 0
automationReturn 1
automationReturn 2
automationReturn 3
monitor pitchBands
monitor pitchRhythm 9
monitor pitchRhythm 8
monitor pitchRhythm 3
monitor pitchRhythm 0
rackActions
rackWindows
rowQuick
rowNoise
aliases
legacyAliases
synthLabels
noiseLabels
customRow
deleteRow
rowEdit
quickAdd
myTemplates
designerLive env 0
designerLive env 1
designerLive env 2
designerLive osc 0
designerLive osc 1
designerLive osc 2
designerLive env 0 --pcm-probe --idle
designerLive env 0 --pcm-probe --edit
navAudio idle --loop
navAudio env --loop
navAudio curve --loop
navAudio lfo --loop
navAudio rack --loop
navAudio windows --loop
navAudio switch --loop
navAudio playlist --loop
navAudio browser --loop
navAudio bassBrowse --loop
navAudio bassFxOpen --loop
navAudio kitBrowse --loop
navAudio mixer --loop
navAudio piano --loop
navAudio drums --loop
navAudio loop --loop
navAudio idle
navAudio env
navAudio curve
navAudio lfo
navStress7 route 150
navStress7 route 240
navStress7 osc 150
navStress7 osc 240
navAudio rack
navAudio windows
navAudio switch
navAudio playlist
navAudio browser
navAudio bassBrowse
navAudio bassFxOpen
navAudio kitBrowse
navAudio mixer
navAudio piano
navAudio drums
navAudio loop
timedBeat holds plugRun
monitor runningSwitch
monitor scopeZoom
recordTake
midiTake
history
liveHistory
fullLive
creator maxForm
labGrid
producer13 style0
producer13 style1
producer13 style2
producer13 style3
producer13 style4
producer13 kit
producer13 browse
producer13 riff
producer13 wave
producer13 wavepro
producer13 patch15
producer13 edit15
producer13 studio26
producer13 cycle
producer13 bounce
producer13 once
producer13 reverse
producer13 table
pulseQuick
protectHistory
autoDraw
hatBrush
guideMode
engineer
engineerBoot
transform35
transformOps
transformDrum
splitCheck
channels
freeRack
engines
link
panStep
hatRuler
halfAll
slideLane
melRoll 0
melRoll 1
melRoll 2 3
favoritesFlow
quickBack
contextHelp
drumpaint
patterncopy
clipboard
save
wormGlobal
fruit
visual
wormLevels
wormGold
rollAudio 0
rollAudio 1
rollAudio 2
rollAudio 3
customPatch 0
customPatch 1
customPatch 2
motionBrush 0
motionBrush 1
motionBrush 2
motionBrush 3
pasteGhost
pasteGhostKick
wormRandom
wormMotion
wormColors
wormRank
dj
bassWaves
threeBars
horizontal
scales
setup
noisePan
rollNumbers
paint
repeatpaint
guide
""".strip().splitlines()


def run(case):
    model, name = case
    with tempfile.TemporaryDirectory() as output:
        env = dict(os.environ, POCKET_PREVIEWS=output)
        result = subprocess.run(
            ["node", "tests/emulate.cjs", model, *name.split()],
            cwd=ROOT, env=env, stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, timeout=160, text=True, errors="replace"
        )
        if os.environ.get("POCKET_CAPTURE_DIR") and not result.returncode:
            out=Path(os.environ["POCKET_CAPTURE_DIR"])
            out.mkdir(parents=True,exist_ok=True)
            for image in Path(output).glob("*.rgba"):
                (out/image.name).write_bytes(image.read_bytes())
    log = result.stdout.strip()
    passed = result.returncode == 0 and ("PASS " in log or "sync passed" in log)
    print(model, name, log.splitlines()[-1] if passed else "FAILED\n" + log, flush=True)
    return passed


def fingerprint():
    return tuple(hashlib.sha256((ROOT / "build" / name).read_bytes()).digest()
                 for name in ("pocket-daw.gb", "pocket-daw.noi", "main.lst"))


if __name__ == "__main__":
    initial = fingerprint()
    print("ROM SHA256", initial[0].hex(), flush=True)
    with ThreadPoolExecutor(max_workers=5) as pool:
        jobs = [(model, case) for case in CASES for model in ("cgb","dmg")]
        bands = [("dmg", "dmgBands")] + [
            ("dmg", f"dmgBands --long --bpm={bpm}") for bpm in (123, 199, 240)
        ]
        results = list(pool.map(run, bands + jobs))
    if fingerprint() != initial:
        raise SystemExit("Build changed during tests. Discard these results and rerun.")
    print(f"{sum(results)}/{len(results)} passed")
    raise SystemExit(0 if all(results) else 1)
