# RC36 verification

## Live controls

Peak milliseconds between input and the displayed value in emulator VRAM. Each build was tested with 32 edits per control at intervals of 16, 24, 32, 48, 52, 64 and 80 frames on both models. All 1,344 edits registered on each build. These figures measure visual response. Audio onset depends on sequencer placement and is logged separately.

| Control | DMG RC35 | DMG RC36 | GBC RC35 | GBC RC36 |
|---|---:|---:|---:|---:|
| Oscillator level | 62.59 | 62.59 | 38.35 | 38.35 |
| ADSR | 68.99 | 68.99 | 40.42 | 40.42 |
| Bass drive | 66.76 | 66.76 | 36 | 36 |

The regression ceilings are 75 ms on DMG and 60 ms on GBC. The six measured peaks match RC35. An additional 448 ADSR edits used intervals of 19, 28, 37, 44, 55, 61 and 72 frames. The tests exclude physical LCD scanout and host audio buffering.

## Piano Roll navigation

The 150 BPM song navigation check observed 241 steps with zero skips on both models. The maximum gap between observed step changes was 8 frames on both models, compared with 7 on DMG and 8 on GBC in RC35. This is measured at frame resolution. No gap exceeded 9 frames. Loop mode also showed zero skips and a maximum of 7 frames on each model.

## Storage and stability

The ROM is 1 MiB with 128 KiB SRAM. Work RAM between the end of static data and the stack top remains at 1,908 bytes. This includes stack space. Redo occupies 1,399 bytes of bank 3 starting at offset 0x1200 after the startup cache has been consumed. The v9 song layout is unchanged.

201 targeted emulator checks passed, including guarded undo and redo, full song storage, PCM, navigation and DMG envelope rendering. The Piano Roll checks cover slide targets and missing destinations, compact slide/roll tiles, reverse selection, phrase jumps at both edges, transpose, cancellation, paste, and zoom. Extended DMG tests covered 4,224 frames each at 123, 199 and 240 BPM. Studio checks cover sample banks, file protection and song transfers. Full regression and extended physical cartridge testing remain pending.

## DMG captures

| Slide target | Missing destination |
|---|---|
| ![Slide](docs/rc36/slide-dmg.png) | ![Missing](docs/rc36/missing-dmg.png) |
| **Selection** | **Preview** |
| ![Range](docs/rc36/range-dmg.png) | ![Ghost](docs/rc36/ghost-dmg.png) |
