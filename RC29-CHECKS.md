# RC29 · Save and history checks

ROM size 1 MiB. MBC5 with 128 KiB SRAM. Save format v9. Keep an independent backup of the matching ROM and save. This distribution contains no personal save data.

## Storage

- 20 editable song slots. Songs 18–20 occupy the three previous personal template records, without a migration write.
- Five factory starters use independent reversible flags. Removing a starter disables it in this save. The ROM data remains available for Restore.
- Dedicated one-step undo and redo work at capacity. Additional snapshots may use unused slots 8–17. Do not rely on additional steps when filling the cartridge.
- To reuse a song, open it and choose a different Save Slot before saving. There is no automatic free-slot selection.

## Emulator results

- DMG and CGB saved and reloaded 20 distinct tempos, cancelled replacement of occupied slots, and verified the source after saving a variation to another slot.
- With all slots full, undo and redo preserved the compared song regions byte for byte. Tests used disposable emulator memory.
- Removing and restoring all five starters left the legacy personal records intact. Studio tested the three flag bytes in isolation and round trips across the last three slots.
- Editing clock peaks across 672 edits per model matched RC28 at 87.39 ms on DMG and 65.80 ms on CGB. 35 of 42 timing records were identical. Six sequencer-to-audio measurements matched. These are emulator observations, not end-to-end hardware guarantees.
- The initial main navigation test pressed A an extra time after choosing a factory starter. Both models passed after correcting that input sequence on the same ROM. See Checks/final.log and Checks/retest.log.

Real cartridges, power loss and long sessions on physical hardware have not been tested.
