# Pocket DAW RC8 · Sound Designer checks

RC8 focuses on changing a sound while the sequencer is running. It keeps existing controls, sample slots and the v9 save format. Measurements below use the binjgb emulator with the CGB and DMG configurations. They do not measure analog output latency or flash cartridge behavior.

## Editing the envelope during playback

A 150 BPM loop plays four adjacent 808 notes. Each run changes all four ADSR controls, makes one isolated Release edit, leaves the editor, undoes the change, then redoes it. The test verifies the values on re-entry, the pattern data, audio activity, transport continuity and a stack guard. It runs from both OSC and ENV on PU1, PU2 and Bass.

| Maximum over six cases per model | CGB RC7 | CGB RC8 | DMG RC7 | DMG RC8 |
|---|---:|---:|---:|---:|
| Longest run of identical stereo samples | 402 ms | 13 ms | 405 ms | 28 ms |
| Consecutive frames with the 808 inactive | 24 | 1 | 24 | 1 |
| Final isolated Release edit to visible digits | 30 frames | 2 frames | 78 frames | 2 frames |

The first row measures an unchanged stereo signal, which can include a natural tail or silence. The second row checks the active PCM voice independently. The third row is visual feedback for an isolated edit after a burst. It is not the time to redraw the entire graph. One video frame is roughly 16.7 ms.

When the voice routing and mute state are compatible, normal live undo and redo keep the triggered sound active. Changing the PU1 bass assignment or track mutes, or moving through a transport mode with an external clock, can still require a reset. During playback a rapid sequence of taps on one ADSR control creates one undo step. Separate taps on different controls remain independent.

## Sequencer timing

The interval between sixteenth notes at 150 BPM should be 100 ms. These are the longest intervals observed during separate 720-frame runs sampled every 512 emulator clock cycles.

| Action | CGB RC7 | CGB RC8 | DMG RC7 | DMG RC8 |
|---|---:|---:|---:|---:|
| Change Attack | 160 ms | 115 ms | 237 ms | 144 ms |
| Move through SEQ | 134 ms | 117 ms | 193 ms | 126 ms |
| Move through FX | 134 ms | 119 ms | 203 ms | 132 ms |

There is still timing variation, particularly on DMG. Faders reuse their graphics across SEQ and FX. Envelope edits update the number first. A superseded curve can be discarded before upload when another adjustment is waiting. The previous complete graph stays visible in the meantime.

## Memory and compatibility

- The pattern clipboard uses 163 bytes of temporary SRAM in bank 1, offsets `0x714–0x7B6`. This leaves the following song block at `0x800` intact. Only the running session treats the clipboard as valid.
- The start of free WRAM moved from `0xDE95` to `0xDDF2`, leaving another 163 bytes available for the stack. The ROM remains 512 KiB with 128 KiB of battery RAM.
- A local full archive opened all 17 songs and started playback on both emulated models. Studio compared each exported song byte for byte with the original after pattern copying and after live ADSR edits with undo and redo. All 17 matched in each of the four runs.
- The editor comparison covered 33 states per model. Tile maps and the 1,440 bytes of envelope graphics matched RC7 at every checkpoint. The CGB images matched. On DMG, the existing gray palette transition can still arrive late during PCM playback. The comparison tracked those palette boundaries separately.

## Reproduce

```powershell
./build.ps1
python tests/release.py
./tests/studio.ps1
node tests/emulate.cjs cgb designerLive env 0
node tests/emulate.cjs dmg designerLive osc 2
node tests/emulate.cjs dmg patterncopy
```

Use channel 0 for PU1, 1 for PU2 and 2 for Bass. Append `dry` to the live test to exit the history menu without changing the sound. The release suite uses synthetic projects for the new regression tests. The local music archive is not required.

Release result: 426/426 emulator checks and four Studio suites passed.
