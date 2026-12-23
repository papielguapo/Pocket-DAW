# RC28 · Shared UI and capacity

## Rendering contract

Compare the left (RC27) and right (RC28) halves of preview.png. The top row is GBC and the bottom row is DMG. Screens.html contains the emulator gallery. Controls reuse the existing transfer sizes, palette slots and tile IDs. The 18 shared tiles occupy 288 bytes in the original ROM bank. The byte comparison against the archived RC27 ROM found 135 differences confined to artwork and the global checksum.

## Capacity

The 1 MiB ROM has 30 unused banks of 16 KiB, or 480 KiB. These can carry factory assets but cannot store user edits. The 128 KiB SRAM remains compatible with 17 songs and three user templates. Song history uses unoccupied slots 8–17. Native audio remains two pulse voices, one wave voice and one noise voice.

One reserved song footprint includes 1152 bytes for the project slot, 1284 bytes of side data, 2432 bytes of mix data, 72 bytes of sample locks and 32 bytes of production settings. This totals 4972 bytes before bank alignment and shared metadata. These regions are not contiguous. Free space in one region does not enlarge the others.

## Expansion options for a future branch

1. Measure the non-default mix and velocity fields of representative songs. Prototype sparse storage outside the active playback path. Retain the current raw format as a worst-case fallback. Never assume a fixed number of extra songs from average compression.
2. Keep the eight active patterns in memory. An additional pattern needs 128 bytes for four tracks of notes and durations, 208 for velocity and 64 for automation alone. Eight more would require at least 3200 bytes per project before per-pattern metadata, history and editing buffers. Extra patterns would extend the arrangement rather than add hardware voices.
3. For an experimental save format, preserve the original file, version every record, verify checksums, simulate interrupted writes, and round-trip all song and template slots in both ROM and Studio before migration. Never decode a whole song on the audio interrupt.
4. For simultaneous percussion, use pre-rendered layers when independent editing is unnecessary. Software PCM mixing requires a separate CPU and fidelity budget.

Physical cartridge and console tests are still required. Timings refer to emulated input-to-VRAM and scheduled-step-to-output intervals.
