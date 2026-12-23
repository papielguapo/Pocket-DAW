#pragma bank 33
#include "studio.h"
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
    if(op<12){set_bkg_data(op==10?128:192,op==10?32:36,about_worm);return;}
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
        if(e&(J_B|J_SELECT)){panel=0;b_used=1;return;}
        if(e&J_UP)setting=setting?setting-1:2;
        else if(e&J_DOWN)setting=(setting+1)%3;
        else if(e&(J_LEFT|J_RIGHT|J_A)){
            if(!setting)wave_plot[481]^=1;
            else if(setting==1)wave_plot[484]=(wave_plot[484]+(e&J_LEFT?2:1))%3;
            else if(e&J_A){panel=1;wave_plot[493]=1;}
        }
        return;
    }
    HIDE_SPRITES;
    if(op==13){
        memset(attributes,0,360);memset(attributes,9,20);memset(attributes+320,8,40);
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
        text(6,1,"SETTINGS");
        tile(1,8+2*setting,30);text(3,8,"NO WALLS");text(13,8,wave_plot[481]?"ON":"OFF");
        text(3,10,"SPEED");text(13,10,wave_plot[484]==1?"NORMAL":wave_plot[484]?"FAST":"SLOW");
        text(3,12,"TOP 5");tile(17,12,30);
        text(1,16,PAD_UD ":PICK " PAD_LR ":SET");
        text(1,17,"A:OK  B:PAUSE");
    }
}
#include "song_builder.h"
void personal(uint8_t op){
    if(op>=20&&op<=25){song_builder(op);return;}
    if(op>=10){worm_card(op);return;}
    if(!op)patch_open();else if(op==1)patch_view();else patch_edit(op==2?1:op==3?-1:0);
}
