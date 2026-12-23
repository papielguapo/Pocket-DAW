# Pocket DAW RC12 · Playback and sound labels

Tested locally with binjgb in DMG and CGB modes. Physical hardware and speaker output remain untested. The cartridge image is 512 KiB with a 128 KiB v9 battery save.

ROM SHA-256 `4bd70cb15ac95aed922d3928685169ec1e383156159430669f0784332e5b8f20`

## What changed

- A Noise row in Drum Rack opens Quick Edit with Rename first. A pulse or native bass voice has Rename in Instrument. The eight-character editor indicates whether a drum row or a whole channel will change. WAV drum samples, 808 PCM and Speech have no Rename action. The existing song title and My Sounds editors remain available.
- The name draft, piano view cache, A/B snapshots and undo list have separate scratch space. Saving and loading retain legacy and packed labels.
- START and STOP keep the same 144 × 48 oscillator image. A fast edit updates the fader and value immediately, then redraws the plot after 14 idle input polls. The envelope plots the horizontal sustain segment in masked groups of eight pixels. The DMG oscillator and envelope can pause a graph transfer partway to service a left or right edit. They finish the upload when the control is released.
- DMG timing now reads subdivisions of the running timer between PCM interrupts. The editor gives the sequencer time between screen transfers, plots and controls. The DMG build also checks the transport partway through the piano keyboard, before its note overlays and after clearing the ADSR grid. Background undo copies use 480-byte blocks instead of 960.

## Checks

- **520/520 passed** in the release suite. The empty-song waveform checks compare every frame during START and STOP on both models. They cover PU1, PU2, 808, drum samples and native WAV. The live level test makes 60 changes at 150 BPM.
- In 33 envelope states at 123, 150, 199 and 240 BPM, the DMG checks compare the four ADSR handles, slider positions and flicker in 13,200 settled LCD frames. A deferred transfer counts as pending work. Testing starts once the frame is stable.
- Four additional five-minute runs covered Playlist and Channel Rack on each model. All four Windows Studio test groups passed.
- A full 17-song save was exercised with live sound editing and pattern copies. Stored song records stayed unchanged on both models. Keep backups before overwriting occupied slots.

- The Drum Channel card groups Quick Move, Choose and Back on three consecutive rows. The regression test checks all 20 cells in each command row across 29 screens on both models. It also checks for an empty grey row immediately above the commands.
- The full capture pass produced 844 frames across both models. Compared with 836 existing references, 834 were identical. The Sound Lab envelope changed on both models and eight additional captures cover empty templates and the three synth channels. Automated inspection flags potential gaps. Complex graphics, layers and intentionally different palettes require visual judgement.

### Sound Lab

The Create menu now uses the Sound Designer curve in place of its 16 columns. All seven parameters stay visible. The creator test walks all seven rows, checks the graph extents and slider tiles, verifies the CGB tile bank for each selection and adjusts a control while the song plays.

Vol LFO and Macro are inferred from the actual lane and synth settings on entry. The Lab test changes all 21 controls across three voices, reopens each one and changes patterns. It exercises both display modes without a save file.

## Button to sound

In an empty song with playback stopped, Sound Lab received 32 A presses per voice per model. The first changed stereo sample pair in the 44.1 kHz emulator output was measured relative to button injection. These 192 trials exclude the output device, operating system buffers and physical hardware.

| Model | Voice | Median ms | p95 ms | Max ms |
| --- | --- | ---: | ---: | ---: |
| DMG | PU1 | 13.57 | 21.10 | 22.17 |
| DMG | PU2 | 14.46 | 20.57 | 21.14 |
| DMG | Bass | 29.68 | 41.43 | 41.79 |
| CGB | PU1 | 12.04 | 20.06 | 20.42 |
| CGB | PU2 | 11.51 | 19.49 | 19.55 |
| CGB | Bass | 18.69 | 26.76 | 28.77 |

## Painting while playing

Each pair of runs starts with PU2 on every beat. In one run A adds a PU1 note on step 9. In the control run A stays up. PU2 remains active and is muted only at the emulator output to isolate PU1. The first two times start at the button press. The third starts at the sequencer reaching step 9. The final column compares the time of step 9 to the control.

| Model | Press on step | Note written ms | Tile in VRAM ms | Step to sound ms | Step shift ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| DMG | 3 | 20.12 | 20.49 | 11.66 | -0.023 |
| DMG | 5 | 19.11 | 19.49 | 11.66 | -0.023 |
| DMG | 6 | 20.31 | 20.69 | 11.64 | +0.315 |
| CGB | 3 | 7.12 | 7.31 | 6.05 | +0.006 |
| CGB | 5 | 7.26 | 7.45 | 6.06 | -0.008 |
| CGB | 6 | 6.88 | 7.31 | 6.06 | -0.008 |

All six notes sounded on step 9. During playback a painted note waits for its scheduled step. It does not audition immediately.

## Button response

During playback at 150 BPM the test alternates left and right on each control 32 times at each of seven spacings. The timer starts at input injection and stops at the first correct two-digit value in VRAM. It does not measure screen scanout, sound at the speaker or the time it takes for an entire graph to settle. Results below cover 1344 edits, with no missed changes or sequencer steps.

| Model | Control | Input spacing in frames | Median ms | p95 ms | Max ms |
| --- | --- | ---: | ---: | ---: | ---: |
| DMG | oscLevel | 16 | 18.97 | 47.61 | 54.88 |
| DMG | oscLevel | 24 | 28.69 | 71.05 | 75.72 |
| DMG | oscLevel | 32 | 20.39 | 50.64 | 68.12 |
| DMG | oscLevel | 48 | 24.75 | 72.17 | 85.95 |
| DMG | oscLevel | 52 | 21.42 | 66.48 | 69.44 |
| DMG | oscLevel | 64 | 22.82 | 63.22 | 83.04 |
| DMG | oscLevel | 80 | 18.76 | 41.86 | 52.57 |
| DMG | adsr | 16 | 21.09 | 53.89 | 58.46 |
| DMG | adsr | 24 | 27.16 | 73.56 | 75.02 |
| DMG | adsr | 32 | 30.42 | 78.15 | 78.47 |
| DMG | adsr | 48 | 26.48 | 74.35 | 91.86 |
| DMG | adsr | 52 | 25.01 | 75.11 | 76.52 |
| DMG | adsr | 64 | 26.4 | 74.92 | 75.48 |
| DMG | adsr | 80 | 21.83 | 45.41 | 59.57 |
| DMG | bassDrive | 16 | 24.67 | 64.48 | 66.65 |
| DMG | bassDrive | 24 | 25.24 | 56.75 | 58.32 |
| DMG | bassDrive | 32 | 25.02 | 53.41 | 70.5 |
| DMG | bassDrive | 48 | 23.62 | 55.78 | 71.2 |
| DMG | bassDrive | 52 | 22.87 | 50.44 | 55.36 |
| DMG | bassDrive | 64 | 26.33 | 48.87 | 56.58 |
| DMG | bassDrive | 80 | 24.82 | 53.39 | 65.82 |
| CGB | oscLevel | 16 | 12.42 | 22.44 | 28.72 |
| CGB | oscLevel | 24 | 13.82 | 35.35 | 35.99 |
| CGB | oscLevel | 32 | 17.5 | 62.33 | 90.92 |
| CGB | oscLevel | 48 | 13.19 | 28.82 | 31.78 |
| CGB | oscLevel | 52 | 11.76 | 29.26 | 42.2 |
| CGB | oscLevel | 64 | 11.54 | 23.93 | 31.68 |
| CGB | oscLevel | 80 | 12.43 | 25.7 | 35.56 |
| CGB | adsr | 16 | 14.02 | 28.97 | 30.97 |
| CGB | adsr | 24 | 60.99 | 87.45 | 91.74 |
| CGB | adsr | 32 | 18.47 | 67.53 | 79.36 |
| CGB | adsr | 48 | 14.79 | 32.83 | 33.48 |
| CGB | adsr | 52 | 12.82 | 29.78 | 38.27 |
| CGB | adsr | 64 | 12.95 | 31.99 | 34.61 |
| CGB | adsr | 80 | 14.99 | 24.15 | 36.53 |
| CGB | bassDrive | 16 | 15.21 | 25.24 | 34.59 |
| CGB | bassDrive | 24 | 14.35 | 38.94 | 41.84 |
| CGB | bassDrive | 32 | 17.29 | 25.13 | 33.96 |
| CGB | bassDrive | 48 | 17.29 | 31.85 | 34.46 |
| CGB | bassDrive | 52 | 13.72 | 40.65 | 46.1 |
| CGB | bassDrive | 64 | 14.88 | 27.09 | 29.05 |
| CGB | bassDrive | 80 | 17.5 | 24.36 | 30.34 |

The chart recovery test ran another 256 changes across eight sessions at two input rates. After 49 paused DMG transfers and the final control release, the 80-tile envelope and 108-tile oscillator returned byte-for-byte to the initial chart after restoring the initial value.

The individual maximum across these tests was 91.86 ms on DMG and 91.74 ms on CGB. These figures apply to the measured controls and conditions only.

## Step timing

Each cell gives RC11 → RC12 in milliseconds. One run per workload and model, 720 frames at 150 BPM. Every sixteenth note should last 100 ms. The test samples the sequencer step counter at intervals of up to 512 emulated clocks. No skipped steps occurred in these runs. This measures timing between steps. Key response, DAC output and perceived latency require separate measurements.

| Model | Workload | Median | p95 | p99 | Longest | RC12 mean |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| DMG | adsr | 99 → 99 | 120 → 107 | 130 → 107 | 137 → 112 | 99.93 |
| DMG | bassFxOpen | 100 → 99 | 118 → 108 | 125 → 109 | 136 → 111 | 100.01 |
| DMG | bassDrive | 96 → 100 | 111 → 107 | 113 → 108 | 114 → 110 | 99.98 |
| DMG | oscLevel | 96 → 100 | 116 → 107 | 132 → 109 | 141 → 110 | 99.98 |
| DMG | idle | 96 → 98 | 111 → 107 | 113 → 108 | 116 → 108 | 100.03 |
| DMG | rack | 97 → 100 | 116 → 107 | 127 → 108 | 128 → 109 | 100.03 |
| DMG | loop | 97 → 98 | 116 → 108 | 128 → 109 | 129 → 110 | 100.00 |
| DMG | piano | 98 → 100 | 115 → 112 | 123 → 113 | 123 → 113 | 99.94 |
| DMG | playlist | 99 → 100 | 114 → 108 | 117 → 110 | 124 → 113 | 100.00 |
| DMG | monitor | 99 → 100 | 113 → 108 | 118 → 109 | 127 → 112 | 99.99 |
| DMG | monitorXY | 99 → 100 | 114 → 106 | 115 → 107 | 125 → 108 | 100.00 |
| CGB | adsr | 100 → 101 | 108 → 108 | 109 → 112 | 112 → 114 | 100.04 |
| CGB | bassFxOpen | 101 → 101 | 108 → 104 | 109 → 106 | 110 → 110 | 99.98 |
| CGB | bassDrive | 101 → 101 | 102 → 103 | 103 → 103 | 104 → 104 | 100.01 |
| CGB | oscLevel | 101 → 101 | 103 → 103 | 108 → 103 | 111 → 105 | 100.01 |
| CGB | idle | 101 → 101 | 102 → 102 | 103 → 103 | 104 → 104 | 100.02 |
| CGB | rack | 101 → 101 | 108 → 105 | 111 → 112 | 112 → 113 | 100.02 |
| CGB | loop | 101 → 101 | 106 → 108 | 111 → 112 | 113 → 114 | 99.98 |
| CGB | piano | 101 → 101 | 107 → 107 | 110 → 110 | 111 → 111 | 99.97 |
| CGB | playlist | 101 → 101 | 104 → 104 | 108 → 109 | 112 → 112 | 99.97 |
| CGB | monitor | 101 → 101 | 108 → 105 | 109 → 110 | 111 → 112 | 99.99 |
| CGB | monitorXY | 101 → 101 | 106 → 105 | 109 → 110 | 110 → 111 | 100.01 |

Small changes in alignment or input timing can move the single longest interval. Compare the distribution as well as the peak. RC12 still has jitter during edits. The oscillator keeps the full-resolution image during playback and can take longer to redraw than the earlier simplified version.

## Continuous editing and save round trip

Each emulator played a 150 BPM loop with a PCM bass and a PU1 part. The test made 600 alternating changes to Attack during 36,000 frames, checking each value. It then edited all four ADSR stages, closed and reopened the editor, undid and redid the last change, stopped, saved to an empty slot and reloaded. It cleared one note in working memory before reloading. The note grid and the four ADSR values had to match after reload. The counts include the extra editing and history checks. The longest unchanged sample pair gives a basic indication of continuity. Assess clicks and timbre by listening separately.

| Model | Frames | Steps | Missed | Longest step in frames | Longest flat output in ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| DMG | 38104 | 6380 | 0 | 9 | 26 |
| CGB | 38104 | 6379 | 0 | 8 | 13 |

## Hardware verification still required

1. Use a copy of a v9 save and a cartridge supporting 128 KiB battery RAM. Start with a free song slot. Test on a DMG and a Color separately.
2. Trigger the same stopped Sound Lab patches, then repeat with the song playing and edit the next beat. To measure button-to-sound time record the electrical button edge and the analogue output together. Keep the hardware traces separate from emulator results.
3. Listen for interruptions while changing Attack, Bass Drive and Level, then switch between the rack, piano and playlist. Check the oscillator on a blank pattern before, during and after playback.
4. Save to the free slot, wait for the save confirmation and power cycle. Reopen the song and verify the notes, labels, automation and envelope. Retain the source backup.

## Build and verification

Static WRAM ends at `0xDDEF`. The remaining 529 bytes include stack and runtime space. This is a linker margin. No extra save slot or sample was removed. The linker reserves space for the packed PCM preview table in ROM bank 12 even if the largest code bank shrinks.

```powershell
./build.ps1
$env:POCKET_CAPTURE_DIR = "build/rc12/cleanframes"
python tests/release.py
node tests/footers.cjs
node tests/audio_response.cjs both
python tests/edit_clock.py
python tests/step_clock.py build/pocket-daw.gb
./tests/studio.ps1
foreach ($model in 'cgb','dmg') {
    node tests/emulate.cjs $model editClock oscLevel 48 --tiles
    node tests/emulate.cjs $model editClock adsr 64 --tiles
    node tests/emulate.cjs $model designerLive env 0 --soak
    node tests/emulate.cjs $model labGrid
    node tests/emulate.cjs $model noiseLabels
    node tests/emulate.cjs $model synthLabels
    node tests/emulate.cjs $model playlistTiming 5 playlist
    node tests/emulate.cjs $model playlistTiming 5 rack
}
```
