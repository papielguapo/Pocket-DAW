# Sustained playback

## Alpha 45.0 · Quick Edit and save protection

Idle undo copies check the target slot before each chunk. If all history slots are busy, retries stop until the next edit. The latest undo remains available. The fullLive emulator test fills the ten candidate areas with full and partial signatures, compares their bytes after painting, and checks undo. The maxForm case exercises 64 bars. Both are part of the 336-case release run.

## Alpha 14.0 · Live note entry

Eight consecutive taps spaced by cursor moves took 3 frames each on CGB and 5 on DMG in the livePaintPulse emulator scenario. The previous run measured 3–5 and 5–9. These are input-to-memory times, not speaker latency. The editor stages 192 bytes per eligible idle pass in an unused undo slot. Full history, active link, or back-to-back edits can fall back to a normal copy. Static allocations end at 0xDE94, leaving 364 bytes for stack and runtime use. The liveHistory test checks four successive undos and redos with lane data.

## Alpha 13.7 · Playback, memory and pulse editing

- On both emulated models, switch PU1 and PU2 from Kick to Pluck and Bass to Pluck. Check the names and attributes. Paint a mixed pattern, copy a sound through Used, inspect rack, playlist and mixer, and reload PUL1. Corrupt optional metadata to check fallback.
- With playback active, eight button presses reached note memory in 2–5 frames on CGB and 5–9 frames on DMG. This is edit latency, not measured audio latency. The live volume sweeps at 90, 140, 150, 180 and 220 BPM recorded no skipped steps in the test window.
- Stereo zoom replaces one tile column per sweep. Each model exercised freeze, resume, source changes, transport and return to peak/RMS meters.
- The ROM remains 512 KiB with 128 KiB SRAM. Bank 3 uses three temporary bytes at offsets 0x1F5C–0x1F5E, following the live recorder state. The saved layout is unchanged. The linker reports 0xDE8E as the end of static allocations, leaving 370 bytes up to 0xE000 for stack and runtime use. The 32-byte guard survived the live paint test. This is not a worst-case stack measurement.

## Alpha 13.6 · Speech, graphics and PCM

- Run `python tests/release.py` after building the ROM. Set `POCKET_CAPTURE_DIR` to an empty folder to inspect the rendered frames.
- The final emulator run passed 315 of 316 cases on the first attempt. DMG drawIntegrity 3 read VRAM at a display transition. The test now waits for HBlank or VBlank. All 26 draw cases passed on the same ROM after that correction, including the 2,048-byte tile comparison.
- Both models traversed 33 shortcut topics and 52 pages. The [shortcut index](docs/Shortcuts.md) uses the CGB captures. Speech tests check the grid, selected syllable, release row and 36 playback addresses.
- The PCM timer now checks fixed voice slots directly. Each model matched 1,024 reference bytes for decoding and 1,024 for mixing. The pulse preview test observed sound register activity within one emulated frame on five presses per model. This does not measure speaker latency or demonstrate a speedup on hardware.
- Studio passed six checks including save transfers and stem rendering. Hardware listening and cartridge tests remain open.

## Alpha 13.3 · Audio and live editing

The OSC test changes PU1 level 60 times over 720 emulated frames while a song plays at 150 BPM. Run `node tests/emulate.cjs cgb oscTiming` and repeat with `dmg`. The last column counts frames from the generated button edge to the changed instrument value in memory. Audio output latency depends on the device and is outside this test.

| Model | Changes seen on 13.2 | Changes seen on 13.3 | Steps missed on 13.3 | Longest 13.3 gap between steps | Max input delay on 13.3 |
|---|---:|---:|---:|---:|---:|
| DMG | 9/60 | 60/60 | 0 | 9 frames | 3 frames |
| CGB | 19/60 | 60/60 | 0 | 7 frames | 2 frames |

A separate Studio Profile run at 150 BPM used the Playlist with a custom startup sound. Both models completed 23 loops in ten emulated minutes.

| Model | Steps | Missed steps | Frame range | Effective BPM |
|---|---:|---:|---:|---:|
| DMG | 6,001 | 0 | 4–8 | 150.02 |
| CGB | 6,000 | 0 | 4–8 | 150.00 |

Run `node tests/emulate.cjs cgb playlistTiming 10 playlist` or switch to `dmg`. The complete test suite uses `python tests/release.py`. Keep the matching GBDK object listings and symbol file in `build`. The PCM tests call the compiled routines in an in-memory copy and compare the results with reference arithmetic. The save test injects a write fault and checks the error, retry and reload paths.

Static WRAM ends at `0xDE8D`, leaving 371 bytes to `0xE000` for the stack and interrupt overhead. A sentinel left 117 bytes untouched in both sample-lock tests. This is a measurement of one workload. The save remains 128 KiB. These are binjgb emulator runs. Physical cartridges, power loss during an actual save, audio output and end-to-end latency still need hardware tests.

## Alpha 13.2 · Studio and Pocket Worm

The Studio Playlist test ran for ten emulated minutes per model at 150 BPM, using the starter save. Both runs completed 23 loops. The minimum and maximum show the gap between consecutive step changes in video frames.

| Model | Steps | Missed steps | Frame range | Effective BPM |
|---|---:|---:|---:|---:|
| DMG | 6,001 | 0 | 4–9 | 150.02 |
| CGB | 6,000 | 0 | 5–7 | 150.00 |

Run `node tests/emulate.cjs cgb playlistTiming 10 playlist` and repeat with `dmg`. The timing run used a build with a custom startup sample. The test measures sequencer progress at frame resolution. Physical hardware and end-to-end audio latency still need testing.

The linker places the end of static WRAM at `0xDE86`, leaving 378 bytes up to `0xE000` for the stack and interrupt overhead. A memory sentinel left 124 bytes untouched during the sample-lock test and at least 209 during the map and ranking tests. Those are observations for these specific runs. No extra static allocation is needed for the maps or leaderboards.

The 128 KiB save keeps its 17 songs and three templates. In SRAM bank 2, the optional 20 × 72-byte sample records span `0x1504–0x1AA3`. The editor uses `0x1B00–0x1E7F` for temporary locks and history. Six independent 64-byte Pocket Worm tables use `0x1E80–0x1FFF`. Each has a four-byte header and five entries. An entry uses one byte for fruit, two for moves and nine for a packed name.

Run `python tests/release.py` for both model suites. The relevant cases are `drawIntegrity`, `sampleLock`, `wormLevels` and `wormRank`. The `fruit` and `visual` cases exercise Classic and automatic steering with playback.

## Alpha 8

98/98 emulator checks passed. Studio profile, 150 BPM, 30 emulated minutes per model, 70 loops each. CGB advanced 17,999 steps with a maximum gap of 8 frames. DMG advanced 18,000 with a maximum gap of 12 frames. Neither run skipped steps or changed project data. Pulse preview took one emulated frame and recording took one to two. These measurements exclude device audio buffering and physical hardware.

## Input bursts and playback

Run `node tests/emulate.cjs cgb moveBurst` or substitute `dmg`. With playback active, 12 right presses spaced four frames apart reached step 13 by frame 50 on CGB and 56 on DMG. This measures cursor state, not speaker or LCD latency.

In `playlistTiming 10` at 150 BPM, both emulated models completed 23 loops without skipped steps or project changes. Maximum observed step intervals were 7 frames on CGB and 12 on DMG.

## Studio Playlist after the redraw fix

Keep the Studio profile enabled. During playback the Playlist now updates only the bar indicator, leaving the grid intact. Edits still use the normal redraw path.

The same four-bar song at 140 BPM ran for one emulated hour per model in binjgb. Each run completed 525 loops, responded to Stop and retained the original project bytes at the minute checks. No step positions were skipped by the sampler. The longest gaps improved on both models.

| Model | Before, frames | After, frames | Gaps over 12 frames before | After |
|---|---:|---:|---:|---:|
| GBC | 28 | 8 | 6,298 | 0 |
| DMG | 42 | 12 | 2,720 | 0 |

[Studio results per minute](playlist-studio.csv) use the public ROM. The earlier baseline used a custom startup sound. These measurements track sequencer progress at frame resolution. They do not measure analog audio, input latency or physical consoles. DMG still has more timing variation than GBC.

After building, run these checks with the local binjgb configuration. The optional final argument sets the number of emulated minutes. Omit it for a one-minute check. The test also checks the position marker and its removal after Stop.

```sh
node tests/emulate.cjs cgb playlistTiming 60
node tests/emulate.cjs dmg playlistTiming 60
```

## Baseline before the fix

Tests used binjgb with the Producer build at b490c4b and a custom startup sound. These are accelerated emulation results. Physical consoles, analog audio quality and input-to-audio latency remain unverified.

| Test | Minutes per model | Longest gap, CGB frames | Longest gap, DMG frames |
|---|---:|---:|---:|
| Channel Rack loop | 20 | 8 | 10 |
| Mixer loop | 20 | 8 | 13 |
| Full-screen stereo scope loop | 20 | 12 | 12 |
| Playlist, Studio profile | 60 | 28 | 42 |
| Same song, Channel Rack | 5 | 7 | 10 |
| Playlist, Live flag set in test memory | 5 | 7 | 10 |
| Playlist, Live selected in Settings | 20 | 8 | 10 |

All 14 sessions completed and responded to Stop. The project bytes matched the starting snapshot at each minute and after stopping. This covers five hours in aggregate, with one continuous hour per model as the longest run. It does not test writing saves or editing while playing.

[Minute-by-minute data](playback.csv) records cumulative counters per run. Each frame the test sampled the sequencer step. The max column counts frames between observed changes, long counts gaps over 12 frames, and skips counts intermediate positions unseen by the frame sampler. Silent measures the longest stretch in frames with no active audio channel reported by NR52. These counters cannot establish whether individual notes were audible or lost.

The Studio Playlist reached gaps of roughly 469 ms in CGB mode and 703 ms in DMG mode. The comparison with the rack and Live profile makes Playlist redraws worth investigating. The runs used different durations, so the results do not establish an upper bound on jitter.
