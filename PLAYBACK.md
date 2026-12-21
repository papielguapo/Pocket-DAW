# Sustained playback

**Use Settings → Profile → Live for Playlist playback.** At 140 BPM a sixteenth takes about 6.4 frames. The Studio profile showed uneven step timing on the Playlist, even though transport kept running. Switching to Live from Settings reduced the longest observed interval to 8 frames in CGB mode and 10 in DMG mode over 20 minutes.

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
