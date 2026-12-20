#pragma bank 10
#include "studio.h"
extern int8_t key_preview,degree_shift[12];
extern uint8_t degree_preview;
static uint8_t preview_pitch(uint8_t n){
    return n+(degree_preview?degree_shift[(n-1)%12]:key_preview);
}
static uint8_t seed,mods[3][4],cycle,arpnote[3];
void modulate(void){
    uint8_t i,n,t;int16_t f;
    cycle++;
    for(i=0;i<3;i++){
        if(!remaining[i]||(!mods[i][0]&&!mods[i][2]))continue;
        if(i==2&&(project.inst[2].wave>=3&&project.inst[2].wave<=8))continue;
        n=arpnote[i];if(!n||n>96)continue;
        if(mods[i][2]&&n<90){
            t=(cycle>>2)%3;
            if(t)n+=t==2?7:mods[i][2]==1?3:4;
        }
        f=i==2?wave_frequencies[n-1]:frequencies[n-1];
        t=(cycle*(1+mods[i][1]))&31;
        if(t>15)t=31-t;
        f+=((int16_t)(t-8)*mods[i][0])>>2;
        if(f<0)f=0;if(f>2047)f=2047;
        if(!i){NR13_REG=f;NR14_REG=f>>8;}
        else if(i==1){NR23_REG=f;NR24_REG=f>>8;}
        else if(!pcm_active[0]&&!pcm_active[1]&&!pcm_active[2]&&!pcm_active[3]){NR33_REG=f;NR34_REG=f>>8;}
    }
}
static uint8_t gain(uint8_t v,uint8_t g){return g>=15?v:(v*g+7)/15;}
static void mix_step(void){
    uint8_t i,ch,p,v,a,b,h,src[4];
    for(i=0;i<4;i++)src[i]=source_pat(i);
    PRO_BANK(4);
    memcpy(mods,MIX->mod,12);drive=MIX->drive;glide=MIX->glide;decay=MIX->decay;swing=MIX->swing;
    step_limit=live==1?7680:15360+((play_step&1)?-320:320)*swing;
    for(i=0;i<13;i++){
        ch=i<3?i:3;p=src[ch];pan[i]=MIX->pan[i];
        v=MIX->mute[i]?0:gain(project.inst[i>=3&&i<9?2:ch].volume,MIX->level[i]);
        if(p<8&&v){
            a=MIX->pat[p].velocity[i][play_step];b=MIX->pat[p].automation[ch][play_step];
            if(a)v=gain(v,a-1);
            if(b)v=gain(v,b-1);
            seed=seed*65+17;h=(seed>>5)&MIX->human;
            if(v>h)v-=h;
        }
        if(solo&&solo!=(i>=3&&i<9?3:ch+1))v=0;
        levels[i]=gain(v,master);
    }
    PRO_BANK(3);
}
extern uint8_t launch_grid;
void play_bank(void) {
    uint8_t i,half=1920/project.bpm;
    if(live==3)return;
    if(dj_next&&launch_grid&&(launch_grid==3||!(play_step&(launch_grid==1?7:3)))){
        if(dj_next>8){song_pos=(dj_next-9)%project.length;song_mode=1;play_pattern=project.song[song_pos];}
        else{pattern=dj_next-1;bar=0;baridx=0;song_mode=0;}
        dj_next=0;dirty=1;
    }
    mix_step();if(linkmode==2)link_note(3,0);if(live==4)step_limit<<=1;
    for(i=0;i<13;i++)peaks[i]=peaks[i]>3?peaks[i]-3:0;
    if(_cpu!=CGB_TYPE)half=(half+2)>>2;
    duration=half*2;
    for(i=0;i<5;i++)reps[i]=0;
    pulse_wait[0]=pulse_wait[1]=roll_wait=cut_wait=slide_left=0;
    for(i=0;i<4;++i) {
        if(remaining[i]) { --remaining[i]; if(!remaining[i]){link_note(i,0);if(env_active&(1<<i))run(12,i+5);else channel_off(i);} }
        play_pattern=source_pat(i);
        if(play_pattern==15){link_note(i,0);env_active&=~(1<<i);channel_off(i);remaining[i]=0;continue;}
        if(project.notes[play_pattern][i][play_step]) {
            uint8_t note=project.notes[play_pattern][i][play_step];
            if((degree_preview||key_preview)&&i<3&&(project.inst[i].wave<=3||project.inst[i].wave>8))note=preview_pitch(note);
            channel_off(i);
            if(i<2&&project.inst[i].wave==0&&note>=13&&!(project.muted&(1<<i))){
                uint8_t effect=(project.mode[play_pattern]>>(i?4:2))&3;
                if(effect==3&&note<=84&&(play_step&1))note+=12;
                if(effect==1||effect==2){
                    pulse_action[i]=effect;pulse_hi[i]=0x80|(frequencies[note-1]>>8);pulse_wait[i]=half;
                }
            }
            if(i<3){
                if(mods[i][3]==1&&note<=84)note+=12;
                if(mods[i][3]==2&&note>(i==2?12:24))note-=12;
                arpnote[i]=note;
            }
            trigger(i,note);if(linkmode==2&&levels[i]&&!(project.muted&(1<<i)))link_note(i,note+23);if(i<3&&!(project.muted&(1<<i)))peaks[i]=levels[i];
            remaining[i]=project.lengths[play_pattern][i][play_step];
        }
    }
    {
        uint16_t bit=(uint16_t)1<<play_step;
        uint8_t p=source_pat(3);
        hit_count=noise_choice_live=0;
        if(p<8)for(i=0;i<6;i++)if(project.hits[p][i]&bit){playing_mod=LANE(p,i)[play_step];
            if(!i&&(degree_preview||key_preview)){
                uint8_t pitch=playing_mod&63;
                playing_mod=(playing_mod&192)|preview_pitch(pitch?pitch:25);
            }
            if(live==2)playing_mod|=192;rack_fire(i);}playing_mod=0;
        p=source_pat(2);
        if(p<8){
            if(project.fx[p][1]&bit)for(i=0;i<4;i++)if(pcm_active[i]&&pcm_kind[i]==0&&pcm_stride[i]<32000){
                slide_voice=i;slide_delta=pcm_stride[i]>>(_cpu==CGB_TYPE?5:3);
                slide_left=_cpu==CGB_TYPE?16:4;break;
            }
            if(project.fx[p][2]&bit)cut_wait=half;
        }
        p=source_pat(3);
        if(p<8&&(project.fx[p][0]&bit)&&!(project.muted&8)&&project.inst[3].volume){rack_fire(6);roll_wait=half;}
        if(p<8)for(i=10;i>6;i--)if(project.hits[p][i-1]&bit){playing_mod=LANE(p,i-1)[play_step];if(live==2)playing_mod|=192;rack_fire(i-1);playing_mod=0;break;}
    }
    if(linkmode==2){
        static const uint8_t drums[]={36,38,42,39,35,49,42,38,39,49};
        uint8_t p=source_pat(3);
        if(p<8)for(i=0;i<10;i++)if((project.hits[p][i]&(1u<<play_step))&&levels[3+i]&&!(project.muted&(i<6?4:8))){link_note(3,drums[i]);break;}
    }
    gate_closed=0;
    if(nav){
        if(nav==15&&!dirty&&!(play_step&1)){
            set_bkg_tile_xy(11+(((play_step>>1)+7)&7),17,8);
            set_bkg_tile_xy(11+(play_step>>1),17,7);
            if(!play_step){number(16,0,song_pos+1);set_bkg_tiles(16,0,2,1,screen+16);}
        }
        if(nav==14&&!dirty){
            uint8_t prev=(play_step+15)&15;
            set_bkg_tile_xy(2+prev,6,screen[122+prev]);set_bkg_tile_xy(2+play_step,6,97);
        }
        if(nav==6&&!dirty&&(options&2)&&(_cpu==CGB_TYPE||!(play_step&1)))run(14,4);return;}
    if(!studio&&!dirty&&!tools_open&&!sound_dialog&&!confirm_action&&page==0){
        if(options&2){
            uint8_t prev=(play_step+15)&15;
            set_bkg_tile_xy(3+prev,3,screen[63+prev]);
            set_bkg_tile_xy(3+play_step,3,97);
        }
        return;
    }
    if(!(options&2)&&!studio)return;
    if(studio){if(tab==5&&!dirty)run(9,6);return;}
    if(!dirty&&!tools_open&&!confirm_action&&!sound_dialog&&(page==1||page==7||page==8)){
        uint8_t off=page==1?4:3,prev=(play_step+15)&15;
        set_bkg_tile_xy(off+prev,3,screen[60+off+prev]);
        set_bkg_tile_xy(off+play_step,3,97);
    }else dirty=1;
}
