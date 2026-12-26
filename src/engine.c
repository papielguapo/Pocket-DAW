#pragma bank 10
#include "studio.h"
#include "production.h"
#include "bass.h"
uint8_t is_noise(uint8_t k);
extern uint8_t guide_off;
#include "detail.h"
extern int8_t key_preview,degree_shift[12];
extern uint8_t degree_preview;
static uint8_t preview_pitch(uint8_t n){
    return n+(degree_preview?degree_shift[(n-1)%12]:key_preview);
}
extern uint8_t hat_lag;
extern volatile int8_t note_slope[3];
extern volatile uint8_t delays[5],reloads[5];
uint8_t rack_voice(uint8_t kind);
// Delay and alternate-step swing are fractions of one sequencer step.
static uint8_t lag_for(uint8_t i,uint8_t pos){
    uint8_t a,v;
    if(!(ACTIVE_TABLES&128))return 0;
    PRO_BANK(1);a=GROOVE(i);PRO_BANK(3);
    if(!a)return 0;
    v=(a&15)+((pos&1)?a>>4:0);
    return ((uint16_t)v*duration+16)>>5;
}
static void groove_hit(uint8_t kind,uint8_t p,uint8_t pos){
    uint8_t fx=project.chain[p][4],family;
    hat_lag=lag_for(kind+3,pos);
    if((pos&2)&&(fx&136)){
        family=rack_voice(kind);
        if(family==2||family==6)hat_lag+=fx&128?duration/4:(duration+4)/8;
    }
    if(hat_lag>=duration)hat_lag=duration-1;
    rack_fire(kind);hat_lag=0;
}
#include "arp_table.h"
uint8_t notice;
static uint8_t mod_enabled,seed,mods[3][4],cycle;
// PAT SOUND restores the project patch after each trigger. Rolls, slides
// and the shared WAV channel still need the waveform that actually started.
volatile uint8_t active_wave[3];
uint8_t arpnote[3];

static void cache_mod(uint8_t ch){
    uint8_t *m=MIX->mod[ch];
    mods[ch][0]=m[0];mods[ch][1]=m[1];mods[ch][2]=m[2];mods[ch][3]=m[3];
}
static void start_bend(uint8_t i,uint8_t p,uint8_t pos,uint8_t slow,uint8_t note){
    uint8_t x,n=0;
    uint16_t bits;
    bits=i==2?project.fx[p][1]:MIX->pulseSlides[p][i];
    PRO_BANK(3);
    if((uint8_t)(active_wave[i]-3)<=5)return;
    if(!(bits&(1u<<pos)))return;
    for(x=pos+1;x<(slow?8:16);x++)if((n=project.notes[p][i][x]))break;
    if(!n)n=note<=84?note+12:96;
    else{
        if(slow&&i<2&&n>12)n-=12;
        if(degree_preview||key_preview)n=preview_pitch(n);
        if(i<2&&((project.mode[p]>>(i?4:2))&3)==3&&(x&1)&&n<=84)n+=12;
        if((mods[i][3]&3)==1&&n<=84)n+=12;
        if((mods[i][3]&3)==2&&n>(i==2?12:24))n-=12;
        if(i==2&&PU_LOCK&&n<13)n+=12;
    }
    BEND_TARGET(i)=n;
}
void modulate(void){
    uint8_t i,n,t,pwm,arp,tune;int16_t f;
    if(!playing){
        if(staff>2||!studio||tab!=12||(mod_page!=1&&mod_page!=3&&mod_page!=8)||(uint16_t)(clock_read()-preview_time)>180)return;
        PRO_BANK(4);cache_mod(staff);PRO_BANK(3);
    }
    cycle++;
    if(playing&&!mod_enabled&&!(ACTIVE_TABLES&7)&&!BEND_TARGET(0)&&!BEND_TARGET(1)&&!BEND_TARGET(2))return;
    for(i=0;i<3;i++){
        if(playing?!remaining[i]:i!=staff)continue;
        // Upper nibbles store pulse extensions. Existing songs have zeros.
        pwm=mods[i][0]>>4;tune=mods[i][1]>>4;arp=mods[i][2]&3;
        uint8_t dest=playing?BEND_TARGET(i):0;
        if(!dest&&!(mods[i][0]&247)&&!arp&&!tune&&!(ACTIVE_TABLES&(1<<i)))continue;
        uint8_t wave=playing?active_wave[i]:project.inst[i].wave;
        if(i<2&&(wave||TAKEN(i)))continue;
        if(i==2&&wave>=3&&wave<=8)continue;
        n=playing?arpnote[i]:i==2?25:(mods[i][3]&3)==1?49:(mods[i][3]&3)==2?25:37;if(!n||n>96)continue;
        if(dest)arp=0;
        if(arp==3){
            uint8_t elapsed=clock_read()-(playing?BEND_TIME(i):preview_time);
            uint8_t sync;
            PRO_BANK(4);sync=(MIX->motionClock>>(i+i))&3;PRO_BANK(3);
            t=table_pitch(mods[i],playing&&sync?(play_step>>(sync-1))&3:(elapsed>>(3+table_rate(mods[i])))&3);
            if(n+t<=96)n+=t;
        }else if(arp&&n<90){
            t=(cycle>>2)%3;
            if(t)n+=t==2?7:arp==1?3:4;
        }
        if(!dest&&(ACTIVE_TABLES&(1<<i))){
            static const uint8_t semis[]={0,3,7,12};
            uint8_t sync,ix;
            PRO_BANK(4);sync=(MIX->motionClock>>(i+i))&3;PRO_BANK(3);
            ix=playing&&sync?play_step>>(sync-1):(clock_read()-(playing?BEND_TIME(i):preview_time))>>(3+table_rate(mods[i]));
            if(ix&4){
                PRO_BANK(1);t=semis[TSTEP(i,ix&3)>>6];PRO_BANK(3);
                if(n+t<=96)n+=t;
            }
        }
        f=i==2&&!PU_LOCK?wave_frequencies[n-1]:frequencies[n-1];
        if(dest&&dest<=96){
            uint16_t age=clock_read()-BEND_TIME(i);
            int16_t end=i==2&&!PU_LOCK?wave_frequencies[dest-1]:frequencies[dest-1];
            if(EX[0x1f44]==1)age*=2;
            if(EX[0x1f44]==2)age>>=1;
            if(age>=16)f=end;
            else f+=((end-f)*(int16_t)age)>>4;
        }
        t=(cycle*(1+(mods[i][1]&7)))&31;
        if(t>15)t=31-t;
        if(i<2&&pwm){
            uint8_t d=project.inst[i].duty;
            if(t<pwm)d=(d+(pwm>10?2:1))&3;
            if(!i)NR11_REG=d<<6;else NR21_REG=d<<6;
        }
        if(tune)f+=tune<=7?(int16_t)tune:(int16_t)tune-15;
        f+=((int16_t)(t-8)*(mods[i][0]&7))>>2;
        if(f<0)f=0;if(f>2047)f=2047;
        if(!i||(i==2&&TAKEN(0))){NR13_REG=f;NR14_REG=f>>8;}
        else if(i==1||(i==2&&TAKEN(1))){NR23_REG=f;NR24_REG=f>>8;}
        else if(!pcm_active[0]&&!pcm_active[1]&&!pcm_active[2]&&!pcm_active[3]){NR33_REG=f;NR34_REG=f>>8;}
    }
}
// Exact rounded 4-bit product. Keep the wide path for imported levels.
static uint8_t gain(uint8_t v,uint8_t g){
    static const uint8_t product[]={
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,
        0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,
        0,0,0,1,1,1,1,1,2,2,2,2,2,3,3,3,
        0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,
        0,0,1,1,1,2,2,2,3,3,3,4,4,4,5,5,
        0,0,1,1,2,2,2,3,3,4,4,4,5,5,6,6,
        0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,
        0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,
        0,1,1,2,2,3,4,4,5,5,6,7,7,8,8,9,
        0,1,1,2,3,3,4,5,5,6,7,7,8,9,9,10,
        0,1,1,2,3,4,4,5,6,7,7,8,9,10,10,11,
        0,1,2,2,3,4,5,6,6,7,8,9,10,10,11,12,
        0,1,2,3,3,4,5,6,7,8,9,10,10,11,12,13,
        0,1,2,3,4,5,6,7,7,8,9,10,11,12,13,14,
        0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,
    };
    if(g>=15)return v;
    return v<16?product[(v<<4)|g]:(v*g+7)/15;
}
// The high bit of each three-bit pattern offset in chain byte 1 is free.
static uint8_t slowed(uint8_t p,uint8_t ch){
    if(p>=8)return 0;
    if(ch<2)return project.mode[p]&64;
    return project.chain[p][1]&(ch==2?8:128);
}
static const uint16_t step_bits[16]={1,2,4,8,16,32,64,128,256,512,1024,2048,4096,8192,16384,32768};
static uint16_t event_bit(uint8_t p,uint8_t ch){
    if(slowed(p,ch))return (play_step&1)?0:step_bits[play_step>>1];
    return step_bits[play_step];
}
extern uint8_t cycle_no,condition_delay;
uint8_t clip_codes[6];
static int8_t shifts[3];
static uint8_t skip_note;
static uint8_t shifted(uint8_t n,uint8_t ch){
    int16_t v=n+shifts[ch];
    return v<1?1:v>96?96:v;
}
static void mix_step(const uint8_t *src){
    static const int8_t semis[]={0,2,5,7,12,-12,-7,-5};
    uint8_t i,ch,p,v,a,b=0,h,speed,at=0,kit_cached=0;
    const uint8_t *velocity=0;
    uint8_t kit_human=0,human;
    PRO_BANK(4);
    skip_note=0;
    if(!play_step){
        for(i=0;i<3;i++){
            if(!song_mode)shifts[i]=0;
            else if(nav==45)shifts[i]=semis[clip_codes[song_pos*3+i]];
            else shifts[i]=semis[(MIX->pat[3+i].velocity[3][song_pos]>>6)|
                ((MIX->pat[i==2?7:6].velocity[3][song_pos]>>(4+(i&1)))&4)];
        }
    }
    speed=MIX->motionClock>>6;mod_enabled=0;human=MIX->human;
    memcpy(mods,MIX->mod,sizeof(mods));
    for(i=0;i<3;i++){
        mod_enabled|=(mods[i][0]&247)|(mods[i][1]&240)|(mods[i][2]&3);
    }
    drive=MIX->drive;glide=MIX->glide;decay=MIX->decay;swing=MIX->swing;
    step_limit=live==1?7680:15360+((play_step&1)?-320:320)*swing;
    for(i=0;i<13;i++){
        // A flat kit shares one velocity column and one automation value.
        // Consume its plain rows in order. Fall through at the first override
        // so probability, pan locks, mute and the RNG keep their exact order.
        if(i==4&&kit_cached&&!b&&!kit_human&&!human&&!solo&&master>=15&&project.inst[3].volume){
            const uint8_t *col=velocity+64;
            while(i<13&&!(MIX->mute[i]&3)&&(MIX->level[i]&15)==15&&(!*col||*col==16)){
                pan[i]=MIX->pan[i]&3;
                levels[i]=project.inst[3].volume;
                seed=seed*65+17;
                ++i;col+=16;
            }
            if(i==13)break;
        }
        pan[i]=MIX->pan[i]&3;
        if(MIX->mute[i]&3){levels[i]=0;continue;}
        if(i>=4){
            ch=3;p=src[3];v=project.inst[3].volume;
        }else{
            ch=i;p=src[i];v=i==3?project.inst[2].volume:project.inst[i].volume;
        }
        a=MIX->level[i]&15;
        if(a!=15)v=gain(v,a);
        if(p<8&&v){
            if(i<4||!kit_cached){
                at=slowed(p,ch)?play_step>>1:play_step;
                b=MIX->pat[p].automation[ch][at]&31;
                velocity=(const uint8_t *)MIX->pat[p].velocity+at;
                kit_human=project.chain[p][2]&128;
                if(i>=3)kit_cached=1;
            }
            a=velocity[i<<4];
            // Drum velocity bits 7:6 = follow mixer / left / right / centre.
            if(a){
                if(i>=4&&(a>>6))pan[i]=(a>>6)==3?0:a>>6;
                a&=63;
                if(a>16){
                    if(a==32||a==48){
                        if(((cycle_no-condition_delay)&(a==32?1:3))!=(a==32?1:3)){
                            v=0;if(i<3)skip_note|=1<<i;
                        }
                    }else if(a<32&&(seed&64))v=0;
                    else v=gain(v,a&15);
                }else if(a&&a!=16)v=gain(v,a-1);
            }
            if(b&&b<16)v=gain(v,b-1);
            // Keep the generator aligned even on steps without humanization.
            seed=seed*65+17;
            if(!human&&!kit_human)goto output;
            h=(seed>>5)&human;
            if(i>=4&&kit_human&&v>2&&seed<192)v-=seed>>6;
            if(v>h)v-=h;
        }
output:
        if(solo&&solo!=(i==3?3:ch+1))v=0;
        levels[i]=master>=15?v:gain(v,master);
    }
    PRO_BANK(3);EX[0x1f44]=speed;
}
extern uint8_t launch_grid;
extern volatile uint8_t input_read,input_write;
extern volatile uint8_t cross_mix,cross_target,native_level,native_ramp;
extern uint8_t instant_duck;
void route(uint8_t ch,uint8_t pos);
uint8_t native_hold;
// A sample can take one or more steps from a sustained bass. Only restore
// the part that still belongs to the original note.
static void finish_handoff(void){
    if(PU_LOCK||!remaining[2]||!levels[2]||(project.muted&4)){
        native_hold=cross_target=cross_mix=0;
        return;
    }
    if(hit_count){
        if((uint8_t)(active_wave[2]-3)>5){
            native_hold=1;env_active&=~4;
        }
    }else if(native_hold){
        uint8_t saved=project.inst[2].wave;
        native_hold=0;
        project.inst[2].wave=active_wave[2];
        trigger(2,arpnote[2]);
        project.inst[2].wave=saved;
        if(!(env_active&4)){
            NR32_REG=0x60;native_level=levels[2]>10?32:levels[2]>5?64:96;
            native_ramp=_cpu==CGB_TYPE?5:2;
        }
    }else if(cross_target){
        route(2,pan[2]);
        CRITICAL {
            cross_target=0;
            if(instant_duck){cross_mix=0;pcm_active[3]=0;}
        }
    }
}
// Keep the meter pointer out of the sequencer's large stack frame.
static void decay_peaks(void){
    uint8_t *p=peaks,n=13;
    do{
        uint8_t v=*p;
        *p++=v>3?v-3:0;
    }while(--n);
}
#ifdef STREAM38_TEST
#include "stream38.h"
#endif
// Poll for fresh edges between audio and graphics. Held keys still repeat
// on VBlank only. Avoid changing the joypad multiplexer during its ISR.
extern uint8_t input_previous;
void sample_input(void);
static void poll_edit42(void){
    if(!input_previous&&input_read==input_write){
        // A P1 read can span the DMG palette split. Defer to VBlank there.
        if(_cpu!=CGB_TYPE&&(uint8_t)(LYC_REG-LY_REG)<=3)return;
        CRITICAL {if(!input_previous)sample_input();}
    }
}
// Common half-step durations at 120-160 BPM, rounded down.
void play_bank(void) {
    uint8_t src[4],i,slow,pos,half=(project.bpm>=138 && project.bpm<=147)?13:1920/project.bpm;
    if(live==3)return;
    if(live==5){silence();step_limit=15360;return;}
    if(dj_next&&launch_grid&&(launch_grid==3||!(play_step&(launch_grid==1?7:3)))){
        if(dj_next>8){song_pos=(dj_next-9)%project.length;song_mode=1;play_pattern=project.song[song_pos];}
        else{pattern=dj_next-1;bar=0;baridx=0;song_mode=0;}
        dj_next=0;dirty=1;
    }
    if(nav==27)run(20,5);
    if(!remaining[2])native_hold=0;
    if(!pcm_active[2]||remaining[2]<=1)cross_target=cross_mix=0;
    // Resolve the arrangement once, after any queued scene change.
    src[0]=source_pat(0);
    if(song_mode){for(i=1;i<4;i++)src[i]=source_pat(i);}
    else src[1]=src[2]=src[3]=src[0];
    mix_step(src);if(linkmode==2)link_note(3,0);if(live==4)step_limit<<=1;
    decay_peaks();
    if(_cpu!=CGB_TYPE)half=(half+2)>>2;
    duration=half*2;
    reps[0]=reps[1]=reps[2]=reps[3]=reps[4]=0;
    pulse_wait[0]=pulse_wait[1]=roll_wait=cut_wait=slide_left=0;
    for(i=0;i<4;++i) {
        if(TAKEN(i)){remaining[i]=0;env_active&=~(1<<i);continue;}
        if(remaining[i]) { --remaining[i]; if(!remaining[i]){link_note(i,0);if(env_active&(1<<i))run(12,i+5);else channel_off(i);} }
        play_pattern=src[i];
        if(play_pattern==15){link_note(i,0);env_active&=~(1<<i);channel_off(i);remaining[i]=0;continue;}
        slow=slowed(play_pattern,i);
        if(slow&&(play_step&1))continue;
        pos=slow?play_step>>1:play_step;
        if(project.notes[play_pattern][i][pos]&&!(skip_note&(1<<i))) {
            uint8_t note=project.notes[play_pattern][i][pos];
            if(i<3&&shifts[i])note=shifted(note,i);
            if(slow&&i<2&&note>12)note-=12;
            if((degree_preview||key_preview)&&i<3&&(project.inst[i].wave<=3||project.inst[i].wave>8))note=preview_pitch(note);
            if(i==2){native_hold=0;borrowed[2]=0;}
            channel_off(i);
            if(i<2&&project.inst[i].wave==0&&note>=13&&!(project.muted&(1<<i))){
                uint8_t effect=(project.mode[play_pattern]>>(i?4:2))&3;
                if(effect==3&&note<=84&&(pos&1))note+=12;
                if(effect==1||effect==2){
                    pulse_action[i]=effect;pulse_hi[i]=0x80|(frequencies[note-1]>>8);pulse_wait[i]=half;
                }
            }
            if(i<3){
                if((mods[i][3]&3)==1&&note<=84)note+=12;
                if((mods[i][3]&3)==2&&note>(i==2?12:24))note-=12;
                if(i==2&&PU_LOCK&&note<13)note+=12;
                arpnote[i]=note;
            }
            HIT_LAG=i<3?lag_for(i,pos):0;
            if(i<3)run(24,40+i);else trigger(i,note);if(linkmode==2&&levels[i]&&!(project.muted&(1<<i)))link_note(i,note+23);if(i<3&&!(project.muted&(1<<i)))peaks[i]=levels[i];
            if(i<3&&levels[i]&&!(project.muted&(1<<i))&&(i==2||note>=13||active_wave[i]>=3)){
                uint8_t repeats,code;
                PRO_BANK(4);code=MIX->pat[play_pattern].velocity[i][pos];repeats=code>>6;
                start_bend(i,play_pattern,pos,slow,note);
                if(repeats||HIT_LAG){
                    uint8_t gap=(duration-HIT_LAG)/(repeats+1);
                    uint8_t first=HIT_LAG?HIT_LAG:gap?gap:1;
                    if(HIT_LAG)repeats+=129;
                    note_slope[i==2&&PU_LOCK?BPU:i]=!(code&15)?0:(code&48)==32?2:(code&48)==48?-2:0;
                    if(i<2){pulse_wait[i]=0;pulse_hi[i]=128|(frequencies[note-1]>>8);}
                    if(i==2&&PU_LOCK){uint8_t u=BPU;active_wave[u]=0;pulse_hi[u]=128|(frequencies[note-1]>>8);delays[u]=first;reloads[u]=gap?gap:1;reps[u]=repeats;}
                    else{delays[i]=first;reloads[i]=gap?gap:1;reps[i]=repeats;}
                }
            }
            HIT_LAG=0;
            remaining[i]=project.lengths[play_pattern][i][pos];if(slow)remaining[i]*=2;
        }
    }
    {
        uint8_t p=src[3];
        uint16_t bit=event_bit(p,3);
        pos=slowed(p,3)?play_step>>1:play_step;
        hit_count=noise_choice_live=0;
        if(p<8)for(i=0;i<6;i++)if(levels[3+i]&&(project.hits[p][i]&bit)){playing_mod=LANE(p,i)[pos];
            if(!i&&(degree_preview||key_preview)){
                uint8_t pitch=playing_mod&63;
                playing_mod=(playing_mod&192)|preview_pitch(pitch?pitch:25);
            }
            if(live==2)playing_mod|=192;groove_hit(i,p,pos);}playing_mod=0;
        finish_handoff();
        p=src[2];bit=event_bit(p,2);
        if(p<8){
            if(project.fx[p][1]&bit)for(i=0;i<4;i++)if(pcm_active[i]&&pcm_kind[i]==0&&pcm_stride[i]<32000){
                slide_voice=i;slide_delta=pcm_stride[i]>>(_cpu==CGB_TYPE?5:3);
                slide_left=_cpu==CGB_TYPE?16:4;
                if(EX[0x1f44]==1){slide_left>>=1;slide_delta<<=1;}
                if(EX[0x1f44]==2){slide_left<<=1;slide_delta>>=1;}
                // Aim at the next pitched bass head. Old isolated bends retain their rise.
                if(i==2){
                    uint8_t x;
                    for(x=(slowed(p,2)?play_step>>1:play_step)+1;x<(slowed(p,2)?8:16);x++){
                        uint8_t target=project.notes[p][2][x];
                        if(target&&target<=96){
                            target=shifted(target,2);
                            int16_t gap=(int16_t)(pcm_tuning[target-1]-pcm_stride[i]);
                            slide_delta=gap/(int16_t)slide_left;
                            break;
                        }
                    }
                }
                break;
            }
            if(project.fx[p][2]&bit)cut_wait=half;
        }
        p=src[3];bit=event_bit(p,3);
        if(p<8&&(project.fx[p][0]&bit)&&!(project.muted&8)&&project.inst[3].volume){rack_fire(6);roll_wait=half;}
        if(p<8&&!(noise_choice_live==4))for(i=10;i>6;i--)if(levels[i+2]&&(project.hits[p][i-1]&bit)){playing_mod=LANE(p,i-1)[pos];if(live==2)playing_mod|=192;groove_hit(i-1,p,pos);playing_mod=0;break;}
    }
    if(linkmode==2){
        static const uint8_t drums[]={36,38,42,39,35,49,42,38,39,49};
        uint8_t p=src[3];
        if(p<8)for(i=0;i<10;i++)if((project.hits[p][i]&event_bit(p,3))&&levels[3+i]&&!(project.muted&(i?8:4))){link_note(3,drums[i]);break;}
    }
    gate_closed=0;
    if(studio||nav==6)poll_edit42();
#ifdef STREAM38_TEST
    if(song_mode && project.length==16 && (play_step&3)){
        uint8_t next=(song_pos+1)&15,dest=6+(next&1);
        if((play_step&3)==1)stage38(next,dest,play_step-1);
        stage38(next,dest,play_step);
    }
#endif
    if(nav){
        if(nav==45){run(34,9);return;}
        if(nav==18)run(16,9);
        if(nav==14&&!dirty){
            uint8_t prev=(play_step+15)&15;
            set_bkg_tile_xy(2+prev,6,screen[122+prev]);set_bkg_tile_xy(2+play_step,6,97);
        }
        return;}
    if(!studio&&!tools_open&&!sound_dialog&&!confirm_action&&!selecting&&!phrase_place&&
       (page==0||page==1||page==7||page==2)){
        if(page==2&&song_mode&&!EX[0x1f87]){
            if(!dirty&&(!play_step||EX[0x1f8b]))run(17,17);
            return;
        }
        if(!play_step&&!dirty&&!EX[0x1f87]&&(song_mode||bars()>1)&&page!=2)run(21,26);
        if(page==1&&play_step==1&&_cpu!=CGB_TYPE&&!dirty&&!EX[0x1f87]&&(song_mode||bars()>1))
            set_bkg_tiles(0,10,20,6,screen+200);
        if(page!=2){
            uint8_t off=page==1?4:3,prev=(play_step+15)&15;
            if(!dirty){
                set_bkg_tile_xy(off+prev,3,screen[60+off+prev]);
                set_bkg_tile_xy(off+play_step,3,97);
            }
            return;
        }
    }
    if(!(options&2)&&!studio)return;
    if(studio){if(tab==5&&!dirty)run(9,6);return;}
    // Playlist playback only changes the marker after each bar. Keep edits
    // on the normal redraw path and handle jumps across four-bar pages.
    if(page==2){
        if(!play_step&&!dirty&&!tools_open&&!confirm_action&&!sound_dialog){
            uint8_t x;
            for(x=7;x<20;x+=4){
                uint8_t mark=song_mode&&song_pos==(cursor&12)+(x>>2)-1?97:0;
                if(screen[80+x]!=mark){
                    screen[80+x]=mark;
                    set_bkg_tile_xy(x,4,mark);
                }
            }
        }
        return;
    }
    if(!dirty&&!tools_open&&!confirm_action&&!sound_dialog&&(page==1||page==7||page==8)){
        uint8_t off=page==1?4:3,prev=(play_step+15)&15;
        set_bkg_tile_xy(off+prev,3,screen[60+off+prev]);
        set_bkg_tile_xy(off+play_step,3,97);
    }else dirty=1;
}

static void preset(uint8_t save){
    // Keep the 30-byte preset off the stack. On load it must survive
    // remember_change(), whose history scratch ends at wave_plot[1521].
    uint8_t *buf=PRESET_BUF,*slot=EX+128+32*staff;
    if(save){
        memcpy(buf,project.inst+staff,4);memcpy(buf+4,project.user_wave,16);
        PRO_BANK(4);memcpy(buf+20,MIX->adsr[staff],5);memcpy(buf+25,MIX->mod[staff],4);buf[29]=(MIX->motionClock>>(2*staff))&3;PRO_BANK(15);
        memcpy(slot+1,buf,30);slot[0]=183;PRO_BANK(3);notice=1;
    }else{
        PRO_BANK(15);if(slot[0]!=181&&slot[0]!=182&&slot[0]!=183){PRO_BANK(3);notice=3;return;}
        memset(buf+25,0,5);memcpy(buf,slot+1,slot[0]==181?25:slot[0]==182?29:30);PRO_BANK(3);remember_change();mark_changed();
        memcpy(project.inst+staff,buf,4);if(staff==2)memcpy(project.user_wave,buf+4,16);
        PRO_BANK(4);memcpy(MIX->adsr[staff],buf+20,5);memcpy(MIX->mod[staff],buf+25,4);MIX->motionClock=(MIX->motionClock&~(3u<<(2*staff)))|((buf[29]&3)<<(2*staff));PRO_BANK(3);notice=2;
    }
}
static void mod_edit(int8_t dx){
    uint8_t e=proedges,*p,n,v;
    Instrument *in=project.inst+staff;
    notice=0;
    uint8_t count=staff<2?11:8,id;
    if(e&J_DOWN)focus=(focus+1)%count;
    if(e&J_UP)focus=(focus+count-1)%count;
    id=staff<2?(focus+8)%11:focus;
    if(id==2&&(e&J_A)&&(staff<2||in->wave<3||in->wave>8)){
        PRO_BANK(4);v=MIX->mod[staff][2]&3;PRO_BANK(3);
        if(v==3){mod_page=3;focus=0;return;}
    }
    if(id>=6&&id<8&&(e&J_A)){preset(id==6);return;}
    if(id>=8&&dx){
        if(!gesture){remember_change();gesture=1;}mark_changed();
        PRO_BANK(4);p=MIX->mod[staff]+(id==8?2:id-9);
        v=((*p>>4)+dx+(id==10?15:16))%(id==10?15:16);
        if(id==8){proarg=v;run(11,21);}else *p=(*p&15)|(v<<4);
        PRO_BANK(3);
    }
    if(id<4&&dx){
        if(!gesture){remember_change();gesture=1;}mark_changed();
        PRO_BANK(4);p=MIX->mod[staff]+id;n=id<2?8:id==2?4:3;
        if(staff==2&&in->wave==3&&id<3){
            p=id==0?&MIX->drive:id==1?&MIX->glide:&MIX->decay;
            n=id==0?8:id==1?9:13;
            if(id==2&&(MIX->adsr[staff][0]&1)){p=MIX->adsr[staff]+2;n=16;}
        }
        if(staff==2&&in->wave==3&&id<3)*p=(*p&240)|(((*p&15)+n+dx)%n);
        else{
            uint8_t mask=id<2?7:3;
            *p=(*p&~mask)|(((*p&mask)+n+dx)%n);
            if(id==2&&(*p&3)==3&&!(p[1]&252))p[1]|=0xe4;
        }
        PRO_BANK(3);
    }
    if((e&J_A)&&(id==4||id==5)){
        remember_change();mark_changed();v=clock_read();
        in->duty=id==4?v&3:2;in->decay=id==4?(v>>2)&7:3;in->volume=12;
        in->wave=staff==2&&id==4?v%3:0;
        PRO_BANK(4);p=MIX->adsr[staff];memset(p,0,5);p[2]=3;p[3]=10;p[4]=3;
        memset(MIX->mod[staff],0,4);PRO_BANK(3);
    }
    if(!playing&&((e&J_A)||(dx&&staff<2))){silence();if(staff==2&&in->wave==3&&dx){notice=4;return;}preview_time=clock_read();trigger(staff,staff<2?37:in->wave==3?1:25);}
}
#include "mod_grid.h"
// Create tools share the Create cursor in bank 3.
void monitor(uint8_t op){
    if(op>=20&&op<=23){run(19,op);return;}
    if(op==10)mod_edit(proedges&J_RIGHT?1:proedges&J_LEFT?-1:0);
    else if(op==11)table_edit();
    else if(op==12)table_view();
    else if(op==13)grid_edit();
    else if(op==14)grid_view();
    else run(21,op);
}
