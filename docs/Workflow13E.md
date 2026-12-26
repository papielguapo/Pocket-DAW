# Workflow 13E playback checks

The Channel Rack now checks the playback clock between sections of the redraw. Step dispatch remains cooperative. The 1 MiB ROM keeps the static memory boundary at DC3B.

| Metric | GBC | DMG |
| --- | ---: | ---: |
| Maximum PU2 onset shift on return with B, 12P | 16.83 ms | 13.29 ms |
| Same test, 13E | 1.82 ms | 2.51 ms |
| Full Rack redraw in song follow, 13E | 63.79 ms | 111.42 ms |
| Pinned Rack redraw, 13E | 46.07 ms | 85.82 ms |

Onset shift compares 36 PU2 attacks with an uninterrupted run of the same build at 150 BPM in Binjgb. With five additional input offsets the largest shifts were 2.51 ms on each model, rounded. Screen completion still exceeds the 30/60 ms targets. The pinned redraw increased by 0.21 ms on GBC and 0.98 ms on DMG versus 12P.

The emulator suite passed 74 checks, 32 bar transitions and 84 reference images. SameBoy 1.0.5 completed 75 returns per model over 3,600 frames each with no skipped steps detected. Physical hardware and mobile audio buffers remain unverified. Keep a backup of your save.

ROM SHA-256 `bc82bededf24aaf3443af522b068eedcc7a6c74be2d9259e86d9f8e93465202d`
