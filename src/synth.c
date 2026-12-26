#pragma bank 12
#include "studio.h"
#include "ui_parts.h"
#include "production.h"
#include "bass.h"
void bass_gain(uint8_t vol);
uint8_t env_active,peaks[13],osc_note;
typedef struct {uint8_t a,d,s,r,top,hi,now,stage,base,hit,key;uint16_t time;} Envelope;
static Envelope env[3];
uint16_t morph_age;
uint8_t morph_last;
static void begin(uint8_t ch){
    Envelope *q=env+ch;
    uint8_t *p=MIX->adsr[ch];
    PRO_BANK(4);
    uint8_t seq=((p[0]&2)||(ACTIVE_TABLES&(1<<ch)))&&(ch<2||project.inst[2].wave<3||project.inst[2].wave>8);
    if((p[0]&1)||seq){
        q->hit=ch<2?MIX->level[ch]>>4:project.inst[2].wave==3?128:0;q->key=osc_note;
        q->a=(p[1]&15)*6;q->d=(p[2]&15)*8;q->s=p[3]&15;q->r=(p[4]&15)*8;
        if(!(p[0]&1)){q->a=q->d=q->r=0;q->s=15;}
        PRO_BANK(3);
        q->top=playing?levels[ch]:project.inst[ch].volume;
        // Exact rounded 4-bit product without a general division.
        {uint16_t z=q->top*q->s+7;q->s=(z+1+(z>>4))>>4;}q->hi=128|(frequencies[osc_note-1]>>8);
        q->now=255;q->stage=seq?2:0;q->base=0;q->time=clock_read();if(ch==2)morph_last=0;
        env_active|=1<<ch;
    }
    PRO_BANK(3);
}
static void release(uint8_t ch){
    Envelope *q=env+ch;
    if(q->stage&1)return;
    q->stage=1;q->time=clock_read();q->base=q->now==255?0:q->now;
}
void route(uint8_t ch,uint8_t pos);
void wave_load(uint8_t kind);
extern volatile uint8_t wave_hi;
// One clock for pitch, level, pan and duty. Read the packed lane only
// while enabled. The upper six bits of byte zero hold duty deltas 2-4.
static uint8_t motion(uint8_t ch,uint8_t level,uint16_t dt){
    uint8_t *m=MIX->mod[ch],*a=MIX->adsr[ch],step,v,d,k,morph;
    PRO_BANK(4);
    v=(MIX->motionClock>>(ch+ch))&3;
    step=playing&&v?(play_step>>(v-1)):(dt>>(3+((m[0]&8)>>3)+((m[1]&8)>>2)));
    morph=m[0]>>4;
    if((step&4)&&(ACTIVE_TABLES&(1<<ch))){
        PRO_BANK(1);v=TSTEP(ch,step&3);PRO_BANK(4);
        d=v&3;v=(v>>2)&15;
    }else{
        step&=3;v=a[step+1]>>4;
        d=step?(a[0]>>(step*2))&3:0;
    }
    if(ch==2&&morph>=5&&active_wave[2]==9&&((a[0]>>4)&7)==4)v=0;
    PRO_BANK(3);
    k=ch==2&&PU_LOCK?BPU:ch;
    if(k==2&&(pcm_active[0]||pcm_active[1]||pcm_active[2]||pcm_active[3]))return level;
    route(k,(v&3)==3?0:(v&3)?v&3:pan[ch]);
    if(k<2){
        d=(project.inst[ch].duty+d)<<6;
        if(k)NR21_REG=d;else NR11_REG=d;
    }else if(active_wave[2]==9&&morph>=5){
        morph_age=dt;
        run(30,0);
    }else if(d!=env[2].base){
        // Wave RAM is only writable with the DAC off. Leave PCM alone.
        if(d&&active_wave[2]==9&&morph&&morph<=4)wave_load(32+(morph-1)*4+d);
        else wave_load(!d?active_wave[2]:d==1?FIRST_BASS:d==2?1:2);
        NR30_REG=128;NR34_REG=wave_hi;env[2].base=d;
    }
    return v>=12?0:level>>(v>>2);
}
// Four contours in semitones, clocked from the note onset on either pulse.
static const int8_t contour[4][8]={
    {12,0,-8,-14,-18,-21,-23,-24},{24,9,-3,-9,-12,-15,-17,-18},
    {26,4,19,-3,14,0,9,-4},{20,31,2,23,-2,15,-5,-9}
};
static void hit_pitch(Envelope *q,uint8_t ch,uint16_t age){
    int8_t n=q->key+contour[q->hit-1][age>=28?7:age>>2];
    uint16_t f=frequencies[(n<13?13:n>96?96:n)-1];
    q->hi=128|(f>>8);
    if(ch){NR23_REG=f;NR24_REG=f>>8;}
    else{NR13_REG=f;NR14_REG=f>>8;}
}
// ADSR elapsed is below duration and the result fits in four bits.
static uint8_t ramp(uint8_t elapsed,uint8_t level,uint8_t duration){
    uint8_t out=0;
    uint16_t n,d;
    if(!level||!elapsed)return 0;
    n=(uint16_t)elapsed*level;d=(uint16_t)duration<<3;
    if(n>=d){n-=d;out=8;}d>>=1;
    if(n>=d){n-=d;out|=4;}d>>=1;
    if(n>=d){n-=d;out|=2;}
    return out+(n>=duration);
}
static void tick(void){
    uint8_t ch,v;
    uint16_t now=clock_read(),dt;
    if(env_active&8)run(22,142);
    for(ch=0;ch<3;ch++)if(env_active&(1<<ch)){
        Envelope *q=env+ch;
        if(!playing&&(uint16_t)(now-preview_time)>180)release(ch);
        dt=now-q->time;
        if(q->hit&&q->hit<=4&&!(q->stage&1))hit_pitch(q,ch,dt);
        if(q->stage&1){
            if(dt>=q->r){v=0;env_active&=~(1<<ch);}
            else v=q->base-ramp(dt,q->base,q->r);
        }else if(dt<q->a)v=ramp(dt,q->top,q->a);
        else if((dt-=q->a)<q->d)v=q->top-ramp(dt,q->top-q->s,q->d);
        else v=q->s;
        // The decay calculation consumes dt. The table clock always starts at note-on.
        if(q->stage==2)v=motion(ch,v,now-q->time);
        if(v==q->now)continue;
        q->now=v;
        if(!ch||(ch==2&&TAKEN(0))){NR12_REG=v<<4;if(v)NR14_REG=q->hi;continue;}
        if(ch==1||(ch==2&&TAKEN(1))){NR22_REG=v<<4;if(v)NR24_REG=q->hi;continue;}
        if(ch==2&&q->hit==128){
            if(pcm_active[2]&&!borrowed[2]&&!pcm_kind[2])bass_gain(v);
            else if(!pcm_active[2])env_active&=~4;
            continue;
        }
        if(ch==2&&!pcm_active[0]&&!pcm_active[1]&&!pcm_active[2]&&!pcm_active[3])
            NR32_REG=v>10?32:v>5?64:v?96:0;
    }
}
static const char * const names[]={"PULSE 1","PULSE 2","WAV GB"};
static const char * const duty[]={"1/8","1/4","1/2","3/4"};
static const char * const waves[]={"TRI","SAW","SQR","808","SNARE","HAT","CLAP","PERC","CRASH","DRAW"};
static const char * const labels[]={"SHAPE","LEVEL","ADSR","ATTACK","DECAY","SUSTAIN","RELEASE"};
static const uint8_t widths[]={2,4,8,12};
static void preview(void){
    uint8_t i,x,y,v,h,old=0,choice=0,shape;
    for(i=0;i<6;i++)if(screen[82+40*i]==30)choice=i;
    memset(screen+320,0,40);
    for(i=0;i<16;i++){
        if(track<2){
            shape=choice==4?project.inst[track].duty:choice==2?1:choice==3?0:2;
            v=i<widths[shape]?1:14;
        }else if(!choice)v=15-((const uint8_t*)0x76e0)[16*project.song[8]+i];
        else if(choice==1)v=15-(project.user_wave[i]>>4);
        else if(choice==2)v=i<8?15-2*i:2*i-15;
        else if(choice==3)v=15-i;
        else v=i<8?0:15;
        y=16+(v>>3);x=2+i;
        for(h=16;h<=17;h++){
            uint8_t code=h==y?(v&7):8;
            if(i&&((old^v)&8))code=h==y?(v&7)+9:17;
            if(_cpu==CGB_TYPE)tile(x,h,code==17?94:code==16?95:112+code);
            else if(h==y)tile(x,h,7);
        }
        old=v;
    }
}
uint8_t mod_page;
extern uint8_t notice;
static const char * const modnames[]={"VIBRATO","LFO RATE","ARP","OCTAVE","RANDOM","RESET","SAVE PRESET","LOAD PRESET","TONE","PWM","DETUNE"};
static const char * const tones[]={"CLEAN","SOFT","HOLLOW","PLUCK","BELL","ORGAN","LEAD","PAD","SUB","TICK","ACID","MIN ARP","MAJ ARP","GLASS","BRASS","WOBBLE"};
static const char * const arpnames[]={"OFF","MIN","MAJ","TBL"};
extern uint8_t voice_key;
static void patch_open(void);
static void patch_view(void);
static void patch_edit(int8_t dx);
static uint8_t last_staff,last_shape,last_level,last_sample,last_drive;
static void osc_panel(void){
    Instrument *in=project.inst+staff;
    uint8_t w=in->wave,sample=staff==2&&w>=4&&w<=8;
    uint8_t *env=MIX->adsr[staff],shape=staff<2?in->duty:w>=PU_BASS?PU_BASS+in->duty:w,bank=staff==2&&w>=3&&w<=8?project.song[w+5]:0;
    uint8_t i,x,y,id,v,t=128,first=focus>2?focus-2:0,thumb=9+focus,fill;
    uint8_t *m=MIX->mod[staff],bass=staff==2&&w==3;
    if(mod_page){
        if(staff<2){if(first>7)first=7;thumb=9+(focus*6+5)/10;}
        else{if(first>4)first=4;thumb=9+(focus*6+3)/7;}
    }
    extern uint8_t osc_pending;
    // The static plot uses 128..235. Installing a second tile set while
    // these IDs were visible briefly drew glyph fragments over the trace.
    osc_pending=0;
    if(screen[21]!=47||(mod_page&&notice==2)||screen[61]!=128||last_staff!=staff||last_shape!=shape||
       last_level!=in->volume||last_sample!=bank||last_drive!=MIX->drive){
        last_staff=staff;last_shape=shape;last_level=in->volume;last_sample=bank;last_drive=MIX->drive;
        proarg=staff;propmode=sample||bass?w-3:10;PRO_BANK(3);run(11,14);PRO_BANK(4);
    }
    MIX_AUDIO_YIELD();
    run(13,4);
    memset(screen+20,0,340);memset(attributes+20,0,340);
    text(1,1,mod_page?"MOD / PRESET":"OSC / ADSR");number(13,1,focus+1);tile(15,1,15);number(16,1,mod_page?staff<2?11:8:sample?3:7);tile(19,1,5);
    if(staff==2&&!sample&&!mod_page){
        run(22,143);
        tile(8,2,focus==7?30:28);
    }else text(1,2,bass?"808 PCM":names[staff]);text(10,2,staff==2&&w==9?"SEL+A:DRAW":"SEL+A:WAVE");
    if(mod_page)text(10,2,"SEL+" PAD_DOWN ":BANK");
    memset(attributes+20,9,20);memset(attributes+33,8,5);memset(attributes+41,3,9);
    if(!mod_page&&staff==2&&focus==7)memset(attributes+40,9,9);
    memset(attributes+50,1,10);memset(attributes+60,staff<2?staff+2:staff==2?(!mod_page&&bass&&(EX[2178]&112)==64?run(25,212):5):4,120);
    MIX_AUDIO_YIELD();
    // The full-resolution scope uses consecutive tile IDs, even in PLAY.
    {
        uint8_t *row=screen+61;
        for(y=0;y<6;y++){
            for(x=0;x<18;x++)*row++=t++;
            row+=2;
        }
    }
    MIX_AUDIO_YIELD();
    if(mod_page||(!sample&&staff!=2)){
        for(y=9;y<17;y++){tile(19,y,UI_RAIL_CELL(y,9,16));attributes[20*y+19]=1;}
        UI_GRIP(thumb);
    }
    if(!mod_page&&first>3)first=3;
    if(!mod_page&&staff==2)first=0;
    for(i=0;i<(mod_page?4:sample?3:staff==2?7:4);i++){
        if(!(i&1))MIX_AUDIO_YIELD();
        id=first+i;if(mod_page&&staff<2)id=(id+8)%11;y=9+(!mod_page&&staff==2?i:2*i);
        text(3,y,mod_page?(bass&&id<3?(id==0?"DRIVE":id==1?"GLIDE":"DECAY"):modnames[id]):!id&&bass?"SAMPLE":!id&&(staff<2||PU_LOCK)?"DUTY":sample&&id==2?"SAMPLE":labels[id]);
        // Value columns differ for wave names, tone presets and action arrows.
        x=!mod_page&&!id?10:mod_page&&id==8?11:mod_page&&id>=4&&id<8?17:13;
        if(first+i==focus){tile(1,y,30);memset(attributes+20*y+1,9,18);}
        else memset(attributes+20*y+x,3,19-x);
        if(mod_page){
            if(id==8){
                fill=m[2]>>4;text(11,y,tones[fill]);
            }else if(id>=9){
                v=m[id-9]>>4;fill=v;
                if(id==10){fill=v>7?v-8:v+7;text(14,y,v>7?"-":v?"+":" ");if(v>7)v=15-v;}
                number(15,y,v);
            }else if(id>=4){tile(17,y,30);continue;}
            else if(id==3){
                text(15,y,(m[3]&3)==1?"+1":(m[3]&3)==2?"-1":" 0");
                fill=(m[3]&3)==1?15:(m[3]&3)==2?0:8;
            }else if(!bass&&id==2){
                text(15,y,arpnames[m[2]&3]);fill=(m[2]&3)*5;
            }else{
                v=bass?(id==0?MIX->drive:id==1?MIX->glide:(env[0]&1)?env[2]&15:MIX->decay):m[id]&7;
                number(15,y,v);
                fill=(15*v+3)/(bass&&id?(id==1?8:(env[0]&1)?15:12):7);
            }
        }else if(!id&&bass){
            number(15,y,bank+1);fill=(bank*15+6)/12;
        }else if(!id){
            if(staff==2&&w>=FIRST_BASS&&w<PU_BASS)text(10,y,bass_names[w-FIRST_BASS]);else text(13,y,staff<2||w>=PU_BASS?duty[in->duty]:waves[w]);
            fill=staff<2||w>=PU_BASS?widths[in->duty]:w==9?15:w>=FIRST_BASS?((w-FIRST_BASS+3)*15)/(BASS_ROWS-1):w>=3?11:w*4;
        }else if(id==2&&!sample){
            tile(12,y,(env[0]&1)?243:241);tile(13,y,(env[0]&1)?244:242);
            text(15,y,(env[0]&1)?"ON":"OFF");continue;
        }else{
            v=id==1?in->volume:sample?bank:env[id-2]&15;
            number(15,y,v+(sample&&id==2));fill=sample&&id==2?(v*15+6)/12:v;
        }
        if(!mod_page&&staff==2){if(i!=focus)continue;y=15;}
        for(x=0;x<16;x++){
            uint16_t pos=20*y+22+x;
            t=!x?250:x==15?251:(x%4==0?238:236)+(x<fill);
            if(x==fill)t=!x?252:x==15?253:240;
            screen[pos]=t;
            attributes[pos]=x==fill?(first+i==focus?1:3):x<fill&&first+i==focus?1:6;
        }
    }
    if(mod_page){
        text(1,17,focus==(staff<2?5:2)&&!bass&&(m[2]&3)==3?"A:TABLE     B:OSC":notice==1?"SAVED       B:OSC":notice==2?"LOADED      B:OSC":notice==3?"EMPTY       B:OSC":focus>=(staff<2?7:4)?"A:USE       B:OSC":PAD_LR ":EDIT     B:BACK");
    }else{
    text(0,17,staff==2&&!sample&&focus==7?PAD_LR ":ENG A:TRY B:BACK":staff==2&&!sample&&!focus?PAD_UP ":ENG SEL+" PAD_UP ":LAB":"A:TRY SEL+" PAD_DOWN ":BANK B:X");
    }
    if(!mod_page&&bass&&(EX[2178]&112)==80)run(22,144);
    run(19,4);
    memset(attributes+340,8,20);
    // Finish copying the waveform to VRAM before starting the PCM timer workload.
    if(notice==4){
        i=(EX[2178]&112)==80?voice_key+1:1;notice=0;PRO_BANK(3);preview_time=clock_read();trigger(2,i);PRO_BANK(4);
    }
}
static void edit_osc(void){
    uint8_t e=proedges,k=prokeys;
    int8_t dx=(e&J_RIGHT)?1:(e&J_LEFT)?-1:0;
    Instrument *in=project.inst+staff;
    uint8_t w=in->wave,n=staff==2&&w>=4&&w<=8?3:7,*p;
    if(mod_page==9){patch_edit(dx);return;}
    if(((k&J_SELECT)&&(e&J_DOWN))||(mod_page==1&&focus>=(staff<2?9:6)&&dx)){
        patch_open();return;
    }
    if((k&J_SELECT)&&(e&J_UP)){mod_page=7;focus=0;return;}
    if(mod_page==7){if(e&J_SELECT){mod_page=0;focus=EX[0x1f41];return;}run(16,23);return;}
    if(mod_page==3){run(10,11);return;}
    if(mod_page==2){
        if(dx)focus=(focus+13+dx)%13;
        if(e&J_A)run(11,20);
        return;
    }
    if((k&J_SELECT)&&dx){staff=(staff+3+dx)%3;mod_page=focus=0;return;}
    if((k&J_SELECT)&&(e&J_A)){
        if(staff==2&&w==9){track=2;studio=drum_piano=mod_page=0;page=5;}
        else{mod_page=2;focus=0;}
        return;
    }
    if(e==J_SELECT){
        mod_page=!mod_page?4:mod_page==4?1:mod_page==1?(staff==2&&w>=3&&w<=8?0:5):mod_page==5?6:mod_page==6?7:0;
        focus=notice=0;return;
    }
    if(mod_page>=4){run(19,6);return;}
    if(mod_page){run(10,10);return;}
    if(staff==2&&n==7)n=8;
    if(e&J_DOWN)focus=(focus+1)%n;
    if(e&J_UP)focus=(focus+n-1)%n;
    if(dx){
        if(playing&&n!=3&&focus>=3&&focus<=6){run(14,12);return;}
        if(playing&&focus==1){run(14,13);return;}
        if(playing)run(14,11);
        else{if(!gesture){remember_change();gesture=1;}mark_changed();}
        if(staff==2&&(focus==7||!focus)){run(20,dx>0?11:12);if(focus==7)return;}
        else if(!focus){
            in->wave=0;in->duty=(in->duty+4+dx)&3;
        }else if(focus==1)in->volume=(in->volume+16+dx)&15;
        else if(n==3){p=&project.song[w+5];*p=(*p+13+dx)%13;}
        else{
            PRO_BANK(4);p=MIX->adsr[staff];
            if(focus==2)p[0]^=1;
            else{p[0]|=1;p[focus-2]=(p[focus-2]&240)|((p[focus-2]+16+dx)&15);}
            PRO_BANK(3);
        }
    }
    if(playing&&dx)run(25,215);
    if(!playing&&(dx||(e&J_A))){
        silence();if(staff==2&&in->wave==3){notice=4;return;}preview_time=clock_read();trigger(staff,staff<2?37:in->wave==3?1:25);
    }
}
#include "pitch_bands.h"
void synth_bank(uint8_t op){
    if(op>=30){pitch_bands(op);return;}
    if(op==16){patch_open();return;}
    if(op==14){
        uint8_t w=project.inst[staff].wave;
        // Redraw only the existing 108 tiles, never the surrounding controls.
        last_staff=255;proarg=staff;
        propmode=staff==2&&w>=3&&w<=8?w-3:10;run(11,30);return;
    }
    if(op==9){
        uint8_t i,v;
        const uint8_t *s=(const uint8_t*)0x76e0+208u*(proarg-3)+16*propmode;
        for(i=0;i<16;i++){
            v=15-s[i];tile(i+2,4+(v>>3),_cpu==CGB_TYPE?112+(v&7):7);
        }
    }else if(!op){
        uint8_t j;
        for(j=0;j<3;j++){
            uint8_t *p=MIX->adsr[j];p[2]=3;p[3]=10;p[4]=3;
        }
    }else if(op==8){
        uint8_t i;
        const uint8_t *s=(const uint8_t*)0x76e0+208u*rack_row+16*project.song[8+rack_row];
        for(i=0;i<16;i++)tile(i+3,2,112+((15-s[i])>>1));
    }else if(op>=10)begin(op-10);
    else if(op>=5)release(op-5);
    else if(op==4)preview();else if(op==1)tick();
    else if(op==2){if(mod_page==9)patch_view();else if(mod_page==8)run(10,14);else if(mod_page==7)run(16,24);else if(mod_page>=4)run(19,5);else if(mod_page==3)run(10,12);else if(mod_page==2)run(11,19);else osc_panel();}
    else if(op==3)edit_osc();
}
static void patch_open(void){run(33,0);}
static void patch_view(void){run(33,1);}
static void patch_edit(int8_t dx){run(33,dx>0?2:dx<0?3:4);}

