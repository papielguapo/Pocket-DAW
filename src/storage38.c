#pragma bank 34
#include "studio.h"
#include "smp_save.h"
#include "production.h"
#include "pool38.h"
extern uint8_t guide_off;
uint8_t bank38,media38;
#define WORK38 ((P38Work*)wave_plot)
#define META (EX+5120)
#define ID38 (EX+0xb00)
static void page_io(uint8_t bank,uint8_t put){
    uint8_t p,*a;
    for(p=0;p<8;p++){
        a=EX+(uint16_t)p*640;
        if(put){
            PRO_BANK(3);memcpy(wave_plot,LANE(p,0),160);
            PRO_BANK(4);memcpy(wave_plot+160,&MIX->pat[p],272);
            memcpy(wave_plot+432,MIX->pulseSlides[p],4);
            memcpy(wave_plot+464,MIX->names[p],7);wave_plot[471]=MIX->colors[p];
            PRO_BANK(1);memcpy(wave_plot+436,PU_DATA+20*p,20);
            PRO_BANK(2);memcpy(wave_plot+456,SML_ACTIVE+8*p,8);
            PRO_BANK(bank);
            memcpy(a,project.notes[p],64);memcpy(a+64,project.lengths[p],64);
            memcpy(a+128,project.hits[p],20);memcpy(a+148,project.fx[p],6);
            memcpy(a+154,project.chain[p],8);a[162]=project.mode[p];
            memcpy(a+163,wave_plot,472);memset(a+635,0,5);
        }else{
            PRO_BANK(bank);
            memcpy(project.notes[p],a,64);memcpy(project.lengths[p],a+64,64);
            memcpy(project.hits[p],a+128,20);memcpy(project.fx[p],a+148,6);
            memcpy(project.chain[p],a+154,8);project.mode[p]=a[162];
            memcpy(wave_plot,a+163,472);
            PRO_BANK(3);memcpy(LANE(p,0),wave_plot,160);
            PRO_BANK(4);memcpy(&MIX->pat[p],wave_plot+160,272);
            memcpy(MIX->pulseSlides[p],wave_plot+432,4);
            memcpy(MIX->names[p],wave_plot+464,7);MIX->colors[p]=wave_plot[471];
            PRO_BANK(1);memcpy(PU_DATA+20*p,wave_plot+436,20);
            PRO_BANK(2);memcpy(SML_ACTIVE+8*p,wave_plot+456,8);
        }
    }
    PRO_BANK(bank);
    if(put){
        memcpy(META,project.arrangement,32);META[32]=project.length;
        memcpy(META+33,project.song,16);
    }else{
        memcpy(project.arrangement,META,32);project.length=META[32];
        memcpy(project.song,META+33,16);
    }
    PRO_BANK(3);
}
static void globals38(uint8_t put){
    if(put){
        PRO_BANK(4);MIX->masterVol=master;
        memcpy(wave_plot,EX+2176,223);wave_plot[223]=MIX->motionClock;
        PRO_BANK(1);memcpy(wave_plot+224,PROD,28);
        PRO_BANK(3);memcpy(wave_plot+252,EX+1280,4);
        PRO_BANK(5);
        memcpy(META+50,wave_plot,256);
        memcpy(META+306,project.inst,16);memcpy(META+322,project.user_wave,16);
        memcpy(META+338,project.name,12);
        META[350]=project.bpm;META[351]=project.muted;META[352]=bank38;
    }else{
        PRO_BANK(5);
        memcpy(wave_plot,META+50,256);
        memcpy(project.inst,META+306,16);memcpy(project.user_wave,META+322,16);
        memcpy(project.name,META+338,12);project.name[11]=0;
        project.bpm=META[350];project.muted=META[351];bank38=META[352]&1;
        PRO_BANK(4);memcpy(EX+2176,wave_plot,223);MIX->motionClock=wave_plot[223];
        master=MIX->masterVol&15;guide_off=MIX->scale&128;scale=MIX->scale&7;root=MIX->root;
        memset(EX+0x1da0,0,120);
        PRO_BANK(1);memcpy(PROD,wave_plot+224,28);
        {uint8_t i;ACTIVE_TABLES=LONG_SEQ&7;for(i=0;i<13;i++)if(GROOVE(i))ACTIVE_TABLES|=128;}
        PRO_BANK(3);memcpy(EX+1280,wave_plot+252,4);
    }
    PRO_BANK(3);
}
static void reset38(void){
    pattern=barbase=baridx=bar=song_pos=selection_valid=undo_valid=redo_valid=0;
    EX[0x1e60]=EX[0x1f8f]=0;
    PRO_BANK(4);memset(EX+0x1fe0,0,22);PRO_BANK(3);
    run(23,8);dirty=1;
}
static uint8_t detect38(void){
    uint16_t i;
    uint8_t n,*p;
    PRO_BANK(0);
    if(!memcmp(ID38,"PD38V101",8))return 1;
    // Refuse to initialize any save containing a legacy directory or slot.
    for(i=0;i<8192;i++)if(EX[i]&&EX[i]!=255)return 0;
    for(n=5;n<=15;n++){
        PRO_BANK(n);
        if(n<15){
            p=EX+0x1300;
            if(*p=='P'||(p[1]=='D'&&p[2]=='A'))return 0;
        }else for(i=0;i<3;i++){
            p=EX+0x300+i*0x990;
            if(*p=='P'||(p[1]=='D'&&p[2]=='A'))return 0;
        }
    }
    PRO_BANK(0);memset(EX,0,2560);memcpy(ID38,"PD38V101",8);return 1;
}
static uint8_t slot38(uint8_t idx){
    uint8_t id;
    PRO_BANK(0);id=p38_lookup(idx);
    if(id<40)memcpy(wave_plot,EX+3072u+12u*idx,12);
    PRO_BANK(3);return id<40;
}
static uint8_t slot_label(uint8_t n,uint8_t y){
    extern uint8_t media38;
    uint8_t i,c,ok;
    volatile uint8_t *p=(volatile uint8_t *)(n<7?0xa000+1152u*n:n<17?0xb300:0xa300+(uint16_t)(n-17)*0x990u);
    if(media38==1){
        ok=slot38(n);
        if(ok&&y)for(i=0;i<11&&wave_plot[i];i++){
            c=wave_plot[i];screen[20*y+6+i]=c>=32&&c<=95?c-32:31;
        }
        return ok;
    }
    PRO_BANK(n<7?0:n<17?n-2:15);
    ok=p[0]=='P'&&p[1]=='D'&&p[2]=='A';
    if(ok&&y){
        for(i=0;i<11;i++){
            c=p[1115+i];if(!c)break;
            screen[20*y+6+i]=c>=32&&c<=95?c-32:31;
        }
    }
    PRO_BANK(3);
    return ok;
}
uint8_t slot_occupied(void);
uint8_t pattern_used(uint8_t target);
static void show_memory(uint8_t color){
    uint8_t i,n=0,slot=save_slot;
    if(color){
        memset(attributes+60,0,300);memset(attributes+60,9,20);
        memset(attributes+140,2,20);memset(attributes+200,3,20);return;
    }
    memset(screen+60,0,300);
    text(2,3,"MEMORY / SRAM");
    for(i=0;i<20;i++){
        save_slot=i;
        if(i<17?slot_occupied():slot_label(i,0)){n++;tile(i,7,97);}else tile(i,7,96);
    }
    save_slot=slot;
    text(1,6,"SONGS");number(12,6,n);text(14,6,"/20");
    n=0;
    for(i=0;i<8;i++){
        if(pattern_used(i)){n++;tile(1+i,10,97);}else tile(1+i,10,96);
    }
    text(1,9,media38==1?(bank38?"PAT 09-16":"PAT 01-08"):"PATTERNS");number(12,9,n);text(14,9,"/08");
    text(1,12,"78 PCM + START");
    text(1,14,"128K SAVE 1M ROM");
    text(1,17,"B:SETTINGS");
}
// Continuous audition. The editable pages stay intact in SRAM 5/6.
// Two four-track sets alternate. Only write the inactive set during play.
static uint8_t count39[2],at39,pass39,repeat39[2],clip39[8],savedMode39;
static uint8_t next39(void){
    uint8_t n=at39+1;
    return n==count39[0]+count39[1]?0:n;
}
// Empty extension bytes inherit a local clip. 1..16 are explicit sources.
static uint8_t lane40;
#define SLOT40(t,b) META[353+16*(t)+(b)]
static uint8_t source40(uint8_t bank,uint8_t t,uint8_t b){
    uint8_t v=SLOT40(t,b),p;
    if(v&&v<=17)return v==17?255:v-1;
    v=META[t*8+(b>>1)];p=b&1?v&15:v>>4;
    return p<8?p+8*bank:255;
}
static void edit40(uint8_t e){
    uint8_t bank=at39>=count39[0],b=at39-(bank?count39[0]:0),id;
    if(e&J_UP)lane40=(lane40+3)&3;
    if(e&J_DOWN)lane40=(lane40+1)&3;
    if((e&(J_LEFT|J_RIGHT))&&!(prokeys&J_A)){
        if(e&J_LEFT)at39=at39?at39-1:count39[0]+count39[1]-1;
        else at39=next39();
    }else if(e&(J_LEFT|J_RIGHT|J_SELECT)){
        PRO_BANK(5+bank);id=source40(bank,lane40,b);
        SLOT40(lane40,b)=e&J_SELECT?0:id==255?(e&J_LEFT?16:1):
            e&J_LEFT?(id?id:17):id+2;
        PRO_BANK(3);project_dirty=1;
    }
    dirty=1;
}
static void grid40(uint8_t color){
    static const char * const names[]={"PU1","PU2","WAV","NOI"};
    uint8_t t,x,b,k,j,id,y,col;
    if(color){memset(attributes,0,360);memset(attributes,8,20);memset(attributes+280,8,80);memset(attributes+40,8,20);memset(attributes+44+4*(at39&3),9,4);memset(attributes+240,8,20);}
    else{
        text(0,0,"ALL CLIPS   00/00");number(12,0,at39+1);number(15,0,count39[0]+count39[1]);
        if(project_dirty)text(19,0,"*");
        text(0,2,"BAR");
        text(0,14,PAD_LR ":BAR " PAD_UD ":ROW A+" PAD_LR ":PAT");
        text(0,15,"SEL:RESET    B:BACK");
        text(0,16,"START:PLAY FROM BAR");
        text(0,17,"+ PINNED    -- REST");
    }
    for(t=0;t<4;t++){
        y=4+t*2;col=2+(t<2?t:5-t);
        if(!color)text(0,y,names[t]);else memset(attributes+20*y,col,3);
        for(x=0;x<4;x++){
            b=(at39&252)+x;if(b>=count39[0]+count39[1])break;
            k=b>=count39[0];j=b-(k?count39[0]:0);
            if(color){memset(attributes+20*y+4+x*4,(b==at39&&lane40==t)?9:col,4);continue;}
            if(!t){number(5+x*4,2,b+1);if(b==at39)text(4+x*4,2,">");}
            PRO_BANK(5+k);id=source40(k,t,j);k=SLOT40(t,j);PRO_BANK(3);
            if(b==at39&&lane40==t){
                text(4+x*4,y,">");
                text(0,12,k?"PINNED":"LOCAL");
                text(8,12,names[t]);
                if(id==255)text(13,12,"REST");
                else{text(13,12,"P");number(14,12,id+1);}
            }else if(k)text(4+x*4,y,"+");
            if(id==255)text(5+x*4,y,"--");else number(5+x*4,y,id+1);
        }
    }
}
static void plan39(uint8_t set,uint8_t pos){
    uint8_t bank=pos>=count39[0],ch,p;
    if(bank)pos-=count39[0];
    PRO_BANK(5+bank);
    // The top two bits of the first drum velocity store extra passes.
    repeat39[set]=EX[323+48+pos]>>6;
    for(ch=0;ch<4;ch++){
        p=clip39[set*4+ch]=source40(bank,ch,pos);
        clip_set(ch,set,p<16?set*4+ch:15);
    }
    PRO_BANK(3);
}
static void slice39(uint8_t row,uint8_t part){
    uint8_t id=clip39[row],*a;
    if(id==255)return;
    a=EX+(uint16_t)(id&7)*640;
    PRO_BANK(5+(id>>3));
    if(!part){
        memcpy(project.notes[row],a,64);
        memcpy(project.lengths[row],a+64,64);
        memcpy(project.hits[row],a+128,20);
        memcpy(project.fx[row],a+148,6);
        memcpy(project.chain[row],a+154,8);
        project.mode[row]=a[162];
    }else if(part==1){
        memcpy(wave_plot,a+163,160);
        PRO_BANK(3);memcpy(LANE(row,0),wave_plot,160);
    }else if(part==2){
        memcpy(wave_plot,a+323,160);
        PRO_BANK(4);memcpy(&MIX->pat[row],wave_plot,160);
    }else{
        memcpy(wave_plot,a+483,144);
        PRO_BANK(4);memcpy((uint8_t*)&MIX->pat[row]+160,wave_plot,112);
        memcpy(MIX->pulseSlides[row],wave_plot+112,4);
        PRO_BANK(1);memcpy(PU_DATA+20*row,wave_plot+116,20);
        PRO_BANK(2);memcpy(SML_ACTIVE+8*row,wave_plot+136,8);
    }
    PRO_BANK(3);
}
static void display39(uint8_t full){
    uint8_t i,x,n,bank=at39>=count39[0];
    if(full){
        text(1,0,"PLAYLIST    ALL 16");
        text(1,2,"BAR   /    PASS ");
        number(8,2,count39[0]+count39[1]);
        text(1,4,"BANK");
        text(1,7,"PU1  PU2  WAV  NOI");
        text(2,12,"1   2   3   4");

        text(1,16,"A:EDIT ALL CLIPS");
        text(1,17,"START / B   STOP");
    }
    number(5,2,at39+1);number(17,2,pass39+1);
    text(7,4,bank?"P09 - P16":"P01 - P08");
    for(i=0;i<16;i++)tile(2+i,5,i<(bank?count39[1]:count39[0])?97:96);
    tile(2+at39-(bank?count39[0]:0),5,104);
    for(i=0;i<4;i++){
        x=1+i*5;n=clip39[4*song_pos+i];
        if(n==255)text(x,9,"---");
        else{text(x,9,"P");number(x+1,9,n+1);}
    }
    if(!full){
        set_bkg_tiles(5,2,14,1,screen+45);
        set_bkg_tiles(7,4,9,1,screen+87);
        set_bkg_tiles(2,5,16,1,screen+102);
        set_bkg_tiles(1,9,18,1,screen+181);
    }
}
static uint8_t chain39(uint8_t op){
    uint8_t i;
    if(op==8){
        if(proedges&J_B)op=7;
        else if(playing){
            if(proedges&J_START)op=7;
            else{if(proedges&J_A){transport();lane40=track&3;}return 1;}
        }else if(proedges&J_START)op=6;
        else{edit40(proedges);return 1;}
    }
    if(!playing&&op>=11){grid40(op==12);return 1;}
    if(op==6&&nav!=45){
        if(playing||linkmode||live||dj_next)return 0;
        page_io(5+bank38,1);
        for(i=0;i<2;i++){
            PRO_BANK(5+i);count39[i]=META[32];PRO_BANK(3);
            if(!count39[i]||count39[i]>16)return 0;
        }
        savedMode39=song_mode;at39=pass39=0;
    }
    if(op==6){
        pass39=0;project.length=2;plan39(0,at39);
        for(i=0;i<16;i++)slice39(i>>2,i&3);
        PRO_BANK(5+(clip39[3]==255?(at39>=count39[0]):(clip39[3]>>3)));memcpy(project.song+8,META+41,8);PRO_BANK(3);
        nav=45;song_mode=1;transport();
    }else if(op==7){
        if(playing)transport();
        page_io(5+bank38,0);song_mode=savedMode39;
        b_used=1;nav=0;dirty=1;
    }else if(op==9){
        if(!play_step){
            plan39(song_pos^1,next39());

            if(!dirty)display39(0);
        }
        slice39(((song_pos^1)<<2)+(play_step>>2),play_step&3);
        if(!dirty){
            set_bkg_tile_xy(2+((play_step+15)&15),13,96);
            set_bkg_tile_xy(2+play_step,13,97);
        }
    }else if(op==10){
        if(++pass39>repeat39[song_pos]){
            pass39=0;at39=next39();song_pos^=1;
        }
        PRO_BANK(5+(clip39[song_pos*4+3]==255?(at39>=count39[0]):(clip39[song_pos*4+3]>>3)));
        memcpy(project.song+8,META+41,8);PRO_BANK(3);
    }else if(op==11){
        display39(1);memset(screen+262,96,16);screen[262+play_step]=97;
    }else if(op==12){
        memset(attributes,0,360);memset(attributes,8,20);
        for(i=0;i<4;i++){uint8_t c=2+(i<2?i:5-i);memset(attributes+141+i*5,c,3);memset(attributes+181+i*5,c,3);}
        memset(attributes+87,1,9);memset(attributes+102,4,16);memset(attributes+262,2,16);
        memset(attributes+320,8,40);
    }
    return 1;
}
static uint8_t origin44,lesson44;
// Guide flags live in the existing settings byte. Old Full and Basic
// saves retain their respective layouts. No song or history bytes are used.
static void learning(uint8_t op){
    if(op<21){
        uint8_t mode=options&16?2:options&128?0:1;
        mode=(mode+(op==19?2:1))%3;
        options=(options&111)|(mode==2?16:mode?0:128);
        PRO_BANK(15);EX[2]=options;PRO_BANK(3);dirty=1;
    }else if(op==21){
        text(1,17,options&16?"COMPACT  B:BACK":options&128?"TIPS ON  B:BACK":"SHORTCUTS  B:BACK");
    }else{
        const char *hint;
        switch(op-128){
        case 1:case 16:hint="PICK A SOUND FIRST";break;
        case 2:case 3:case 69:hint="SLIDE GLIDES PITCH";break;
        case 4:case 5:case 6:case 17:hint="ROLL REPEATS A HIT";break;
        case 7:hint="CLIPS PLAY IN TIME";break;
        case 10:case 86:hint="PAN = LEFT / RIGHT";break;
        case 12:hint="VELOCITY = LEVEL";break;
        case 8:hint="ATTACK = FADE IN";break;
        case 44:case 58:hint="NOISE SHARES 1 VOICE";break;
        case 15:hint="GATE SETS LENGTH";break;
        case 82:hint="LFO REPEATS MOTION";break;
        case 83:case 84:hint="DRAW LEVEL CHANGES";break;
        case 66:hint="SAVE IN A FREE SLOT";break;
        case 35:hint="GUIDE CHANGES HELP";break;
        case 50:hint="SWING DELAYS HITS";break;
        case 21:hint="OSC SHAPES SOUND";break;
        default:hint="SEL MEANS SELECT";break;
        }
        text(0,15,hint);
    }
}
// Read the active bank only. Never change the composition to run a lesson.
static uint16_t beat_mask(uint8_t step){
    static const uint8_t lane[]={0,4,1,2};
    uint16_t bits=0;uint8_t i;
    if(step<4)return project.hits[pattern][lane[step]];
    for(i=0;i<16;i++)if(project.notes[pattern][step==4?2:1][i])bits|=1u<<i;
    return bits;
}
static void first44(uint8_t op){
    static const char * const cards[][5]={
        {"START A BEAT","HOME > NEW SONG","CHOOSE EMPTY","SET KEY AND BPM","A CONFIRMS"},
        {"ADD A KICK","DRUMS > DRUM RACK","PICK KICK","A ON STEPS 01 09","START TO LISTEN"},
        {"ADD A SNARE","DRUMS > + ADD","CHOOSE SNARE","A ON STEPS 05 13","B RETURNS TO RACK"},
        {"ADD HI-HATS","DRUMS > + ADD","CHOOSE HI-HATS","A ON ODD STEPS","HOLD A FOR ROLLS"},
        {"WRITE A BASS","BASS > PIANO ROLL",PAD_LR " STEP  " PAD_UD " PITCH","A ON STEPS 01 09","HOLD A TO EDIT"},
        {"ADD A MELODY","MELODY > PIANO ROLL","A PLACES A NOTE","TRY STEPS 03 07 11","HOLD A TO EDIT"},
        {"BUILD A SONG","SELECT > PLAYLIST","B+" PAD_LR " PICKS PATTERN","A PLACES A CLIP","HOLD A TO EDIT"},
        {"SAVE YOUR SONG","SELECT > SONGS","PICK A FREE SLOT","CHOOSE SAVE SONG","WAIT FOR SAVED"}
    };
    uint8_t i,e=proedges;
    if(op==13){
        origin44=nav;lesson44=0;
        if(nav==1){lesson44=1;while(lesson44<6&&beat_mask(lesson44))lesson44++;}
        nav=46;dirty=1;return;
    }
    if(op==8){
        if(e&J_B||((e&J_A)&&lesson44==7)){nav=origin44;b_used=1;}
        else if(e&(J_RIGHT|J_DOWN|J_A)){if(lesson44<7)lesson44++;}
        else if(e&(J_LEFT|J_UP)){if(lesson44)lesson44--;}
        dirty=1;
    }else if(op==11){
        text(1,0,"FIRST BEAT    0/8");tile(15,0,17+lesson44);
        for(i=0;i<8;i++)tile(6+i,2,i==lesson44?104:i<lesson44?97:96);
        for(i=0;i<5;i++)text(1,4+i*2,cards[lesson44][i]);
        if(lesson44&&lesson44<6){
            static const uint16_t example[]={0,0x0101,0x1010,0x5555,0x0101,0x0444};
            uint16_t bits=origin44==1?beat_mask(lesson44):example[lesson44];
            text(2,14,origin44==1?"YOUR PATTERN":"EXAMPLE");
            for(i=0;i<16;i++)tile(2+i,15,bits&(1u<<i)?97:96);
        }
        text(1,16,PAD_LR ":PAGE     B:BACK");
        text(1,17,lesson44==7?"A:DONE":"A:NEXT");
    }else{
        memset(attributes,0,360);memset(attributes,8,20);memset(attributes+46,2,8);
        memset(attributes+80,9,20);memset(attributes+302,lesson44<4?4:lesson44==4?5:3,16);
        memset(attributes+320,8,40);
    }
}
static uint8_t extra_occupied(uint8_t n){
    uint8_t *p=EX+0x300u+(uint16_t)(n-17)*0x990u,yes;
    if(media38==1)return slot38(n);
    PRO_BANK(15);yes=p[0]=='P'||(p[1]=='D'&&p[2]=='A');PRO_BANK(3);
    return yes;
}
// A copy never targets an occupied or partially committed song.
uint8_t slot_occupied(void);
uint8_t load_project(void);
static uint8_t free_song(void){
    uint8_t old=save_slot,n;
    for(n=0;n<20;n++){
        save_slot=n;
        if(!(n<17?slot_occupied():extra_occupied(n)))break;
    }
    save_slot=old;
    return n;
}
static void copy_song(uint8_t e){
    uint8_t old=save_slot,dest,mode=choice;
    if(e&J_B){
        b_used=1;dirty=1;message=0;
        if(mode==1){nav=9;choice=10;}else choice=0;
        return;
    }
    if(!(e&J_A))return;
    dest=free_song();if(dest>=20)return;
    if(playing)transport();
    dirty=1;
    if(mode==1){
        save_slot=dest;run(11,1);
        if(message!=1)save_slot=old;
        nav=9;choice=0;
    }else{
        save_slot=field;page=4;nav=drum_piano=0;row=3;
        if(load_project()){
            save_slot=dest;project_dirty=1;event_sound();
        }else{save_slot=old;nav=22;choice=0;}
    }
}
// Precomputed 48x48 stereo grid avoids 192 point calls on every source change.
static const uint8_t xy_grid[]={
128,0,0,0,32,0,0,0,8,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,1,1,0,2,1,4,0,8,1,16,0,32,1,64,0,128,
0,128,0,64,0,32,0,16,0,8,0,4,0,2,0,1,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,1,0,0,0,4,0,0,0,16,0,0,0,64,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,128,1,0,2,32,4,0,8,
8,16,0,32,2,64,0,128,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,128,0,64,4,32,0,16,
16,8,0,4,64,2,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
0,1,0,2,0,4,0,8,0,16,0,32,0,64,170,128,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,170,0,129,0,0,0,33,0,0,0,9,0,0,0,3,0,170,0,
1,0,0,0,4,0,0,0,16,0,0,0,64,0,170,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,170,0,0,128,0,64,0,32,0,16,0,8,0,4,0,2,170,1,
0,128,0,64,0,32,0,16,0,8,0,4,0,2,0,1,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,1,0,0,0,5,0,0,0,17,0,0,0,65,0,0,0,
128,0,0,0,32,0,0,0,8,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,0,1,0,2,0,4,0,8,0,16,0,32,0,64,0,128,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,128,0,64,4,32,0,16,
16,8,0,4,64,2,0,1,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,
0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,128,1,0,2,32,4,0,8,
8,16,0,32,2,64,0,128,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
1,0,0,0,4,0,0,0,16,0,0,0,64,0,0,0,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,1,128,0,64,1,32,0,16,1,8,0,4,1,2,0,1,
0,1,0,2,0,4,0,8,0,16,0,32,0,64,0,128,0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,128,0,0,0,32,0,0,0,8,0,0,0,2,0,0,0,
};
// Render help only on demand. The current menu and its cursor stay intact.
static void control_help(uint8_t op){
    enum { VOL, PAN, DRIVE, GLIDE, DUCK, FADE, AUTO, DECAY, SAMPLE, MUTE, SOLO, DUTY, ENV, ATT, DEC, SUS, REL, REV, OFFSET, GATE, CUT, FIN, FOUT };
    extern uint8_t conflict;
    static const char * const fx[]={
        "CHANNEL LEVEL","LEFT CENTER RIGHT","ADD GRIT TO SOUND","SLIDE BETWEEN NOTES",
        "DIP BASS ON KICK","BLEND TRANSITIONS","VARY OVER TIME","SHORTEN THE TAIL",
        "PICK A RECORDING","SILENCE CHANNEL","HEAR ONLY THIS ONE","PULSE WIDTH",
        "SHAPE NOTE VOLUME","TIME TO PEAK","FALL TO HOLD LEVEL","LEVEL WHILE HELD",
        "FADE AFTER KEY UP","PLAY BACKWARDS","SKIP SAMPLE INTRO","TRIM SAMPLE END",
        "CUT ANOTHER HIT","SOFTEN THE START","SOFTEN THE END"
    };
    static const char * const note[]={
        "STEPS HELD","ONE NOTE LEVEL","GLIDE TO NEXT NOTE","REPEATS PER STEP",
        "TUNE THIS NOTE","ERASE THIS NOTE","SET FUTURE NOTES","COPY MOVE OR PASTE",
        "EDIT THE INSTRUMENT"
    };
    static const char * const drum[]={
        "PICK A NEW SOUND","EDIT DRUM ENGINE","EDIT HIT PITCHES","TUNE THIS HIT",
        "ONE HIT LEVEL","HITS PER STEP","ONE HIT LEFT OR RT","COPY MOVE OR PASTE","ERASE THIS HIT"
    };
    static const char * const seq[]={
        "ENABLE STEP MOTION","PICK A SEQUENCE","TIME PER STEP",
        "STEP VOLUME","STEP LEFT OR RIGHT","CHANGE STEP TIMBRE"
    };
    static const char * const clip[]={
        "PLACE ONE TRACK","PLACE ALL TRACKS","SEPARATE TRACKS","COPY THIS CLIP",
        "MOVE THIS CLIP","PLACE A COPY","CLEAR THIS CLIP","EDIT CLIP NOTES",
        "SET SONG LENGTH","NAME THIS CLIP","SET CLIP COLOR","MAKE A PRIVATE COPY"
    };
    const char *hint=0;
    if(op<107)hint=fx[op-84];
    else if(nav==8){
        if(choice<7||track<2){
            if(choice<9)hint=note[choice];
            else if(choice<12)hint=choice==9?"REUSE A SOUND":choice==10?"SET BRUSH SOUND":"CHANGE ONE NOTE";
        }else{
            uint8_t count=9+(project.inst[2].wave==3?2:0)+(run(25,0)?2:0);
            if(choice>=count-2&&choice<count)hint=note[choice-count+9];
            else if(choice<9)hint=fx[choice==7?REV:DRIVE];
        }
    }
    else if(nav==11&&!conflict&&choice<11)hint=choice<9?drum[choice]:fx[choice==9?REV:DRIVE];
    else if(nav==10&&choice<12)hint=clip[choice];
    else if(studio&&tab==12){
        if(mod_page==4&&focus<5)hint=fx[12+focus];
        if(mod_page==5&&focus<6)hint=seq[focus];
        if(!mod_page&&focus<7)hint=focus==0?(staff==2?"BASS SOUND SOURCE":fx[DUTY]):focus==1?fx[VOL]:fx[10+focus];
    }
    if(hint){
        memset(screen+300,0,20);text(0,15,hint);
        memset(attributes+300,2,20);
    }
}
uint8_t storage38(uint8_t op){
    uint8_t result=0,n;
    if(op>=84&&op<=107){control_help(op);return 1;}
    if((op>=19&&op<=21)||op>=128){learning(op);return 1;}
    if(op==18){memcpy(wave_plot,xy_grid,576);memcpy(wave_plot+576,xy_grid,576);return 1;}
    if(op==15)return free_song();
    if(op==16){copy_song(proedges);return 1;}
    if(op==17)return extra_occupied(save_slot);
    if(op==13||nav==46){first44(op);return 1;}
    if(op==0){
        bank38=0;
        if(!media38)media38=detect38()?1:2;
        if(media38==1){
            for(n=5;n<=6;n++){
                PRO_BANK(n);memset(EX,0,P38_PAGE+8);
                page_io(n,1);
            }
        }
        PRO_BANK(3);return 1;
    }
    if(op>=64&&op<84)return slot_label(op-64,proarg);
    if(op==4||op==5){show_memory(op-4);return 1;}
    if(media38!=1)return 0;
    if(op>=6&&op<=12)return chain39(op);
    if(op>=32&&op<52)return slot38(op-32);
    if(playing||save_slot>=20)return 0;
    if(op==3){
        page_io(5+bank38,1);bank38^=1;page_io(5+bank38,0);reset38();
        return 1;
    }
    if(op==1){
        page_io(5+bank38,1);globals38(1);
        result=p38_save(WORK38,save_slot);
        if(result==P38_OK){
            PRO_BANK(0);n=p38_lookup(save_slot);
            if(n<40)memcpy(EX+3072u+12u*save_slot,project.name,12);
        }
    }else if(op==2){
        result=p38_load(WORK38,save_slot);
        if(result==P38_OK){
            globals38(0);page_io(5+bank38,0);reset38();solo=0;
        }
    }
    PRO_BANK(3);
    message_time=clock_read();
    if(result!=P38_OK){message=result==P38_FULL?4:3;return 0;}
    PRO_BANK(15);EX[1]=save_slot;PRO_BANK(3);
    project_dirty=0;undo_was_dirty=redo_was_dirty=1;
    message=op;if(op==1)event_sound();return 1;
}
