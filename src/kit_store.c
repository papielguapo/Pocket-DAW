#pragma bank 25
#include "studio.h"
uint8_t aliases(uint8_t op);
void pack_label(uint8_t *p,const uint8_t *s);
// Ten independent 144-byte gaps after the paired PU records in banks 5..14.
// Never copy pattern steps, melodic aliases or the low mute bits of Bass.
static void kit_copy(void *a,const void *b,uint8_t n){memcpy(a,b,n);}
uint8_t drum_kit(uint8_t *slot,Mix *mix){
    uint8_t bank=5+EX[0x1eA5],save=EX[0x1eb0],*b=wave_plot+128;
    uint8_t i,j=0,sum=93;
    if(bank>14)return 0;
    if(save){
        kit_copy(b,project.song+9,7);kit_copy(b+7,EX+1280,4);
        kit_copy(b+11,project.inst+3,4);
        PRO_BANK(4);kit_copy(b+15,mix->level+4,9);kit_copy(b+24,mix->pan+4,9);
        kit_copy(b+33,mix->mute+4,9);b[42]=mix->mute[3];b[43]=mix->mute[2];
        for(i=1;i<=9;i++){aliases(240+i);kit_copy(b+44+(i-1)*8,wave_plot,8);}
        PRO_BANK(3);kit_copy(b+116,project.name,12);
    }else{
        PRO_BANK(bank);i=slot[0];j=slot[1];kit_copy(b,slot+2,128);PRO_BANK(3);
        if(i!=213)return 0;
    }
    for(i=0;i<128;i++)sum=(sum<<1)+(sum>>7)+b[i];
    if(save){
        PRO_BANK(bank);slot[0]=0;kit_copy(slot+2,b,128);slot[1]=sum;slot[0]=213;PRO_BANK(3);
    }else{
        if(j!=sum)return 0;
        remember_change();
        // Undo borrows wave_plot, so stage again after the snapshot.
        PRO_BANK(bank);kit_copy(b,slot+2,128);PRO_BANK(3);
        kit_copy(project.song+9,b,7);kit_copy(EX+1280,b+7,4);kit_copy(project.inst+3,b+11,4);
        PRO_BANK(4);kit_copy(mix->level+4,b+15,9);kit_copy(mix->pan+4,b+24,9);
        kit_copy(mix->mute+4,b+33,9);mix->mute[3]=(mix->mute[3]&3)|(b[42]&252);
        mix->mute[2]=(mix->mute[2]&251)|(b[43]&4);
        for(i=1;i<=9;i++){
            uint8_t *p=(uint8_t*)mix->labels[i-1],*s=b+44+(i-1)*8;
            if(EX[2326]==254)pack_label(p,s);else{kit_copy(p,s,8);p[8]=0;}
        }
        PRO_BANK(3);mark_changed();
    }
    return 1;
}
