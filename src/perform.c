#pragma bank 20
#include "studio.h"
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
    text(1,15,"L/R:PAT  A:ACTION");text(1,16,"SEL:REC START:PLAY");text(1,17,"B:EXIT");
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
    text(1,14,"U/D:ROW   L/R:SET");text(1,15,"A:APPLY B:RETURN");text(1,16,"START:PLAY SONG");text(1,17,"PLAY");number(6,17,song_pos+1);text(10,17,"PASS");number(15,17,pass+1);
}
// The native footer is always page zero. Only refresh the help rows while idle.
extern uint8_t rack_plus,conflict;
static const char * const tips[][10]={
    {0},
    {"A:OPEN SEL+A:INST","L/R:STEP U/D:CHANNEL","B:CHANNEL SEL+B:MAKE","SEL:MENU START:PLAY","SEL+START:WINDOWS"},
    {"A:NOTE HOLD A:EDIT","SEL+A:SLIDE SEL+B:ROLL","B+A:DELETE B:BACK","B+U/D:LENGTH B+L/R:PAT","SEL+U/D:OCTAVE","SEL+L/R:SIZE","B+SEL:TOOLS B+START:BARS","SEL:MENU START:PLAY","SEL+START:WINDOWS"},
    {"A:NOTE HOLD A:EDIT","SEL+A:SLIDE SEL+B:ROLL","B+A:DELETE B:BACK","B+U/D:LENGTH B+L/R:PAT","SEL+U/D:OCTAVE","SEL+L/R:SIZE","B+SEL:TOOLS B+START:BARS","SEL:MENU START:PLAY","SEL+START:WINDOWS"},
    {"B+A:ERASE SEL:MENU","SEL+START:WINDOWS","START:PLAY B:RACK","L/R:STEP U/D:PITCH","B+SEL:TOOLS","A:PITCH SEL+L/R:ROLL"},
    {"SEL+A:DECAY B+ST:WID","B+A:ERASE SEL:MENU","SEL+START:WINDOWS","L/R:STEP U/D:PITCH","B+SEL:TOOLS","START:PLAY B:RACK"},
    {"SEL+A:INST B+A:PIANO","SEL+B:LAB SEL+L/R:FL","UP:MANAGE B+L/R:PAT","B+DOWN:ADD IF FREE","B+SEL:TOOLS","B+START:SND/WIDTH","A+L/R:PAINT B:BACK"},
    {"SEL+A:DUPLICATE","B+START:OPEN CLIP","B+A:CLEAR B+L/R:PAT","B+U/D:LENGTH","SEL+B:FORM SEL:MENU","SEL+START:WINDOWS","START:PLAY B:BACK"},
    {"U/D:ROW L/R:SET B:X","SEL+L/R:CHANNEL","SEL+A:WAVE SEL:TAB","START:PLAY A:TEST","SEL+UP:SOUND LAB"},
    {"SEL:TAB SEL+L/R:CH","U/D:ROW L/R:SET B:X","SEL+A:WAVE START:PLY"},
    {"U/D:CH SEL+L/R:PAN","L/R:VOL A:MUTE B:X"},
    {"SEL+L/R:PAT","SEL+U/D:CH","A+L/R:DRAW B:BACK"},
    {"SEL:LANES START:PLAY","U/D:ROW B:BACK"},
    {"A+SEL:PERFORM","UP+SEL:LAUNCH GRID","DOWN+SEL:MODE","SEL:SETTINGS B:BACK"},
    {"B:BACK START:PLAY","HOLD A:FAVORITE","U/D:SOUND L/R:BANK","A+START:PREVIEW"},
    {"U/D:ROW START:PLAY"},
    {"A:INST SEL+A:EDITOR","U/D:CHANNEL L/R:GRID","SEL+B:CREATE B:HOME","SEL:MENU START:PLAY","SEL+START:WINDOWS"},
    {"SEL+A:INST B+A:PIANO","SEL+B:LAB SEL+L/R:FL","B+U/D:MOVE B+L/R:PAT","SEL+UP:DEL SEL+DN:ROW","B+START:SND/WIDTH","B+SEL:TOOLS"},
    {"SEL:MENU L/R:SOURCE","START:PLAY B:BACK","U/D:VIEW A:FULL","FULL A:HOLD B:METERS"},
    {"SEL:MORE START:PLAY","L/R:CHOOSE A:OPEN"},
    {"START:RACK B:BACK"},
    {"U/D:PICK START:PLAY"},
    {"SEL:HALF START:PLAY","A:LENGTH B:ROLL"},
    {"L/R:SHAPE A:DRAW","START:PLAY B:CANCEL"},
    {"U/D:ROW L/R:SET","START:PLAY B:BACK"},
    {"U/D:LEVEL L/R:POINT","A+L/R:DRAW SEL:PIANO"},
    {"U/D:ROW START:PLAY"},
    {"START:PLAY B:BACK","A+L/R:ADJUST"},
    {"U/D:WIN L/R:CHANGE","A:OPEN B:BACK"},
    {"U/D:PAT L/R:CHANNEL","A:PLAYLIST B:BACK"},
    {"A:STUTTER UP:HALF","LEFT:ROLL RIGHT:TAPE","HOLD FX B:BACK"},
    {"U/D:ROW L/R:SET","START:PLAY B:BACK"},
    {"U/D/L/R:GROUP","SEL:FAVORITE B:BACK"},
    {"U/D:SELECT A:OPEN","B:BACK"},
    {"U/D:ROW A:APPLY","B:CANCEL"},
    {"SEL:MEMORY B:BACK","U/D:ROW A:SET","START:PLAY"},
    {"SEL:AUTO START:MUSIC","PAD:TURN B:EXIT"},
    {"U/D:ROW START:PLAY","A:OPEN B:DONE"},
    {"A:STEP HOLD A:FX","B+L/R:PAT B:BACK"},
    {"L/R:STEP U/D:FX","A+L/R:DRAW B+L/R:PAT"},
    {"L/R:LINK A:CHANGE","A:CHANGE B:BACK"},
    {"U/D:CHOOSE A:OPEN","L/R:ACTION ON COPIES"},
    {"U/D:ROW L/R:SET","START:PREVIEW B:BACK"},
    {"U/D:CHOOSE A:OPEN","START:PLAY B:BACK"},
    {"A:TEST L/R:CHANGE","B:BACK START:PLAY"},
    {"U/D:ROW L/R:SET","A:APPLY B:RETURN"},
    {"U/D:PART L/R:VARIANT","A:APPLY TWICE B:BACK"},
    {"L/R:TYPE U/D:OCTAVE","A:APPLY TWICE B:BACK"},
    {"U/D:CHANNEL A:APPLY","B:BACK"},
    {"U/D:CHANNEL L/R:FX","A:APPLY TWICE B:BACK"},
    {"L/R:GROOVE A:APPLY","B:BACK"},
    {"U/D:PARAM L/R:SET","A:TEST B:BACK"},
    {"L/R:PAGE A:NEXT","B:BACK"},
    {"L/R:THEME A:NEXT","B:BACK"},
    {"U/D:ROW L/R:CHANGE","A:APPLY B:RETURN"},
    {"U/D:ACTION L/R:PAT","A:MUTE SEL:RECORD"},
    {"A:QUEUE SEL:RECORD","B:EXIT START:PLAY"},
    {"A:USE TAKE TWICE","SEL:END RECORDING"},
    {"L/R:WAV / NOI","U/D:ROW B:BACK"},
    {"U/D:ROW L/R:SET B:X","SEL+L/R:CHANNEL","SEL+A:WAVE SEL:TAB","A:TEST START:PLAY","SEL+UP:SOUND LAB"},
    {"L/R:PCM WAV PU1","PU1 LOCKS HARMONY","SEL+A:WAVE SEL:TAB","A:TEST START:PLAY","SEL+UP:SOUND LAB"},
    {"A:TOGGLE B:DONE","START:PLAY"},
    {"U/D:ROW L/R:SET","START:PLAY B:DONE"},
    {"SEL:SETTINGS B:BACK"},
    {"SEL:ENGINE A:TEST","U/D:ROW L/R:EDIT","B:BACK START:PLAY"},
    {"U/D:ROW A:CHOOSE","B:BACK"},
    {"U/D:ROW A:OPEN","B:BACK"},
    {"A:APPLY B:CANCEL"},
    {"L/R:STEP A:APPLY","START:PLAY SEL:NEXT"},
    {"A:NOTE HOLD A:EDIT","SEL+A:SLIDE SEL+B:ROLL","B+A:DELETE B:BACK","B+U/D:LENGTH B+L/R:PAT","SEL+U/D:OCTAVE","SEL+L/R:SIZE","B+SEL:TOOLS B+START:BARS","SEL:MENU START:PLAY","SEL+START:WINDOWS"},
    {"U/D:LETTER L/R:MOVE","A:TYPE START:DONE"},
    {"L/R:POINT U/D:VALUE","A:PREVIEW B:BACK"},
    {"U/D:ROW L/R:SET","START:PLAY B:BACK"},
    {"SEL+START:WINDOWS","SEL:MENU START:PLAY"},
    {"A:OPEN B:BACK","START:PLAY"},
    {"LEFT:SNARE RIGHT:HAT","A:BROWSER DOWN:ROWS"},
    {"U/D:ADSR ROW","L/R:SET A:TEST","SEL:MOD B:OSC","START:PLAY"},
    {"U/D:ROW L/R:SET","STEP:PICK 1 TO 4","TIME:ARP CLOCK","PAN:BASE OR L R C","A:TEST SEL:FX","B:OSC START:PLAY"},
    {"U/D:PICK STAMP","A:REPLACE SEQ","SEL:LAB B:OSC","START:PLAY"},
    {"U/D:ROW A:APPLY","CAPTURE:STORE A","SWAP:HEAR A/B","L/R:TIME/VARY","B:OSC","START:PLAY"},
    {"U/D:ROW A:APPLY","CAPTURE:STORE A","SWAP:HEAR A/B","B:OSC","START:PLAY"}
};
static uint8_t tip_set(void){
    if(nav==15)return 36;
    if(studio){
        if(!tab)return 28;
        if(tab==1)return 29;
        if(tab==10)return 30;
        if(tab==7)return 31;
        if(tab==12&&mod_page==7&&staff==2&&project.inst[2].wave>=3&&project.inst[2].wave<=8)return 80;
        if(tab==12&&mod_page>=4)return 72+mod_page;
        if(tab==12&&!mod_page&&staff==2&&project.inst[2].wave==3)return focus==7?60:59;
        if(tab==12&&!mod_page&&staff==2&&focus==7)return 60;
        if(tab==12)return mod_page==2?23:mod_page?9:8;
        if(tab==5)return 10;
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
    if(nav==27)return choice<4?55:choice==4?56:57;
    if(nav==28)return track==2&&!choice?58:44;
    if(nav==9)return 66;
    if(nav==14)return 13;
    if(nav==7)return screen[41]==28?14:32; /* Bank selector starts with < */
    if(nav==16)return 18;
    if(nav==1)return 19;
    if(nav==2)return 31;
    if(nav==3)return 20;
    if(nav==5)return 21;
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
    if(!redraw||nav==1||nav==2||nav==29)return;
    id=tip_set();EX[0x1f00]=id;
    if(studio&&tab==12)return;
    if(!id||(options&16)||(!nav&&!studio&&page==7))return;
    // Only fill spare lines. Never cover notes, controls or a modal prompt.
    if(nav==15||nav==13||nav==12||nav==3||nav==11||nav==8||nav==10)return;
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
    static const uint8_t pages[]={16,6,17,2,3,69,4,5,7,14,60,8,9,10,66,35,13,44,58,25,12,22,32,46,47,48,49,50,51,55,56,57,255};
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
        for(i=0;i<6;i++)memset(attributes+81+40*i,c,8);
        memset(attributes+320,8,40);return;
    }
    memset(screen,0,360);text(1,0,"MORE");text(7,0,"TOPIC");number(13,0,p+1);text(15,0,"/33");
    if(id==255){run(18,21);return;}
    text(1,2,pages[p]==id?titles[p]:"THIS WINDOW");
    {
        uint8_t n=0,x,y,start=(choice>>6)*6;
        const char *q,*r,*end;
        for(i=0;i<11;i++){
            q=i?tips[id][i-1]:id==6||id==17?"A:HIT HOLD A:STEP FX":id==7?"A:PAINT HOLD:CLIP":"";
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
                    y=4+2*(n-start);
                    for(x=1;q<r&&x<9;x++)tile(x,y,*q++-32);
                    for(x=10,q=r+1;q<end&&x<20;x++)tile(x,y,*q++-32);
                }
                n++;q=end;if(*q)q++;
            }
        }
        EX[0x1f01]=(n+5)/6;
        if(n>6){tile(16,2,17+(choice>>6));tile(17,2,15);tile(18,2,16+EX[0x1f01]);}
        text(1,16,n>6?"U/D:PAGE L/R:TOPIC":"L/R:CHANGE TOPIC");
    }
    text(1,17,"SEL:SELECT  B:BACK");
}
// The kick stays in its own lane, irrespective of its output voice.
static void save_noise(uint8_t kind,uint8_t env,uint8_t width){
    if(kind==4){
        PRO_BANK(4);
        MIX->mute[kind-1]=(MIX->mute[kind-1]&3)|(env<<2);
        MIX->mute[kind+3]=(MIX->mute[kind+3]&159)|((env>>1)&96);
        MIX->mute[kind-2]=(MIX->mute[kind-2]&251)|(width<<2);
        PRO_BANK(3);
    }else{
        uint8_t lane=kind-6,mask=1<<(lane&1),*p=project.song+14+(lane>>1);
        EX[1280+lane]=env;*p=(*p&~mask)|(width?mask:0);
    }
}
static void noise_panel(uint8_t op){
    static const char * const labels[]={"ENGINE","PITCH","TEXTURE","WIDTH","DECAY"};
    uint8_t kind=track==3?rack_row+6:rack_row,noise=is_noise(kind),env=noise?noise_env(kind):0,width=noise?noise_width(kind):0;
    uint8_t start=0,n=noise?5-start:2,x,y,t,i,e=proedges,id=choice+start;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    if(!op){
        if(!e)return;dirty=1;EX[0x1f3e]=0;
        if(e&J_B){b_used=1;nav=0;choice=0;return;}
        if(e&J_START){transport();return;}
        if(e&J_UP)choice=choice?choice-1:n-1;
        if(e&J_DOWN)choice=(choice+1)%n;
        if(d&&!id&&kind!=4){
            uint8_t dest=run(11,26);
            if(!dest){EX[0x1f3e]=1;return;}
            kind=dest;
        }else if(d){
            remember_change();
            if(!id){PRO_BANK(4);MIX->mute[3+kind]^=128;PRO_BANK(3);}
            else if(!noise)project.song[8+kind]=(project.song[8+kind]+13+d)%13;
            else{
                if(id==1)env=(env&199)|((env+d*8)&56);
                if(id==2)env+=d*64;
                if(id==3)width^=1;
                if(id==4)env=(env&248)|((env+d)&7);
                save_noise(kind,env,width);
            }
            mark_changed();
        }
        if(!playing&&(d||(e&J_A))){
            silence();playing_mod=LANE(pattern,kind)[cursor]&63;rack_fire(kind);playing_mod=0;preview_time=clock_read();
        }
        return;
    }
    if(op==2){
        memset(attributes,0,360);memset(attributes,8,40);memset(attributes+40,2,120);
        memset(attributes+160+20*choice,9,20);memset(attributes+300,8,60);
        memset(attributes+16,1,4);return;
    }
    memset(screen,0,360);
    text(1,0,kind==4?"KICK ENGINE":noise?"NOISE OSC":"DRUM SAMPLE");text(16,0,noise?"NOI":"WAV");
    text(1,1,noise?"NOISE / PREVIEW":"SAMPLE / PREVIEW");
    proarg=3;propmode=kind;run(11,14);
    t=128;for(y=2;y<8;y++)for(x=1;x<19;x++)tile(x,y,t++);
    for(i=0;i<n;i++){
        id=i+start;y=i+8;
        text(2,y,!noise&&id?"SAMPLE":labels[id]);
        if(choice==i)tile(0,y,30);
        if(!id)text(14,y,noise?"NOI":"WAV");
        else if(!noise)number(14,y,project.song[8+kind]+1);
        else if(id==1){t=(env>>3)&7;text(14,y,t>=4?"+":"-");tile(15,y,16+(t>=4?8-t:t));}
        else if(id==2)number(14,y,1+(env>>6));
        else if(id==3)text(14,y,(noise_code(kind,25)&8)?"7BIT":"15BIT");
        else if(env&7)number(14,y,env&7);else text(14,y,"AUTO");
    }
    id=choice+start;
    if(id){
        t=!noise?project.song[8+kind]*15/12:id==1?(7-(((env>>3)+4)&7))*2:id==2?(env>>6)*5:id==3?width*15:(env&7)*2;
        for(x=0;x<16;x++)tile(x+2,13,x==t?240:x<t?237:236);
    }
    text(1,14,EX[0x1f3e]?"OTHER BANK FULL":noise?"SHARES NOISE":"SHARES BASS WAV");
    text(1,15,"U/D:ROW L/R:CHANGE");text(1,16,"A:TEST START:PLAY");text(1,17,"B:BACK ALL PATTERNS");
}
static void bass_control(int8_t d){
    Instrument *in=project.inst+2;
    uint8_t w=in->wave,x;
    if(focus==7){
        if(w!=3&&w!=PU_BASS)EX[0x1f40]=w;
        x=w==3?0:w==PU_BASS?2:1;
        x=(x+3+d)%3;
        silence();remaining[0]=remaining[2]=0;
        in->wave=x==0?3:x==2?PU_BASS:EX[0x1f40];
    }else if(w==3)project.song[8]=(project.song[8]+13+d)%13;
    else if(w==PU_BASS)in->duty=(in->duty+4+d)&3;
    else{
        x=w==9?BASS_ROWS-1:w>=FIRST_BASS?w-FIRST_BASS+3:w==1?0:w==0?1:2;
        x=(x+BASS_ROWS+d)%BASS_ROWS;
        in->wave=x==0?1:x==1?0:x==2?2:x==BASS_ROWS-1?9:x+FIRST_BASS-3;
    }
}
void perform_bank(uint8_t op){
    if(op==13){
        uint8_t save=choice;
        choice=EX[0x1f03]<<6;more(13);more(2);choice=save;return;
    }
    if(nav==29&&op<=2){more(op);return;}
    if(op==11||op==12){bass_control(op==11?1:-1);return;}
    if(nav==28&&op<=2){noise_panel(op);return;}
    if(op==10){proarg=collision(proarg);return;}
    if(op>=8){footer(op==8);return;}
    if(op==7){event_sound();return;}
    if(op==6){nav=27;barAt=armed=used=S[6]=0;S[5]=1;pick=pattern;choice=4;return;}
    if(op==4){step_bar();if(nav==26)dirty=1;return;}
    if(op==5){capture();return;}
    if(op==3){barAt=page==2&&cursor<project.length?cursor:0;S[5]=1;S[7]=choice=0;return;}
    if(nav==27){if(!op)live_input();else live_view(op==2);return;}
    if(!op)form_input();else form_view(op==2);
}
