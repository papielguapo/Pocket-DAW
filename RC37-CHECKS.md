# RC37 verification

## Live controls

Peak milliseconds between input and the displayed value in emulator VRAM. Each build was tested with 32 edits per control at intervals of 16, 24, 32, 48, 52, 64 and 80 frames on both models. All 1,344 edits registered on each build. These figures measure visual response. Audio onset depends on sequencer placement and is logged separately.

| Control | DMG RC36 | DMG RC37 | GBC RC36 | GBC RC37 |
|---|---:|---:|---:|---:|
| Oscillator level | 62.59 | 62.41 | 38.35 | 38.35 |
| ADSR | 68.99 | 68.99 | 40.42 | 40.43 |
| Bass drive | 66.76 | 66.76 | 36 | 36 |

An additional 448 edits registered without skips. Their peak changed from 67.28 to 67.41 ms on DMG and stayed at 33.46 ms on GBC. Playlist navigation in loop and song tests recorded 241 steps per model and mode with no skipped steps, matching RC36.

## Storage and stability

The ROM is 1 MiB with 128 KiB SRAM. Work RAM between the end of static data and the stack top remains at 1,908 bytes. This includes stack space. Redo occupies 1,399 bytes of bank 3 starting at offset 0x1200 after the startup cache has been consumed. The v9 song layout is unchanged.

209 targeted emulator checks passed, including guarded undo and redo, full song storage, PCM, navigation and DMG envelope rendering. Extended DMG tests covered 4,224 frames each at 123, 199 and 240 BPM. Studio checks cover sample banks, file protection and song transfers. Full regression and extended physical cartridge testing remain pending.

## DMG captures

![Form](docs/rc37/form-dmg.png) ![Build](docs/rc37/plan-dmg.png) ![Review](docs/rc37/review-dmg.png) ![Intro](docs/rc37/intro-dmg.png) ![Hook](docs/rc37/hook-dmg.png) ![Limit](docs/rc37/blocked-dmg.png)
