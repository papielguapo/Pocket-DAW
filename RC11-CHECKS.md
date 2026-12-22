# RC11 · Creative tools and playback checks

The test cartridge is a 512 KiB dual-mode MBC5 ROM with 128 KiB battery SRAM. Both cartridge checksums pass. Its SHA-256 is `5e75f4f711971f8d8db437b874d1df9bc92148c66f7d9abb881856a2640eba41`.

## What was measured

- The binjgb emulator passed **490/490** initial checks. An additional **10/10** checks measured triplet levels on PU1, PU2, native WAV and PCM, and steered Pocket Worm to a naturally spawned gold fruit on each model. The level test waits for the retrigger countdown to be armed before sampling the first gain. The two progression cases also passed again with a crown tile assertion.
- Four additional five-minute Studio sessions covered the Playlist and Channel Rack on both models. All four looped without a skipped step or a changed project. The display checks exercised 33 states at 123, 150, 199 and 240 BPM on DMG.
- All 17 occupied project slots opened in both models. Editing a sound and copying a pattern with a full save left the stored records unchanged. All four Windows Studio test groups passed, including sample replacement, waveform table isolation, save transfers and validation.
- Ghost tests covered duration, moving, transposing, cancelling, copying and drum hits. Brush tests covered the two pulses, Bass and a drum, including rising and falling levels. Measured register or PCM gain sequences were 5 → 7 → 9 and 13 → 11 → 9. Native WAV used 1 → 2 → 3 and 3 → 2 → 1. These are control levels, not acoustic loudness measurements.
- Sound tests covered named patch recall, A/B switching, single-note, pattern and channel targeting, motion, and undo/redo of Load All. Full instruments and envelopes remain channel-wide. Existing notes retain their sound assignments unless Load All is confirmed.
- The progression test places fruit on a planned route, checks locks, all five personal bests, isolated corruption, pauses, music and the final celebration. A separate steering-only run collected seven fruit at their actual spawn positions.

## Step timing

At 150 BPM a sixteenth note lasts 100 ms. The table shows the **longest observed gap** in milliseconds for each 720-frame workload. It measures the sequencer step counter. Input latency, speaker latency and physical cartridge performance require separate measurements.

| Workload | CGB RC10.2 | CGB RC11 | DMG RC10.2 | DMG RC11 |
| --- | ---: | ---: | ---: | ---: |
| Rack | 118 | 112 | 128 | 128 |
| Loop | 121 | 113 | 130 | 129 |
| Open Bass FX | 115 | 110 | 136 | 136 |
| Piano Roll | 119 | 111 | 126 | 123 |
| Playlist | 117 | 112 | 125 | 124 |
| Scope | 119 | 111 | 122 | 127 |
| XY | 117 | 110 | 124 | 125 |
| Idle | 117 | 104 | 122 | 116 |
| ADSR | 120 | 112 | 137 | 137 |

RC11 recorded zero skipped steps in the 18 timing runs. Mean intervals ranged from 99.97 to 100.10 ms. DMG still has peaks during ADSR and Bass FX. The DMG monitor maxima increased by 5 ms in Scope and 1 ms in XY. These are individual runs in emulation. Retest on physical hardware with a full save before treating the timing as a release guarantee.

## Compatibility and memory

Songs retain the v9 layout. Nine personal instruments occupy 336 bytes in unused areas of SRAM bank 15. The five timed boards use 20 bytes in bank 2 following the SML1 records. Existing rankings use the same 384 bytes. Moving an individual song does not copy these cartridge-wide extras. Keep a backup of the complete save.

Static WRAM ends at `0xDDED`, leaving 531 bytes for stack and runtime use, down three bytes from RC10.2. This is the linker margin, not a measured stack high-water mark. Bank 12 has 445 bytes before the relocated preview table. The new ROM is marked PDWAVE12. Use RC11 Studio for editing, which accepts PDWAVE11 and PDWAVE12.

## Reproduce the main checks

With the project toolchain and local test fixtures configured, run the following in PowerShell.

```powershell
./build.ps1
python tests/release.py
python tests/step_clock.py build/pocket-daw.gb
./tests/studio.ps1
node tests/emulate.cjs dmg dmgBands
foreach ($tempo in 123,199,240) { node tests/emulate.cjs dmg dmgBands --long "--bpm=$tempo" }
foreach ($model in 'cgb','dmg') {
    node tests/emulate.cjs $model playlistTiming 5 playlist
    node tests/emulate.cjs $model playlistTiming 5 rack
}
```
