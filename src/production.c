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

// CREATE owns this state only until B returns to the tools list.
#define PANEL (EX+0x1ea0)
#define section PANEL[3]
#define pageId PANEL[16]
#define item PANEL[17]
#define group PANEL[18]
#define sel PANEL[19]
#define col PANEL[20]
#define isScene PANEL[21]
#define rowId PANEL[22]
#define noteId PANEL[23]
static const char * const titles[]={"PERFORMANCE PADS","GROOVE DESIGNER","ADV TABLES","SAMPLE SLICER"};
static uint8_t move(uint8_t n,int8_t d,uint8_t count){
    if(d<0)return n?n-1:count-1;
    return d?(n+1>=count?0:n+1):n;
}
static void pads(uint8_t e,int8_t dx,int8_t dy){
    uint8_t limit=isScene?project.length:8;
    if(dx)sel=move(sel,dx,limit);
    if(dy){sel=move(sel,dy,limit);sel=move(sel,dy,limit);}
    if(e&J_SELECT){isScene^=1;sel=isScene?song_pos:pattern;if(sel>=(isScene?project.length:8))sel=0;}
    if(e&J_A){
        uint8_t cue=sel+(isScene?9:1);
        if(playing)dj_next=dj_next==cue?0:cue;
        else{
            dj_next=0;
            if(isScene){song_mode=1;transport();}
            else{song_mode=0;pattern=barbase=sel;baridx=bar=0;transport();}
        }
    }
}
static void draw_pads(void){
    uint8_t i,x,y,base=sel&8,n=isScene?project.length:8;
    text(1,2,isScene?"SONG SCENES":"PATTERNS");
    text(14,2,playing?"PLAY":"STOP");
    for(i=base;i<base+8&&i<n;i++){
        x=1+(i&1)*10;y=4+((i&7)>>1)*2;
        text(x+1,y,isScene?"S":"P");number(x+2,y,i+1);
        if(i==sel)tile(x,y,30);
        if(dj_next==i+(isScene?9:1))text(x+5,y,"CUE");
        else if(playing&&song_mode==isScene&&i==(isScene?song_pos:pattern))text(x+5,y,"ON");
    }
    text(1,13,"A:CUE / CANCEL");
    text(1,15,"SEL:PAT / SCENE");
    text(1,16,PAD_UD PAD_LR ":PAD  A:LAUNCH");
}

static void tools(uint8_t op){
    uint8_t e=proedges,i;
    int8_t dx=(e&J_RIGHT)?1:(e&J_LEFT)?-1:0,dy=(e&J_DOWN)?1:(e&J_UP)?-1:0;
    if(op==3){memset(PANEL+16,0,9);section=2;return;}
    if(!op){
        if(!e)return;dirty=1;
        if(e&J_B){if(pageId)pageId=0;else section=0;b_used=1;return;}
        if(e&J_START){dj_next=0;transport();return;}
        if(!pageId){
            if(e&J_SELECT){section=0;choice=0;return;}
            item=move(item,dy,4);
            if(e&J_A){pageId=item+1;group=col=noteId=0;rowId=track<3?track:0;sel=pattern;isScene=0;}
        }else if(pageId==1)pads(e,dx,dy);
        // edit hooks
        return;
    }
    if(op==2){
        memset(attributes,0,360);memset(attributes,9,20);memset(attributes+40,3,20);
        if(!pageId)memset(attributes+80+40*item,9,20);
        else if(pageId==1)for(i=0;i<8;i++)memset(attributes+81+(i&1)*10+40*(i>>1),(sel&7)==i?9:2+(i>>1),8);
        // color hooks
        return;
    }
    text(1,0,pageId?titles[pageId-1]:"PRODUCTION");
    if(!pageId){
        text(1,2,"CREATE / MORE");
        for(i=0;i<4;i++){text(2,4+2*i,titles[i]);tile(0,4+2*i,i==item?30:0);}
        text(1,15,"SEL:TOP   B:CREATE");text(1,16,PAD_UD ":PICK A:OPEN");
    }else if(pageId==1)draw_pads();
    // draw hooks
    text(1,17,"B:BACK START:PLAY");
}
uint8_t production(uint8_t op){
    if(op<4)tools(op);
    if(op==5||op==9)legacy();
    return 0;
}
