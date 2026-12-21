#pragma bank 24
#include "studio.h"
#include "bass.h"
#include "detail.h"
#define UI (EX+0x1ea0)
#define POINTS UI[0]
#define TARGET UI[1]
#define DEP UI[2]
#define RATE UI[3]
#define SHAPE UI[4]
#define ROW UI[5]
#define POS UI[6]
#define PIN UI[7]
#define CURVE UI[8]
#define LANE_ID UI[9]
#define TRACK_ID UI[10]
static uint8_t level_at(uint8_t x){
    uint8_t t=TRACK_ID,v;
    PRO_BANK(4);v=MIX->pat[pattern].automation[t][x]&31;PRO_BANK(3);
    return v&&v<=16?v-1:15;
}
static void put(uint8_t x,uint8_t v){
    uint8_t t=TRACK_ID,*a=MIX->pat[pattern].automation[t]+x;
    PRO_BANK(4);*a=(*a&224)|(v+1);PRO_BANK(3);
}
static uint8_t shape_at(uint8_t x){
    uint8_t phase=(x<<(RATE&3))&15;
    if(TARGET<2)phase=(x*(RATE+1))&15;
    if(TARGET>=2&&SHAPE){
        static const uint8_t sine[16]={8,10,13,14,15,14,13,10,7,5,2,1,0,1,2,5};
        static const uint8_t hold[8]={4,13,7,15,2,10,0,9};
        if(SHAPE==3)return sine[phase];
        if(SHAPE==4)return 15-phase;
        if(SHAPE==5)return hold[phase>>1];
        return SHAPE==1?(phase<8?15:0):phase;
    }
    return phase<8?phase*2:30-phase*2;
}
static void commit_lfo(void){
    uint8_t t=TRACK_ID,k=LANE_ID,v,x,*m=MIX->mod[t],depth=DEP,rate=RATE,target=TARGET;
    remember_change();
    if(target<2){
        PRO_BANK(4);
        if(!target)m[0]=(m[0]&248)|depth;
        else m[0]=(m[0]&15)|(depth<<5);
        m[1]=(m[1]&248)|rate;PRO_BANK(3);
    }else for(x=0;x<16;x++){
        v=shape_at(x);
        if(target==2)put(x,15-((15-v)*depth+3)/7);
        else{
            uint8_t *a=MIX->pat[pattern].velocity[k+3]+x;
            PRO_BANK(4);*a=(*a&63)|(v<depth?64:v>15-depth?128:192);PRO_BANK(3);
        }
    }
    mark_changed();UI[11]=1;
}
// Render and commit the same quantized curve. Only the two endpoints
// are live until Join, so unpinning leaves intermediate values untouched.
static void interpolate(uint8_t *levels){
    uint8_t a=PIN,b=POS,x,tmp,len,u;
    int16_t delta;
    if(a>=16)return;
    if(a>b){tmp=a;a=b;b=tmp;}
    len=b-a;delta=(int16_t)levels[b]-levels[a];
    for(x=a+1;x<b;x++){
        u=((x-a)*32+len/2)/len;
        if(CURVE==1)u=u*u/32;
        if(CURVE==2)u=32-(32-u)*(32-u)/32;
        levels[x]=levels[a]+(delta*u+(delta<0?-16:16))/32;
    }
}
static void join_points(void){
    uint8_t a=PIN,b=POS,x,tmp,levels[16];
    if(a==16){PIN=b;return;}
    if(a>b){tmp=a;a=b;b=tmp;}
    if(b>a+1){
        levels[a]=level_at(a);levels[b]=level_at(b);
        interpolate(levels);
        remember_change();
        for(x=a+1;x<b;x++)put(x,levels[x]);
        mark_changed();
    }
    PIN=16;
}
// Six tile rows, one tile column per step. Draw directly in the existing
// waveform workspace and upload once per edit, never on a playback tick.
static void dot(uint8_t x,uint8_t y,uint8_t ink){
    uint8_t *p=wave_plot+((uint16_t)(y>>3)<<8)+((uint16_t)(x&248)<<1)+((y&7)<<1);
    uint8_t bit=128>>(x&7);
    if(ink&1)p[0]|=bit;else p[0]&=~bit;
    if(ink&2)p[1]|=bit;else p[1]&=~bit;
}
static void graph(void){
    uint8_t x,i,y,j,v,last,step,origin,wide,levels[16],*p;
    const uint8_t heights[]={44,41,39,36,33,30,28,25,22,19,17,14,11,8,6,3};
    for(x=0;x<16;x++){
        if(POINTS)levels[x]=level_at(x);
        else{
            v=shape_at(x);
            if(TARGET==3)levels[x]=v<DEP?15:v>15-DEP?0:8;
            else if(TARGET==2)levels[x]=15-((15-v)*DEP+3)/7;
            else levels[x]=8+((int16_t)v-7)*DEP/8;
        }
    }
    if(POINTS)interpolate(levels);
    memset(wave_plot,0,1536);
    for(j=0;j<6;j++){
        p=wave_plot+((uint16_t)j<<8);
        for(i=0;i<16;i++,p+=16){
            p[0]=0x88;
            p[8]=0x80;
            if(!(i&3))p[4]=p[12]=0x80;
            if(POINTS&&i==POS)p[2]=p[6]=p[10]=p[14]=0x08;
        }
    }
    last=heights[levels[0]];
    for(i=0;i<16;i++){
        y=heights[levels[i]];origin=last;
        for(j=1;j<=8;j++){
            x=i*8+j-4;
            if(x>127)continue;
            if(!i||(!POINTS&&(TARGET==3||(TARGET>=2&&(SHAPE==1||SHAPE==5)))))step=j<4?last:y;
            else step=(origin*(8-j)+y*j+4)>>3;
            while(last!=step){
                dot(x,last,3);
                if(last<step)last++;else last--;
            }
            dot(x,step,3);dot(x,step+1,2);
        }
    }
    for(x=125;x<128;x++)dot(x,last,3);
    if(!POINTS)return;
    for(i=0;i<16;i++){
        wide=i==POS||i==PIN?3:1;
        x=i*8+4;y=heights[levels[i]];
        for(j=0;j<=2*wide;j++)for(v=0;v<=2*wide;v++){
            uint8_t edge=!j||!v||j==2*wide||v==2*wide;
            dot(x+j-wide,y+v-wide,edge||(i==POS&&j>=2&&v>=2&&j<=4&&v<=4)?3:0);
        }
    }
}
// The menu lives in the same transient workspace as the curve editor.
// Keep its selection independent from the Instrument and LFO cursors.
#define MENU_ROW UI[12]
#define VIA_MENU UI[13]
#define RESET_DONE UI[14]
#define STEP_CURSOR UI[15]
static void menu_input(void){
    uint8_t e=proedges,i,changed=0,t=TRACK_ID;
    if(!e)return;
    dirty=1;RESET_DONE=0;
    if(e&J_B){
        b_used=1;
        if(POINTS==3)POINTS=2;else nav=5;
        return;
    }
    if(e&J_START){transport();return;}
    if(POINTS==3){
        if(!(e&J_A))return;
        for(i=0;i<16;++i)if(level_at(i)!=15)changed=1;
        if(changed){
            uint8_t *a=MIX->pat[pattern].automation[t];
            remember_change();PRO_BANK(4);
            for(i=0;i<16;++i)a[i]&=224;
            PRO_BANK(3);mark_changed();
        }
        RESET_DONE=1;POINTS=2;return;
    }
    if(e&J_UP)MENU_ROW=(MENU_ROW+3)&3;
    if(e&J_DOWN)MENU_ROW=(MENU_ROW+1)&3;
    if(!(e&(J_A|J_RIGHT)))return;
    if(!MENU_ROW){POINTS=1;PIN=16;return;}
    if(MENU_ROW==1){
        STEP_CURSOR=cursor;
        nav=0;studio=1;tab=9;staff=t;focus=gesture=0;selected=253;
    }else if(MENU_ROW==2)POINTS=0;
    else if(e&J_A)POINTS=3;
}
static void menu_draw(uint8_t color){
    static const char * const items[]={"VOLUME CURVE","STEP EDITOR","LFO","RESET"};
    static const char * const hints[]={"JOIN TWO POINTS","EDIT EACH STEP","MODULATE A SOUND","CLEAR VOLUME ONLY"};
    static const char * const channels[]={"HARMONY","MELODY","BASS","DRUMS"};
    uint8_t i,x,y,v,t=TRACK_ID,c=t==3?4:t==2?5:2+t;
    if(color){
        memset(attributes+20,0,340);memset(attributes+20,8,20);
        memset(attributes+40,c,20);memset(attributes+62,c,16);
        memset(attributes+82,c,16);
        if(POINTS==3)memset(attributes+140,1,20);
        else{
            for(i=0;i<4;i++)attributes[137+i*40]=3;
            memset(attributes+121+40*MENU_ROW,9,18);
        }
        memset(attributes+280,RESET_DONE?2:3,20);memset(attributes+300,8,60);
        return;
    }
    memset(screen+20,0,340);
    text(1,1,"AUTOMATION");text(14,1,"PAT");number(17,1,pattern+1);
    text(1,2,channels[t]);text(12,2,"VOLUME");
    memset(wave_plot,0,512);
    for(x=0;x<16;x++){
        v=level_at(x);
        for(y=0;y<16;y++){
            uint8_t *p=wave_plot+((uint16_t)(y>>3)<<8)+x*16+2*(y&7);
            p[0]=y==15-v?126:y==7||y==15?66:0;
            if(y>=15-v)p[1]=126;
        }
        tile(x+2,3,128+x);tile(x+2,4,144+x);
    }
    set_bkg_data(128,32,wave_plot);
    if(POINTS==3){
        text(3,7,"RESET VOLUME?");
        text(2,9,"THIS PATTERN ONLY");text(2,11,"KEEP NOTES AND FX");
        text(1,15,"A:RESET VOLUME");text(1,16,"B:CANCEL");text(1,17,"START:PLAY");
        return;
    }
    for(i=0;i<4;i++){
        y=6+i*2;text(3,y,items[i]);tile(17,y,30);
        if(i==MENU_ROW)tile(1,y,30);
    }
    text(1,14,RESET_DONE?"VOLUME RESET":hints[MENU_ROW]);
    text(1,15,PAD_UD ":CHOOSE  A:OPEN");
    text(1,16,"B:BACK  START:PLAY");
}
static void window_hint(uint8_t update){
    static const char * const hints[]={
        "START WITH A SOUND","CHOOSE A PRESET","EDIT NOTES AND FX",
        "ARRANGE YOUR SONG","LEVELS AND PAN","SAVE OR OPEN",
        "METERS AND SCOPE","GUIDE AND THEME","VIEW ALL CONTROLS"};
    memset(screen+260,0,20);text(1,13,hints[icon]);
    if(update)set_bkg_tiles(0,13,20,1,screen+260);
}
static void controls(void){
    uint8_t e=proedges,v,t=TRACK_ID,d=e&J_LEFT?255:1;
    if(!e)return;dirty=1;UI[11]=0;
    if(e&J_B){
        b_used=1;
        if(POINTS&&PIN<16){PIN=16;return;}
        if(VIA_MENU){POINTS=2;return;}
        nav=5;return;
    }
    if(e&J_START){transport();return;}
    if(POINTS){
        if(e&J_SELECT)CURVE=(CURVE+1)%3;
        if(e&J_A)join_points();
        if(e&(J_LEFT|J_RIGHT))POS=(POS+d)&15;
        if(e&(J_UP|J_DOWN)){
            v=level_at(POS);
            if(e&J_UP?v<15:v>0){remember_change();put(POS,e&J_UP?v+1:v-1);mark_changed();}
        }
    }else{
        if(e&J_A){commit_lfo();return;}
        if(e&J_UP)ROW=(ROW+3)&3;
        if(e&J_DOWN)ROW=(ROW+1)&3;
        if(!(e&(J_LEFT|J_RIGHT)))return;
        if(!ROW){
            do{
                TARGET=(TARGET+d)&3;
            }while((TARGET==3&&!LANE_ID)||(TARGET<2&&(t==3||(t==2?(TARGET==1||(project.inst[2].wave>=3&&project.inst[2].wave<=8)):project.inst[t].wave||(!t&&PU_LOCK)))));
            RATE&=3;
        }else if(ROW==1)DEP=(DEP+d)&7;
        else if(ROW==2)RATE=(RATE+d)&(TARGET<2?7:3);
        else if(TARGET>=2)SHAPE=(SHAPE+(d==1?1:5))%6;
    }
}
static const char * const names[]={"PITCH","DUTY","VOLUME","PAN"};
static const char * const forms[]={"TRIANGLE","SQUARE","SAW","SINE","SAW DOWN","S+H"};
static const char * const curves[]={"LINEAR","EASE IN","EASE OUT"};
static void draw(uint8_t color){
    uint8_t x,y,v;
    if(color){
        memset(attributes+20,0,340);memset(attributes+20,8,20);
        memset(attributes+280,8,80);
        if(!POINTS)memset(attributes+200+20*ROW,9,20);
        memset(attributes+40,3,20);
        for(x=0;x<16;x++)for(y=3;y<=9;y++)attributes[y*20+x+2]=POINTS&&x==POS?1:POINTS&&x==PIN?0:TRACK_ID==3?4:TRACK_ID==2?5:TRACK_ID+2;
        if(POINTS){memset(attributes+206,1,2);memset(attributes+215,3,2);memset(attributes+241,2,8);}

        return;
    }
    memset(screen+20,0,340);
    text(1,1,POINTS?"VOLUME CURVE":"LFO");text(14,1,"PAT");number(17,1,pattern+1);
    graph();set_bkg_data(128,96,wave_plot);
    for(y=3,v=128;y<9;y++)for(x=2;x<18;x++)tile(x,y,v++);
    if(POINTS){
        text(1,2,TRACK_ID==3?"DRUMS":TRACK_ID==2?"BASS":TRACK_ID?"MELODY":"HARMONY");
        text(10,2,PIN<16?"PREVIEW":"16 STEPS");
        tile(2+POS,9,30);if(PIN<16&&POS!=PIN)tile(2+PIN,9,27);
    }
    if(POINTS){
        text(1,10,"STEP");number(6,10,POS+1);text(10,10,"VOL");number(15,10,level_at(POS));
        text(1,12,curves[CURVE]);if(PIN<16){text(11,12,"FROM");number(16,12,PIN+1);}
        text(0,14,PAD_LR ":STEP " PAD_UD ":VALUE");text(0,15,PIN<16?"A:JOIN B:UNPIN":"A:PIN B:BACK");
        text(0,16,"SEL:CURVE START:PLAY");text(0,17,PIN<16?"JOIN WRITES CURVE":"PIN TWO ENDPOINTS");
    }else{
        text(1,2,UI[11]?"APPLIED":TARGET<2?"SYNTH / SHARED RATE":"WRITE 16 STEPS");
        text(2,10,"TARGET");text(2,11,"DEPTH");text(2,12,"RATE");text(2,13,"SHAPE");
        tile(0,10+ROW,30);text(10,10,names[TARGET]);number(10,11,DEP);number(10,12,TARGET<2?RATE+1:1<<RATE);
        text(10,13,forms[TARGET<2?0:SHAPE]);
        text(0,14,PAD_UD ":ROW " PAD_LR ":SET");text(0,15,"A:APPLY START:PLAY");text(0,16,"B:BACK");
        text(0,17,TARGET<2?"TRIANGLE LOCKED":"CYCLES / 16 STEPS");
    }
}
extern uint8_t rack_plus;
static void browser_guide(void){
    static const char * const messages[]={"","BANK FULL","FAVORITE SAVED","FAVORITE CLEARED","FAVORITE RECALLED","NO FAVORITE YET","PREVIEW","SOUND LOADED"};
    uint8_t c=propmode;
    if(proarg)text(0,16,messages[proarg]);
    else text(0,16,rack_plus?"A:ADD   HOLD A:FAV":c==9?"A:EDIT  HOLD A:FAV":page==7||drum_piano?"A:SWAP  HOLD A:FAV":c<=3?"A:EDIT  HOLD A:FAV":"A:LOAD  HOLD A:FAV");
    text(0,17,proarg==1?PAD_LR ":BANK      B:BACK":c>=3?"A+" PAD_UP ":FAV SEL:LIBRARY":"A+START:TEST  B:BACK");
}
extern uint8_t phrase_count,drums_clipboard;
static void tool_panel(void){
    uint8_t x,y;for(y=3;y<=15;++y)for(x=1;x<19;++x)tile(x,y,0);
    text(1,3,"+----------------+");text(1,15,"+----------------+");for(y=4;y<15;++y){text(1,y,"|");text(18,y,"|");}
}

static const char * const tool_names[13]={"UNDO","REDO","SELECT + COPY","COPY ROW","PASTE HERE","MOVE RANGE","COPY PATTERN","PASTE PATTERN","DUPLICATE PAT","NAME SONG","BEAT FX","COPY DRUMS","PASTE DRUMS"};
static void draw_tools(void){
    uint8_t i,n,first=(tool_choice/6)*6;tool_panel();
    for(i=0;i<6;++i){n=first+i;if(n>=13)break;if(n==tool_choice)text(2,4+i*2,">");text(3,4+i*2,tool_names[n]);}
    text(0,16,"A:CHOOSE B:CANCEL");
    if(page==1){text(0,17,EX[0x1f49]==1?PAD_LR ":ZOOM 08  PAUSED":PAD_LR ":ZOOM 16  PAUSED");return;}
    if((tool_choice==4&&!phrase_count)||(tool_choice==12&&!drums_clipboard))text(0,17,"COPY FIRST");
    else if(phrase_count&&tool_choice<=4){text(0,17,"CLIP");number(5,17,phrase_count);text(8,17,"STEPS");}
    else text(0,17,PAD_UD ":EDIT TOOLS");
}
void polish(uint8_t op){
    if(op==34){tool_panel();return;}
    if(op==33){draw_tools();return;}
    if(op==30){browser_guide();return;}
    if(op==31||op==32){window_hint(op==32);return;}
    if(op==25){cursor=STEP_CURSOR;POINTS=2;return;}
    if(op>=22&&POINTS>=2){
        if(op==22)menu_input();else menu_draw(op==24);
        return;
    }
    if(op<=21){
        memset(UI,0,16);VIA_MENU=op==19;POINTS=VIA_MENU?2:op==21;TARGET=2;DEP=4;POS=cursor&15;PIN=16;
        LANE_ID=drum_piano?drum_kind:page==7?rack_row+(track==2?0:6):0;
        TRACK_ID=LANE_ID?3:track;
    }else if(op==22)controls();else draw(op==24);
}
