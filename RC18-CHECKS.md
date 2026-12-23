# Pocket DAW RC18

Use Pocket-DAW-RC18.gb with a **copy** of an existing save named Pocket-DAW-RC18.sav. Keep a backup of the original. The save format has not changed.

## Changes

- The PCM timer fills inactive voice buffers with sixteen centered bytes using SM83 stores. The mixer, oscilloscope and note retriggers still see neutral samples.
- Both DMG and CGB can interrupt the scope upload after a strip to handle a level or duty adjustment.
- The scale preview table uses 12 bytes in HRAM at FFD0 through FFDB, leaving 12 more bytes between static data and the stack. The PCM controls end at FFCF.
- Linear One Shot morphing now advances at most one phase per update. Curved envelopes and clocked loops keep their planned phase changes.
- Release tests fingerprint the ROM, linker symbols and CPU listing before and after the suite.

## Emulator results

| Measurement | DMG | GBC |
|---|---:|---:|
| Bass button to audio, median | 28.76 ms | 18.25 ms |
| Bass button to audio, maximum | 41.78 ms | 29.12 ms |
| Prior RC17 maximum | 42.52 ms | 29.31 ms |
| Visible value update in VRAM, maximum | 95.44 ms | 90.54 ms |
| Skipped steps over 672 edits per model | 0 | 0 |
| Distinct test songs saved and reloaded | 17 | 17 |

Sound Lab measures 32 presses per channel. Visual timing covers OSC level, ADSR and Bass Drive at seven edit intervals. Neither test includes host buffering or physical display scanout.

Isolated PCM peak differences between consecutive 8-bit samples were 52 idle and 51 editing on DMG, 52 in both cases on CGB. These figures are a diagnostic for transient changes. They cannot rule out audible clicks.

## Verification

Run the following from the source checkout after building. Keep the build fixed during testing.

```
python tests/release.py
python tests/edit_clock.py --max-ms 100
node tests/audio_response.cjs
node tests/emulate.cjs dmg slots
node tests/emulate.cjs cgb slots
./tests/studio.ps1
```

Open Screens.html locally to compare GBC and DMG screens against the RC15 reference set. The Checks folder includes the machine-readable results.

Physical tests remain open. On each model, use a spare MBC5 cartridge with 128 KiB SRAM. Record the headphone output during playback, rapid menu changes and repeated ADSR and Bass FX edits. Verify a save in a spare slot after power cycling. Compare against an idle take at identical gain and tempo.
