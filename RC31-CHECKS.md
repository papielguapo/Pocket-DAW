# RC31 verification

## Live controls

Peak milliseconds between input and the displayed value in emulator VRAM. Each build was tested with 32 edits per control at intervals of 16, 24, 32, 48, 52, 64 and 80 frames on both models. All 1,344 edits registered on each build. These figures measure visual response. Audio onset depends on sequencer placement and is logged separately.

| Control | DMG RC30 Worm | DMG RC31 | GBC RC30 Worm | GBC RC31 |
|---|---:|---:|---:|---:|
| Oscillator level | 87.39 | 73.15 | 38.91 | 42.26 |
| ADSR | 85.73 | 82.71 | 65.8 | 44.26 |
| Bass drive | 75.98 | 74.58 | 44.7 | 37.22 |

Release limits are 90 ms on DMG and 80 ms on GBC. Stretch targets are 75 and 60 ms respectively.

## Storage and stability

The ROM is 1 MiB with 128 KiB SRAM. Work RAM between the end of static data and the stack top increased from 509 to 1,908 bytes. This includes stack space. Redo occupies 1,399 bytes of bank 3 starting at offset 0x1200 after the startup cache has been consumed. The v9 song layout is unchanged.

63 targeted emulator checks passed, including guarded undo and redo, full song storage, PCM, navigation and DMG envelope rendering. Studio checks cover sample banks, file protection and song transfers. Full regression and extended physical cartridge testing remain pending.
