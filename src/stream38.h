/* Playback cache experiment: stage a complete 16-step pattern into the
   inactive row, 1 slice per step. Only used in a disposable emulator build.
   Two raw 8-pattern pages in SRAM 5/6. The editor must never write a row
   during staging. Marker bits belong to the arrangement, not the clip. */
#include "smp_save.h"
#define STREAM38_STRIDE 640u
static void stage38(uint8_t pat,uint8_t dest,uint8_t step){
    uint8_t buf[48];
    const uint8_t *base=EX+STREAM38_STRIDE*(pat&7);
    PRO_BANK(5+(pat>>3));
    if(step<4){
        memcpy(project.notes[dest][step],base+16*step,16);
        memcpy(project.lengths[dest][step],base+64+16*step,16);
    }else if(step==4){
        memcpy(project.hits[dest],base+128,20);
        memcpy(project.fx[dest],base+148,6);
        memcpy(project.chain[dest],base+154,8);
        project.mode[dest]=base[162];
    }else if(step<9){
        uint8_t offset=(step-5)*40;
        memcpy(buf,base+163+offset,40);
        PRO_BANK(3);memcpy(LANE(dest,0)+offset,buf,40);
    }else if(step<15){
        uint8_t offset=(step-9)*48,n=step==14?32:48;
        memcpy(buf,base+323+offset,n);
        PRO_BANK(4);memcpy((uint8_t*)&MIX->pat[dest]+offset,buf,n);
    }else{
        memcpy(buf,base+595,32);
        PRO_BANK(4);memcpy(MIX->pulseSlides[dest],buf,4);
        PRO_BANK(1);memcpy(PU_DATA+20*dest,buf+4,20);
        PRO_BANK(2);memcpy(SML_ACTIVE+8*dest,buf+24,8);
    }
    PRO_BANK(3);
}
