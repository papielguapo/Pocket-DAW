# Sustained playback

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
