#pragma bank 33
#include "studio.h"
#define ABOUT_FACE
#include "worm_tiles.h"
extern uint8_t bank38;
#include "bass.h"
#include "custom_patch.h"

static const uint8_t about_worm[]={
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,
    0,0,14,0,63,14,127,63,255,127,248,120,244,244,240,240,
    0,0,1,0,135,1,207,135,255,207,255,207,126,94,126,94,
    0,0,192,0,240,192,248,240,252,248,28,24,142,140,14,12,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,3,0,63,3,127,63,
    0,0,0,0,0,0,0,0,0,0,248,0,254,248,191,254,
    1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    240,240,248,120,255,127,127,63,63,14,31,1,31,15,31,15,
    126,94,255,207,255,207,255,183,255,121,255,254,255,255,255,255,
    14,12,28,24,252,248,248,240,240,192,192,0,64,128,64,128,
    0,0,0,0,0,0,0,0,16,0,63,16,79,63,39,31,
    0,0,1,0,3,1,7,3,31,7,126,15,254,127,253,255,
    255,127,255,255,255,255,255,255,255,255,255,255,248,255,240,255,
    191,255,127,255,255,255,255,255,255,255,255,255,31,255,15,255,
    192,0,224,192,252,224,255,248,255,255,247,255,247,255,239,255,
    31,15,63,31,127,31,255,127,251,255,251,255,247,255,255,255,
    255,255,254,255,254,255,253,254,249,254,250,252,246,248,228,248,
    128,0,128,0,128,0,0,0,0,0,0,0,0,0,0,0,
    19,15,9,7,12,3,6,1,3,0,0,0,0,0,0,0,
    255,255,255,255,0,255,0,255,255,0,0,0,0,0,0,0,
    199,248,140,240,48,192,96,128,128,0,0,0,0,0,0,0,
    231,31,51,15,8,7,4,3,3,0,0,0,0,0,0,0,
    255,255,255,255,127,255,31,255,131,127,224,31,28,3,3,0,
    255,255,255,255,254,255,240,255,129,254,14,240,112,128,128,0,
    200,240,144,224,32,192,64,128,128,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,

    0,0,14,0,63,14,127,63,255,127,255,127,223,223,224,224,0,0,1,0,135,1,207,135,255,207,255,207,126,94,254,222,255,255,255,127,255,127,127,63,63,14,31,1,31,15,31,15,254,222,255,207,255,207,255,183,255,121,255,254,255,255,255,255
};
// 192..223 are outside the board and eye sprites. The game already owns cream palette 6.
#define panel wave_plot[472]
#define setting wave_plot[492]
static void worm_card(uint8_t op){
    uint8_t i,e=proedges,win=panel==3;
    if(op<12){
        if(_cpu==CGB_TYPE)worm_tiles(op==10?128:192,op==10?32:36,about_worm);
        else{
            run(35,op+50);
            if(op==11)worm_tiles(224,4,about_worm+512);
        }
        return;
    }
    if(op==14){
        if(win){
            uint8_t phase=clock_read()>>5;
            if(e&(J_B|J_UP)){panel=1;b_used=dirty=1;return;}
            if(phase!=wave_plot[494]){
                if(!(phase&7)||!(wave_plot[494]&7)){
                    for(i=0;i<4;i++)set_bkg_tile_xy(11+(i&1),3+(i>>1),(phase&7)?197+(i&1)+8*(i>>1):224+i);
                }
                wave_plot[494]=phase;
                for(i=0;i<4;i++)set_bkg_tile_xy(i&1?15:4,i<2?3:6,151+((phase+i+(i>>1))&1));
            }
            return;
        }
        if(!e)return;
        dirty=1;
        if(e&(J_B|J_SELECT)){panel=5;setting=2;b_used=1;return;}
        if(e&J_UP)setting=setting?setting-1:2;
        else if(e&J_DOWN)setting=(setting+1)%3;
        else if(e&(J_LEFT|J_RIGHT|J_A)){
            if(!setting)wave_plot[481]^=1;
            else if(setting==1)wave_plot[484]=(wave_plot[484]+(e&J_LEFT?2:1))%3;
            else if(e&J_LEFT)wave_plot[499]=wave_plot[499]?wave_plot[499]-1:wave_plot[478];
            else wave_plot[499]=wave_plot[499]==wave_plot[478]?0:wave_plot[499]+1;
        }
        return;
    }
    HIDE_SPRITES;
    if(op==13){
        memset(attributes,0,360);memset(attributes,9,20);if(panel!=5)memset(attributes+320,8,40);
        for(i=0;i<4;i++)memset(attributes+66+20*i,6,8);
        if(win){
            memset(attributes+160,2,20);memset(attributes+200,9,20);
            attributes[64]=attributes[75]=attributes[124]=attributes[135]=1;
        }else memset(attributes+160+40*setting,9,20);
        return;
    }
    memset(screen,0,360);
    text(4,0,"POCKET WORM");
    for(i=0;i<32;i++)tile(6+(i&7),3+(i>>3),192+i);
    if(win){
        text(4,1,"YOU MADE IT");
        text(4,8,"NEW TOP FIVE");
        text(6,10,"RANK");number(12,10,wave_plot[473]+1);
        i=wave_plot[500]-4;
        text(4,12,"SCORE");number(12,12,i+(i>>3));
        for(i=0;i<4;i++)tile(i&1?15:4,i<2?3:6,151+(i&1));
        text(1,16,"A:ENTER NAME");text(1,17,"B:KEEP NAME");
    }else{
        run(31,49);
    }
}
#include "song_builder.h"
static void audition(uint8_t restore){
    uint8_t *b=EX+0x1e20,p=pattern,t=track,k=drum_piano?drum_kind:page==7?rack_row+(track==2?0:6):0;
    uint8_t was,mode;
    if(restore){
        if(playing)transport();
        PRO_BANK(4);p=b[350];t=b[351];k=b[352];was=b[353];mode=b[354];
        memcpy(&MIX->pat[p],b,sizeof(Changes));
        if(t<3)MIX->adsr[t][0]=b[355];
        MIX->motionClock=b[356];project.chain[p][2]=b[357];
        if(k){memcpy(wave_plot,b+280,16);memcpy(&project.hits[p][k],b+300,2);}
        else{memcpy(project.notes[p][t],b+280,16);memcpy(project.lengths[p][t],b+300,16);}
        PRO_BANK(3);if(k)memcpy(LANE(p,k),wave_plot,16);
        pattern=p;song_mode=mode;if(was)transport();
    }else{
        if(k)memcpy(wave_plot,LANE(p,k),16);
        PRO_BANK(4);b[350]=p;b[351]=t;b[352]=k;b[353]=playing;b[354]=song_mode;
        memcpy(b,&MIX->pat[p],sizeof(Changes));
        if(t<3)b[355]=MIX->adsr[t][0];
        b[356]=MIX->motionClock;b[357]=project.chain[p][2];
        if(k){memcpy(b+280,wave_plot,16);memcpy(b+300,&project.hits[p][k],2);}
        else{memcpy(b+280,project.notes[p][t],16);memcpy(b+300,project.lengths[p][t],16);}
        PRO_BANK(3);
    }
}

// Fixed 16-position faders. Copy the complete rail from ROM, then
// publish only the value columns and the rail during a live edit.
extern uint8_t fader_row,fader_fill;
static const uint8_t rails[16][16]={
    {252,236,236,236,238,236,236,236,238,236,236,236,238,236,236,251},
    {250,240,236,236,238,236,236,236,238,236,236,236,238,236,236,251},
    {250,237,240,236,238,236,236,236,238,236,236,236,238,236,236,251},
    {250,237,237,240,238,236,236,236,238,236,236,236,238,236,236,251},
    {250,237,237,237,240,236,236,236,238,236,236,236,238,236,236,251},
    {250,237,237,237,239,240,236,236,238,236,236,236,238,236,236,251},
    {250,237,237,237,239,237,240,236,238,236,236,236,238,236,236,251},
    {250,237,237,237,239,237,237,240,238,236,236,236,238,236,236,251},
    {250,237,237,237,239,237,237,237,240,236,236,236,238,236,236,251},
    {250,237,237,237,239,237,237,237,239,240,236,236,238,236,236,251},
    {250,237,237,237,239,237,237,237,239,237,240,236,238,236,236,251},
    {250,237,237,237,239,237,237,237,239,237,237,240,238,236,236,251},
    {250,237,237,237,239,237,237,237,239,237,237,237,240,236,236,251},
    {250,237,237,237,239,237,237,237,239,237,237,237,239,240,236,251},
    {250,237,237,237,239,237,237,237,239,237,237,237,239,237,240,251},
    {250,237,237,237,239,237,237,237,239,237,237,237,239,237,237,253},
};
static void panel_fader(uint8_t upload){
    uint8_t y=fader_row,fill=fader_fill>15?15:fader_fill;
    uint16_t pos=(uint16_t)y*20;
    uint8_t *rail=screen+pos+22,lo=0,hi=16;
    if(!upload){memcpy(rail,rails[fill],16);return;}
    set_bkg_tiles(13,y,5,1,screen+pos+13);
    // Compare the resident rail before overwriting it. Include the old
    // and new knob in the same contiguous tile and attribute span.
    while(lo<16&&rail[lo]==rails[fill][lo])lo++;
    if(lo==16)return;
    while(hi>lo&&rail[hi-1]==rails[fill][hi-1])hi--;
    memcpy(rail+lo,rails[fill]+lo,hi-lo);
    set_bkg_tiles(2+lo,y+1,hi-lo,1,rail+lo);
    if(_cpu==CGB_TYPE){
        uint8_t *a=attributes+pos+22,i;
        for(i=lo;i<hi;i++)a[i]=i<=fill?1:6;
        VBK_REG=1;set_bkg_tiles(2+lo,y+1,hi-lo,1,a+lo);VBK_REG=0;
    }
}
// Home is its own screen. Keep the transport visible and reserve the last
// two rows for controls. The five symbols follow the action order in desktop.
static const uint8_t home_art[]={
    0,0,64,64,112,112,124,124,112,112,64,64,0,0,0,0,
    0,0,24,24,24,24,126,126,126,126,24,24,24,24,0,0,
    0,0,112,112,136,136,254,254,130,130,130,130,254,254,0,0,
    0,0,238,238,238,238,238,238,0,0,238,238,238,238,0,0,
    0,0,24,24,90,90,126,126,231,231,126,126,90,90,24,24,
    0,0,8,8,10,10,42,42,170,170,170,170,170,170,0,0,
    0,0,32,32,160,160,168,168,170,170,170,170,170,170,0,0,
    0,0,0,0,0,0,255,255,0,0,0,0,0,0,0,0,
};
static void home_view(uint8_t color){
    static const uint8_t tint[]={2,3,4,5,0};
    uint8_t i,y;
    if(!color){
        set_bkg_data(228,8,home_art);
        memset(screen+20,0,80);
        tile(2,2,233);tile(3,2,234);text(5,2,"POCKET DAW");
        tile(16,2,233);tile(17,2,234);
        for(i=1;i<19;i++)tile(i,3,235);
        for(i=0;i<5;i++){
            y=5+2*i;
            {uint8_t j;for(j=13;j>3;j--)screen[y*20+j+1]=screen[y*20+j-1];}
            tile(2,y,228+i);tile(3,y,0);tile(4,y,0);
            tile(1,y,choice==i?30:0);tile(17,y,0);
        }
        text(1,16,PAD_UD ":CHOOSE  A:OPEN ");
        text(0,17,"B:BACK  " PAD_RIGHT ":FIRST BEAT");
    }else{
        memset(attributes+20,0,300);memset(attributes+40,1,20);
        attributes[42]=2;attributes[43]=3;attributes[56]=5;attributes[57]=4;
        memset(attributes+60,6,20);
        for(i=0;i<5;i++){
            y=5+2*i;
            if(choice==i)memset(attributes+y*20,9,20);
            attributes[y*20+2]=tint[i];
        }
        memset(attributes+320,8,40);
    }
}
static void instrument_grid(void){
    static const char *const groups[]={"KEYS","LEADS","PLUCKS","BELLS","BASS","PADS","KICKS","SNARES","SUB BASS","BASS WAV","808 PCM","SAMPLES","NOISE","FAVORITE","MY SOUNDS","VOICE"};
    static const char *const chs[]={"HARMONY","MELODY","BASS"};
    static const uint8_t icons[][8]={
      {0,127,107,107,107,85,127,0},{0,60,36,36,36,103,0,0},
      {0,64,96,80,72,68,66,0},{8,28,34,34,34,127,8,0},
      {0,30,18,18,114,0,0,0},{0,0,28,34,65,0,0,0},
      {0,28,34,73,65,34,28,0},{0,127,34,85,42,34,127,0},
      {0,0,127,0,62,0,28,0},{0,8,20,34,65,0,0,0},
      {0,20,52,84,82,17,0,0},{0,8,42,107,42,8,0,0},
      {0,73,18,85,34,73,20,0},{8,8,127,62,28,54,34,0},
      {0,48,72,127,65,65,127,0},{0,4,126,4,16,63,16,0}};

    uint8_t i,v=EX[0x1ea5],ch=EX[0x1ea7],f=v&8;
    for(i=0;i<64;i++)wave_plot[i*2]=wave_plot[i*2+1]=icons[f+(i>>3)][i&7];
    set_bkg_data(128,8,wave_plot);
    run(11,18);
    screen[59]=248;screen[299]=249;
    for(i=3;i<14;i++)screen[19+20*i]=245;
    {static const uint8_t rail[]={3,4,5,6,8,9,10,12};i=rail[v>>1];}
    {uint8_t *pos=screen+19+20*i;pos[0]=246;pos[20]=247;}
            text(1,1,chs[ch]);
            text(14,1,f?"02/02":"01/02");
            for(i=0;i<8;i++){
                uint8_t x=1+(i&1)*10,y=3+(i>>1)*3;
                tile(x+4,y,128+i);text(x+((9-strlen(groups[f+i]))>>1),y+1,groups[f+i]);
            }

}
static void beginner_tip(uint8_t op){
        const char *hint;
        switch(op-128){
        case 1:case 16:hint="PICK A SOUND FIRST";break;
        case 2:case 3:case 69:hint="SLIDE GLIDES PITCH";break;
        case 4:case 5:case 6:case 17:hint="ROLL REPEATS A HIT";break;
        case 7:hint="CLIPS PLAY IN TIME";break;
        case 10:case 86:hint="PAN = LEFT / RIGHT";break;
        case 12:hint="VELOCITY = LEVEL";break;
        case 8:hint="ATTACK = FADE IN";break;
        case 44:case 58:hint="ONE NOISE VOICE";break;
        case 15:hint="GATE SETS LENGTH";break;
        case 82:hint="LFO REPEATS MOTION";break;
        case 83:case 84:hint="DRAW LEVEL CHANGES";break;
        case 66:hint="USE A FREE SLOT";break;
        case 35:hint="GUIDE CHANGES HELP";break;
        case 50:hint="SWING DELAYS HITS";break;
        case 21:hint="OSC SHAPES SOUND";break;
        default:hint="SEL MEANS SELECT";break;
        }
        text(0,15,hint);
}
void personal(uint8_t op){
    if(op>=128){beginner_tip(op);return;}
    if(op==30||op==31){home_view(op-30);return;}
    if(op==32){instrument_grid();return;}
    if(op==27||op==28){panel_fader(op==28);return;}
    if(op==6||op==7){audition(op==7);return;}
    if(op>=20&&op<=25){song_builder(op);return;}
    if(op>=10){worm_card(op);return;}
    if(!op)patch_open();else if(op==1)patch_view();else patch_edit(op==2?1:op==3?-1:0);
}
