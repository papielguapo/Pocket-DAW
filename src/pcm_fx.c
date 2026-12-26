#pragma bank 22
#include "studio.h"
extern void music_deadline(void);
#include "ui_parts.h"
#include "bass.h"
static uint8_t drive_sample(uint8_t v){
    int16_t n=((int16_t)v-8)*(drive+2);
    return n<=-16?0:n>=14?15:8+(n>>1);
}
static void load_native(uint8_t kind) {
    uint8_t i, a, b;
    volatile uint8_t *ram = (volatile uint8_t *)0xFF30;
    static const uint8_t reese[16]={0x02,0x35,0x76,0x65,0x54,0x55,0x68,0x9b,0xcd,0xef,0xdc,0xba,0x99,0xab,0xcd,0xef};
    NR30_REG=0;
    for(i=0;i<16;++i) {
        if(kind>=32&&kind<48){
            uint8_t t=kind&3,p=project.user_wave[i],q=bass_cycles[(kind-32)>>2][i];
            if(t==3)t=4;
            a=(((p>>4)*(4-t)+(q>>4)*t)>>2);
            b=(((p&15)*(4-t)+(q&15)*t)>>2);
        }else if(kind==31||kind==9||(kind>=FIRST_BASS&&kind<BASS_END)){
            b=kind==31?reese[i]:kind==9?project.user_wave[i]:bass_cycles[kind-FIRST_BASS][i];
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
// Pan uses bits 0..1. Pack the five noise texture selectors above pulse pan.
static uint8_t texture(uint8_t k,int8_t d){
    uint8_t n=k==4?4:k-6,shift=2+2*(n%3),*p=MIX->pan+n/3,v;
    PRO_BANK(4);v=(*p>>shift)&3;if(v>2)v=0;
    if(d){v=(v+3+d)%3;*p=(*p&~(3<<shift))|(v<<shift);}
    PRO_BANK(3);return v;
}
// Live noise state in bank 3 scratch, outside the save/undo payload.
#define air_mode EX[0x1f35]
#define air_last EX[0x1f36]
#define air_seed EX[0x1f37]
#define air_base EX[0x1f38]
#define air_time (*(uint16_t*)(EX+0x1f39))
static void air_tick(void){
    uint16_t dt=clock_read()-air_time;
    uint8_t code,step=dt>>2;
    if(dt>=240||!(NR52_REG&8)){env_active&=~8;return;}
    if(step==air_last)return;
    if(air_last==255)air_base=NR43_REG>>4;
    air_last=step;code=NR43_REG;
    if(air_mode==1){
        // Narrow irregular transients between stretches of low-clock noise.
        air_seed=air_seed*5+17;
        NR43_REG=(code&15)|((air_seed>>6)==0?(air_base>>1)<<4:0xd0);
    }else{
        uint8_t t=step&31;if(t>15)t=31-t;
        t=air_base+2+(t>>2);NR43_REG=(code&15)|((t>13?13:t)<<4);
    }
}
// The timer reads the same descriptor layout from WRAM as from the ROM kit.
// Called while the replacement voice is inactive, before publication.
extern volatile uint16_t pcm_index[4];
extern uint16_t bass_offset;
uint16_t bass_sample_size(void);
uint16_t chop_slot[2];
// The generated units have two independent bandwidths, on banks 27-29.
// Select one by pitch class in a three-octave cycle. No fetch in the sound ISR
// beyond the existing packed PCM reader.
extern volatile uint8_t pcm_bank[4];
uint8_t voice_key;
static const char * const units[]={
    "AH","EH","EE","OH","OO","UH","AY","AI","OW","MM","SS","SH",
    "BA","BE","BI","BO","BU","DA","DE","DI","DO","DU","KA","KO",
    "PA","PE","PI","PO","PU","TA","TE","TI","TO","TU","MA","MO"
};
static void speak(void){
    uint8_t i=(osc_note-1)%36;
    pcm_bank[2]=27+i/12;
    chop_slot[0]=512u+1152u*(i%12)+(_cpu==CGB_TYPE?0:768);
    chop_slot[1]=_cpu==CGB_TYPE?768:384;
    pcm_index[2]=(uint16_t)chop_slot;pcm_stride[2]=256;
}
static void voice_panel(void){
    static const char * const keys[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    uint8_t i,x,y;
    memset(screen+60,0,120);memset(attributes+60,5,120);
    for(i=0;i<36;i++){
        x=1+(i%6)*3;y=3+i/6;
        text(x,y,units[i]);
        if(i==voice_key){tile(x-1,y,30);memset(attributes+y*20+x-1,9,3);}
    }
    memset(screen+46,0,14);
    text(8,2,keys[voice_key%12]);tile(10,2,17+voice_key/12);
    text(13,2,"A:TEST");
    memset(screen+182,0,16);text(2,9,"UNIT");number(8,9,voice_key+1);
    text(10,9,"/36");text(15,9,units[voice_key]);
    if(!focus){
        memset(screen+320,0,20);
        text(0,17,PAD_UP ":ENG " PAD_LR ":UNIT B:BACK");
    }
}
static void slice_sample(uint8_t count){
    uint16_t bytes=bass_sample_size();
    uint8_t part=((osc_note-1)%12)%count;
    uint16_t span=bytes/count;
    if(!span)return;
    chop_slot[0]=bass_offset+part*span;
    chop_slot[1]=part+1==count?bytes-part*span:span;
    pcm_index[2]=(uint16_t)chop_slot;
    pcm_stride[2]=256;
}
static void pcm_controls(uint8_t k){
    uint8_t noise=k>=16,trim,group,ch=k?3:2,p=playing?source_pat(ch):pattern,x=playing?play_step:cursor,i,v,fx=0,crush=0;
    if(noise)k-=16;
    if(playing&&p<8&&(project.chain[p][1]&(k?128:8)))x>>=1;
    PRO_BANK(4);v=MIX->level[k?3+k:2];
    if(p<8&&(playing||nav==8||nav==11))fx=MIX->pat[p].automation[ch][x];

    if(k&&p<8)crush=(MIX->pat[p].automation[1][x]>>5)&3;
    trim=MIX->pan[k?3+k:2]>>2;PRO_BANK(3);
    // Each of the 64 pan extensions encodes group, gate and start in base 3.
    static const uint8_t decoded[]={0,1,2,4,5,6,8,9,10,16,17,18,20,21,22,24,25,26,32,33,34,36,37,38,40,41,42,48,49,50,52,53,54,56,57,58,64,65,66,68,69,70,72,73,74,80,81,82,84,85,86,88,89,90,96,97,98,100,101,102,104,105,106,112};
    trim=decoded[trim];group=trim>>4;
    if(k){
        cut_id[noise]=group;
        if(group&&group<5&&group==cut_id[!noise]){
            if(noise){pcm_active[3]=0;reps[3]=0;}
            else{NR42_REG=0;reps[4]=0;}
        }
    }
    if(noise){
        air_mode=texture(k,0);env_active&=~8;
        if(air_mode){air_time=clock_read();air_last=255;env_active|=8;}
        return;
    }
    trim_start[ch]=trim&3;gate_shift[ch]=(trim>>2)&3;
    reversed[ch]=(v^fx)&128;
    i=(fx>>5)&3;
    if(!k){if(i)drive=i*2+1;if((v&112)==80)speak();else if(v&48)slice_sample((v&48)>>2);return;}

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
#include "rack_panels.h"
#define LIST_RENDERER
#include "menu_order.h"
// Home, Windows and Transport preserve the rack tile set, palette and
// instrument data. Never retain a snapshot across an editor or bank swap.
extern uint8_t bank38;
extern volatile uint8_t footer_line;
uint8_t rack_restore,rack_cache_state;
uint8_t rack_map[320];
uint8_t rack_color[320];
static void rack_snapshot(void){
    static uint8_t pat,bank,running,mode,pinned,voice,step,grid,footer;
    uint8_t i;
    uint8_t view=song_mode;
    rack_restore=0;
    if(tools_open||sound_dialog||confirm_action||selecting||phrase_place||
       linkmode||live||dj_next||message||(options&144)==144){rack_cache_state=0;return;}
    if(nav){
        if(rack_cache_state==1&&(nav==1||(nav==3&&playing))&&screen[40]==35&&
           screen[80+60*track]==(zone?0:30)&&
           running==playing&&bank==bank38&&mode==view&&pinned==EX[0x1f87]){
            voice=track;step=cursor;grid=zone;footer=footer_line;
            run(37,11);
            rack_cache_state=nav==3?254:2;
        }else if(rack_cache_state<2||bank!=bank38||running!=playing||mode!=view)rack_cache_state=0;
        // 254 is reserved for Home, outside the follow and pinned states.
        if(rack_cache_state==254){
            if(nav!=3)rack_cache_state=0;
            else{run(37,14);rack_restore=3;}
        }
        return;
    }
    if(rack_cache_state>=2&&(proedges&J_B)&&(pat==pattern||(playing&&song_mode&&!pinned&&EX[0x1f88]))&&bank==bank38&&running==playing&&
       mode==view&&voice==track&&step==cursor&&grid==zone&&pinned==EX[0x1f87]){
        // Header, meters and playback marker must always be live.
        // Home owns a different toolbar and transport palette.
        if(rack_cache_state!=254&&(LCDC_REG&8))run(37,15);
        run(13,4);
        run(37,12);
        run(1,0);
        if(_cpu==CGB_TYPE){
            memset(attributes+20,8,20);run(18,9);
        }
        for(i=0;i<4;i++)if(!TAKEN(i)&&screen[89+60*i]!=10)screen[89+60*i]=peaks[i]?7:6;
        if(playing&&!pinned)run(30,46);
        if(playing&&pinned){
            // A pinned grid has an embedded highlight as well as the ruler.
            for(i=0;i<4;i++)if(!TAKEN(i)){
                uint8_t x,*lane=screen+103+60*i;
                if(rack_cache_state!=255)for(x=0;x<16;x++){
                    if(grid&&i==voice&&x==cursor)continue;
                    if(lane[x]==99){
                        lane[x]=97;
                        if(i>=2)attributes[103+60*i+x]=i==2?5:4;
                        break;
                    }
                    else if(lane[x]==98){lane[x]=(x&4)?105:96;break;}
                }
                if(play_step<16&&source_pat(i)==pattern&&!(grid&&i==voice&&play_step==cursor))
                {
                    lane[play_step]=lane[play_step]==97?99:98;
                    if(i>=2&&lane[play_step]==98)attributes[103+60*i+play_step]=(play_step&4)?7:6;
                }
            }
        }
        footer_line=footer;rack_restore=pat==pattern?1:2;
    }
    rack_cache_state=1;pat=pattern;bank=bank38;running=playing;mode=view;pinned=EX[0x1f87];
}
void pcm_fx_bank(uint8_t op){
    if(op==148){rack_snapshot();return;}
    if(op==144){voice_panel();return;}
    if(op==145){text(0,2,"V");text(1,2,units[(proarg-1)%36]);tile(3,2,0);return;}
    if(op==143){
        uint8_t count=(EX[2178]&48)>>2;
        if(project.inst[2].wave==3&&(EX[2178]&112)==80)text(0,2,"SPEECH");
        else if(project.inst[2].wave==3&&count){text(0,2,"SMP");number(4,2,count);}
        else if(project.inst[2].wave==3&&(EX[2178]&64))text(0,2,"SMP MELO");
        else text(0,2,project.inst[2].wave==3?"ENG:PCM":PU_LOCK?BPU?"ENG:PU2":"ENG:PU1":"ENG:WAV");
        return;
    }
    if(op==142){air_tick();return;}

    if(op>=133&&op<=135){noise_panel(op-133);return;}
    if(op==131||op==132){bass_control(op==131?1:-1);return;}

    if(op>=128){
    if(op==140||op==141){edit_list(op==141);return;}
    if(op==146||op==147){song_list(op==147);return;}
        produce(op-128);return;
    }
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
