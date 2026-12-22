# Pocket DAW RC6 · Live editing checks

The largest improvement came when painting notes during playback. In the 150 BPM test, the slowest of six note writes took **2 frames on CGB and 3 frames on DMG**, down from 4 and 9 in RC5. Moving the cursor in the DMG drum piano still took up to 13 frames in a separate stress test.

## Piano Roll

Each cell shows the largest observed delay in emulated video frames, **RC5 → RC6**. One frame is about 16.7 ms. The harness counts the first frame after a button press as frame 1.

| Test | What the harness observes | CGB | DMG |
|---|---|---:|---:|
| `rapidPaint` | First project write for each of eight notes | 3 → 2 | 8 → 2 |
| `liveFeedback` | First project write with a pause between edits | 3 → 1 | 5 → 2 |
| `liveFeedback` | Focused cell changes from empty to filled in the tile map | 7 → 1 | 14 → 2 |
| `liveBeat` | Six melody notes entered over a playing loop | 4 → 2 | 9 → 3 |

The two RC5 `liveFeedback` runs failed the new highlight deadline. Both versions recorded all eight notes. RC6 also passed eight consecutive undo operations followed by eight redos in `rapidPaint`.

## Drum editing

The harness paints eight hits on the kick row, then erases them in reverse while playback continues. It issues one command every eight frames, holding each for three frames. The test starts at eight different offsets from 0 to 7 frames. Each column gives the worst observation across all offsets for that view. The maxima can come from different runs.

| Model and view | Paint | Erase | Move cursor | Gap between steps |
|---|---:|---:|---:|---:|
| CGB Drum Rack | 8 → 5 | 8 → 5 | 4 → 4 | 11 → 10 |
| CGB drum piano | 13 → 7 | 14 → 7 | 10 → 8 | 10 → 10 |
| DMG Drum Rack | 12 → 7 | 13 → 6 | 6 → 6 | 14 → 12 |
| DMG drum piano | 19 → 11 | 22 → 12 | 13 → 13 | 12 → 12 |

All 32 RC6 runs preserved the expected hit and cursor sequences. The 160 bytes of drum hit masks matched their initial values after erasing. Neither build skipped a step at the sampling resolution. The last column measures playback spacing, independently of edit latency.

## 150 BPM loop

`liveBeat` seeds PU2, PCM bass and drums before playback. The harness then uses only joypad input to paint PU1 across 1,440 frames, roughly 24 seconds. Both versions produced the same six pitch IDs in order, 25, 28, 32, 28, 27 and 25. An independent second run of RC6 reproduced the measurements on both models.

| Model | RC5 write delays | RC6 write delays | Steps observed per run | Largest step gap, both builds |
|---|---|---|---:|---:|
| CGB | 3, 4, 4, 4, 4, 4 | 2, 2, 2, 2, 2, 2 | 241 | 7 |
| DMG | 7, 7, 8, 9, 8, 8 | 3, 2, 3, 3, 2, 2 | 241 | 9 |

Each run showed activity on all four APU channels and the bass PCM voice, zero skipped steps at frame resolution, and an intact 32-byte stack guard. These checks measure project writes, tile changes and sequencer state. Audible onset, audio glitches shorter than a frame, physical LCD latency and cartridge behavior require separate testing.

## Undo and save compatibility

- `liveCellUndo` compared 5,339 bytes before and after each undo and redo for PU1, PU2, bass, Drum Rack and drum piano on both models. All ten checks passed.
- `compatWrite` and `compatRead` transferred a 128 KiB save in both directions between RC5 and RC6 on both models. Each reader verified the 1,024 note and length bytes in a two-note song and played it for 120 frames. This fixture covers a small project. Keep a backup of existing songs before testing a new build.

## Reproduce the measurements

Run the RC6 test harness from the project root with Node.js, the local binjgb emulator path in `tools/local.json` and matching ROM and symbol files in `build`. Use a separate capture directory for test screenshots.

```powershell
$env:POCKET_PREVIEWS = (New-Item -ItemType Directory -Force build/rc6-checks).FullName
foreach ($build in 'rc5', 'pocket-daw') {
    $env:POCKET_TEST_ROM = "build/$build.gb"
    $env:POCKET_TEST_NOI = "build/$build.noi"
    foreach ($model in 'cgb', 'dmg') {
        node tests/emulate.cjs $model rapidPaint
        node tests/emulate.cjs $model liveFeedback
        node tests/emulate.cjs $model liveBeat
        foreach ($view in 'rack', 'piano') {
            foreach ($offset in 0..7) {
                node tests/emulate.cjs $model rapidDrum $view $offset
            }
        }
    }
}
```

For the RC6 undo checks, run `node tests/emulate.cjs cgb liveCellUndo 0` with IDs 0 through 4, then repeat for `dmg`. For save compatibility, run `compatWrite` on one build and `compatRead` on the other with the same model. Swap the ROM and symbol paths together. Reverse the direction and repeat for both models. Each write replaces the corresponding test fixture in `build`.

| ROM | SHA-256 |
|---|---|
| RC5 | `D6E8CFA1B2A332810F9BD32C2996A5A9EE6EB88F784534EAA79EE3AB62355438` |
| RC6 | `E7A3D1CA74F45512B7A773E220A5A72B9545852401F7D968DF852B69894AA88A` |

The RC6 emulator regression suite passed all 400 checks. No physical hardware was tested.

## Studio for Windows

Run `./tests/studio.ps1` from PowerShell after building the ROM. It compiles the EXE, exercises the audio slots and checks the new interface off screen. The test screens go to `build/ui6`.

- The audio checks passed on 79 CGB and 79 DMG slot variants, with reverse, trim, fade, silence, gain, checksum and reload checks.
- The editor tests opened every sound, applied a trim and reverse, undid and redid the change, tested the 24-entry history limit, reloaded a patched cartridge, selected a song, moved it back and forth and checked the eight converter actions were registered.
- The save transfer checks passed across 17 song slots and three templates. The extended harness saved and reloaded 17 songs at 140–156 BPM on both CGB and DMG. It explicitly tested confirmation on two partial song headers.
- The conversion fixtures covered MIDI export and import, an experimental LSDj note round trip, FLP generation and parsing for 17 songs, a template, a triplet and a 16-bar arrangement. The FLP check used the installed Basic.flp template. It did not run FL Studio interactively.
- A separate 150 BPM song produced one mix and four non-silent, aligned stereo stems at 44.1 kHz. The relative RMS difference between the mix and the summed stems was 0.00414.

The playhead in the sample editor estimates elapsed time. The checks do not measure Windows audio endpoint latency. Native file dialogs and system error messages may follow the Windows display language.
