#pragma bank 9
#include "studio.h"
extern uint8_t bank38;
#include "ui_parts.h"
extern uint8_t guide_off;
#include "detail.h"
#include "lanes.h"
static const char * const channel_names[]={"KEY","PLK","BAS","DRM"};
void draw_playlist(void){run(17,10);}

static const char * const titles[]={"WINDOWS","PATTERN","CHANNEL","PIANO ROLL","PLAYLIST","MIXER","GROOVE","BASS FX","VELOCITY","AUTOMATION","LIVE FX","PATTERN FX","OSC / ADSR"};
static const uint8_t order[]={1,2,3,4,12,7,5,8,9,6,11,10};
static const char * const voices[]={"KEY","PLUCK","BASS","808","SNARE","HI-HAT","CLAP","KICK","CRASH","N HAT","N SNARE","N CLAP","N CRASH","DRUMS"};
static const char * const params[]={"SWING","HUMAN","SCALE","KEY","DRIVE","GLIDE","DECAY"};
static const uint8_t caps[]={12,3,6,11,7,8,12};
static const char * const keys[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
static const char * const modes[]={"FREE","MINOR","MAJOR","PENTA","H.MIN","PHRYG","PH.DOM"};

static const uint8_t bars8[]={59,60,61,62,63,64,91,93};
static uint8_t *param(uint8_t n){
    switch(n){
        case 0:return &MIX->swing;case 1:return &MIX->human;case 2:return &MIX->scale;
        case 3:return &MIX->root;case 4:return &MIX->drive;case 5:return &MIX->glide;default:return &MIX->decay;
    }
}
static uint8_t *lane(void){
    if(tab==8)return MIX->pat[pattern].velocity[staff];
    return MIX->pat[pattern].automation[staff];
}
static void tint(uint8_t y,uint8_t color){memset(attributes+20*y+2,color,16);}
const char *kit_name(uint8_t kind);
// The channel mixer and scope are mutually exclusive.
#define strips MIX_STRIPS
static uint8_t count,first;
static void channels(int8_t dy){
    uint8_t i,j=0;
    strips[0]=0;strips[1]=1;strips[2]=2;
    count=3+rack_list(strips+3);
    for(i=0;i<count;i++){
        if(i>=3)strips[i]+=3;
        if(strips[i]==staff)j=i;
    }
    if(staff==3)j=3;
    j=(j+count+dy)%count;staff=strips[j];
    first=count>5&&j>2?j-2:0;
    if(first>count-5&&count>5)first=count-5;
    PRO_BANK(4);
}
static void meters(uint8_t refresh){
    uint8_t i,x,j,y,v,*dest;
    for(i=0;i<5&&first+i<count;i++){
        j=strips[first+i];y=5+i*2;v=playing?peaks[j]:0;
        dest=screen+20*y+2;
        for(x=0;x<15;x++)dest[x]=x<v?9:8;
        if(refresh)set_bkg_tiles(2,y,15,1,dest);
    }
}
// Preview is playback-only. All shared patterns are visited exactly once.
int8_t key_preview;
static int8_t delta;
static uint8_t shifting,limit;
static uint8_t target_mode;
// HRAM after PCM controls (FFB0-FFCF). All 12 entries are set before preview.
__at (0xFFD0) int8_t degree_shift[12];
uint8_t degree_preview;
static void degrees(void){
    static const uint16_t masks[]={4095,0x5ad,0xab5,0x4a9,0x9ad,0x5ab,0x5b3};
    uint8_t i,j,k,rank;
    uint16_t from=masks[scale],to=masks[target_mode];
    for(i=0;i<12;i++){
        rank=0;
        if(scale&&target_mode&&scale!=3&&target_mode!=3&&(from&(1u<<i))){
            for(k=0;k<i;k++)if(from&(1u<<k))rank++;
            for(j=0;j<12;j++)if(to&(1u<<j)){if(!rank)break;rank--;}
        }else{
            for(j=i;j&&!(to&(1u<<j));j--);
            for(k=i;k<12&&!(to&(1u<<k));k++);
            if(k-i<i-j)j=k;
        }
        degree_shift[(i+root)%12]=(int8_t)j-i;
    }
}
static uint8_t shift_project(int8_t d,uint8_t apply){
    uint8_t p,t,x,*a,w;
    int16_t n;
    for(p=0;p<8;p++){
        for(t=0;t<3;t++){
            w=project.inst[t].wave;
            if(w>3&&w<=8)continue;
            a=project.notes[p][t];
            for(x=0;x<16;x++)if(a[x]){
                n=a[x];n+=shifting==2?degree_shift[(n-1)%12]:d;
                if(n<((t<2&&!w)?13:1)||n>96)return 0;
                if(apply)a[x]=(uint8_t)n;
            }
        }
        a=LANE(p,0);
        for(x=0;x<16;x++)if(project.hits[p][0]&(1u<<x)){
            n=a[x]&63;
            if(!n)n=25;
            n+=shifting==2?degree_shift[(n-1)%12]:d;
            if(n<1||n>63)return 0;
            if(apply)a[x]=(a[x]&192)|(uint8_t)n;
        }
    }
    return 1;
}
static uint8_t new_root(void){return (root+12+delta)%12;}
static void shift_input(uint8_t e,int8_t dx){
    if(e&J_B){degree_preview=shifting=key_preview=0;return;}
    if(e&J_START){studio_start=1;return;}
    if(shifting==2){
        if(dx){
            target_mode=(target_mode+7+dx)%7;degrees();
            limit=!shift_project(0,0);
            degree_preview=!limit&&target_mode!=scale;
        }
        if((e&J_A)&&!limit){
            if(target_mode!=scale&&shift_project(0,0)){
                remember_change();shift_project(0,1);scale=target_mode;
                PRO_BANK(4);MIX->scale=scale|guide_off;PRO_BANK(3);mark_changed();
            }
            degree_preview=shifting=0;
        }
        return;
    }
    if(dx){
        if((dx>0&&delta<12)||(dx<0&&delta>-12))delta+=dx;
        limit=delta&&!shift_project(delta,0);
        key_preview=limit?0:delta;
    }
    if((e&J_A)&&!limit){
        if(delta&&shift_project(delta,0)){
            remember_change();
            shift_project(delta,1);
            root=new_root();
            PRO_BANK(4);MIX->root=root;PRO_BANK(3);
            mark_changed();
        }
        degree_preview=shifting=key_preview=0;
    }
}
static void slider(uint8_t y,uint8_t v){
    uint8_t x,t;
    for(x=0;x<16;x++){
        UI_FADER_TILE(t,x,v);
        tile(2+x,y+1,t);
    }
}
static void panel(void){
    uint8_t y,x,i,j,v,h,*line;
    if(tab==12){run(12,2);return;}
    run(13,4);PRO_BANK(4);
    memset(screen+20,0,340);memset(attributes+20,0,340);
    memset(attributes+20,9,20);memset(attributes+340,8,20);
    text(1,1,titles[tab]);tile(19,1,5);
    text(1,17,"B:BACK START:PLAY");
    if(shifting){
        if(shifting==2){
            text(3,3,"ADAPT SCALE");tint(3,1);
            text(3,5,modes[scale]);text(9,5,">");text(11,5,modes[target_mode]);
            text(3,7,scale&&target_mode&&scale!=3&&target_mode!=3?"BY DEGREE":"NEAREST NOTE");
        }else{
        text(3,3,"TRANSPOSE ALL");tint(3,1);
        text(3,5,keys[root]);text(8,5,">");text(12,5,keys[new_root()]);
        text(3,7,"SEMITONES");text(13,7,delta<0?"-":"+");number(14,7,delta<0?-delta:delta);
        }
        text(3,9,"PU1 PU2 WAV 808");
        text(3,11,limit?"OUT OF RANGE":"START:PREVIEW");tint(11,limit?1:2);
        text(3,16,PAD_LR ":ADJUST");
        memset(screen+340,0,20);text(1,17,limit?"B:CANCEL":"A:APPLY B:CANCEL");
        return;
    }
    if(!tab){
        for(i=0;i<12;i++){
            y=3+i;text(3,y,titles[order[i]]);
            if(i==selected){tile(1,y,30);memset(attributes+y*20+1,9,18);}
            else if(i<2)memset(attributes+20*y+15,3,3);
        }
        number(15,3,pattern+1+8*bank38);text(15,4,channel_names[track]);
        text(1,16,"A:OPEN  " PAD_LR ":CHANGE");
    }else if(tab==1){
        text(1,3,"PATTERN CONTENTS");tint(3,3);
        for(i=0;i<8;i++){
            y=4+i;tile(0,y,17+i);h=0;
            for(j=0;j<4;j++){
                v=0;for(x=0;x<16;x++)if(project.notes[i][j][x])v=1;
                if(j==3)for(x=0;x<10;x++)if(project.hits[i][x])v=1;
                if(v){
                    h=1;x=j==0?2:j==1?6:j==2?12:17;text(x,y,j==0?"KEY":j==1?"PLUCK":j==2?"BASS":"KIT");
                }
            }
            tint(y,h?2:6);if(!h)text(3,y,"EMPTY");if(i==pattern){tile(1,y,30);memset(attributes+y*20,9,20);}
        }
        text(1,13,"KIT DRUMS");
        text(1,16,"A:OPEN PLAYLIST");
    }else if(tab==5){
        channels(0);text(2,3,"CHANNEL    VOL PAN");tint(3,3);
        for(i=0;i<5&&first+i<count;i++){
            j=strips[first+i];y=4+2*i;
            v=MIX->mute[j]&28;PRO_BANK(3);
            if(j<2){proarg=y;run(26,24+j);}else if(j<3||!v)text(2,y,voices[j]);
            else text(2,y,j<9?kit_name(j-3):voices[3+rack_voice(j-3)]);
            PRO_BANK(4);
            // Strips 0..2 are PU1, PU2 and Bass. Drum strips start at 4.
            if(run(25,j>=4?237+j:250+j)){memset(screen+20*y+2,0,10);text(2,y,(char*)wave_plot);}
            if(j==staff){tile(1,y,30);memset(attributes+20*y+1,9,18);}
            if(MIX->mute[j]&1)text(13,y,"M");else number(13,y,MIX->level[j]&15);
            text(17,y,(MIX->pan[j]&3)==1?"L":(MIX->pan[j]&3)==2?"R":"C");
            tint(y+1,2);memset(attributes+(y+1)*20+12,1,3);memset(attributes+(y+1)*20+15,5,2);
        }
        meters(0);text(2,15,PAD_LR ":VOL A:MUTE");text(2,16,"SELECT+" PAD_LR ":PAN");
    }else if(tab==7){
        proarg=2;propmode=project.inst[2].wave==3?0:10;
        run(11,14);PRO_BANK(4);h=128;
        for(y=3;y<=8;y++)for(x=1;x<19;x++)tile(x,y,h++);
        memset(attributes+60,2,120);
        for(i=0;i<3;i++){
            y=9+2*i;j=4+i;v=*param(j);
            text(2,y,params[j]);number(15,y,v);
            if(i==focus){tile(1,y,30);memset(attributes+20*y+1,9,17);}
            v=(15*v+(caps[j]>>1))/caps[j];
            slider(y,v);
            memset(attributes+22+20*y,6,16);attributes[22+20*y+v]=i==focus?1:3;
        }
        text(2,16,PAD_UD ":ROW " PAD_LR ":EDIT");
    }else if(tab==6){
        for(i=0;i<4;i++){
            j=i;y=4+i*3;v=j==2?scale:*param(j);
            tile(2,y,i==focus?30:0);text(3,y,params[j]);
            if(j==2)text(11,y,modes[v]);else if(j==3)text(11,y,keys[v]);else number(13,y,v);
            if(j>=2)for(x=0;x<=caps[j];x++)tile(3+x,y+1,x==v?7:8);
            tint(y,i==focus?1:0);tint(y+1,i==focus?2:3);
        }
        text(2,16,focus==2?"A:ADAPT SCALE":focus==3?"A:TRANSPOSE":PAD_UD ":ROW " PAD_LR ":EDIT");
    }else if(tab==8||tab==9){
        line=lane();text(3,4,voices[tab==9&&staff==3?13:staff]);number(11,4,cursor+1);
        number(15,4,VEL(line[cursor]&(tab==9?31:255)));
        for(x=0;x<16;x++){
            v=VEL(line[x]&(tab==9?31:255));
            for(y=0;y<8;y++){
                h=v>2*y?v-2*y:0;
                tile(x+2,13-y,h?bars8[h>1?7:3]:8);attributes[262-20*y+x]=x==cursor?1:2;
            }
            tile(x+2,14,cursor==x?30:!(x&3)?7:8);
        }
        text(0,17,playing?"START:STOP    B:BACK":"A+START:LOOP  B:BACK");if(tab==9){text(0,15,focus==1?"SEL+A:IN  A+" PAD_UD ":RAMP":focus==2?"SEL+A:OUT A+" PAD_UD ":RAMP":"SEL+A:LIN A+" PAD_UD ":RAMP");}text(0,16,"SEL+" PAD_UD ":CH A+" PAD_LR ":SET");
    }else{
        text(3,4,"HOLD TO PLAY");
        text(5,7,"A  STUTTER");text(5,9,PAD_LEFT "  ROLL X4");text(5,11,PAD_RIGHT "  TAPE STOP");text(5,13,PAD_UP "  HALF TIME");
        for(i=1;i<=4;i++){tile(3,5+2*i,live==i?7:6);tint(5+2*i,live==i?1:2);}
    }
}
static void change(void){
    PRO_BANK(3);if(!gesture){remember_change();gesture=1;}mark_changed();PRO_BANK(4);
}
static uint8_t inc(uint8_t v,uint8_t max,int8_t d){
    if(d>0)return v<max?v+1:v;
    return v?v-1:0;
}
static void input(void){
    uint8_t e=proedges,k=prokeys,n,i,*p,v,old;
    int8_t dx=(e&J_RIGHT)?1:(e&J_LEFT)?-1:0,dy=(e&J_DOWN)?1:(e&J_UP)?-1:0;
    if(!studio){studio=1;selected=tab=gesture=0;dirty=1;return;}
    extern uint8_t osc_pending,osc_tail;
    if(osc_tail){
        if(!playing||tab!=12||dirty||(k&&k!=J_RIGHT&&k!=J_LEFT))osc_tail=0;
        else if(!e){dirty=1;run(11,31);dirty=0;}
    }
    if(osc_pending){
        if(!playing||tab!=12||(mod_page&&mod_page!=4))osc_pending=0;
        else if(!k&&!e&&!dirty&&!--osc_pending){
            extern uint16_t phase;
            // Keep a full chart render away from the next sequencer attack.
            if(!linkmode&&step_limit){
                // DMG needs a longer quiet window to plot a full envelope.
                uint16_t limit=step_limit/2;
                if(mod_page==4&&_cpu!=CGB_TYPE)limit>>=2;
                if(phase>limit){osc_pending=1;return;}
            }
            dirty=1;
            if(mod_page==4){
                PRO_BANK(4);run(31,_cpu==CGB_TYPE?33:39);PRO_BANK(3);
                if(_cpu==CGB_TYPE){
                    VBK_REG=1;set_bkg_tiles(0,3,20,5,attributes+60);VBK_REG=0;
                }
            }else run(12,14);
            dirty=0;
        }
    }
    if(!k&&(!playing||tab!=12||(mod_page&&mod_page!=4)))gesture=0;
    if(tab==12&&(e&(J_SELECT|J_B|J_UP|J_DOWN|J_START)))gesture=0;
    if(!playing&&tab==12&&mod_page!=2&&staff<3)run(10,1);
    if(tab==10){
        n=(e&(J_B|J_START))?0:(k&J_A)?1:(k&J_LEFT)?2:(k&J_RIGHT)?3:(k&J_UP)?4:0;
        if(live!=n){
            if(live==3){tape=0;NR51_REG=255;}
            live=n;if(n==3)tape=_cpu==CGB_TYPE?60:15;dirty=1;
        }
    }
    if(!e)return;dirty=1;
    if(shifting){shift_input(e,dx);if(!shifting&&selected==254){selected=studio=0;nav=19;b_used=1;}return;}
    if(tab==6&&focus==2&&(e&J_A)){
        shifting=2;target_mode=scale;key_preview=delta=limit=degree_preview=0;degrees();return;
    }
    if(tab==6&&focus==3&&(e&J_A)){shifting=1;key_preview=delta=limit=0;return;}
    // Retain the OSC row across designer tabs, including a held Select chord.
    if(tab==12&&!mod_page)EX[0x1f41]=focus;
    if(tab==12&&mod_page==8){
        if(e&J_B){mod_page=5;focus=(focus&24)|1;return;}
        if(!(e&J_START)){run(10,13);return;}
    }
    if(tab==12&&mod_page==5&&(focus&7)==1&&e==J_A&&!(k&J_SELECT)){
        mod_page=8;focus&=24;return;
    }
    if((e&J_B)&&tab==9&&selected==253){
        studio=tab=selected=0;nav=31;b_used=1;run(24,25);return;
    }
    if(e&J_B){if(tab==9&&mixpage){studio=0;nav=6;b_used=1;return;}if(tab==12&&mod_page==3){mod_page=1;focus=staff<2?5:2;return;}if(tab==12&&mod_page){focus=mod_page==7?EX[0x1f41]:0;mod_page=0;return;}if(tab==12&&selected==2){studio=tab=0;selected=4;b_used=1;return;}if(tab&&EX[0x1f8f]&&EX[0x1f8f]<=4&&EX[0x1f90+22*EX[0x1f8f]+19]==50)studio=tab=0;else if(tab)tab=0;else studio=0;return;}
    if((e&J_START)&&(k&J_A)&&(tab==8||tab==9||(tab==12&&mod_page==3))){run(16,27);return;}
    if(e&J_START){studio_start=1;return;}
    if(!tab){
        selected=(selected+12+dy)%12;
        if(dx){
            if((selected==1||selected==2)&&page!=7&&!drum_piano)track=(track+dx+4)&3;
            else pattern=(pattern+8+dx)&7;
        }
        if(!(e&J_A))return;
        tab=order[selected];mod_page=focus=0;staff=track;
        if(tab==12&&staff>2)staff=0;
        if(tab==2||tab==3||tab==4||tab==11){
            studio=drum_piano=row=0;
            if(tab==2)page=0;
            if(tab==4){if(page!=2)cursor=0;page=2;}
            if(tab==11){page=8;fx_row=cursor=0;}
            if(tab==3){
                if(page==7){drum_piano=1;drum_kind=rack_row+(track==2?0:6);}
                else if(track==3){drum_piano=1;drum_kind=6;rack_row=0;}
                page=1;floor_note=drum_piano?19:track==2?1:19;row=drum_piano||track!=2?5:11;octave=(floor_note+10-row)/12;
            }
        }
        return;
    }
    if(tab==12){run(12,3);return;}
    if(tab==1){
        pattern=(pattern+8+dy)&7;if(page!=7&&!drum_piano)track=(track+dx+4)&3;
        if(e&J_A){studio=drum_piano=0;if(page!=2)cursor=0;page=2;}
        return;
    }
    PRO_BANK(4);
    if(tab==5){
        channels(dy);
        if(dx||(e&J_A)){
            change();
            if(e&J_A)MIX->mute[staff]^=1;
            else if(k&J_SELECT)MIX->pan[staff]=(MIX->pan[staff]&252)|(((MIX->pan[staff]&3)+3+dx)%3);
            else MIX->level[staff]=(MIX->level[staff]&240)|inc(MIX->level[staff]&15,15,dx);
        }
    }else if(tab==6||tab==7){
        n=tab==6?4:3;focus=(focus+n+dy)%n;
        if(dx){change();i=tab==6?focus:focus+4;p=param(i);if(i==2)*p=inc(scale,caps[i],dx)|guide_off;else *p=inc(*p,caps[i],dx);scale=MIX->scale&7;root=MIX->root;}
    }else if(tab==8||tab==9){
        if(k&J_SELECT){
            if(tab==9&&(e&J_A))focus=(focus+1)%3;
            n=tab==8?13:4;staff=(staff+n+dy)%n;pattern=(pattern+8+dx)&7;
        }else{
            old=cursor;cursor=(cursor+dx+16)&15;
            if(dy||(dx&&(k&J_A))){
                change();p=lane();v=VEL(p[old]&(tab==9?31:255));
                if(tab==9&&dy&&(k&J_A)){
                    // Draw a ramp from this step to the end of the current pattern.
                    for(i=cursor;i<16;i++){
                        uint8_t distance=i-cursor,span=15-cursor;
                        if(span&&focus==1)distance=(distance*distance+span/2)/span;
                        if(span&&focus==2)distance=span-((span-distance)*(span-distance)+span/2)/span;
                        uint8_t value=!span?(dy<0?15:0):dy<0?v+(15-v)*distance/span:v-v*distance/span;
                        p[i]=(p[i]&224)|(value+1);
                    }
                }else{if(dy)v=inc(v,15,-dy);p[cursor]=tab==9?(p[cursor]&224)|(v+1):PACK(p[cursor],v);}
            }
        }
    }
    PRO_BANK(3);
}
static void trim(void){
    uint8_t x,y;
    if(studio)return;
    tile(14,0,playing?95:27);tile(19,1,5);
    if(sound_dialog||tools_open||confirm_action){
        if(sound_dialog){
            if(sound_dialog==1)run(12,4);
            for(x=1;x<19;x++)tile(x,15,1);
            for(y=4;y<15;y++){tile(1,y,2);tile(18,y,4);}
            tile(1,3,2);tile(2,3,0);tile(18,3,5);
            for(x=17;x>3&&screen[60+x]==13;x--)tile(x,3,1);
        }
        return;
    }
    if(!page){
        text(0,16,track==3?"A:RACK B:MENU":"A:PIANO B:OSC MENU");
        for(y=0;y<4;y++){
            tile(1,4+y*3,project.muted&(1<<y)?6:27);
            tile(1,5+y*3,94);tile(2,5+y*3,94);
            tile(19,4+y*3,4);
        }
        text(3,3,"1   2   3   4");
    }


}
static void finish(void){
    uint8_t y,x;
    if(studio){
        if(tab==12)return;
        if(!tab||tab==1||tab==5)return;
        else if(tab==6)memset(attributes+82+60*focus,9,16);
        else if(tab==8||tab==9)memset(attributes+82,11,16);

        return;
    }
    memset(attributes,8,11);memset(attributes+15,8,5);attributes[14]=playing?2:1;
    memset(attributes+20,8,14);memset(attributes+35,9,3);attributes[39]=1;
    if(sound_dialog||tools_open||confirm_action){
        if(sound_dialog){
            if(sound_dialog==1){memset(attributes+322,10,16);memset(attributes+342,10,16);}memset(attributes+61,8,17);attributes[78]=1;
            for(y=4;y<15;y++)if(attributes[20*y+2]==1)memset(attributes+20*y+2,9,16);
        }
        return;
    }

    if(page==0){
        for(y=0;y<(page==0?4:track==2?6:4);y++){
            uint8_t r=4+y*(page==0?3:2);
            memset(attributes+r*20+2,10+y%4,page==0?7:13);
            if(!page){
                attributes[r*20]=1;attributes[r*20+1]=project.muted&(1<<y)?6:2;
                memset(attributes+r*20+10,y==track?9:8,9);
                for(x=0;x<16;x++)if(screen[20*(r+1)+3+x]!=97)attributes[20*(r+1)+3+x]=((x/4)&1)?7:6;
            }
        }
    }
    if(page==2){
        for(y=0;y<4;y++)for(x=0;x<4;x++){
            uint16_t pos=104+40*y+4*x;
            if(screen[pos+1]==48)memset(attributes+pos,10+y,4);
            if(x==(cursor&3)&&track==y)memset(attributes+pos,9,4);
        }
    }
    if(page==1)for(y=4;y<16;y++)attributes[20*y]=0;
}
// Keep row identity independent of its position and chosen sound.
static void assign_drum(void){
    uint8_t k=rack_row+(track==2?0:6),i,n=0,list[9],family=proarg;
    if(rack_plus){
        n=rack_list(list);
        for(i=1;i<10;i++)if((i<6)==(family<6)&&rack_hidden(i))break;
        if(i==10){proarg=0;return;}
        k=i;list[n++]=k;
    }else if((family<6)!=(k<6)){
        if(k==4){proarg=0;return;}
        k=run(11,26);if(!k){proarg=0;return;}
        goto assign;
    }
    remember_change();mark_changed();
    if(rack_plus)rack_rank(list,n);
assign:
    PRO_BANK(4);MIX->mute[k+3]=(MIX->mute[k+3]&(k==4?97:225))|((family<6?family:family-5)<<2);PRO_BANK(3);
    if(k<6)project.song[8+k]=propmode;
    track=k<6?2:3;rack_row=k<6?k:k-6;
    rack_plus=drum_piano=nav=0;page=7;dirty=1;
    if(!playing){silence();preview_time=clock_read();rack_fire(k);}
}
static const char * const notes[]={"LENGTH","VELOCITY","SLIDE","ROLL X","PITCH","DELETE","BRUSH","TOOLS","OSC / ADSR"};
static const char * const hits[]={"CHANGE SOUND","SWITCH BANK","PIANO ROLL","PITCH","VELOCITY","ROLL X","PAN","EDIT TOOLS","DELETE"};
extern uint8_t plot_step;
uint8_t is_noise(uint8_t k);
static void step_panel(uint8_t color){
    uint8_t i,n=9,k=rack_row+(track==2?0:6),v,base=nav==8?7:9;
    if(nav==8?track==2&&project.inst[2].wave==3:k&&!is_noise(k))n+=2;
    if(nav==8&&track<2)n=12;
    if(nav==8&&track==2&&run(25,0))n+=2;
    {
        uint8_t start=choice>1?choice-1:0,id,x,y,t=128,max,at=9+choice*6/(n-1);
        if(start>n-4)start=n-4;
        if(nav==8&&choice<4)start=0;
        if(nav==11&&choice>=3&&choice<=6)start=drum_piano||choice==6?3:2;
        if(color){
            memset(attributes+20,0,340);memset(attributes+20,9,20);memset(attributes+33,8,5);
            memset(attributes+40,3,20);memset(attributes+60,n==13?run(25,210):nav==11?4:track==2?5:track+2,120);
            for(i=0;i<4;i++){
                y=9+2*i;
                if(start+i==choice)memset(attributes+20*y+1,9,17);
                else memset(attributes+20*y+15,3,3);
                attributes[20*y+19]=attributes[20*y+39]=1;
                for(x=2;x<18;x++){
                    uint16_t pos=20*y+20+x;
                    t=screen[pos];
                    attributes[pos]=t==240||t>=252?(start+i==choice?1:3):start+i==choice&&(t==237||t==239||t==250)?1:6;
                }
            }
            memset(attributes+340,8,20);return;
        }
        if(plot_step){
            proarg=nav==11?3:track>2?0:track;
            propmode=nav==11?k:track==2&&project.inst[2].wave==3?0:10;
            if(n==13)run(25,8);else run(11,14);plot_step=0;
        }
        memset(screen+20,0,340);text(1,1,nav==11?choice<2?"CHANNEL":choice==2?"PIANO ROLL":choice==7?"EDIT TOOLS":"ONE SHOT":"PIANO NOTE");
        number(13,1,choice+1);tile(15,1,15);number(16,1,n);tile(19,1,5);
        text(0,2,"S");number(1,2,cursor+1);
        text(4,2,n==13?"SMP":nav==11?is_noise(k)?"NOISE":"SAMPLE":track==2?"BASS":track?"PU2":"PU1");
        if(nav==8&&track<2)text(10,2,PAD_UP ":SOUND");else text(11,2,"SEL:LANES");
        if(n==13)run(25,211);
        for(y=3;y<=8;y++)for(x=1;x<19;x++)tile(x,y,t++);
        for(y=9;y<17;y++)tile(19,y,UI_RAIL_CELL(y,9,16));
        UI_GRIP(at);
        for(i=0;i<4;i++){
            id=i+start;y=9+2*i;
            if(id==choice)tile(1,y,30);
            if(n==13&&(id==9||id==10)){
                run(25,80+i+(id==10?4:0));continue;
            }
            if(nav==8&&track<2&&id>=9){if(id==11)run(24,62);else{proarg=id;run(26,20+i);}continue;}
            if(nav==8&&track==2&&id>=n-2)id=id-n+7;
            else if(id>=base&&!(nav==8&&track<2)){
                PRO_BANK(4);v=MIX->pat[pattern].automation[nav==8?2:3][cursor];PRO_BANK(3);
                if(id==base){text(2,y,"REVERSE");text(13,y,v&128?"FLIP":"BASE");}
                else{text(2,y,"DRIVE");v=(v>>5)&3;if(v)number(15,y,2*v+1);else text(13,y,"BASE");}
                continue;
            }
            text(2,y,nav==11?(id==1?"ENGINE / EDIT":hits[id]):notes[id]);max=15;
            if(id==(nav==11?4:1)){
                PRO_BANK(4);v=MIX->pat[pattern].velocity[nav==11?k+3:track][cursor];PRO_BANK(3);v=VEL(v);
            }else if(nav==11&&id==6){
                PRO_BANK(4);v=MIX->pat[pattern].velocity[k+3][cursor]>>6;PRO_BANK(3);
                text(13,y,v==1?"LEFT":v==2?"RIGHT":v==3?"MID":"AUTO");continue;
            }else if(nav==11&&id==5){
                v=1+(LANE(pattern,k)[cursor]>>6);max=4;if(v==3)text(10,y,"TRI");
            }else if(nav==11&&id==3){v=LANE(pattern,k)[cursor]&63;if(!v)v=25;max=63;}
            else if(nav==8&&id==2){
                uint16_t bits=0;
                if(track<3)GET_SLIDES(bits,pattern,track);
                text(14,y,bits&(1u<<cursor)?"ON":"OFF");continue;
            }else if(nav==8&&id==3){
                PRO_BANK(4);v=1+(MIX->pat[pattern].velocity[track][cursor]>>6);PRO_BANK(3);
                max=4;if(v==3)text(10,y,"TRI");
            }else if(nav==8&&id==4){v=project.notes[pattern][track][cursor];max=96;}
            else if(nav==8&&(!id||id==6)){v=id?brush:project.lengths[pattern][track][cursor];max=16;}
            else{tile(17,y,30);continue;}
            number(15,y,v);
            v=max==4?(v-1)*5:(15*v+(max>>1))/max;
            slider(y,v);
        }
        if(n==13&&(choice==9||choice==10))run(25,9);
        else if(nav==8&&track<2&&(choice==9||choice==10))run(26,18);else run(23,41);
    }
}
extern uint8_t wave_cursor;
static void plot_wave(void){
    uint8_t col,y,left,right,a,b,grid,base;
    uint8_t *dst;
    // Render one 16-tile row (256 bytes) at a time. The entire
    // 2048-byte grid would overwrite project notes past PLOT_BYTES.
    for(base=0;base<64;base+=8){
        dst=wave_plot;
        for(col=0;col<16;++col){
            uint8_t pair=project.user_wave[col];
            a=63-(pair>>4)*4;b=63-(pair&15)*4;
            for(y=base;y!=(uint8_t)(base+8);++y){
                grid=(y%16)==15?1:0;
                left=y>=a?(wave_cursor==(uint8_t)(col*2)?3:2):grid;
                right=y>=b?(wave_cursor==(uint8_t)(col*2+1)?3:2):grid;
                *dst++=((left&1)?0xF0:0)|((right&1)?15:0);
                *dst++=((left&2)?0xF0:0)|((right&2)?15:0);
            }
        }
        if(playing)run(1,0);
        set_bkg_data(128+base*2,16,wave_plot);
    }
}
void studio_bank(uint8_t op){
    if(op==10){plot_wave();return;}
    if(op==8||op==9){step_panel(op==9);return;}
    if(op==7){assign_drum();return;}
    if(op==6)meters(1);if(op==4)trim();if(op==5)finish();if(!op)input();
    if(op==1){PRO_BANK(4);panel();PRO_BANK(3);}
    if(op==2)draw_playlist();
}
