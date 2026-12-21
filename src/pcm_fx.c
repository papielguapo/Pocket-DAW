#pragma bank 22
#include "studio.h"
#include "bass.h"
static uint8_t drive_sample(uint8_t v){
    int16_t n=((int16_t)v-8)*(drive+2);
    return n<=-16?0:n>=14?15:8+(n>>1);
}
static void load_native(uint8_t kind) {
    uint8_t i, a, b;
    volatile uint8_t *ram = (volatile uint8_t *)0xFF30;
    NR30_REG=0;
    for(i=0;i<16;++i) {
        if(kind==9||(kind>=FIRST_BASS&&kind<BASS_END)){
            b=kind==9?project.user_wave[i]:bass_cycles[kind-FIRST_BASS][i];
            a=b>>4;b&=15;
        }else if(kind==0) { a=i<8?2*i:31-2*i; b=i<8?a+1:a-1; }
        else if(kind==1) { a=i; b=i; }
        else { a=i<8?15:0; b=a; }
        if(drive){a=drive_sample(a);b=drive_sample(b);}
        ram[i]=(a<<4)|b;
    }
}
// HRAM scratch for the active PCM voices, outside the OAM DMA routine.
volatile __at (0xFFB0) uint8_t reversed[4];
volatile __at (0xFFB4) uint8_t drum_amp[16];
extern volatile uint8_t drum_sat;
#define drum_fades (*(volatile uint8_t *)0xFFCF)
volatile __at (0xFFC5) uint8_t gate_shift[4];
volatile __at (0xFFC9) uint8_t trim_start[4];
volatile __at (0xFFCD) uint8_t cut_id[2];
static void pcm_controls(uint8_t k){
    uint8_t noise=k>=16,trim,group,ch=k?3:2,p=playing?source_pat(ch):pattern,x=playing?play_step:cursor,i,v,fx=0,crush=0;
    if(noise)k-=16;
    if(playing&&p<8&&(project.chain[p][1]&(k?128:8)))x>>=1;
    PRO_BANK(4);v=MIX->level[k?3+k:2];
    if(p<8&&(playing||nav==8||nav==11))fx=MIX->pat[p].automation[ch][x];

    if(k&&p<8)crush=(MIX->pat[p].automation[1][x]>>5)&3;
    PRO_BANK(3);
    PRO_BANK(4);trim=MIX->pan[k?3+k:2]>>2;PRO_BANK(3);
    group=trim/9;
    if(k){
        cut_id[noise]=group;
        if(group&&group<5&&group==cut_id[!noise]){
            if(noise){pcm_active[3]=0;reps[3]=0;}
            else{NR42_REG=0;reps[4]=0;}
        }
    }
    if(noise)return;
    trim_start[ch]=trim%3;gate_shift[ch]=(trim/3)%3;
    reversed[ch]=(v^fx)&128;
    i=(fx>>5)&3;
    if(!k){if(i)drive=i*2+1;return;}

    drum_sat=i?i*2+1:(v>>4)&7;
    if(drum_sat||crush)for(i=0;i<16;i++){
        int16_t n=((int16_t)i-8)*(drum_sat+2);
        if(n>14)n=14;if(n< -16)n=-16;
        if(crush){
            // Round magnitude, then restore sign. Keep silence at code 8.
            uint8_t mag=n<0?-n:n;
            mag=(mag+(1u<<crush))&~((1u<<(crush+1))-1);
            if(mag>14)mag=14;
            n=n<0?-(int16_t)mag:mag;
        }
        n*=pcm_gain[3]>>4;
        drum_amp[i]=8+(n<0?-((-n+16)>>5):((n+16)>>5));
    }
    if(crush)drum_sat=1;
}
#include "produce.h"
// Precomputed 48x48 stereo grid avoids 192 point calls on every source change.
static const uint8_t xy_grid[]={
128,0,0,0,32,0,0,0,8,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,1,1,0,2,1,4,0,8,1,16,0,32,1,64,0,128,
0,128,0,64,0,32,0,16,0,8,0,4,0,2,0,1,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,1,0,0,0,4,0,0,0,16,0,0,0,64,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,128,1,0,2,32,4,0,8,
8,16,0,32,2,64,0,128,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,128,0,64,4,32,0,16,
16,8,0,4,64,2,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
0,1,0,2,0,4,0,8,0,16,0,32,0,64,170,128,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,170,0,129,0,0,0,33,0,0,0,9,0,0,0,3,0,170,0,
1,0,0,0,4,0,0,0,16,0,0,0,64,0,170,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,170,0,0,128,0,64,0,32,0,16,0,8,0,4,0,2,170,1,
0,128,0,64,0,32,0,16,0,8,0,4,0,2,0,1,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,1,0,0,0,5,0,0,0,17,0,0,0,65,0,0,0,
128,0,0,0,32,0,0,0,8,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,0,1,0,2,0,4,0,8,0,16,0,32,0,64,0,128,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,128,0,64,4,32,0,16,
16,8,0,4,64,2,0,1,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,128,1,0,2,32,4,0,8,
8,16,0,32,2,64,0,128,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
1,0,0,0,4,0,0,0,16,0,0,0,64,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,1,128,0,64,1,32,0,16,1,8,0,4,1,2,0,1,
0,1,0,2,0,4,0,8,0,16,0,32,0,64,0,128,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,128,0,0,0,32,0,0,0,8,0,0,0,2,0,0,0,
};
#include "rack_panels.h"
void pcm_fx_bank(uint8_t op){
    if(op==140||op==141){instrument_list(op==141);return;}
    if(op>=133&&op<=135){noise_panel(op-133);return;}
    if(op==131||op==132){bass_control(op==131?1:-1);return;}
    if(op==121){memcpy(wave_plot,xy_grid,576);memcpy(wave_plot+576,xy_grid,576);return;}
    if(op>=128){produce(op-128);return;}
    if(op==120){clip_view();return;}
    if(op>=32)load_native(op-32);
    else {
        pcm_controls(op);
        if(op>0&&op<=5){
            uint8_t m[3];
            PRO_BANK(4);
            memcpy(m,MIX->mute,3);
            drum_fades=((m[0]>>(op+2))&1)|((m[1]>>(op+1))&2);
            PRO_BANK(3);
        }
    }
}
