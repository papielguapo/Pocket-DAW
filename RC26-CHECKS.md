# Pocket DAW RC26 · Validation notes

## Changes since RC18

- RC19 reduces envelope redraw work during playback.
- RC20 reuses scratch memory and reserves optional record space.
- RC21 expands the MBC5 ROM to 64 × 16 KiB and updates Studio.
- RC22 adds pattern and scene pads.
- RC23 adds per-lane groove and portable song settings.
- RC24 extends instrument motion from four to eight steps for pulse and native WAV voices.
- RC25 maps equally spaced cuts of a WAV drum lane to piano keys.
- RC26 fixes bank handling during edits, audition and confirmation dialogs. It adds regression checks and the English production guide.

## Timing in emulation

The input test exercises oscillator level, ADSR and bass drive at seven input intervals, 32 changes each. Times measure input to visible VRAM change. The p95 column takes the highest 95th percentile among the 21 runs for each system.

| Model | Changes | Missed | Worst p95 | Maximum |
| --- | ---: | ---: | ---: | ---: |
| DMG | 672 | 0 | 83.24 ms | 104.34 ms |
| GBC | 672 | 0 | 89.56 ms | 98.27 ms |

The 100 ms worst-case target remains open on DMG. Three PU1 live-note tests per model measured 11.867–12.449 ms on DMG and 6.080–6.088 ms on GBC from the scheduled sequencer step to audio onset. Quantization can delay a newly written note until its scheduled step.

Sampling the emulated program counter outside known HALT locations gives an approximate activity indicator. This includes busy waiting. Bass FX reached about 98.2% on DMG during the exercise. Treat the available margin as small. Expanding cartridge ROM does not increase runtime RAM or CPU speed.

## Compatibility and scope

The emulator tests use isolated save images. Both models wrote and read back 17 distinct songs. Studio exercised 20 record positions including template space. Optional extension records consume 640 bytes in existing gaps and a 28-byte working copy. A damaged extension is ignored by the ROM. Keep backups before changing versions.

The visual comparison checks frame dimensions, image variation and pixel changes from RC18. A changed image can be expected during playback. These checks do not certify every possible combination. Physical console, cartridge and link tests remain outstanding.

594/594 release cases passed. Gallery comparison against RC18 yielded 853 unchanged frames, 51 changed and 10 new. No missing, invalid or flat frames were detected.
