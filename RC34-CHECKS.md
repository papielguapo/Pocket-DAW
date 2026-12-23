# RC34 verification

## Live controls

Peak milliseconds between input and the displayed value in emulator VRAM. Each build was tested with 32 edits per control at intervals of 16, 24, 32, 48, 52, 64 and 80 frames on both models. All 1,344 edits registered on each build. These figures measure visual response. Audio onset depends on sequencer placement and is logged separately.

| Control | DMG RC33 | DMG RC34 | GBC RC33 | GBC RC34 |
|---|---:|---:|---:|---:|
| Oscillator level | 62.59 | 62.59 | 38.35 | 38.35 |
| ADSR | 68.99 | 68.99 | 48.04 | 40.42 |
| Bass drive | 66.76 | 66.76 | 36 | 36 |

The regression ceilings are 75 ms on DMG and 60 ms on GBC. The GBC peak fell by 7.62 ms. DMG retained its RC33 peak. An additional 448 ADSR edits at intervals of 19, 28, 37, 44, 55, 61 and 72 frames peaked at 67.28 ms on DMG and 33.46 ms on GBC. The measurements exclude display scanout and host buffering.

## Storage and stability

The ROM is 1 MiB with 128 KiB SRAM. Work RAM between the end of static data and the stack top remains at 1,908 bytes. This includes stack space. Redo occupies 1,399 bytes of bank 3 starting at offset 0x1200 after the startup cache has been consumed. The v9 song layout is unchanged.

107 targeted emulator checks passed, including guarded undo and redo, full song storage, PCM, navigation and DMG envelope rendering. Two additional redraw checks confirm that changing Attack moves the trace and restoring it recovers the original tiles. Extended DMG tests covered 4,224 frames each at 123, 199 and 240 BPM. Studio checks cover sample banks, file protection and song transfers. Full regression and extended physical cartridge testing remain pending.
