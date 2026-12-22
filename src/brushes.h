// Bank 3 transient editor state, cleared at boot. The brush writes ordinary
// v9 steps. Each pitched roll has its own brush, drums share a fourth.
#include "detail.h"
#define PEN_FLAGS(c) EX[0x1f60+(c)]
#define PEN_RAMP(c)  EX[0x1f64+(c)]
#define PEN_SEED     EX[0x1f5f]
static void paint_motion(uint8_t c,uint8_t lane,uint8_t roll){
    uint8_t f=PEN_FLAGS(c),r=PEN_RAMP(c),amount=f>>5,shape=(f>>1)&3;
    uint8_t *dst=MIX->pat[pattern].velocity[lane]+cursor,raw;
    int8_t v;
    uint16_t bits;
    if(c<3&&(f&1)){
        GET_SLIDES(bits,pattern,c);
        bits|=1u<<cursor;
        SET_SLIDES(pattern,c,bits);
    }
    if(!amount&&!r&&(!roll||!shape))return;
    PRO_BANK(4);raw=*dst;PRO_BANK(3);
    v=VEL(raw);
    if(r)v=(((r>>4)*(15-cursor)+(r&15)*cursor)+7)/15;
    else if(roll&&shape==1&&v>15-roll*2)v=15-roll*2;
    if(amount){
        PEN_SEED=PEN_SEED*13+37;
        v+=(int8_t)(((uint16_t)PEN_SEED*(amount*2+1))>>8)-amount;
    }
    if(v<1)v=1;if(v>15)v=15;
    if(roll&&shape)raw=(raw&192)|((shape+1)<<4)|v;
    else raw=PACK(raw,v);
    PRO_BANK(4);*dst=raw;PRO_BANK(3);
}

// A roll contour shapes retriggers within the step. Pitch walk uses the
// normal snapped cursor for each subsequent cell in a drag.
static void brush_menu(uint8_t op){
    static const char * const labels[]={"SLIDE","REPEAT","ROLL LEVEL","PITCH WALK","VELOCITY","FROM","TO","HUMANIZE","RESET BRUSH"};
    static const char * const dirs[]={"FLAT","RISE","FALL"};
    static const char * const hints[]={"BEND TO NEXT NOTE","HITS PER STEP","LEVEL WITHIN A HIT","HOLD A AND MOVE","RAMP OVER 16 STEPS","STEP 01 LEVEL","STEP 16 LEVEL","RANDOM LEVEL +/-","KEEP DRAWN NOTES"};
    uint8_t c=drum_piano?3:track,i,e=proedges,r=choice&15,f=PEN_FLAGS(c),v=PEN_RAMP(c);
    uint8_t *roll=c==3?&repeat_mode:EX+0x1f84+c,shape=(f>>1)&3,walk=(f>>3)&3;
    int8_t d,a;
    if(op==50){
        EX[0x1f68]=choice;choice=c==3?17:16;nav=5;tools_open=0;dirty=1;return;
    }
    if(op==51){
        if(!e)return;
        dirty=1;
        if((e&J_B)||((e&J_A)&&r!=8)){
            choice=EX[0x1f68];nav=0;
            if(e&J_B){tools_open=1;b_used=1;}
            return;
        }
        if(e&J_START){transport();return;}
        if(e&J_UP)choice=r==(c==3?1:0)?24:choice-1;
        if(e&J_DOWN)choice=r==8?(c==3?17:16):choice+1;
        if(r==8&&(e&J_A)){f=v=*roll=0;}
        if(e&(J_LEFT|J_RIGHT)){
            d=e&J_LEFT?-1:1;
            if(!r)f^=1;
            else if(r==1)*roll=(*roll+d)&3;
            else if(r==2){
                shape=(shape+3+d)%3;
                f=(f&249)|(shape<<1);
                if(shape&&!*roll)*roll=2;
            }else if(r==3)f=(f&231)|(((walk+3+d)%3)<<3);
            else if(r==4)v=v?0:0x6f;
            else if(r<=6){
                if(!v)v=0x6f;
                a=(r==5?v>>4:v&15)+d;
                if(a>0&&a<16)v=r==5?(v&15)|(a<<4):(v&240)|a;
            }else if(r==7)f=(f&31)|((((f>>5)+6+d)%6)<<5);
        }
        PEN_FLAGS(c)=f;PEN_RAMP(c)=v;return;
    }
    if(op==53){
        memset(attributes+40,0,320);
        memset(attributes+40,9,20);
        for(i=0;i<8;i++)memset(attributes+95+20*i,3,4);
        memset(attributes+80+20*r,9,20);
        memset(attributes+280,c==3?1:c==2?5:2+c,20);
        memset(attributes+320,8,40);return;
    }
    memset(screen+40,0,320);
    text(1,2,"NOTE BRUSH");text(14,2,c==3?"DRUMS":c==2?"BASS":c?"PU2":"PU1");
    for(i=c==3?1:0;i<9;i++)text(2,4+i,labels[i]);
    text(0,r+4,">");
    if(c!=3)text(15,4,f&1?"ON":"OFF");
    text(15,5,"X");tile(16,5,17+*roll);
    text(15,6,dirs[shape]);text(15,7,dirs[walk]);
    text(15,8,v?"RAMP":"KEEP");
    if(v){number(15,9,v>>4);number(15,10,v&15);}
    else{text(15,9,"--");text(15,10,"--");}
    number(15,11,f>>5);
    text(1,14,hints[r]);
    text(0,16,PAD_UD ":ROW  " PAD_LR ":ADJUST");
    text(0,17,r==8?"A:RESET  B:TOOLS":"A:PIANO  B:TOOLS");
}
