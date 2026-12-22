#pragma bank 17
#include "studio.h"
uint16_t bass_sample_size(void);
// Bank 4 EX[2178] is Mix.level[2]. Direct addressing avoids an SDCC optimizer fault.
static uint8_t slices;
static uint16_t window_size(void){
    uint8_t trim,panBytes[3];
    uint16_t size=bass_sample_size(),skip=0;
    PRO_BANK(4);slices=(EX[2178]&112)==80?36:(EX[2178]&48)>>2;memcpy(panBytes,MIX->pan,3);PRO_BANK(3);trim=panBytes[2]>>2;
    if(slices==36)return _cpu==CGB_TYPE?768:384;
    if(slices)size/=slices;
    // Gate and start are absolute positions, even for reversed playback.
    if(trim%3==1)skip=size>>4;
    if(trim%3==2)skip=size>>3;
    return (size>>((trim/3)%3))-skip;
}

static uint16_t stride_for(uint8_t n){return pcm_tuning[n-1];}
void audible_widths(void){
    uint8_t x,n,j,oct,*notes=project.notes[pattern][2],len,global=project.song[8],last,mel=run(25,0);
    uint16_t size=0,left,speed,width,ramp,next;
    if(project.inst[2].wave==3){
        size=window_size();
        if(_cpu!=CGB_TYPE)size=size+size;
    }
    last=global;oct=wave_plot[49]&3;
    for(x=0;x<16;x++){
        n=notes[x];if(!n)continue;
        if(mel){
            uint8_t slot=run(25,224+x);
            if(slot!=last){
                last=project.song[8]=slot;
                size=window_size();project.song[8]=global;
                if(_cpu!=CGB_TYPE)size+=size;
            }
        }
        len=project.lengths[pattern][2][x]*8;
        if(!size){wave_plot[50+x]=len;continue;}
        if(oct==1&&n<=84)n+=12;
        else if(oct==2&&n>12)n-=12;
        speed=slices?256:stride_for(n);left=size;width=0;
        if((project.fx[pattern][1]&(1u<<x))&&speed<32000){
            for(j=x+1;j<16&&!notes[j];j++);
            next=speed+(speed>>1);if(j<16)next=stride_for(notes[j]);
            // The legacy pitch ramp lasts 1/16 second on both models.
            ramp=(speed>>2)+(next>>2);
            if(left>ramp){left-=ramp;width=(project.bpm+15u)/30u;speed=next;}
            else speed=(speed>>1)+(next>>1);
        }
        // Divide before multiplication to stay within the 16-bit budget.
        width+=(((left+7u)/15u)*project.bpm+(speed>>2))/speed;
        wave_plot[50+x]=!width?1:width<len?width:len;
    }
}
