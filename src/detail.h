// Existing velocity codes 0..16 are unchanged. Extra articulation codes
// store the audible level directly. 17..31 half chance, 32+ rise, 48+ fall.
#define MODE(a) (((a)&63)<=16||!((a)&15)?0:(((a)>>4)&3))
#define VEL(a) (((a)&63)>16?(((a)&15)?((a)&15):15):((a)&63)?((a)-1)&15:15)
#define PACK(a,v) (((a)&192)|(MODE(a)?((a)&48)|((v)?(v):1):((v)+1)))
extern volatile int8_t roll_slope[2];
void detail(uint8_t op);
