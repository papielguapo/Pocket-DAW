# RC38 Break preview

Stop playback in Playlist. Hold SELECT and tap B, release both, then tap SELECT. Choose 8, 12 or 16 bars. Toggle each available track with A in Intro, Verse, Hook, Break and Outro. Review Apply to Song and confirm with A. SELECT + up/down jumps between markers.

This preview keeps eight patterns and twenty save slots. Use a copy of your save. New arrangements use the existing BREAK marker. Earlier RC38 Bridge markers also display as BREAK. No compressed save is written by this ROM.

Four builder and save checks passed on DMG and CGB for the BREAK update. The previous Bridge build passed 209 targeted emulator checks. The peak visual edit times were 68.99 ms DMG and 40.43 ms CGB across 1,344 edits. Playlist navigation had zero skipped steps over 241 steps per model and mode. No physical device testing.

The separate tests/pattern_pool38.py capacity experiment combines existing records into paired banks. It reserves 24 KiB for active bank changes and undo/redo plus one worst-case replacement record. It does not map the resulting stream into cartridge banks or change the sequencer. The cartridge still needs new clip addressing, active-bank handling, history isolation and a safe save migration before P09-P16 can ship.
