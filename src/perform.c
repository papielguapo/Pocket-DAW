#pragma bank 20
#include "studio.h"
// Scratch follows the cache in SRAM bank 3. Song data lives inside the
// existing checksummed Mix. The legacy noise lane ignores its two top bits.
static uint8_t *scratch(void){return EX+0x1e60;}
#define S (scratch())
#define pass S[0]
#define barAt S[1]
#define armed S[2]
#define used S[3]
#define pick S[4]
#define take (S+16)
static const char * const marks[]={"-","INTRO","VERSE","HOOK","BREAK","OUTRO","BUILD","DROP"};
static const char * const rows[]={"POSITION","SECTION","REPEAT","COPY RANGE","APPEND COPY","FADE IN","FADE OUT","LIVE SET","UNDO","REDO"};
static uint8_t bits(uint8_t bank,uint8_t i){return MIX->pat[bank].velocity[3][i]>>6;}
static void put(uint8_t bank,uint8_t i,uint8_t v){
    uint8_t *a=MIX->pat[bank].velocity[3]+i;*a=(*a&63)|(v<<6);
}
static uint8_t label(uint8_t i){return bits(1,i)|((bits(2,i)&1)<<2);}
static void step_bar(void){
    uint8_t n;
    PRO_BANK(4);n=bits(0,song_pos);PRO_BANK(3);
    if(++pass>n){pass=0;song_pos=(song_pos+1)%project.length;}
}
static void capture(void){
    uint8_t i;
    if(!play_step&&armed&&used<16){
        for(i=0;i<4;i++)take[used*4+i]=(project.muted&(1<<i))?15:source_pat(i);
        if(++used==16)armed=0;
    }
    dirty=1;
}
static void commit_take(void){
    uint8_t i,j;
    if(!used)return;
    if(playing)transport();
    remember_change();
    for(i=0;i<used;i++){
        for(j=0;j<4;j++)clip_set(j,i,take[4*i+j]);
        PRO_BANK(4);put(0,i,0);put(1,i,0);put(2,i,0);PRO_BANK(3);
    }
    project.length=used;cursor=barAt=pass=0;song_mode=1;nav=0;page=2;track=0;mark_changed();
}
static void live_input(void){
    uint8_t e=proedges;
    if(!e)return;dirty=1;
    if(e&J_B){b_used=1;armed=0;dj_next=0;nav=26;choice=7;return;}
    if(e&J_LEFT)pick=(pick+7)&7;
    if(e&J_RIGHT)pick=(pick+1)&7;
    if(e&J_UP)choice=choice?choice-1:5;
    if(e&J_DOWN)choice=(choice+1)%6;
    if(e&J_START){if(!playing){pattern=barbase=pick;baridx=song_mode=0;}transport();return;}
    if(e&J_SELECT){if(!armed&&!used)armed=1;else armed=0;return;}
    if(e&J_A){
        if(choice<4){remember_change();project.muted^=1<<choice;mark_changed();}
        else if(choice==4){if(playing)dj_next=pick+1;else pattern=barbase=pick;}
        else if(used&&!armed){if(S[6]){commit_take();return;}S[6]=1;return;}
    }
    S[6]=0;
}
static void live_view(uint8_t c){
    uint8_t i,j;
    static const char * const tracks[]={"KEY","PLK","BAS","DRM"};
    if(c){
        memset(attributes,0,360);memset(attributes,9,20);
        for(i=0;i<4;i++)memset(attributes+80+i*40,((i==choice)?8:0)+(i<2?2+i:7-i),20);
        memset(attributes+240,choice==4?9:3,20);memset(attributes+260,choice==5?9:2,20);memset(attributes+300,8,60);return;
    }
    text(1,0,"LIVE SET");text(12,0,playing?"PLAY":"STOP");
    text(1,1,"PAT");number(5,1,pattern+1);text(9,1,"CUE");if(dj_next)number(13,1,dj_next);else text(13,1,"--");
    for(i=0;i<16;i++)tile(i+2,2,i==play_step?104:i&3?96:97);
    for(i=0;i<4;i++){
        uint8_t y=4+i*2;
        text(1,y,tracks[i]);if(project.muted&(1<<i))text(6,y,"MUTE");
        else for(j=0;j<13;j++)tile(6+j,y,j<peaks[i]?97:96);
    }
    text(1,12,"QUEUE PAT");number(14,12,pick+1);
    text(1,13,S[6]?"A:REPLACE SONG":armed?"RECORDING":"USE TAKE");number(17,13,used);
    tile(0,choice<4?4+2*choice:choice+8,30);
    text(1,15,"LR:PAT  A:ACTION");text(1,16,"SEL:REC START:PLAY");text(1,17,"B:EXIT");
}
static void form_input(void){
    uint8_t e=proedges,i,j,n,v,k,at=barAt;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    if(!e)return;dirty=1;S[7]=0;
    if(e&J_B){nav=0;b_used=1;if(page==2)cursor=at;return;}
    if(e&J_START){song_mode=1;transport();return;}
    if(e&J_UP)choice=choice?choice-1:9;
    if(e&J_DOWN)choice=(choice+1)%10;
    if(!d&&!(e&J_A))return;
    if(!d)d=1;
    if(!choice){barAt=(at+project.length+d)%project.length;S[5]=1;return;}
    if(choice==3){n=project.length-at;S[5]=1+(S[5]-1+n+d)%n;return;}
    if(choice<3){
        remember_change();PRO_BANK(4);
        if(choice==1){v=(label(at)+8+d)&7;put(1,at,v);put(2,at,v>>2);}
        else put(0,at,(bits(0,at)+4+d)&3);
        PRO_BANK(3);mark_changed();return;
    }
    if(!(e&J_A))return;
    if(choice==7){nav=27;pick=pattern;armed=used=S[6]=0;choice=4;return;}
    if(choice>=8){if(choice==8)undo_change();else redo_change();barAt=pass=0;S[5]=1;return;}
    if(choice==4){
        n=S[5];k=project.length;
        if(k+n>16){S[7]=1;return;}
        remember_change();
        for(i=0;i<n;i++){
            for(j=0;j<4;j++)clip_set(j,k+i,clip_get(j,at+i));
            PRO_BANK(4);for(j=0;j<3;j++)put(j,k+i,bits(j,at+i));PRO_BANK(3);
        }
        project.length+=n;barAt=k;mark_changed();return;
    }
    remember_change();
    for(j=0;j<4;j++){
        k=clip_get(j,at);if(k>=8)continue;
        PRO_BANK(4);
        for(i=0;i<16;i++)MIX->pat[k].automation[j][i]=choice==5?i+1:16-i;
        PRO_BANK(3);
    }
    mark_changed();
}
static void form_view(uint8_t c){
    uint8_t i,total=0,at=barAt;
    if(c){memset(attributes,0,360);memset(attributes,9,20);memset(attributes+20,3,20);memset(attributes+60+20*choice,9,20);memset(attributes+280,8,80);return;}
    text(1,0,"SONG FORM");text(12,0,"BARS");
    PRO_BANK(4);for(i=0;i<project.length;i++)total+=1+bits(0,i);
    number(17,0,total);number(15,3,at+1);text(13,4,marks[label(at)]);number(15,5,1+bits(0,at));PRO_BANK(3);
    for(i=0;i<16;i++)tile(2+i,1,i==at?104:i<project.length?97:96);
    for(i=0;i<10;i++)text(2,3+i,rows[i]);
    number(15,6,S[5]);tile(0,3+choice,30);
    text(0,13,S[7]?"PLAYLIST FULL":choice==5||choice==6?"ALL SHARED PATTERNS":"");
    text(1,14,"UD:ROW   LR:SET");text(1,15,"A:APPLY B:RETURN");text(1,16,"START:PLAY SONG");text(1,17,"PLAY");number(6,17,song_pos+1);text(10,17,"PASS");number(15,17,pass+1);
}
// The native footer is always page zero. Only refresh the help rows while idle.
extern uint8_t rack_plus,conflict;
static const char * const tips[][9]={
    {0},
    {"SEL+B:CREATE","SEL:MENU START:PLAY","SEL+START:WINDOWS","UD:CHANNEL LR:STEP"},
    {"SEL+A:FX SEL+B:ROLL","SEL+UD:OCT SEL+LR:SZ","B+UD:LENGTH B+A:DEL","B+LR:PAT B+SEL:TOOLS","B+START:BARS B:BACK","SEL+START:WINDOWS","SEL:MENU START:PLAY","A:NOTE HOLD A:EDIT"},
    {"SEL+B:ROLL HOLD:EDIT","SEL+UD:OCT SEL+LR:SZ","B+UD:LENGTH B+A:DEL","B+LR:PAT B+SEL:TOOLS","B+START:BARS B:BACK","SEL+START:WINDOWS","SEL:MENU START:PLAY","A:NOTE HOLD A:EDIT"},
    {"B+A:ERASE SEL:MENU","SEL+START:WINDOWS","START:PLAY B:RACK","LR:STEP UD:PITCH"},
    {"SEL+A:DECAY B+ST:WID","B+A:ERASE SEL:MENU","SEL+START:WINDOWS","LR:STEP UD:PITCH"},
    {"SEL+A:INST B+A:PIANO","SEL+B:LAB SEL+LR:SET","B+UD:MOVE B+LR:PAT","SEL+DOWN:MANAGE","B+START:SOUND","SEL+START:WINDOWS","SEL:MENU START:PLAY","A+LR:PAINT B:BACK"},
    {"B+UD:LENGTH SEL:MENU","B+SEL:TOOLS","SEL+START:WINDOWS","START:PLAY B:BACK"},
    {"UD:ROW LR:SET B:BACK","SEL+LR:CHANNEL","SEL+A:WAVE SEL:FX","START:PLAY A:TEST"},
    {"SEL:OSC SEL+LR:CH","UD:ROW LR:SET B:OSC","SEL+A:WAVE START:PLY"},
    {"UD:CH SEL+LR:PAN","LR:VOL A:MUTE B:BACK"},
    {"SEL+LR:PAT SEL+UD:CH","A+LR:DRAW B:BACK"},
    {"SEL:LANES START:PLAY","UD:ROW B:BACK"},
    {"A+SEL:PERFORM","UP+SEL:LAUNCH GRID","DOWN+SEL:MODE","SEL:SETTINGS B:BACK"},
    {"B:BACK START:PLAY","HOLD A:FAVORITE","UD:SOUND LR:BANK"},
    {"UD:ROW START:PLAY"},
    {"SEL:MENU START:PLAY","UD:CHANNEL LR:GRID","SEL+START:WINDOWS","SEL+B:CREATE B:HOME"},
    {"SEL+UP:DELETE","SEL+A:INST B+A:PIANO","B+UD:MOVE B+LR:PAT","SEL+DOWN:MANAGE","B+START:SOUND","SEL+START:WINDOWS","SEL:MENU START:PLAY","A+LR:PAINT B:BACK"},
    {"SEL:MENU LR:SOURCE","START:PLAY B:BACK"},
    {"SEL:CLOSE START:PLAY"},
    {"START:RACK B:BACK"},
    {"UD:CHOOSE START:PLAY"},
    {"SEL:HALF START:PLAY","A:LENGTH B:ROLL"},
    {"LR:SHAPE A:DRAW","START:PLAY B:CANCEL"},
    {"UD:ROW LR:SET","START:PLAY B:BACK"},
    {"UD:LEVEL LR:POINT","A+LR:DRAW SEL:PIANO"},
    {"UD:ROW START:PLAY"},
    {"START:PLAY B:BACK"}
};
static uint8_t tip_set(void){
    if(studio){
        if(tab==12)return mod_page==2?23:mod_page?9:8;
        if(tab==5)return 10;
        if(tab==8||tab==9)return 11;
        return 0;
    }
    if(nav==8||(nav==11&&!conflict))return 12;
    if(nav==14)return 13;
    if(nav==7&&screen[41]==28)return 14; /* Bank selector starts with < */
    if(nav==16)return 18;
    if(nav==1||nav==2)return 19;
    if(nav==3)return 20;
    if(nav==5)return 21;
    if(nav==10)return 24;
    if(nav==17)return 26;
    if(nav==18)return 27;
    if(nav==6&&mixpage)return 15;
    if(nav||sound_dialog||tools_open||confirm_action||selecting||phrase_place)return 0;
    if(!page)return zone?1:16;
    if(page==1)return drum_piano?(track==3?5:4):track==2?3:2;
    if(page==7&&!rack_plus)return track==3||(track==2&&rack_row&&rack_row!=4)?17:6;
    if(page==2)return 7;
    if(page==9)return 22;
    if(page==5)return 25;
    return 0;
}
static void footer(uint8_t redraw){
    uint8_t *state=EX+0x1f00,id=state[0],phase=state[1];
    uint16_t now=clock_read();
    uint8_t pair;
    if(id>=sizeof(tips)/sizeof(tips[0])||phase>8){state[0]=state[1]=id=phase=0;}
    if(redraw){
        uint8_t next=tip_set();
        if(next!=id||proedges){state[0]=id=next;state[1]=phase=0;*(uint16_t*)(state+2)=now;}
        if(!id)return;
        memcpy(state+4,screen+320,40);
    }else if(!id)return;
    pair=(id>=1&&id<=7)||id==16||id==17;
    if((uint16_t)(now-*(uint16_t*)(state+2))>=768){
        *(uint16_t*)(state+2)=now;
        phase=tips[id][phase]?phase+1+pair:0;state[1]=phase;
    }else if(!phase||!redraw)return;
    if(phase){
        if(pair){memset(screen+320,0,20);text(0,16,tips[id][phase-2]);}
        memset(screen+340,0,20);
        if((id==8||id==9)&&phase==3&&staff==2&&project.inst[2].wave==9)text(0,17,"SEL+A:DRAW");
        else text(0,17,tips[id][phase-1]);
    }else memcpy(screen+320,state+4,40);
    if(pair)set_bkg_tiles(0,16,20,2,screen+320);
    else set_bkg_tiles(0,17,20,1,screen+340);
}
void perform_bank(uint8_t op){
    if(op>=8){footer(op==8);return;}
    if(op==7){event_sound();return;}
    if(op==6){nav=27;barAt=armed=used=S[6]=0;S[5]=1;pick=pattern;choice=4;return;}
    if(op==4){step_bar();if(nav==26)dirty=1;return;}
    if(op==5){capture();return;}
    if(op==3){barAt=page==2&&cursor<project.length?cursor:0;S[5]=1;S[7]=choice=0;return;}
    if(nav==27){if(!op)live_input();else live_view(op==2);return;}
    if(!op)form_input();else form_view(op==2);
}
