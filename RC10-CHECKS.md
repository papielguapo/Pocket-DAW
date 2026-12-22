# Pocket DAW RC10 · Final release candidate

## Rename a drum without leaving the rack

With the cursor on a drum row, hold **SELECT** and release it when Quick Edit opens. **0 RENAME** is already selected. Press **A**. Pick a name or **CUSTOM**, then confirm with **A**. Press **B** to cancel. A label applies to the whole drum row. The same action works on a hit and in an empty step. **AUTO** restores the original label. Save the song to make the name persistent.

From Channel Rack, tap **SELECT**, **↑**, **A**. Windows now starts with **0 RENAME** above **1 CHANNEL RACK**. The action follows PU1, PU2, Bass or the selected drum. Choosing it on the Drums group opens the list of rows. **↑** from 0 opens the tempo strip. Tapping **SELECT** twice still shows shortcuts.

## From RC1 to RC10

The eight-note Piano Roll run measures how soon the note enters working memory after pressing A during playback. A video frame takes about 16.7 ms. The RC1 reference is the recorded eight-note run in RC-CHECKS.md. RC10 was measured with the same input timings and eight undo and redo operations on each model.

| Emulated model | RC1 mean / max in frames | RC10 mean / max in frames |
| --- | ---: | ---: |
| DMG | 14.375 / 20 | 1.500 / 2 |
| CGB | 4.750 / 5 | 1.125 / 2 |

These are note registration times. Hardware output latency depends on the console, emulator and audio path.

## Display and playback

The display handler can run during PCM playback. RC10 removes a long interrupt lock in drum priority selection and checks LCD access before returning to interrupted video work. Original Game Boy mode only copies the sprite table while Pocket Worm needs it. The rack and effects grids take fewer operations to draw. The sequencer gets time to advance during oscilloscope and XY display uploads.

The DMG palette check reads real frame buffers in 33 settled PU1, PU2 and 808 envelope states. There were no unexpected background or graphic changes across **13,200 frames**. These include the three longer runs that exposed brief white bands in RC9.

| Tempo | Frames | RC9 affected frames | RC10 affected frames |
| --- | ---: | ---: | ---: |
| 123 | 4,224 | 1 | 0 |
| 150 | 528 | 0 | 0 |
| 199 | 4,224 | 2 | 0 |
| 240 | 4,224 | 0 | 0 |

For a repeatable check run `node tests/emulate.cjs dmg dmgBands`, then repeat with `--long --bpm=123`, `--long --bpm=199` and `--long --bpm=240`. A separate comparison matched 43 settled rack and effects screens and 20 monitor screens per model to RC9, including tile attributes, pixels and stack guards.

The following numbers are the longest intervals observed between sixteenth notes over 720 emulated frames while navigating at 150 BPM. The target is 100 ms. Timing still varies under load, especially on DMG. Each test sampled the sequencer every 512 emulator ticks. None skipped a step.

| Action | DMG RC9 | DMG RC10 | CGB RC9 | CGB RC10 |
| --- | ---: | ---: | ---: | ---: |
| Channel Rack | 150 ms | 145 ms | 122 ms | 119 ms |
| Rack in Loop mode | 151 ms | 142 ms | 125 ms | 119 ms |
| Open and close Bass FX | 171 ms | 141 ms | 117 ms | 118 ms |
| Switch monitor views | 187 ms | 145 ms | 129 ms | 119 ms |
| Expand and close XY | 139 ms | 138 ms | 117 ms | 117 ms |

A separate set of 32 navigation runs covered 7,712 steps across both emulated models in each build. Both builds reported zero skipped steps. Intervals longer than nine video frames fell from eleven to zero on DMG and stayed at zero on CGB. Eight additional RC10 stress runs at 150 and 240 BPM covered 2,544 steps with no skipped steps and one interval longer than nine frames. These tests do not rule out every audible transient.

## Cost of custom names

The local diagnostic sampled the program counter in the bank 25 alias routine during 720-frame runs. The percentages estimate time in that routine, excluding other text drawing and interrupt work. They are not measurements of power consumption.

| Screen | DMG automatic / custom | CGB automatic / custom |
| --- | ---: | ---: |
| Playback without input | 0 / 0% | 0 / 0% |
| Channel Rack navigation | 0.25 / 1.30% | 0.12 / 0.66% |
| Drum Rack navigation | 0.35 / 1.76% | 0.17 / 0.87% |

The test used eight-character names and a populated project. Four additional live Instrument rename runs each covered 70 steps without skips. The Quick Edit test opens an active noise row, cancels and reopens it, plays the beat and confirms the custom name. The Windows test verifies all three melodic targets, the drum picker, a single drum and the Add row.

## Save safety and scope

The cartridge stays at 512 KiB with a 128 KiB v9 battery save. A two-note test save went from RC9 to RC10 and back in separate write/read runs on both models. The supplied private test bank loaded all 17 songs and started each song on DMG and CGB. After testing live edits and pattern copying, four record comparisons found all 17 stored songs unchanged. Make a backup before saving to this full bank.

All 434 ROM checks and four Windows Studio test groups passed. Run `python tests/release.py` for the ROM checks and `./tests/studio.ps1` for the four Windows Studio test groups. The local package includes the ROM, matching battery save, Studio and test logs. Tests use binjgb emulation. Physical cartridges, analog audio and long sessions on original hardware still need hands-on testing.
