#ifndef SMP_SAVE_H
#define SMP_SAVE_H

// SRAM bank 2. Legacy slot 7 side data ends at offset 0x1504.
// 20 optional SML1 records (17 songs + 3 templates) end at 0x1aa4.
// Two steps per byte. Even steps use the low nibble, 0 follows the patch.
#define SML_PATTERN_BYTES (STEPS / 2u)
#define SML_BYTES (PATTERNS * SML_PATTERN_BYTES)
#define SML_RECORD_BYTES (8u + SML_BYTES)
#define SML_RECORD(slot) (EX + 0x1504u + (uint16_t)(slot) * SML_RECORD_BYTES)
#define SML_ACTIVE (EX + 0x1b00u)
#define SML_UNDO (EX + 0x1b40u)
#define SML_REDO (EX + 0x1b80u)
// Temporary brush (reset on project load) and phrase clipboard.
#define SML_BRUSH EX[0x1bc8u]
#define SML_PHRASE (EX+0x1bd0u)
#define SML_CLIP (EX + 0x1bc0u)
// Mirror occupied history entries in banks 5..14, never the saved songs.
#define SML_HISTORY(bank) (EX + 0x1c00u + ((bank) - 5u) * SML_BYTES)

#endif
