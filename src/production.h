// SRAM bank 1. Side blocks end at 0504, 0D04, 1504 and 1D04.
// Clipboard ends at 07B7. Pulse history consumes 4,4,2 records of 160 bytes.
// Leave the active payload outside every history block and song record.
#define PROD (EX+0x7c0u)
#define PROD_BYTES 28
#define PROD_SLOT(n) (EX+((n)==0?0x7e0u:(n)<4?0xf90u+32u*((n)-1):(n)<7?0x1790u+32u*((n)-4):0x1e50u+32u*((n)-7)))
#define GROOVE(i) PROD[i]
#define LONG_SEQ PROD[13]
#define TSTEP(i,x) PROD[14u+4u*(i)+(x)]
#define SLICE_ROW PROD[26]
#define SLICE_DIV PROD[27]

// HRAM follows the piano pitch scratch (FFDC..FFEB). Interrupts read
// the slice selector only, never touch a switchable SRAM window.
#define HIT_LAG (*(volatile uint8_t *)0xffec)
#define SLICE_KEY (*(volatile uint8_t *)0xffed)
#define ACTIVE_TABLES (*(volatile uint8_t *)0xffee)
