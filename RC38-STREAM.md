# RC38 · 16-pattern experiments

**Do not install the test binaries on a cartridge.** They use a disposable SRAM layout and reuse P07/P08 as playback buffers. The default editor still has eight patterns. Neither the old song slots nor the new directory can safely be written over the other. The regular ROM remains unchanged.

Run tests/rc38.ps1 in PowerShell with the local GBDK and binjgb paths configured. The script builds two separate test cartridges. It fails the latency gate on DMG. Never use a personal save in this test.

## Storage

The MBC5 test uses a directory in bank 0, two working pages in 5 and 6, and 240 sectors of 256 bytes in 7–14. It stores two generations of directory metadata per slot, allocates new sectors before switching the committed entry and checks the compressed stream before restoring the active pages. The upper 512 bytes of each data bank are excluded. Capacity is shared. Twenty slots do not guarantee that twenty incompressible projects fit.

Tests on both models populated and read 20 synthetic songs with 16 note signatures each. The stress case rewrote three slots with dense data before the next overwrite was rejected. The prior version survived. A damaged stream was also rejected. The original v9 editor does not call this writer.

## Sequencer

The harness copies the two restored pages through a file between emulator instances. It runs the DAW engine with one four-track pattern per bar, in ascending order, while moving in Playlist. It checks all 16 positions and the first note in the playing row. It does not test arbitrary per-track clips. The comparison uses the RC37 ROM alternating two static rows, with the same tempo and navigation, not identical musical content.

| Emulator | RC37 mean / max step | Test mean / max step | RC37 peak edit | Test peak edit |
|---|---|---|---|---|
| DMG | 100.03 / 122 ms | 100.04 / 122 ms | 72.15 ms | 80.25 ms |
| GBC | 100.01 / 113 ms | 100.01 / 113 ms | 42.74 ms | 43.47 ms |

551 measured step periods per model at 150 BPM, no skipped steps. The separate knob test ran 672 edits per model. The first implementation let history claim page banks and reached 562.08 ms. Excluding them from extended history reduced this to 81.49 ms. Moving transfers off quarter-note boundaries reduced the peak to 80.25 ms, above the 75 ms DMG gate. This measures VRAM feedback, not sound latency.

## Release blockers

Separate editor state from playback buffers, support arbitrary clip IDs and rests, connect the compressed directory to save/load with safe migration and a full-space warning, preserve undo history without borrowing pool sectors and pass the RC37 latency comparison. No physical hardware test has run.
