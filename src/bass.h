#ifndef BASS_H
#define BASS_H
// v9 instrument ids 0..9 keep their original meanings. 9 is user-drawn.
#define FIRST_BASS 10
#define BASS_COUNT 20
#define BASS_END (FIRST_BASS+BASS_COUNT)
#define PU_BASS 30
#define PU_LOCK (project.inst[2].wave>=PU_BASS)
#define BPU (project.inst[2].wave-PU_BASS)
#define TAKEN(t) ((t)<2 && project.inst[2].wave==PU_BASS+(t))
uint8_t drum_pu(uint8_t kind);
#define BASS_ROWS (4+BASS_COUNT)
extern const uint8_t bass_cycles[][16];
extern const char * const bass_names[];
#endif
