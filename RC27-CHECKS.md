# Pocket DAW RC27 · Playback and production UI

RC27 preserves 17 user song slots and the existing RC26 production records. The ROM has 64 banks of 16 KiB, with banks 34–63 currently unused. The cartridge save remains 128 KiB. No new presets, commands or song content were added.

## Editing response in emulation

The input test exercises oscillator level, ADSR and bass drive at seven input intervals, 32 changes each. Times measure input to visible VRAM change, excluding scanout and host buffering. Each entry below is the maximum across the seven runs in milliseconds.

| Control | DMG RC26 | DMG RC27 | GBC RC26 | GBC RC27 |
| --- | ---: | ---: | ---: | ---: |
| ADSR | 104.34 | 85.73 | 98.27 | 65.80 |
| Bass Drive | 72.86 | 75.98 | 48.84 | 44.70 |
| OSC level | 91.06 | 87.39 | 39.89 | 38.91 |

The DMG Bass Drive maximum rose 3.12 ms. Its largest run-level p95 fell from 69.91 to 59.02 ms. DMG oscillator level p95 rose from 67.36 to 75.75 ms. No sequencer step skips were detected in the timing runs. These are bounded test results with one fixture, not guarantees across all projects.

## Audio timing

In three live PU1 trials per model the maximum scheduled-step-to-output interval rose from 12.449 to 13.231 ms on DMG and from 6.088 to 6.525 ms on GBC. The controller-to-screen gains do not imply faster audio onset.

## Production

From Channel Rack hold SELECT and tap B, release both, then tap SELECT twice. Select SAMPLE SLICER. Up/Down chooses a WAV drum lane, Left/Right selects 4, 8 or 16 equal cuts. A sets the lane. SELECT advances one cut and auditions when stopped. The orange region corresponds to the green key in the drum piano roll. DMG uses the outlined position strip. The plot is a downsampled overview of the source PCM. It does not show post-FX audio or detect transients.

## Remaining hardware checks

Physical DMG/GBC audio output, flash cartridge retention and prolonged sessions on hardware remain unverified. Keep a backup of your .sav before trying a new ROM.

## Color verification

The Slicer uses a family and sample-index palette for the label and waveform. Orange marks only the selected interval. The automatic pixel test verified cuts 1/4, 3/8, 16/16 and 2/16 including a change of source while playing. Run python tests/check_slicer.py with the frame directory.

The CPU activity sample in cpu2.log was recorded before the final Slicer palette adjustment. It estimates time away from HALT and includes busy waits. Bass FX still leaves little headroom on DMG.
