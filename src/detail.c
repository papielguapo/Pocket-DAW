#pragma bank 16
#include "studio.h"
#include "bass.h"
uint8_t is_noise(uint8_t k);
#include "detail.h"
#include "lanes.h"

#include "lane_art.h"

extern uint8_t sel_start,sel_end,sel_track,sel_pattern,plot_step;
extern uint8_t launch_grid;
static uint8_t origin,tool,kind,notice,scene_id;
static const char * const titles[]={"VELOCITY","PAN","PITCH","CHANCE","ROLL","CONTOUR","FILL 2","FILL 4","FILL 8","ALT PAN","HUMANIZE","808 SLIDE"};
static const char * const positions[]={"AUTO","LEFT","RIGHT","MID"};
static const char * const shapes[]={"FLAT","FLAT","RISE","FALL"};

static uint8_t lane_id(void){return kind?3+kind:track;}
static uint8_t active(uint8_t x){
    if(kind)return (project.hits[pattern][kind]&(1u<<x))!=0;
    return project.notes[pattern][track][x]!=0;
}
static uint8_t read_level(uint8_t x){
    uint8_t a;
    PRO_BANK(4);a=MIX->pat[pattern].velocity[lane_id()][x];PRO_BANK(3);
    return a;
}
static void write_level(uint8_t x,uint8_t a){
    PRO_BANK(4);MIX->pat[pattern].velocity[lane_id()][x]=a;PRO_BANK(3);
}
static uint8_t pitch(uint8_t x){
    uint8_t p=LANE(pattern,kind)[x]&63;
    return p?p:25;
}
static void set_pitch(uint8_t x,uint8_t v){
    uint8_t *p=LANE(pattern,kind)+x;
    *p=(*p&192)|v;
}
static uint8_t selected_range(void){
    return selection_valid&&sel_track==lane_id()&&sel_pattern==pattern;
}
extern uint16_t full;
static uint8_t blocked(uint8_t x){
    run(35,45+kind);return (full&(1u<<x))!=0;
}
static void batch(void){
    uint8_t lo=0,hi=15,x,a,n=0,v,s=clock_read(),changed=0;
    if(selected_range()){lo=sel_start<sel_end?sel_start:sel_end;hi=sel_start>sel_end?sel_start:sel_end;}
    for(x=lo;x<=hi;x++){
        if(tool<9){
            if(((x-lo)&((2u<<(tool-6))-1))||active(x))continue;
            if(blocked(x)){notice=2;continue;}
            if(!changed)remember_change();
            project.hits[pattern][kind]|=1u<<x;
            LANE(pattern,kind)[x]=0;write_level(x,0);
        }else{
            if(!active(x))continue;
            if(!changed)remember_change();
            a=read_level(x);
            if(tool==9)write_level(x,(a&63)|((n++&1)?128:64));
            else{
                s=s*73+19;v=VEL(a);
                if(v>2)v-=1+(s>>7);
                write_level(x,PACK(a,v));
                v=pitch(x);
                if(v>1&&v<63)set_pitch(x,(s&8)?v+1:v-1);
            }
        }
        changed=1;
    }
    if(changed)mark_changed();
    if(!notice)notice=changed?1:3;
}
static uint8_t head_at(uint8_t step){
    uint8_t i=step;
    while(!active(i)&&i)--i;
    return active(i)&&i+project.lengths[pattern][track][i]>step?i:step;
}
static void adjust(int8_t d){
    uint8_t a,v,m,p,*b;
    if(tool==11){
        p=head_at(cursor);if(!active(p))return;
        uint16_t bits;remember_change();GET_SLIDES(bits,pattern,track);bits^=1u<<p;SET_SLIDES(pattern,track,bits);mark_changed();return;
    }
    if(!active(cursor)){notice=3;return;}
    a=read_level(cursor);v=VEL(a);m=MODE(a);
    remember_change();
    b=LANE(pattern,kind)+cursor;
    switch(tool){
    case 0:
        if((d>0&&v<15)||(d<0&&v))v+=d;
        write_level(cursor,PACK(a,v));break;
    case 1:write_level(cursor,(a&63)|((((a>>6)+4+d)&3)<<6));break;
    case 2:
        p=pitch(cursor);if((d>0&&p<63)||(d<0&&p>1))set_pitch(cursor,p+d);break;
    case 3:case 5:
        if(tool==3)m=m==1?0:1;
        else m=d>0?(m<2?2:m==2?3:0):(m<2?3:m==3?2:0);
        write_level(cursor,(a&192)|(m?((m<<4)|(v?v:1)):v+1));break;
    case 4:*b=(*b&63)|((((*b>>6)+4+d)&3)<<6);break;

    }
    mark_changed();
    if(kind&&!playing){silence();playing_mod=*b;rack_fire(kind);playing_mod=0;preview_time=clock_read();}
}
// Bank 3 transient audition flag: 1 = loop, 2 = song before preview.
static void hear_pattern(void){
    if(EX[0x1f42]){
        if(playing)transport();
        song_mode=EX[0x1f42]-1;EX[0x1f42]=0;dirty=1;
    }else if(playing)transport();
    else{
        EX[0x1f42]=song_mode+1;song_mode=0;transport();
    }
}
static void controls(void){
    uint8_t e=proedges,k=prokeys;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    if(!e)return;dirty=1;notice=0;
    if(e&J_B){
        if(!kind&&track==2)cursor=head_at(cursor);
        if(page==1&&active(cursor)){
            uint8_t n=kind?pitch(cursor):project.notes[pattern][track][cursor];
            // Keep the viewport stable when returning from the lane editor.
            if(n<floor_note||n>=floor_note+12){
                floor_note=n<=6?1:n-6;
                if(kind&&floor_note>52)floor_note=52;
                if(floor_note>85)floor_note=85;
            }
            row=floor_note+11-n;
        }
        nav=origin;plot_step=1;b_used=1;return;
    }
    if(e&J_START){transport();return;}
    if(tool==11&&(k&J_SELECT)&&d){
        uint8_t speed;
        remember_change();PRO_BANK(4);speed=MIX->motionClock>>6;
        MIX->motionClock=(MIX->motionClock&63)|(((speed+3+d)%3)<<6);
        PRO_BANK(3);mark_changed();return;
    }
    if(e&J_SELECT){tool=kind?(tool+1)%11:track<3&&!tool?11:0;return;}
    if(d&&!(k&J_A)){cursor=(cursor+16+d)&15;return;}
    if(tool>=6&&tool<=10){if(e&J_A)batch();return;}
    if(e==J_A){hear_pattern();return;}
    if(e&(J_UP|J_DOWN))adjust(e&J_UP?1:-1);
    else if(d)adjust(d);
}
static void lanes(uint8_t color){
    uint8_t x,y,a,h,v,m,p;
    if(tool==11){wave_plot[34]=head_at(cursor);run(14,8+color);return;}
    if(color&&tool>=6&&tool<=9){run(14,7);return;}
    if(color){
        memset(attributes+20,0,340);memset(attributes+20,9,20);
        memset(attributes+40,3,20);memset(attributes+180,8,20);
        memset(attributes+60,6,240);
        for(x=0;x<16;x++)for(y=3;y<=14;y++){
            uint16_t pos=20*y+x+2;
            uint8_t id=screen[pos];
            if(playing&&y==3&&!(x&3))run(1,0);
            attributes[pos]=x==cursor?1:y==9?8:id==131?3:id==139||id==138?2:
                id>=133&&id<=135?(y<11?1:2):6;
        }
        attributes[201]=3;attributes[281]=3;
        memset(attributes+340,8,20);return;
    }
    memset(screen+20,0,340);text(1,1,kind?"DRUM LANES":"NOTE LANES");text(13,1,"STEP");number(17,1,cursor+1);
    text(1,2,titles[tool]);
    if(tool>=6&&tool<=10)text(13,2,selected_range()?"RANGE":"ALL");
    else if(!active(cursor))text(13,2,"EMPTY");
    else{
        a=read_level(cursor);m=MODE(a);
        if(!tool)number(15,2,VEL(a));
        if(tool==1)text(13,2,positions[a>>6]);
        if(tool==2)number(15,2,pitch(cursor));
        if(tool==3)text(13,2,m==1?"50%":"100%");
        if(tool==4)number(15,2,1+(LANE(pattern,kind)[cursor]>>6));
        if(tool==5)text(13,2,shapes[m]);
        if(tool==11)text(13,2,project.fx[pattern][1]&(1u<<cursor)?"ON":"OFF");
    }
    if(tool>=6&&tool<=9){
        uint8_t lo=0,hi=15,n=0;
        if(selected_range()){lo=sel_start<sel_end?sel_start:sel_end;hi=sel_start>sel_end?sel_start:sel_end;}
        wave_plot[32]=tool;wave_plot[33]=notice;
        for(x=0;x<16;x++){
            if(playing&&!(x&3))run(1,0);
            v=active(x)?(tool==9?"ALRC"[read_level(x)>>6]-32:97):0;
            wave_plot[x]=v;
            if(x>=lo&&x<=hi){
                if(tool==9){if(v)v=(n++&1)?50:44;}
                else if(!v&&!((x-lo)&((2u<<(tool-6))-1)))v=blocked(x)?255:97;
            }
            wave_plot[16+x]=v;
        }
        run(14,6);return;
    }
    for(x=0;x<16;x++){
        if(playing&&!(x&3))run(1,0);
        tile(x+2,9,x==cursor?30:x%4?140:17+(x>>2));
        for(y=3;y<=8;y++)tile(x+2,y,x==cursor?130:(x&3)?128:129);
        for(y=10;y<=14;y++)tile(x+2,y,(tool==1||tool==9)&&y==12?137:136);
        if(!active(x))continue;
        a=read_level(x);m=MODE(a);p=kind?pitch(x):project.notes[pattern][track][x];
        // Six-row overview centered on the current hit. Clamp distant notes.
        h=active(cursor)?(kind?pitch(cursor):project.notes[pattern][track][cursor]):25;
        y=p+3<h?8:p>h+2?3:5+h-p;
        tile(x+2,y,x==cursor?132:131);
        v=VEL(a);
        if(tool==1||tool==9){tile(x+2,(a>>6)==1?10:(a>>6)==2?14:12,(a>>6)?139:138);continue;}
        if(tool==2)v=p>>2;
        if(tool==3)v=m==1?8:15;
        if(tool==4)v=3+4*(LANE(pattern,kind)[x]>>6);
        if(tool==5){text(x+2,12,m==2?"/":m==3?"V":"-");continue;}
        if(tool==11){tile(x+2,12,project.fx[pattern][1]&(1u<<x)?30:13);continue;}
        for(y=0;y<5;y++){
            h=v>3*y?v-3*y:0;
            if(h)tile(x+2,14-y,h>=3?135:132+h);
        }
    }
    if(tool==1||tool==9){text(1,10,"L");text(1,12,"C");text(1,14,"R");}
    else{tile(1,10,11);tile(1,14,13);}
    if(tool<6&&tool!=3&&tool!=5&&!notice)text(1,15,playing?"START:STOP":"START:PLAY");
    if(notice)text(1,15,notice==2?"BUSY STEPS SKIPPED":notice==1?"APPLIED":"NO HITS");
    else if(tool==5||tool==3)text(1,15,"CHANCE OR CONTOUR");
    text(1,16,tool>=6&&tool<=10?"A:APPLY " PAD_LR ":STEP":PAD_UD ":EDIT " PAD_LR ":STEP");
    text(0,17,tool>=6&&tool<=10?"SEL:NEXT B:BACK":playing?"A:STOP SEL:FX B:BACK":"A:LOOP SEL:FX B:BACK");
}

static void performance(uint8_t op){
    static const char * const fx[]={"STUTTER","ROLL X4","TAPE STOP","HALF TIME","CUT"};
    static const char * const names[]={"KEY","PLK","BASS","KIT"};
    uint8_t x,v,e=proedges,k=prokeys;
    if(!op){
        v=(k&J_A)&&!(k&J_SELECT)?tool+1:0;
        if(e&J_B)v=0;
        if(v!=live){
            if(live==3){tape=0;NR51_REG=255;}
            live=v;if(v==3)tape=_cpu==CGB_TYPE?60:15;dirty=1;
        }
        if(!e)return;dirty=1;
        if(e&J_B){nav=14;b_used=1;return;}
        if(e&J_START){transport();return;}
        if(e&J_SELECT){dj_next=dj_next==scene_id+9?0:scene_id+9;return;}
        if(e&J_UP)tool=(tool+4)%5;
        if(e&J_DOWN)tool=(tool+1)%5;
        if(e&J_RIGHT)scene_id=(scene_id+1)%project.length;
        if(e&J_LEFT)scene_id=(scene_id+project.length-1)%project.length;
    }else if(op==1){
        memset(screen+20,0,340);text(1,1,"PERFORMANCE");text(13,1,playing?"PLAY":"STOP");
        text(1,3,"SCENE");number(7,3,scene_id+1);
        if(dj_next>8){text(11,3,"NEXT");number(16,3,dj_next-8);}
        for(x=0;x<4;x++){
            text(5*x,5,names[x]);v=clip_get(x,scene_id);
            if(v<8)number(5*x+1,6,v+1);else text(5*x+1,6,"--");
        }
        for(x=0;x<16;x++)tile(2+x,7,!(x&3)?7:140);
        for(x=0;x<5;x++){
            text(4,x+9,fx[x]);tile(2,x+9,x==tool?30:140);
            tile(16,x+9,live==x+1?141:140);
        }
        text(1,15,PAD_LR ":SCENE SEL:CUE");text(1,16,PAD_UD ":FX HOLD A:PLAY");text(1,17,"B:BACK START:PLAY");
    }else{
        memset(attributes+20,0,340);memset(attributes+20,9,20);memset(attributes+60,3,20);
        for(x=0;x<4;x++)memset(attributes+120+5*x,x+2,5);
        memset(attributes+140,2,20);memset(attributes+180+20*tool,live?10:9,20);memset(attributes+340,8,20);
    }
}
static void overlay(uint8_t color){
    uint8_t x,t,n,a;
    uint16_t pos;
    if(drum_piano){
        // The beat ruler belongs to the transport. Only the two upper
        // velocity bits carry a pan override on the selected hit.
        if(!(project.hits[pattern][drum_kind]&(1u<<cursor)))return;
        PRO_BANK(4);
        a=MIX->pat[pattern].velocity[3+drum_kind][cursor]>>6;
        PRO_BANK(3);
        if(a){
            if(color)attributes[63]=11;
            else tile(3,3," LRC"[a]-32);
        }
        return;
    }
    for(t=0;t<3;t++)if(t!=track&&(!TAKEN(t)))for(x=0;x<16;x++){
        n=project.notes[pattern][t][x];
        if(!n||n<floor_note||n>=floor_note+12)continue;
        pos=20*(15+floor_note-n)+4+x;
        a=screen[pos];
        if(color){if(a==14)attributes[pos]=6;}
        else if(a==108||a==109||a==111)screen[pos]=14;
    }
}
extern volatile uint8_t footer_line;
static void fader(uint8_t y,uint8_t v,uint8_t max){
    uint8_t x,n=((uint16_t)v*15+max/2)/max;
    for(x=0;x<16;x++)tile(2+x,y,x==n?240:236+(!(x&3)?2:0)+(x<n));
}
static void chrome(uint8_t color){
    uint16_t at;
    uint8_t i;
    extern uint8_t worm_show;
    if(nav==15&&worm_show){footer_line=143;return;}
    if(color){
        for(i=0;i<40;i++)attributes[i]|=8;
        // Song Form has a timeline in the second header row. The bevel
        // bank contains icons at these tile indices, not timeline cells.
        if(nav==26&&choice<10)memset(attributes+22,3,16);
        memset(attributes+20*((footer_line+1)>>3),8,360-20*((footer_line+1)>>3));
        return;
    }
    // A colon separates each shortcut from its action in the help rows.
    if((nav==1||nav==2)&&!studio&&!tools_open&&!sound_dialog&&!confirm_action&&page!=6)
        footer_line=nav==1?111:119;
    else{
        for(at=280;at<340;at++)if(screen[at]==26)break;
        footer_line=8*(at/20)-1;
    }
    if(nav!=15&&studio&&tab==6&&screen[82]!=0xff&&screen[83]==51){
        run(11,25);PRO_BANK(4);fader(5,MIX->swing,12);fader(8,MIX->human,3);PRO_BANK(3);
    }else if(!studio&&!tools_open&&!sound_dialog&&!confirm_action){
        if(nav==2&&!field){run(11,25);fader(13,project.bpm-40,200);}

        else if(nav==10&&choice==8){run(11,25);fader(4,project.length-1,15);}

        else if(!nav&&page==3){
            run(11,25);fader(6,project.inst[track].volume,15);fader(8,project.inst[track].duty,3);fader(10,project.inst[track].decay,7);
        }
    }
}
extern uint8_t guide_off;
// Only suggest a key for music without a declared scale. Count pitch
// classes across the melodic channels, with a bias for bass roots.
static uint8_t estimate(void){
    uint8_t p,t,x,n,k,m,best=255;
    uint16_t hist[12],score,high=0,mask;
    memset(hist,0,sizeof(hist));
    for(p=0;p<8;p++)for(t=0;t<3;t++)for(x=0;x<16;x++){
        n=project.notes[p][t][x];
        if(n)hist[(n-1)%12]+=t==2?2:1;
    }
    for(m=1;m<=2;m++)for(k=0;k<12;k++){
        mask=m==1?0x5ad:0xab5;score=hist[k]*2+hist[(k+7)%12];
        for(x=0;x<12;x++,mask>>=1)if(mask&1)score+=hist[(k+x)%12]*4;
        if(score>high){high=score;best=k+12*m;}
    }
    return best;
}
static void setup(uint8_t op){
    static const char * const keys[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    static const char * const modes[]={"FREE","MINOR","MAJOR","PENTA","H.MIN","PHRYG","PH.DOM"};
    static const char * const rows[]={"BPM","KEY","SCALE","IN SCALE","SWING","TRANSPOSE","ADAPT SCALE"};
    static const uint8_t ys[]={3,5,7,9,11,13,14};
    uint8_t e=proedges,y=ys[choice],i,v;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    if(op==15){tool=scale?255:estimate();return;}
    if(op==12){
        if(!e)return;
        dirty=1;
        if(e&J_B){nav=0;b_used=1;return;}
        if(e&J_START){transport();return;}
        if(e&(J_UP|J_DOWN)){choice=(choice+(e&J_UP?6:1))%7;return;}
        if(e&J_A){
            if(choice>=5){
                studio=1;tab=6;focus=choice==5?3:2;selected=254;nav=0;run(9,0);return;
            }
            if(choice==3)d=1;
            else {nav=0;return;}
        }
        if(!d||choice>=5)return;
        if(!choice){
            if((d>0&&project.bpm<240)||(d<0&&project.bpm>40)){project.bpm+=d;mark_changed();}
            return;
        }
        PRO_BANK(4);
        if(choice==1)root=MIX->root=(root+12+d)%12;
        if(choice==2){scale=(scale+7+d)%7;if(!scale)guide_off=0;}
        if(choice==3){
            if(!scale){scale=tool==255?1:tool/12;if(tool!=255)MIX->root=root=tool%12;guide_off=0;}
            else guide_off^=128;
        }
        MIX->scale=scale|guide_off;
        if(choice==4){
            v=MIX->swing;
            if((d>0&&v<12)||(d<0&&v))MIX->swing+=d;
        }
        PRO_BANK(3);mark_changed();return;
    }
    if(op==14){
        memset(attributes+20,0,340);memset(attributes+20,9,20);
        for(i=0;i<5;i++)memset(attributes+20*ys[i]+12,3,6);
        memset(attributes+80,choice?3:1,20);memset(attributes+240,choice==4?1:3,20);
        memset(attributes+20*y+1,9,18);memset(attributes+300,2,20);return;
    }
    memset(screen+20,0,340);text(1,1,"SONG SETUP");tile(19,1,5);
    for(i=0;i<7;i++)text(3,ys[i],rows[i]);
    tile(1,y,30);tile(14,3,16+project.bpm/100);number(15,3,project.bpm%100);
    text(12,5,keys[root]);text(12,7,modes[scale]);text(12,9,guide_off||!scale?"OFF":"ON");
    PRO_BANK(4);v=MIX->swing;PRO_BANK(3);number(15,11,v);
    run(11,25);fader(4,project.bpm-40,200);fader(12,v,12);
    tile(17,13,30);tile(17,14,30);
    if(!scale&&tool!=255){text(2,15,"GUESS");text(9,15,keys[tool%12]);text(12,15,modes[tool/12]);}
    else text(2,15,choice>=5?"PITCH PREVIEW":"NOTES UNCHANGED");
    text(1,16,PAD_UD ":ROW   " PAD_LR ":EDIT");text(1,17,choice>=5?"A:OPEN     B:DONE":choice==3?"A:TOGGLE   B:DONE":"A:DONE START:PLAY");
}
// Within bank 4, after the pattern clipboard. One temporary comparison per voice.
typedef char clip_guard[(3*sizeof(Mix)+sizeof(Changes)<=0x1d94)?1:-1];
static void lab_bytes(uint8_t *saved,uint8_t *current,uint8_t n,uint8_t swap){
    while(n--){uint8_t v=*current;if(swap)*current=*saved;*saved++=v;current++;}
}
static void sound_lab(uint8_t draw){
    static const char * const styles[]={"PLUGG","TRAP","CHIP","ACID","SUB","BELL","RUBBER","PAD"};
    static const uint8_t waves[]={0,FIRST_BASS,2,FIRST_BASS+10,FIRST_BASS+1,FIRST_BASS+14,FIRST_BASS+12,FIRST_BASS+18};
    static const uint8_t duties[]={1,2,0,1,2,0,3,2};
    static const char * const clocks[]={"FREE","1/16","1/8","1/4"};
    static const char * const actions[]={"CAPTURE A","SWAP A/B","CLOCK","EVOLVE","REVERSE","AUDITION"};
    uint8_t *slot=EX+0x1da0+40*staff,*a=MIX->adsr[staff],i,j,v,shift=staff*2;
    uint8_t e=proedges,w=project.inst[staff].wave,pcm=staff==2&&w>=3&&w<=8;
    uint8_t sync,pulse=staff<2||PU_LOCK;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    if(draw){
        run(13,4);memset(screen+20,0,340);memset(attributes+20,0,340);
        text(1,1,"SOUND LAB");text(12,1,staff==0?"PU1":staff==1?"PU2":pcm?"808":PU_LOCK?BPU?"BAS PU2":"BAS PU1":"BAS WAV");
        memset(attributes+20,9,20);
        proarg=staff;propmode=staff==2&&pcm?w-3:10;PRO_BANK(3);run(11,14);PRO_BANK(4);
        for(i=0;i<6;i++)for(j=0;j<18;j++)tile(1+j,2+i,128+i*18+j);
        memset(attributes+40,staff==0?2:staff==1?3:5,120);
        for(i=0;i<6;i++)if(!pcm||i<2||i==5)text(2,9+i,actions[i]);
        text(14,9,*slot?"SET":"--");text(14,10,*slot==1?"B":*slot==2?"A":"--");
        if(!pcm){
            text(14,11,clocks[(MIX->motionClock>>shift)&3]);
            text(11,12,pulse?"DUTY":"WAVE");
            for(i=0;i<4;i++){v=i?(a[0]>>(i*2))&3:0;tile(16+i,12,pulse?17+((v+project.inst[staff].duty)&3):"OSTQ"[v]-32);}
            text(14,13,"SEQ");
        }
        tile(0,9+focus,30);memset(attributes+180+20*focus,9,20);
        text(0,16,focus==2?PAD_LR ":CLOCK A:TEST":focus==3?"A:APPLY " PAD_LR ":VARY":focus==1?!*slot?"CAPTURE A FIRST":"A:COMPARE A/B":!focus?"A:STORE CURRENT":focus==4?"A:REVERSE STEPS":"A:TEST SOUND");
        if(!pcm){text(2,15,"PRESET");text(11,15,styles[slot[35]&7]);}
        if(focus==6)text(0,16,PAD_LR ":PICK A:LOAD     ");
        text(0,17,PAD_UD ":ROW B:OSC");memset(attributes+320,8,40);return;
    }
    if(e&(J_UP|J_DOWN)){
        do{focus=(focus+(e&J_UP?6:1))%7;}while(pcm&&focus!=0&&focus!=1&&focus!=5);
        return;
    }
    if(focus==6&&d){
        PRO_BANK(4);slot[35]=(slot[35]+d)&7;PRO_BANK(3);return;
    }
    if(!(e&J_A)&&!(d&&(focus==2||focus==3)))return;
    PRO_BANK(4);v=*slot;PRO_BANK(3);
    if(focus==1&&!v)return;
    if(focus==6||(focus&&focus<5&&(focus!=2||d))){remember_change();mark_changed();}
    PRO_BANK(4);sync=(MIX->motionClock>>shift)&3;
    if(focus<2){
        lab_bytes(slot+1,(uint8_t*)&project.inst[staff],4,focus);
        lab_bytes(slot+5,a,5,focus);lab_bytes(slot+10,MIX->mod[staff],4,focus);
        if(staff==2){
            lab_bytes(slot+14,project.user_wave,16,focus);
            lab_bytes(slot+30,project.song+8,1,focus);
            lab_bytes(slot+31,&MIX->drive,3,focus);
        }
        if(focus)MIX->motionClock=(MIX->motionClock&~(3u<<shift))|(slot[34]<<shift);
        slot[34]=sync;*slot=focus?3-v:1;
    }else if(focus==6){
        static const uint8_t patches[8][9]={
            {1,0,4,6,5,2,3,0,0},
            {1,0,2,13,2,0,0,0,0},
            {111,0,19,44,4,1,1,2,0},
            {1,0,3,5,1,2,4,0,0},
            {1,1,4,14,3,0,0,0,0},
            {1,0,7,2,6,2,2,0,0},
            {1,0,5,8,2,3,5,0,0},
            {1,5,6,11,7,1,2,0,0}};
        uint8_t style=slot[35]&7;
        memcpy(a,patches[style],5);memcpy(MIX->mod[staff],patches[style]+5,4);
        MIX->motionClock&=~(3u<<shift);
        if(pulse)project.inst[staff].duty=duties[style];
        else project.inst[staff].wave=waves[style];
    }else if(focus==2&&d){
        MIX->motionClock=(MIX->motionClock&~(3u<<shift))|(((sync+d)&3)<<shift);a[0]|=2;
    }else if(focus==3){
        v=d<0?108:d>0?156:228;
        a[0]=(a[0]&1)|v|2;
    }else if(focus==4){
        v=a[2];a[2]=(a[2]&15)|(a[4]&240);a[4]=(a[4]&15)|(v&240);
        a[0]=(a[0]&51)|((a[0]&12)<<4)|((a[0]&192)>>4)|2;
    }
    PRO_BANK(3);
    if(!playing){silence();preview_time=clock_read();trigger(staff,staff<2?37:project.inst[2].wave==3?1:25);}
}
// Template menu. The reversible removal mask belongs to the cartridge,
// between the personal wave slots (end 688) and the first template (768).
static void styles_panel(uint8_t op){
    static const char *const names[]={"EMPTY","PLUG","DRILL","HARD TECHNO","FAVELA FUNK"};
    uint8_t i,e=proedges,m,n=choice;
    PRO_BANK(15);m=EX[688]==174&&EX[689]==(uint8_t)~EX[690]?EX[689]:0;PRO_BANK(3);
    if(op==43){proarg=m&1;return;}
    if(!op){
        proarg=255;if(!e)return;dirty=1;
        if(e&J_B){if(field)field=0;else proarg=254;b_used=1;return;}
        if(e&(J_UP|J_DOWN)){choice=(n+(e&J_UP?4:1))%5;field=0;return;}
        if(e&(J_LEFT|J_RIGHT)){field=field?0:1;return;}
        if(!(e&J_A))return;
        if(!field&&!(m&(1<<n))){proarg=n?9+n:0;return;}
        if(field!=2){field=2;return;}
        m^=1<<n;
        PRO_BANK(15);EX[689]=m;EX[690]=~m;EX[688]=174;PRO_BANK(3);field=0;return;
    }
    if(op==2){
        memset(attributes+20,0,340);memset(attributes+20,9,20);
        memset(attributes+80+40*n,9,20);memset(attributes+280,3,20);memset(attributes+300,8,60);return;
    }
    memset(screen+20,0,340);text(1,1,"BEAT TEMPLATES");
    for(i=0;i<5;i++){
        text(2,4+i*2,names[i]);
        if(m&(1<<i))text(16,4+i*2,"OFF");
    }
    tile(1,4+n*2,30);
    text(1,14,field==2?"A AGAIN TO CONFIRM":m&(1<<n)?"RESTORE":field?"DELETE":n?"OPEN / NOI DRUMS":"OPEN EMPTY");
    text(1,15,PAD_UD ":PICK " PAD_LR ":ACTION");text(1,16,"A:OK B:BACK");text(1,17,"NO SONGS REPLACED");
}
void detail(uint8_t op){
    if(op==90){
        uint8_t n=((uint16_t)(project.bpm-40)*15+100)/200;
        if(screen[262+n]!=240){fader(13,project.bpm-40,200);set_bkg_tiles(2,13,16,1,screen+262);}
        return;
    }
    if(op>=40&&op<=43){styles_panel(op==43?43:op-40);return;}
    if(op==44){
        uint8_t i,x[4],*a=MIX->adsr[staff];
        remember_change();PRO_BANK(4);
        for(i=0;i<4;i++)x[i]=a[i+1]&240;
        for(i=0;i<4;i++)a[i+1]=(a[i+1]&15)|x[(i+(proedges&J_LEFT?1:3))&3];
        a[0]|=2;PRO_BANK(3);mark_changed();return;
    }
    if(op==27){hear_pattern();return;}
    if(op==25||op==26){
        uint8_t idx=op==25?pattern:proarg;
        lab_bytes(EX+0x1d94,(uint8_t*)MIX->pulseSlides[idx],4,op==26);
        if(op==26)lab_bytes(EX+0x1d94,(uint8_t*)MIX->pulseSlides[idx],4,0);
        return;
    }
    if(op==23||op==24){sound_lab(op==24);return;}
    if(op==18){
        set_bkg_data(128,sizeof(lane_art)/16,lane_art);
        origin=0;kind=drum_kind;tool=notice=0;nav=18;dirty=1;return;
    }
    if(op==16||op==17){
        set_bkg_data(128,sizeof(lane_art)/16,lane_art);
        origin=0;kind=rack_row+(track==2?0:6);notice=0;
        tool=op==16?6:7;nav=18;dirty=1;return;
    }
    if(op==4||op==28){
        set_bkg_data(128,sizeof(lane_art)/16,lane_art);origin=nav;kind=nav==11?rack_row+(track==2?0:6):0;
        tool=nav==5||(nav==8&&choice==2)?11:op==28&&kind?(choice==3?2:choice==6?1:0):0;
        notice=0;scene_id=song_pos%project.length;nav=18;dirty=1;return;
    }
    if(op>=12){setup(op);return;}
    if(op==10||op==11){chrome(op==11);return;}

    if(op==9){if(origin==14&&!dirty){uint8_t old=(play_step+15)&15;set_bkg_tile_xy(2+old,7,screen[142+old]);set_bkg_tile_xy(2+play_step,7,141);}return;}
    if(op>=5){overlay(op==6);return;}
    if(origin==14)performance(op);
    else if(!op)controls();
    else lanes(op==2);

}
