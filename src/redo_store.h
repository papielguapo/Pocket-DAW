// Bank 3 after read_cache(). DRUMBUF ends at offset 0x1120.
// Only access with bank 3 mapped. This is scratch, never part of a song.
#define REDO_IMAGE ((Project *)(EX+0x1200u))
typedef char redo_fits_before_frequencies[sizeof(Project)<=0x600u?1:-1];
