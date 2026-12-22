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

// Bank 1: gaps after each 1284-byte side block at multiples of 2048.
// Ten bytes per pulse lane: eight packed low nibbles plus two high-bit masks.
// Bank 3, following the 12-byte live record state.
#define PU_PAINT(t) EX[0x1f5c+(t)]
#define PU_DATA (EX+0x510u)
#define PU_BYTES 160u
#define PU_UNDO (PU_DATA+PU_BYTES)
#define PU_REDO (PU_UNDO+PU_BYTES)
#define PU_CLIP (PU_REDO+PU_BYTES)
#define PU_PHRASE (PU_CLIP+20)
#define PU_HISTORY(b) (EX+0xd10u+(((b)-5u)>>2)*2048u+(((b)-5u)&3)*PU_BYTES)
// Banks 5..14, beyond the last undo byte (0x1e10). Two records per bank.
#define PU_RECORD(slot) (EX+0x1e20u+((slot)&1u)*168u)
#define PU_BANK(slot) (5+((slot)>>1))
#ifdef PULSE_ACCESS
static uint8_t pulse_get(uint8_t p,uint8_t t,uint8_t x){
    uint8_t *a=PU_DATA+20*p+10*t,v;
    PRO_BANK(1);
    v=a[x>>1];v=x&1?v>>4:v&15;
    if(a[8+(x>>3)]&(1u<<(x&7)))v+=16;
    PRO_BANK(3);
    return v<=19?v:0;
}
#ifdef PULSE_WRITE
static void pulse_put(uint8_t p,uint8_t t,uint8_t x,uint8_t v){
    uint8_t *a=PU_DATA+20*p+10*t,*b=a+(x>>1),mask=1u<<(x&7);
    PRO_BANK(1);
    *b=x&1?(*b&15)|(v<<4):(*b&240)|(v&15);
    b=a+8+(x>>3);
    *b=(*b&~mask)|(v>=16?mask:0);
    PRO_BANK(3);
}

#endif
#endif
#endif
