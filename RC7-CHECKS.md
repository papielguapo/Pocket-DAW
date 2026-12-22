# Pocket DAW RC7 · Playback while editing

**Target** — Keep the sequencer moving as you browse instruments, edit envelopes and paint drum parts. The ROM still uses MBC5 with a 512 KiB cartridge and 128 KiB of battery RAM. The v9 song layout is unchanged. The linker reports the same start of the heap in RC6 and RC7 (`0xDE95`).

## Timing during navigation

The table shows the **longest observed interval between sequencer steps**, in milliseconds. One sixteenth at 150 BPM is 100 ms. A separate diagnostic sampled the step counter at 512 CPU-clock intervals over 720 video frames per route. Results vary with the project, clock and edit timing.

| Action during playback | CGB RC6 | CGB RC7 | DMG RC6 | DMG RC7 |
|---|---:|---:|---:|---:|
| Move between envelope rows | 381 | 118 | 694 | 141 |
| Change an ADSR value | 336 | 160 | 656 | 237 |
| Move along Volume Curve | 291 | 115 | 522 | 129 |
| Browse LFO values | 261 | 120 | 435 | 138 |
| Navigate bass Slide | 183 | 118 | 220 | 126 |
| Navigate drum Pan | 179 | 119 | 184 | 135 |
| Navigate FX | 134 | 134 | 203 | 203 |

The main improvement comes from letting the transport run between groups of drawing operations. PCM triggers now prepare the sample descriptor and gain before making a voice active. The drum grid uses a shorter drawing path while the sequencer is running.

**Remaining timing variation.** Changing ADSR values can still stretch a step, especially on DMG. The FX page also remains a slow case. An interval above 100 ms measures sequencer timing, not the duration of a silent audio dropout.

## Continuous 808 test

A four-hit bass loop plays alone for 1,440 frames. One run alternates the oscillator and rack. A second run crosses the rack, FX, browser, piano, playlist, mixer and meter screens. The test reads the sequencer once per video frame, checks audio activity, and compares project data before and after navigation.

At 240 BPM on CGB, RC6 advanced past six positions between frame reads on the oscillator route and one on the mixed route. RC7 exposed every position on both routes on CGB and DMG. Each RC7 run reported 386 steps. The longest identical stereo sample run on the oscillator route was 13 ms on CGB and 26 ms on DMG, the same as the idle control. Skipped observations in RC6 do not establish that the audio hardware dropped the corresponding notes.

## Drum Piano Roll

Worst input-to-project delay in frames across eight offsets, each with eight hits and eight erases. Cursor movement is measured from the cursor state. One frame is about 16.7 ms.

| Action | CGB RC6 → RC7 | DMG RC6 → RC7 |
|---|---:|---:|
| Add a hit | 7 → 2 | 11 → 6 |
| Erase a hit | 7 → 5 | 12 → 10 |
| Move the cursor | 8 → 5 | 13 → 10 |

The 16 runs restored the original hits with no missing step observations. A separate layout comparison covered 124 states per model, including roll digits and blocked cells. Screen tiles matched the reference, as did CGB attributes. The 32-byte stack guard remained intact.

## Reproduce the release checks

The release run passed 414 of 414 checks across the two models. All four Studio suites passed, including the 79-slot sample editor, v9 save validation, copy protection against overwrites and song transfers.

Build the ROM before running the tests. The release suite uses per-frame sampling, so maxima can differ slightly from the finer diagnostic above.

```powershell
./build.ps1
python tests/release.py
./tests/studio.ps1
node tests/emulate.cjs cgb navStress7 osc 240
node tests/emulate.cjs dmg navStress7 route 150
node tests/emulate.cjs cgb navAudio curve
node tests/emulate.cjs dmg navAudio lfo
node tests/emulate.cjs dmg rapidDrum piano 7
```

For a longer check, set `POCKET_NAV_CYCLES` to `8` and run `navAudio env`. Over 11,520 frames on each model, the counter reported 1,928 steps without a skipped observation. The largest interval was eight frames on CGB and ten on DMG.

All numbers above come from emulation. Physical DMG and CGB consoles, flash cartridges, audio output latency and the iOS SameBoy audio buffer still need separate testing.
