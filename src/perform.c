#pragma bank 20
#include "studio.h"
extern uint8_t bank38;
#include "bass.h"
#include "lanes.h"
uint8_t is_noise(uint8_t k);
uint8_t noise_env(uint8_t k);
uint8_t noise_width(uint8_t k);
uint8_t noise_code(uint8_t k,uint8_t note);
static uint8_t collision(uint8_t action){
    uint8_t i,src=16,occupied=0;
    uint16_t bit=(uint16_t)1<<cursor;
    if(track!=2||page!=7||is_noise(rack_row)||project.hits[pattern][rack_row]&bit)return 0;
    for(i=0;i<6;i++)if(!is_noise(i)&&!rack_hidden(i)&&(project.hits[pattern][i]&bit))occupied=1;
    if(!PU_LOCK)for(i=0;i<=cursor;i++)if(project.notes[pattern][2][i]&&i+project.lengths[pattern][2][i]>cursor)src=i;
    if(!action)return occupied||src<16;
    if(action==1&&(occupied||src==16||src+project.lengths[pattern][2][src]<=cursor+1))return 0;
    if(action==2&&(occupied||src>=cursor))return 0;
    remember_change();
    if(src<16&&action!=1){
        if(action==2)project.lengths[pattern][2][src]=cursor-src;
        else project.notes[pattern][2][src]=0;
    }
    for(i=0;i<6;i++)if(!is_noise(i)&&!rack_hidden(i)&&(project.hits[pattern][i]&bit)){
        project.hits[pattern][i]&=~bit;LANE(pattern,i)[cursor]=0;
    }
    project.hits[pattern][rack_row]|=bit;LANE(pattern,rack_row)[cursor]=0;
    mark_changed();return 1;
}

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
static uint8_t label(uint8_t i){uint8_t v=bits(1,i)|(bits(2,i)<<2);return v==8?4:v&7;}
static void step_bar(void){
    uint8_t n;
    PRO_BANK(4);n=bits(0,song_pos);PRO_BANK(3);
    if(++pass>n){
        extern uint8_t loop_in,loop_out;
        pass=0;
        if(loop_out&&loop_out<=project.length&&(song_pos<loop_in||song_pos+1>=loop_out))song_pos=loop_in;
        else song_pos=(song_pos+1)%project.length;
    }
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
    text(1,1,"PAT");number(5,1,pattern+1+8*bank38);text(9,1,"CUE");if(dj_next)number(13,1,dj_next+8*bank38);else text(13,1,"--");
    for(i=0;i<16;i++)tile(i+2,2,i==play_step?104:i&3?96:97);
    for(i=0;i<4;i++){
        uint8_t y=4+i*2;
        text(1,y,tracks[i]);if(project.muted&(1<<i))text(6,y,"MUTE");
        else for(j=0;j<13;j++)tile(6+j,y,j<peaks[i]?97:96);
    }
    text(1,12,"QUEUE PAT");number(14,12,pick+1);
    text(1,13,S[6]?"A:REPLACE SONG":armed?"RECORDING":"USE TAKE");number(17,13,used);
    tile(0,choice<4?4+2*choice:choice+8,30);
    text(1,15,PAD_LR ":PAT  A:ACTION");text(1,16,"SEL:REC START:PLAY");text(1,17,"B:EXIT");
}
static void form_input(void){
    uint8_t e=proedges,i,j,n,v,k,at=barAt;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    if(!e)return;dirty=1;S[7]=0;
    if(e&J_B){nav=0;b_used=1;if(page==2)cursor=at;return;}
    if(e&J_SELECT){if(playing)S[7]=2;else run(33,20);return;}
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
        run(33,24);if(S[7])return;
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
        for(i=0;i<16;i++)MIX->pat[k].automation[j][i]=(MIX->pat[k].automation[j][i]&224)|(choice==5?i+1:16-i);
        PRO_BANK(3);
    }
    mark_changed();
}
static void form_view(uint8_t c){
    uint8_t i,total=0,at=barAt;
    uint16_t seconds;
    if(c){memset(attributes,0,360);memset(attributes,9,20);memset(attributes+20,3,20);for(i=3;i<7;i++)memset(attributes+20*i+13,3,7);memset(attributes+60+20*choice,9,20);memset(attributes+280,8,80);return;}
    text(1,0,"SONG FORM");text(12,0,"BARS");
    PRO_BANK(4);for(i=0;i<project.length;i++)total+=1+bits(0,i);
    number(17,0,total);number(15,3,at+1);text(13,4,marks[label(at)]);number(15,5,1+bits(0,at));PRO_BANK(3);
    if(project.bpm){
        seconds=((uint16_t)total*240u+project.bpm/2u)/project.bpm;
        text(1,2,"TIME");number(6,2,seconds/60u);text(8,2,":");number(9,2,seconds%60u);
        number(13,2,project.bpm%100);if(project.bpm>=100)tile(12,2,16+project.bpm/100);text(15,2,"BPM");
    }
    for(i=0;i<16;i++)tile(2+i,1,i==at?104:i<project.length?97:96);
    for(i=0;i<10;i++)text(2,3+i,rows[i]);
    number(15,6,S[5]);tile(0,3+choice,30);
    text(0,13,S[7]==3?"HIDDEN BARS - EXTEND":S[7]==2?"STOP TO BUILD":S[7]?"PLAYLIST FULL":choice==5||choice==6?"ALL SHARED PATTERNS":"SELECT:BUILD SONG");
    text(1,14,PAD_UD ":ROW   " PAD_LR ":SET");text(1,15,"A:APPLY B:RETURN");text(1,16,"START:PLAY SONG");text(1,17,"PLAY");number(6,17,song_pos+1);text(10,17,"PASS");number(15,17,pass+1);
}
// The native footer is always page zero. Only refresh the help rows while idle.
extern uint8_t rack_plus,conflict;
static const char * const tips[][10]={
{0},
    {"A:OPEN SEL+A:INST",PAD_LR ":STEP " PAD_UD ":CHANNEL","B:CHANNEL SEL+B:MAKE","SEL:MENU START:PLAY","SEL+START:WINDOWS"},
    {"A:NOTE HOLD A:EDIT","SEL+A:SLIDE B:BACK","SEL+B:ROLL B+A:DELETE","B+" PAD_UD ":LENGTH B+" PAD_LR ":PAT","SEL+" PAD_UD ":OCTAVE","SEL+" PAD_LR ":SIZE","B+SEL:TOOLS B+START:BARS","SEL:MENU START:PLAY","SEL+START:WINDOWS","TOOLS " PAD_LR ":ZOOM SEL:PEN"},
    {"A:NOTE HOLD A:EDIT","SEL+A:SLIDE B:BACK","SEL+B:ROLL B+A:DELETE","B+" PAD_UD ":LENGTH B+" PAD_LR ":PAT","SEL+" PAD_UD ":OCTAVE","SEL+" PAD_LR ":SIZE","B+SEL:TOOLS B+START:BARS","SEL:MENU START:PLAY","SEL+START:WINDOWS","TOOLS " PAD_LR ":ZOOM SEL:PEN"},
    {"A:HIT SEL+" PAD_LR ":ROLL","B+A:ERASE B:RACK",PAD_LR ":STEP " PAD_UD ":PITCH","B+SEL:TOOLS","TOOLS " PAD_LR ":ZOOM SEL:PEN","SEL:MENU START:PLAY","SEL+START:WINDOWS"},
    {"SEL+A:DECAY B:RACK","B+START:WIDTH","B+A:ERASE SEL:MENU","SEL+START:WINDOWS","TOOLS " PAD_LR ":ZOOM SEL:PEN",PAD_LR ":STEP " PAD_UD ":PITCH","B+SEL:TOOLS","SEL+" PAD_LR ":ROLL","START:PLAY"},
    {"SEL+A:INST B+A:PIANO","SEL+B:LAB SEL+" PAD_LR ":FILL",PAD_UP ":MANAGE B+" PAD_LR ":PAT","B+" PAD_DOWN ":ADD ROW","B+SEL:TOOLS","B+START:SND/WIDTH","A+" PAD_LR ":PAINT B:BACK"},
    {"SEL+A:DUPLICATE","B+START:OPEN CLIP","B+A:CLEAR B+" PAD_LR ":PAT","B+" PAD_UD ":LENGTH","SEL+B:FORM SEL:MENU","SEL+" PAD_RIGHT ":APPEND BAR","SEL+" PAD_LEFT ":DUP PART","SEL+" PAD_UD ":SECTION","SEL+START:ALL A:CLIPS","START:PLAY B:BACK"},
    {PAD_UD ":ROW " PAD_LR ":SET B:BACK","SEL+" PAD_LR ":CHANNEL","SEL+A:WAVE SEL:TAB","START:PLAY A:TEST","SEL+" PAD_UP ":SOUND LAB","SEL+" PAD_DOWN ":PRESETS"},
    {"SEL:TAB SEL+" PAD_LR ":CH",PAD_UD ":ROW " PAD_LR ":SET B:BACK","SEL+A:WAVE START:PLAY"},
    {PAD_LR ":STRIP " PAD_UD ":ADJUST","A:NEXT HOLD A:EDIT","B:BACK START:PLAY","MASTER+A:MONITOR"},
    {"SEL+" PAD_LR ":PAT","SEL+" PAD_UD ":CH","A+" PAD_LR ":DRAW B:BACK"},
    {PAD_UD ":ROW " PAD_LR ":VALUE","A:ROW ACTION","SEL:LANES","START:PLAY B:BACK"},
    {"A+SEL:PERFORM",PAD_UP "+SEL:GRID",PAD_DOWN "+SEL:MODE","SEL:SETTINGS B:BACK"},
    {"B:BACK START:PLAY","HOLD A:FAVORITE",PAD_UD ":SOUND " PAD_LR ":BANK","A+START:PREVIEW","A+" PAD_UP ":RECALL FAV","A+" PAD_DOWN ":FOR ALL","A+" PAD_RIGHT ":PAT SOUND"},
    {PAD_UD ":ROW START:PLAY"},
    {"A:INST SEL+A:EDITOR",PAD_LEFT ":SOUND " PAD_RIGHT ":GRID","SEL+B:CREATE B:HOME",PAD_UD ":CHANNEL","SEL:MENU START:PLAY","SEL+START:WINDOWS"},
    {"SEL+A:INST B+A:PIANO","SEL+B:LAB SEL+" PAD_LR ":FILL","B+" PAD_UD ":MOVE B+" PAD_LR ":PAT","SEL+" PAD_UP ":DEL SEL+" PAD_DOWN ":ROW","B+START:SND/WIDTH","B+SEL:TOOLS"},
    {"SEL:MENU " PAD_LR ":SOURCE","START:PLAY B:BACK",PAD_UD ":VIEW A:FULL","FULL A:HOLD B:METERS"},
    {PAD_UD " " PAD_LR ":CHOOSE","A:OPEN B:BACK","SEL:MORE START:PLAY"},
    {"START:RACK B:BACK"},
    {PAD_UD ":PICK " PAD_LEFT ":PAGE","A:OPEN B:BACK",PAD_RIGHT ":SOUNDS",PAD_RIGHT "+OSC:LFO",PAD_RIGHT "+FX:PRODUCE FX",PAD_RIGHT "+AUTO:CURVE","SEL+A:STEPS","START:PLAY",PAD_RIGHT "+SND:ONE SOUND"},
    {"SEL:HALF START:PLAY","A:LENGTH B:ROLL"},
    {PAD_LR ":SHAPE A:DRAW","START:PLAY B:CANCEL"},
    {PAD_UD ":ROW " PAD_LR ":SET","START:PLAY B:BACK"},
    {PAD_UD ":LEVEL " PAD_LR ":POINT","A+" PAD_LR ":DRAW SEL:PIANO"},
    {PAD_UD ":ROW START:PLAY"},
    {"START:PLAY B:BACK","A+" PAD_LR ":ADJUST"},
    {PAD_UD ":WIN " PAD_LR ":CHANGE","A:OPEN B:BACK"},
    {PAD_UD ":PAT " PAD_LR ":CHANNEL","A:PLAYLIST B:BACK"},
    {"A:STUTTER " PAD_UP ":HALF",PAD_LEFT ":ROLL " PAD_RIGHT ":TAPE","HOLD FX B:BACK"},
    {PAD_UD ":ROW " PAD_LR ":SET","START:PLAY B:BACK"},
    {PAD_UD " " PAD_LR ":GROUP","SEL:FAVORITE B:BACK"},
    {PAD_UD ":SELECT A:OPEN","B:BACK"},
    {PAD_UD ":ROW A:APPLY","B:CANCEL"},
    {"SEL:MEMORY B:BACK",PAD_UD ":ROW A:SET","START:PLAY"},
    {"SEL:AUTO START:MUSIC","PAD:TURN B:EXIT"},
    {PAD_UD ":ROW START:PLAY","A:OPEN B:DONE"},
    {"A:STEP HOLD A:FX","B+" PAD_LR ":PAT B:BACK"},
    {PAD_LR ":STEP " PAD_UD ":FX","A+" PAD_LR ":DRAW B+" PAD_LR ":PAT"},
    {PAD_LR ":LINK A:CHANGE","A:CHANGE B:BACK"},
    {PAD_UD ":CHOOSE A:OPEN",PAD_LR ":ACTION ON COPIES"},
    {PAD_UD ":ROW " PAD_LR ":SET","START:PREVIEW B:BACK"},
    {PAD_UD ":CHOOSE A:OPEN","START:PLAY B:BACK"},
    {"A:TEST " PAD_LR ":CHANGE","B:BACK START:PLAY"},
    {PAD_UD ":ROW " PAD_LR ":SET","A:APPLY B:RETURN"},
    {PAD_UD ":PART " PAD_LR ":VARIANT","A:APPLY X2 B:BACK"},
    {PAD_LR ":TYPE " PAD_UD ":OCTAVE","A:APPLY X2 B:BACK"},
    {PAD_UD ":CHANNEL A:APPLY","B:BACK"},
    {PAD_UD ":CHANNEL " PAD_LR ":FX","A:APPLY X2 B:BACK"},
    {PAD_LR ":GROOVE A:APPLY","B:BACK"},
    {PAD_UD ":PARAM " PAD_LR ":SET","A:TEST B:BACK"},
    {PAD_LR ":PAGE A:NEXT","B:BACK"},
    {PAD_LR ":THEME A:NEXT","B:BACK"},
    {PAD_UD ":ROW " PAD_LR ":SET","A:APPLY B:RETURN","START:PLAY SONG"},
    {PAD_UD ":ACTION " PAD_LR ":PAT","A:MUTE SEL:RECORD"},
    {"A:QUEUE SEL:RECORD","B:EXIT START:PLAY"},
    {"A:USE X2","SEL:END REC B:EXIT"},
    {PAD_LR ":WAV / NOI",PAD_UD ":ROW B:BACK"},
    {PAD_UD ":ROW " PAD_LR ":SET B:BACK","SEL+" PAD_LR ":CHANNEL","SEL+A:WAVE SEL:TAB","A:TEST START:PLAY","SEL+" PAD_UP ":SOUND LAB","SEL+" PAD_DOWN ":PRESETS"},
    {PAD_UP ":ENGINE " PAD_LR ":CHANGE","A:TEST SEL:TAB","SEL+" PAD_UP ":SOUND LAB","SEL+" PAD_DOWN ":PRESETS","B:BACK START:PLAY"},
    {"A:TOGGLE B:DONE","START:PLAY"},
    {PAD_UD ":ROW " PAD_LR ":SET","START:PLAY B:DONE"},
    {"SEL:SETTINGS B:BACK"},
    {"SEL:ENGINE A:TEST",PAD_UD ":ROW " PAD_LR ":EDIT","B:BACK START:PLAY"},
    {PAD_UD ":ROW A:CHOOSE","B:BACK"},
    {PAD_UD ":ROW A:OPEN","B:BACK"},
    {"A:APPLY B:CANCEL"},
    {PAD_LR ":STEP A:APPLY","START:PLAY SEL:NEXT"},
    {"A:NOTE HOLD A:EDIT","SEL+A:SLIDE B:BACK","SEL+B:ROLL B+A:DELETE","B+" PAD_UD ":LENGTH B+" PAD_LR ":PAT","SEL+" PAD_UD ":OCTAVE","SEL+" PAD_LR ":SIZE","B+SEL:TOOLS B+START:BARS","SEL:MENU START:PLAY","SEL+START:WINDOWS","TOOLS " PAD_LR ":ZOOM SEL:PEN"},
    {PAD_UD ":LETTER " PAD_LR ":MOVE","A:TYPE START:DONE"},
    {PAD_LR ":POINT " PAD_UD ":VALUE","A:PREVIEW B:BACK"},
    {PAD_UD ":ROW " PAD_LR ":SET","START:PLAY B:BACK"},
    {"SEL+START:WINDOWS","SEL:MENU START:PLAY"},
    {"A:OPEN B:BACK","START:PLAY"},
    {PAD_LEFT ":SNARE " PAD_RIGHT ":HAT","A:ADD DRUM " PAD_DOWN ":ROWS",PAD_UP ":LAST ROW B:BACK"},
    {PAD_UD ":ADSR ROW",PAD_LR ":SET A:TEST","SEL:MOD B:OSC","START:PLAY"},
    {PAD_UD ":ROW " PAD_LR ":SET","STEP:PICK 1 TO 4","TIME:ARP CLOCK","PAN:BASE OR L R C","A:TEST SEL:FX","B:OSC START:PLAY"},
    {PAD_UD ":PICK STAMP","A:REPLACE SEQ","SEL:LAB B:OSC","START:PLAY"},
    {PAD_UD ":ROW A:APPLY","CAPTURE:STORE A","SWAP:HEAR A/B",PAD_LR ":TIME/VARY","B:OSC","START:PLAY"},
    {PAD_UD ":ROW A:APPLY","CAPTURE:STORE A","SWAP:HEAR A/B","B:OSC","START:PLAY"},
    {PAD_UD ":STAMP",PAD_LR ":AMOUNT","SEL:DRY / WET","A:APPLY","START:PLAY","B:CANCEL"},
    {PAD_UD ":PARAMETER",PAD_LR ":ADJUST","A:APPLY","START:PLAY","B:BACK"},
    {PAD_LR ":STEP",PAD_UD ":VOLUME","A:PIN / JOIN","SEL:CURVE","START:PLAY","B:UNPIN/BACK"},
    {PAD_UD ":CHOOSE","A:OPEN","B:BACK","START:PLAY"},
    {"A:RESET VOL","B:CANCEL","START:PLAY"},
    {PAD_UD ":CHANNEL SEL+" PAD_LR ":PAN",PAD_LR ":VOL A:MUTE B:BACK"},
    {PAD_UD ":SCOPE",PAD_LR ":SOUND","SEL:HEAR","A:REVIEW","A:APPLY","B:BACK","START:PLAY"},
    {PAD_UD ":CHOOSE","A:APPLY","B:CANCEL","START:PLAY"}
};
static uint8_t tip_set(void){
    if(nav==30)return 81;
    if(nav==31)return 82+EX[0x1ea0];
    if(nav==15)return 36;
    if(studio){
        if(!tab)return 28;
        if(tab==1)return 29;
        if(tab==10)return 30;
        if(tab==7)return 31;
        if(tab==12&&mod_page==7&&staff==2&&project.inst[2].wave>=3&&project.inst[2].wave<=8)return 80;
        if(tab==12&&mod_page==9)return 88;
        if(tab==12&&mod_page>=4)return 72+mod_page;
        if(tab==12&&!mod_page&&staff==2&&project.inst[2].wave==3)return focus==7?60:59;
        if(tab==12&&!mod_page&&staff==2&&focus==7)return 60;
        if(tab==12)return mod_page==2?23:mod_page?9:8;
        if(tab==5)return 86;
        if(tab==8||tab==9)return 11;
        return 0;
    }
    if(nav==8||(nav==11&&!conflict))return 12;
    if(nav==11||nav==13)return 34;
    if(nav==4)return 41;
    if(nav==22)return 0;
    if(nav==12)return screen[62]==45?63:choice==3?40:35;
    if(nav==19)return choice>=5?37:choice==3?61:62;
    if(nav==21)return 67;
    if(nav==23)return 65;
    if(nav==24&&(track==3||rack_row==4))return 64;
    if(nav==25){
        static const uint8_t help[]={46,47,47,48,49,50,51,0,0,52,53,0};
        return EX[0x1ea3]&&choice<12?help[choice]:0;
    }
    if(nav==26)return 54;
    if(nav==27)return choice<4?55:choice==4?56:57;
    if(nav==28)return track==2&&!choice?58:44;
    if(nav==9)return 66;
    if(nav==14)return 13;
    if(nav==7)return screen[41]==33?88:screen[41]==28?14:32; /* Bank selector starts with < */
    if(nav==16)return 18;
    if(nav==1)return 19;
    if(nav==2)return 31;
    if(nav==3)return 20;
    if(nav==5)return choice&128?87:21;
    if(nav==10)return 24;
    if(nav==17)return 26;
    if(nav==18)return (screen[321]==33||screen[321]==193)?68:27;
    if(nav==6)return mixpage?15:10;
    if(nav)return 0;
    if(tools_open)return 65;
    if(sound_dialog||confirm_action||selecting||phrase_place)return 0;
    if(page==8)return 39;
    if(!page)return zone?1:16;
    if(page==1)return drum_piano?(track==3?5:4):track==2?(project.inst[2].wave==3?3:69):2;
    if(page==6)return 70;
    if(page==3)return 72;
    if(page==7&&rack_plus)return 75;
    if(page==7)return track==3||(track==2&&rack_row&&rack_row!=4)?17:6;
    if(page==2)return 7;
    if(page==9)return 22;
    if(page==5)return 25;
    return 0;
}
// Save the source editor before SELECT replaces it with the window list.
static void footer(uint8_t redraw){
    uint8_t id,i;
    if(tools_open==2||!redraw||nav==1||nav==2||nav==29)return;
    id=tip_set();EX[0x1f00]=id;
    if(studio&&tab==12)return;
    if((!page&&!nav&&!studio)||!id||(options&16)||(!nav&&!studio&&page==7))return;
    // These screens already show their controls. Do not duplicate them
    // above the actual footer, leaving an empty line in the middle.
    if(id==30||nav==21||nav==23||nav==25||(nav==17&&choice>=9))return;
    // Only fill spare lines. Never cover notes, controls or a modal prompt.
    if(nav==16||nav==15||nav==13||nav==12||nav==3||nav==11||nav==8||nav==10)return;
    for(i=0;i<40;i++)if(screen[280+i])return;
    text(0,14,tips[id][0]);
    if(tips[id][1])text(0,15,tips[id][1]);
    run(21,32);set_bkg_tiles(0,14,20,2,screen+280);
    if(_cpu==CGB_TYPE){
        memset(attributes+280,8,40);VBK_REG=1;
        set_bkg_tiles(0,14,20,2,attributes+280);VBK_REG=0;
    }
}
static void more(uint8_t op){
    static const uint8_t pages[]={16,6,17,2,3,69,4,5,7,14,60,8,9,10,66,35,13,44,58,25,12,22,32,46,47,48,49,50,51,54,56,57,255};
    static const char * const titles[]={"CHANNEL RACK","KICK","DRUMS","PIANO ROLL","808 ROLL","BASS ROLL","SAMPLE ROLL","NOISE ROLL","PLAYLIST","BROWSER","BASS ENGINE","OSC / ADSR","MOD / PRESET","MIXER","SONGS","SETTINGS","LIVE","NOISE","KICK ENGINE","DRAW WAVE","NOTE EDIT","PAT BARS","BANKS","PLUGG","CHORDS","RANDOM","STEP FX","GROOVE","SOUND","SONG FORM","QUEUE","TAKE","POCKET WORM"};
    uint8_t i,e=proedges,id=EX[0x1f00],p=0;
    for(i=0;i<sizeof(pages);i++)if(pages[i]==id)p=i;
    if(!op){
        if(!e)return;
        dirty=1;
        if(e&(J_B|J_SELECT)){nav=0;b_used=1;return;}
        if(e&J_START)transport();
        if(e&J_LEFT)choice=((choice&63)+sizeof(pages)-1)%sizeof(pages);
        if(e&J_RIGHT)choice=((choice&63)+1)%sizeof(pages);
        if(e&(J_UP|J_DOWN|J_A)){
            uint8_t count=EX[0x1f01],part=choice>>6;
            if(count)choice=(choice&63)|(((part+(e&J_UP?count-1:1))%count)<<6);
        }
        return;
    }
    p=(p+(choice&63))%sizeof(pages);if(op<13)id=pages[p];
    if(op==2){
        uint8_t c=p==1||p==2||p==6||p==7||p==17||p==18?4:p==4||p==5||p==10?5:p==3?2:3;
        memset(attributes,0,360);memset(attributes,8,20);memset(attributes+40,c,20);
        if(id==255){
            memset(attributes+81,c,15);
            for(i=8;i<=14;i++)memset(attributes+20*i+1,c,9);
        }else{
            for(i=0;i<6;i++)memset(attributes+81+40*i-((options&144)==128?20:0),c,9);
            if((options&144)==128)memset(attributes+300,2,20);
        }
        memset(attributes+320,8,40);return;
    }
    memset(screen,0,360);text(1,0,"MORE");text(7,0,"TOPIC");number(13,0,p+1);text(15,0,"/33");
    if(id==255){run(18,21);return;}
    text(1,2,id==86?"SUBMIX":id==55?"LIVE SET":id==81?"PRODUCE FX":id==82?"LFO":id==83?"VOLUME CURVE":id==84?"AUTOMATION":id==85?"RESET VOLUME":pages[p]==id?titles[p]:"THIS WINDOW");
    {
        uint8_t n=0,x,y,start=(choice>>6)*6;
        const char *q,*r,*end;
        for(i=0;i<11;i++){
            q=i?tips[id][i-1]:id==6||id==17?"A:HIT HOLD A:STEP FX":id==7?"A:PAINT HOLD A:CLIP":"";
            if(!q)break;
            while(*q){
                r=q;while(*r&&*r!=':')r++;
                if(!*r)break;
                end=r+1;
                while(*end&&*end!=':')end++;
                if(*end){
                    while(end>r+1&&*end!=' ')end--;
                    if(end>=r+6&&end[-4]=='H'&&end[-3]=='O'&&end[-2]=='L'&&end[-1]=='D')end-=5;
                }
                if(n>=start&&n<start+6){
                    y=((options&144)==128?3:4)+2*(n-start);
                    for(x=1;q<r&&x<10;x++)tile(x,y,*q++-32);
                    for(x=(x==10?11:10),q=r+1;q<end&&x<20;x++)tile(x,y,*q++-32);
                }
                n++;q=end;if(*q)q++;
            }
        }
        if((options&144)==128)run(33,128+id);
        EX[0x1f01]=(n+5)/6;
        if(n>6){tile(16,2,17+(choice>>6));tile(17,2,15);tile(18,2,16+EX[0x1f01]);}
        text(1,16,n>6?PAD_UD ":PAGE " PAD_LR ":TOPIC":PAD_LR ":CHANGE TOPIC");
    }
    text(1,17,EX[0x1f01]>1?"A:PAGE  SEL/B:BACK":"SEL/B:BACK");
}
// The kick stays in its own lane, irrespective of its output voice.
static void beat_template(uint8_t n,Mix *mix){
    static const char *const names[]={"PLUG","DRILL","HARD TECHNO","FAVELA FUNK"};
    static const uint8_t bpms[]={144,142,155,130};
    // Kick, snare, clap, closed hat and metallic percussion share NOI.
    static const uint16_t masks[][5]={
      {0x0481,0x0100,0x0010,0x5044,0x2000},
      {0x4421,0x0080,0x1000,0x0a4a,0x8000},
      {0x1111,0x0200,0x0020,0x4444,0x8888},
      {0x4921,0x0204,0x0080,0x1052,0xa008}
    };
    static const uint8_t lanes[]={4,7,8,6,9};
    static const uint8_t timbre[][4]={{1,11,2,17},{9,19,3,25},{1,27,10,9},{17,10,11,33}};
    uint8_t i,j,k;
    project.bpm=bpms[n];strcpy(project.name,names[n]);
    for(i=0;i<4;i++)EX[1280+i]=timbre[n][i];
    project.song[14]=n==2?3:0;project.song[15]=n==3?2:0;
    PRO_BANK(4);
    mix->mute[7]=128;mix->mute[3]|=(2+n)<<2;
    for(i=0;i<5;i++){
        k=lanes[i];project.hits[0][k]=masks[n][i];
        if(i)mix->mute[3+k]=(i-1)<<5;
        for(j=0;j<16;j++)if(masks[n][i]&(1u<<j))
            mix->pat[0].velocity[3+k][j]=i==3?(j&2?9:12):i==4?8:15;
    }
    PRO_BANK(3);
    if(n==1||!n)LANE(0,6)[n?11:14]=153;
}
void perform_bank(uint8_t op){
    if(op>=40&&op<44){beat_template(op-40,MIX);return;}
    if(op==13){
        uint8_t save=choice;
        choice=EX[0x1f03]<<6;more(13);more(2);choice=save;
        if(((options&144)==128)||(nav==6&&mixpage))run(14,14);
        return;
    }
    if(nav==29&&op<=2){more(op);return;}
    if(op==11||op==12){run(22,120+op);return;}
    if(nav==28&&op<=2){run(22,133+op);return;}
    if(op==10){proarg=collision(proarg);return;}
    if(op==9){
        extern uint16_t phase;
        extern uint8_t osc_tail;
        extern volatile uint8_t input_read,input_write;
        // Catch a fresh press before spending the idle slice on history.
        // Leave held keys and repeats to the VBlank handler.
        if(playing&&((!studio&&!nav&&!page)||(nav>=1&&nav<=2)||nav==7||(studio&&tab==12)||(nav==6&&mixpage==2))&&!linkmode&&input_read==input_write){
            extern uint8_t input_previous;
            extern void sample_input(void);
            // Keep the DMG palette split interrupt clear of the P1 read.
            if(!input_previous&&(_cpu==CGB_TYPE||(uint8_t)(LYC_REG-LY_REG)>3)){
                CRITICAL {if(!input_previous)sample_input();}
                if(input_read!=input_write)return;
            }
        }
        extern uint8_t rack_cache_state;
        if(rack_cache_state>=2&&playing&&song_mode&&input_read==input_write)run(30,45);
        if(playing&&(options&144)==144)run(35,5);
        if(nav==25&&choice==17&&EX[0x1ea3]&&(!playing||EX[0x1ef2]))run(30,24);
        extern uint8_t media38;
        if(media38!=1&&playing&&!linkmode&&!nav&&!prokeys&&!proedges&&undo_valid&&!redo_valid&&!tools_open&&!sound_dialog&&!confirm_action&&!selecting&&!phrase_place&&
           (studio?(tab==12&&mod_page>=4&&mod_page<=6):(page==1||page==7))){
            // Do not copy history over a suspended graph or before a step attack.
            if(studio&&(osc_tail||input_read!=input_write||
               (_cpu!=CGB_TYPE&&step_limit-phase<=((uint16_t)project.bpm<<5))))return;
            run(23,9);
        }
        return;
    }
    if(op>=8){footer(op==8);return;}
    if(op==7){event_sound();return;}
    if(op==6){nav=27;barAt=armed=used=S[6]=0;S[5]=1;pick=pattern;choice=4;return;}
    if(op==4){if(nav==45){run(34,10);return;}step_bar();if(nav==26)dirty=1;return;}
    if(op==5){capture();return;}
    if(op==3){barAt=page==2&&cursor<project.length?cursor:0;S[5]=1;S[7]=choice=0;return;}
    if(nav==27){if(!op)live_input();else live_view(op==2);return;}
    if(choice>=10){run(33,21+op);return;}
    if(!op)form_input();else form_view(op==2);
}
