#pragma bank 10
#include "studio.h"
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
extern volatile uint8_t delays[5],reloads[5];
uint8_t rack_voice(uint8_t kind);
static void groove_hit(uint8_t kind,uint8_t p,uint8_t pos){
    uint8_t fx=project.chain[p][4],family;
    hat_lag=0;
    if((pos&2)&&(fx&136)){
        family=rack_voice(kind);
        if(family==2||family==6)hat_lag=fx&128?duration/4:(duration+4)/8;
    }
    rack_fire(kind);hat_lag=0;
}
#include "arp_table.h"
uint8_t notice;
static uint8_t seed,mods[3][4],cycle;
static uint8_t note_start[3];
uint8_t arpnote[3];

static void cache_mod(uint8_t ch){
    uint8_t *m=MIX->mod[ch];
    mods[ch][0]=m[0];mods[ch][1]=m[1];mods[ch][2]=m[2];mods[ch][3]=m[3];
}
// Bank 3, between the undo stack and the recording scratch area.
#define BEND_TARGET(i) EX[0x1f47+(i)]
#define BEND_TIME(i) (*(uint16_t*)(EX+0x1f4a+2*(i)))
static void start_bend(uint8_t i,uint8_t p,uint8_t pos,uint8_t slow,uint8_t note){
    uint8_t x,n=0;
    uint16_t bits;
    bits=i==2?project.fx[p][1]:MIX->pulseSlides[p][i];
    PRO_BANK(3);
    if(project.inst[i].wave>=3&&project.inst[i].wave<=8)return;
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
    BEND_TARGET(i)=n;BEND_TIME(i)=note_start[i];
}
void modulate(void){
    uint8_t i,n,t,pwm,arp,tune;int16_t f;
    if(!playing){
        if(staff>2||!studio||tab!=12||(mod_page!=1&&mod_page!=3)||(uint16_t)(clock_read()-preview_time)>180)return;
        PRO_BANK(4);cache_mod(staff);PRO_BANK(3);
    }
    cycle++;
    for(i=0;i<3;i++){
        if(playing?!remaining[i]:i!=staff)continue;
        // Upper nibbles store pulse extensions. Existing songs have zeros.
        pwm=mods[i][0]>>4;tune=mods[i][1]>>4;arp=mods[i][2]&3;
        uint8_t dest=playing?BEND_TARGET(i):0;
        if(!dest&&!(mods[i][0]&247)&&!arp&&!tune)continue;
        if(i<2&&(project.inst[i].wave||(!i&&PU_LOCK)))continue;
        if(i==2&&(project.inst[2].wave>=3&&project.inst[2].wave<=8))continue;
        n=playing?arpnote[i]:i==2?25:(mods[i][3]&3)==1?49:(mods[i][3]&3)==2?25:37;if(!n||n>96)continue;
        if(dest)arp=0;
        if(arp==3){
            uint8_t elapsed=clock_read()-(playing?note_start[i]:preview_time);
            uint8_t sync;
            PRO_BANK(4);sync=(MIX->motionClock>>(i+i))&3;PRO_BANK(3);
            t=table_pitch(mods[i],playing&&sync?(play_step>>(sync-1))&3:(elapsed>>(3+table_rate(mods[i])))&3);
            if(n+t<=96)n+=t;
        }else if(arp&&n<90){
            t=(cycle>>2)%3;
            if(t)n+=t==2?7:arp==1?3:4;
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
        if(!i||(i==2&&PU_LOCK)){NR13_REG=f;NR14_REG=f>>8;}
        else if(i==1){NR23_REG=f;NR24_REG=f>>8;}
        else if(!pcm_active[0]&&!pcm_active[1]&&!pcm_active[2]&&!pcm_active[3]){NR33_REG=f;NR34_REG=f>>8;}
    }
}
static uint8_t gain(uint8_t v,uint8_t g){return g>=15?v:(v*g+7)/15;}
// The high bit of each three-bit pattern offset in chain byte 1 is free.
static uint8_t slowed(uint8_t p,uint8_t ch){
    if(p>=8)return 0;
    if(ch<2)return project.mode[p]&64;
    return project.chain[p][1]&(ch==2?8:128);
}
static uint16_t event_bit(uint8_t p,uint8_t ch){
    if(slowed(p,ch))return (play_step&1)?0:1u<<(play_step>>1);
    return 1u<<play_step;
}
static void mix_step(void){
    uint8_t i,ch,p,v,a,b,h,src[4],speed;
    for(i=0;i<4;i++)src[i]=source_pat(i);
    PRO_BANK(4);
    speed=MIX->motionClock>>6;for(i=0;i<3;i++)cache_mod(i);drive=MIX->drive;glide=MIX->glide;decay=MIX->decay;swing=MIX->swing;
    step_limit=live==1?7680:15360+((play_step&1)?-320:320)*swing;
    for(i=0;i<13;i++){
        ch=i<3?i:3;p=src[ch];pan[i]=MIX->pan[i]&3;
        v=(MIX->mute[i]&3)?0:gain(project.inst[i==3?2:ch].volume,MIX->level[i]&15);
        if(p<8&&v){
            uint8_t at=slowed(p,ch)?play_step>>1:play_step;
            a=MIX->pat[p].velocity[i][at];b=MIX->pat[p].automation[ch][at]&31;
            // Drum velocity bits 7:6 = follow mixer / left / right / centre.
            if(a){
                if(i>=4&&(a>>6))pan[i]=(a>>6)==3?0:a>>6;
                a&=63;
                if(a>16){
                    if(a<32&&(seed&64))v=0;
                    else v=gain(v,a&15);
                }else if(a)v=gain(v,a-1);
            }
            if(b)v=gain(v,b-1);
            seed=seed*65+17;h=(seed>>5)&MIX->human;
            if(i>=4&&p<8&&(project.chain[p][2]&128)&&v>2)v-=(seed>>6)%3;
            if(v>h)v-=h;
        }
        if(solo&&solo!=(i==3?3:ch+1))v=0;
        levels[i]=gain(v,master);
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
        if(project.inst[2].wave<3||project.inst[2].wave>=9){
            native_hold=1;env_active&=~4;
        }
    }else if(native_hold){
        native_hold=0;
        trigger(2,arpnote[2]);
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
void play_bank(void) {
    uint8_t i,slow,pos,half=1920/project.bpm;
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
    mix_step();if(linkmode==2)link_note(3,0);if(live==4)step_limit<<=1;
    for(i=0;i<13;i++)peaks[i]=peaks[i]>3?peaks[i]-3:0;
    if(_cpu!=CGB_TYPE)half=(half+2)>>2;
    duration=half*2;
    for(i=0;i<5;i++)reps[i]=0;
    pulse_wait[0]=pulse_wait[1]=roll_wait=cut_wait=slide_left=0;
    for(i=0;i<4;++i) {
        if(!i&&PU_LOCK){remaining[0]=0;env_active&=254;continue;}
        if(remaining[i]) { --remaining[i]; if(!remaining[i]){link_note(i,0);if(env_active&(1<<i))run(12,i+5);else channel_off(i);} }
        play_pattern=source_pat(i);
        if(play_pattern==15){link_note(i,0);env_active&=~(1<<i);channel_off(i);remaining[i]=0;continue;}
        slow=slowed(play_pattern,i);
        if(slow&&(play_step&1))continue;
        pos=slow?play_step>>1:play_step;
        if(project.notes[play_pattern][i][pos]) {
            uint8_t note=project.notes[play_pattern][i][pos];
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
                arpnote[i]=note;note_start[i]=clock_read();BEND_TARGET(i)=0;
            }
            if(i<3)run(24,40+i);else trigger(i,note);if(linkmode==2&&levels[i]&&!(project.muted&(1<<i)))link_note(i,note+23);if(i<3&&!(project.muted&(1<<i)))peaks[i]=levels[i];
            if(i<3&&levels[i]&&!(project.muted&(1<<i))&&(i==2||note>=13||project.inst[i].wave>=3)){
                uint8_t repeats;
                PRO_BANK(4);repeats=MIX->pat[play_pattern].velocity[i][pos]>>6;
                start_bend(i,play_pattern,pos,slow,note);
                if(repeats){
                    uint8_t gap=duration/(repeats+1);
                    if(i<2){pulse_wait[i]=0;pulse_hi[i]=128|(frequencies[note-1]>>8);}
                    if(i==2&&PU_LOCK){pulse_hi[0]=128|(frequencies[note-1]>>8);delays[0]=reloads[0]=gap?gap:1;reps[0]=repeats;}
                    else{delays[i]=reloads[i]=gap?gap:1;reps[i]=repeats;}
                }
            }
            remaining[i]=project.lengths[play_pattern][i][pos];if(slow)remaining[i]*=2;
        }
    }
    {
        uint8_t p=source_pat(3);
        uint16_t bit=event_bit(p,3);
        pos=slowed(p,3)?play_step>>1:play_step;
        hit_count=noise_choice_live=0;
        if(p<8)for(i=0;i<6;i++)if(project.hits[p][i]&bit){playing_mod=LANE(p,i)[pos];
            if(!i&&(degree_preview||key_preview)){
                uint8_t pitch=playing_mod&63;
                playing_mod=(playing_mod&192)|preview_pitch(pitch?pitch:25);
            }
            if(live==2)playing_mod|=192;groove_hit(i,p,pos);}playing_mod=0;
        finish_handoff();
        p=source_pat(2);bit=event_bit(p,2);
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
        p=source_pat(3);bit=event_bit(p,3);
        if(p<8&&(project.fx[p][0]&bit)&&!(project.muted&8)&&project.inst[3].volume){rack_fire(6);roll_wait=half;}
        if(p<8&&!(noise_choice_live==4))for(i=10;i>6;i--)if(levels[i+2]&&(project.hits[p][i-1]&bit)){playing_mod=LANE(p,i-1)[pos];if(live==2)playing_mod|=192;groove_hit(i-1,p,pos);playing_mod=0;break;}
    }
    if(linkmode==2){
        static const uint8_t drums[]={36,38,42,39,35,49,42,38,39,49};
        uint8_t p=source_pat(3);
        if(p<8)for(i=0;i<10;i++)if((project.hits[p][i]&event_bit(p,3))&&levels[3+i]&&!(project.muted&(i?8:4))){link_note(3,drums[i]);break;}
    }
    gate_closed=0;
    if(nav){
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

// The phrase and drum clipboards sit after the pattern buffer in SRAM bank 3.
// Neither touches saved song data or the cached tables at B800.
extern uint8_t phrase_notes[16],phrase_lengths[16],phrase_count;
extern uint8_t sel_start,sel_end,sel_track,sel_pattern,paste_error,drums_clipboard;
extern uint8_t phrase_move,phrase_source_start,phrase_source_track,phrase_source_pattern;
extern int8_t phrase_transpose;
#define CLIPVEL (EXCLIP+160)
#define CLIPROLL (EXCLIP+176)
#define DRUMBUF (EXCLIP+192)
static void drum_buffer(uint8_t paste){
    uint8_t *b=DRUMBUF;
    if(paste){
        remember_change();
        memcpy(project.hits[pattern]+1,b,18);
        memcpy(LANE(pattern,1),b+18,144);
        memcpy(project.fx[pattern],b+162,2);
        memcpy(project.notes[pattern][3],b+164,16);
        memcpy(project.lengths[pattern][3],b+180,16);
        memcpy(wave_plot,b+196,144);
        PRO_BANK(4);memcpy(MIX->pat[pattern].velocity[4],wave_plot,144);PRO_BANK(3);
        mark_changed();
    }else{
        memcpy(b,project.hits[pattern]+1,18);
        memcpy(b+18,LANE(pattern,1),144);
        memcpy(b+162,project.fx[pattern],2);
        memcpy(b+164,project.notes[pattern][3],16);
        memcpy(b+180,project.lengths[pattern][3],16);
        PRO_BANK(4);memcpy(wave_plot,MIX->pat[pattern].velocity[4],144);PRO_BANK(3);
        memcpy(b+196,wave_plot,144);drums_clipboard=1;
    }
}
static void copy_row(uint8_t t){
    uint8_t a=0,b=15,i,x,m;
    if(selection_valid&&sel_track==t&&sel_pattern==pattern){
        a=sel_start<sel_end?sel_start:sel_end;b=sel_start>sel_end?sel_start:sel_end;
    }
    phrase_count=b-a+1;phrase_source_start=a;phrase_source_track=t;phrase_source_pattern=pattern;
    for(i=0;i<phrase_count;++i){
        x=a+i;CLIPROLL[i]=0;
        if(t>3){
            m=LANE(pattern,t-3)[x];CLIPROLL[i]=m&192;
            phrase_notes[i]=project.hits[pattern][t-3]&(1u<<x)?((m&63)?m&63:25):0;
            phrase_lengths[i]=1;
        }else{
            phrase_notes[i]=project.notes[pattern][t][x];
            m=project.lengths[pattern][t][x];phrase_lengths[i]=m>b-x+1?b-x+1:m;
        }
    }
    PRO_BANK(4);memcpy(wave_plot,MIX->pat[pattern].velocity[t]+a,phrase_count);PRO_BANK(3);
    memcpy(CLIPVEL,wave_plot,phrase_count);
    if(t<3){
        uint16_t bits;GET_SLIDES(bits,pattern,t);
        for(i=0;i<phrase_count;i++)CLIPROLL[i]=(wave_plot[i]&192)|((bits>>(a+i))&1);
    }
}
static uint8_t clashes(uint8_t t,uint8_t x){
    uint8_t i;
    uint16_t bit=1u<<x;
    if(t<2||(t==2&&PU_LOCK))return 0;
    if(t>3&&is_noise(t-3)){
        if(project.fx[pattern][0]&bit||project.notes[pattern][3][x])return 1;
    }else if(t>3&&!PU_LOCK){
        for(i=0;i<=x;i++)if(project.notes[pattern][2][i]&&i+project.lengths[pattern][2][i]>x)return 1;
    }
    for(i=0;i<10;i++)if(is_noise(i)==(t>3&&is_noise(t-3))&&i+3!=t&&(project.hits[pattern][i]&bit))return 1;
    return 0;
}
static void erase_range(uint8_t p,uint8_t t,uint8_t start){
    uint8_t i,x;
    for(i=0;i<phrase_count;i++){
        x=start+i;
        if(t>3){project.hits[p][t-3]&=~(1u<<x);LANE(p,t-3)[x]=0;}
        else{project.notes[p][t][x]=0;project.lengths[p][t][x]=1;}
    }
    if(t<3){
        uint16_t bits;GET_SLIDES(bits,p,t);
        for(i=0;i<phrase_count;i++)bits&=~(1u<<(start+i));
        SET_SLIDES(p,t,bits);
    }
    PRO_BANK(4);memset(MIX->pat[p].velocity[t]+start,0,phrase_count);PRO_BANK(3);
}
static void preset(uint8_t save){
    // Keep the 29-byte preset off the small DMG interrupt stack.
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
void monitor(uint8_t op){
    if(op==10)mod_edit(proedges&J_RIGHT?1:proedges&J_LEFT?-1:0);
    else if(op==11)table_edit();
    else if(op==12)table_view();
    else run(21,op);
}
void clipboard(uint8_t op){
    static const uint16_t masks[]={4095,0x5ad,0xab5,0x4a9,0x9ad,0x5ab,0x5b3};
    uint8_t t=drum_piano?3+drum_kind:page==7?3+rack_row+(track==2?0:6):track;
    uint8_t i,j,x;
    int16_t n;
    if(op>=4){drum_buffer(op==5);return;}
    if(op==2){copy_row(t);return;}
    if(!phrase_count||cursor+phrase_count>16)return;
    // Chained paste must also protect notes under rests in the source.
    if(page==1&&!phrase_move&&(prokeys&J_SELECT)){
        for(i=cursor;i<cursor+phrase_count;i++){
            if(t<3?project.notes[pattern][t][i]:(project.hits[pattern][t-3]&(1u<<i))){
                paste_error=3;return;
            }
        }
    }
    for(i=0;i<phrase_count;i++)if(phrase_notes[i]){
        n=(int16_t)phrase_notes[i]+phrase_transpose;
        if(n<(t<2?13:1)||n>(t>3?63:96)){paste_error=1;return;}
        if(t<3&&!guide_off&&scale&&scale<7&&!(masks[scale]&(1u<<((n+11-root)%12)))){paste_error=2;return;}
        x=cursor+i;
        for(j=0;j<(t>3?1:phrase_lengths[i]);j++)if(clashes(t,x+j)){paste_error=3;return;}
        if(t<3)for(j=0;j<cursor;j++)if(project.notes[pattern][t][j]&&j+project.lengths[pattern][t][j]>x&&
            !(phrase_move&&j>=phrase_source_start&&j<phrase_source_start+phrase_count)){paste_error=3;return;}
    }
    remember_change();
    if(phrase_move)erase_range(phrase_source_pattern,phrase_source_track,phrase_source_start);
    erase_range(pattern,t,cursor);
    for(i=0;i<phrase_count;i++)if(phrase_notes[i]){
        x=cursor+i;n=phrase_notes[i]+phrase_transpose;
        if(t>3){project.hits[pattern][t-3]|=1u<<x;LANE(pattern,t-3)[x]=n|(CLIPROLL[i]&192);}
        else{project.notes[pattern][t][x]=n;project.lengths[pattern][t][x]=phrase_lengths[i];}
    }
    memcpy(wave_plot,CLIPVEL,phrase_count);
    if(t<3){
        uint16_t bits;GET_SLIDES(bits,pattern,t);
        for(i=0;i<phrase_count;i++){
            wave_plot[i]=(wave_plot[i]&63)|(CLIPROLL[i]&192);
            if(phrase_notes[i]&&(CLIPROLL[i]&1))bits|=1u<<(cursor+i);
        }
        SET_SLIDES(pattern,t,bits);
    }
    else if(phrase_source_track<3)for(i=0;i<phrase_count;i++)wave_plot[i]&=63;
    PRO_BANK(4);memcpy(MIX->pat[pattern].velocity[t]+cursor,wave_plot,phrase_count);PRO_BANK(3);
    phrase_place=selection_valid=paste_error=0;mark_changed();
    if(page==1&&!phrase_move&&(prokeys&J_SELECT)&&cursor+2*phrase_count<=16){
        cursor+=phrase_count;phrase_place=1;
    }
}
