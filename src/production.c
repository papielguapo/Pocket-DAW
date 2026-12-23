#pragma bank 32
#include "studio.h"
#include "production.h"
extern uint8_t wave_cursor;
static void legacy(void){
    uint8_t x,y,packed=project.user_wave[(wave_cursor&31)>>1];
    if(page==9){
        text(1,5,"BARS");number(7,5,bars());text(11,5,"BAR");number(15,5,bar_cursor+1);
        for(x=0;x<16;x++)tile(2+x,7,x<bars()?(x==bar_cursor?97:(x&4)?105:96):0);
        for(x=0;x<bars();x++){tile(2+x,9,17+part(x));if(playing&&bar==x)tile(2+x,10,97);}
        tile(2+bar_cursor,8,30);
        text(1,14,"A:1/2/4/8/16");text(1,15,PAD_UD ":PATTERN");
    }
    if(page==5){
        run(9,10);
        for(y=0;y<8;++y)for(x=0;x<16;++x)tile(x+2,y+4,128+y*16+x);
        text(2,3,"YOUR WAVE - 32PT");
        text(2,13,"PT");number(5,13,wave_cursor+1);text(9,13,"LEVEL");number(15,13,(wave_cursor&1)?packed&15:packed>>4);
        text(1,14,PAD_LR ":POINT");text(1,15,PAD_UD ":DRAW");
    }
}
uint8_t production(uint8_t op){
    if(op==5||op==9)legacy();
    return 0;
}
