#pragma bank 24
#include "studio.h"
extern uint8_t bank38;
#include "bass.h"
#define PULSE_ACCESS
#define PULSE_WRITE
#include "smp_save.h"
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
    static const uint8_t mask[]={128,64,32,16,8,4,2,1};
    uint8_t bit=mask[x&7];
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
    if(playing)run(1,0);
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
        if(playing)run(1,0);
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
        if(playing&&!(i&1))run(1,0);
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
    text(1,1,"AUTOMATION");text(14,1,"PAT");number(17,1,pattern+1+8*bank38);
    text(1,2,channels[t]);text(12,2,"VOLUME");
    memset(wave_plot,0,512);
    for(x=0;x<16;x++){
        if(playing&&!(x&3))run(1,0);
        v=level_at(x);
        for(y=0;y<16;y++){
            uint8_t *p=wave_plot+((uint16_t)(y>>3)<<8)+x*16+2*(y&7);
            p[0]=y==15-v?126:y==7||y==15?66:0;
            if(y>=15-v)p[1]=126;
        }
        tile(x+2,3,128+x);tile(x+2,4,144+x);
    }
    if(playing)run(1,0);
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
    text(1,16,"B:BACK");text(1,17,"START:PLAY");
}
static void window_hint(uint8_t update){
    static const char * const hints[]={
        "NOTES AND SOUNDS","A:LOAD HOLD A:FAV","EDIT NOTES AND FX",
        "ARRANGE YOUR SONG","LEVELS AND PAN","SAVE OR OPEN",
        "METERS AND SCOPE","GUIDE AND THEME",PAD_DOWN " FIRST BEAT GUIDE"};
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
            }while((TARGET==3&&!LANE_ID)||(TARGET<2&&(t==3||(t==2?(TARGET==1||(project.inst[2].wave>=3&&project.inst[2].wave<=8)):project.inst[t].wave||(TAKEN(t))))));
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
    text(1,1,POINTS?"VOLUME CURVE":"LFO");text(14,1,"PAT");number(17,1,pattern+1+8*bank38);
    graph();
    for(x=0;x<96;x+=16){
        if(playing)run(1,0);
        set_bkg_data(128+x,16,wave_plot+16u*x);
    }
    if(playing)run(1,0);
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
    if(c<=3&&!drum_piano&&page!=7&&(!PU_LOCK||c==1-BPU)){
        if(!proarg)text(0,16,"A:EDIT A+" PAD_LEFT ":LOAD");
        text(0,17,"A+" PAD_RIGHT "PAT A+" PAD_DOWN "ALL B:BACK");return;
    }
    text(0,17,proarg==1?PAD_LR ":BANK      B:BACK":c>=3?"A+" PAD_UP ":FAV SEL:LIBRARY":"A+START:TEST  B:BACK");
}
extern uint8_t phrase_count,drums_clipboard;
static void tool_panel(void){
    uint8_t x,y;for(y=3;y<=15;++y)for(x=1;x<19;++x)tile(x,y,0);
    text(1,3,"+----------------+");text(1,15,"+----------------+");for(y=4;y<15;++y){text(1,y,"|");text(18,y,"|");}
}

static void draw_tools(void){
    uint8_t act=tool_choice;
    run(22,140);
    text(0,16,"A:CHOOSE B:CANCEL");
    if(page==1){text(0,17,EX[0x1f49]==1?PAD_LR ":ZOOM 08 SEL:BRUSH":PAD_LR ":ZOOM 16 SEL:BRUSH");return;}
    if((act==4&&!phrase_count)||(act==12&&!drums_clipboard))text(0,17,"COPY FIRST");
    else if(phrase_count&&act<=4){text(0,17,"CLIP");number(5,17,phrase_count);text(8,17,"STEPS");}
    else text(0,17,PAD_UD ":EDIT TOOLS");
}
// Pattern-local instrument choices. Only the unused high three bits of
// Harmony volume automation bytes 0..5 are used. Zero inherits the channel.
#define PATCH_CH EX[0x1f3c]
#define PATCH_ROW EX[0x1f3d]
static uint8_t patch_id(uint8_t p,uint8_t ch){
    uint8_t v,*a;
    if(p>=8||ch>=3||(PU_LOCK&&ch!=1-BPU))return 0;
    a=MIX->pat[p].automation[0]+2*ch;
    PRO_BANK(4);v=(a[0]>>5)|((a[1]>>5)<<3);PRO_BANK(3);
    return v>(ch==2?38:19)?0:v;
}
static const char *arrangement_label(uint8_t ch){
    static const char * const labels[]={"KEY","PLK","BAS","DRM"};
    if(ch==2&&run(25,216)==36)return "VOX";
    if(ch<3){
        uint8_t id;
        id=patch_id(pattern,ch);
        if(id)return ch==2?"BAS":id==13||id==14?"KIK":id==15||id==16?"SNR":id==6||id>16?"BAS":labels[ch];
    }
    if(ch<2&&!project.inst[ch].wave&&(!TAKEN(ch))){
        uint8_t hit;
        PRO_BANK(4);hit=MIX->level[ch]>>4;PRO_BANK(3);
        if(hit&&hit<=8)return hit<3?"KIK":hit<5?"SNR":"BAS";
    }
    if(ch==2&&project.inst[2].wave==3){
        uint8_t slices;
        PRO_BANK(4);slices=EX[2178]&112;PRO_BANK(3);
        if(slices)return slices==80?"VOX":"SMP";
    }
    return labels[ch];
}
static const char *patch_name(uint8_t ch,uint8_t id){
    static const char *const pulse[]={"GLOBAL","SOFT KEYS","LEAD","PLUCK","SQUARE","BELL","BASS","SHORT","ORGAN",
        "SOFT PAD","GLASS","BRASS","STAB","KICK DEEP","KICK HARD","SNARE TAP","SNARE ZAP","BASS SUB","BASS BITE","BASS PLUCK"};
    static const char *const low[]={"GLOBAL","808","REESE","SAW","TRIANGLE","SQUARE","SINE","DEEP SUB","ROUND","SOFT SQ",
        "PULSE 25","PULSE 12","PWM","OCTAVE","FIFTH","HOLLOW","ACID","GROWL","RUBBER","METAL","FM BASS","FOLDED","STAIRS","BIT CRUSH","ORGAN","GRIT","DRAW WAVE"};
    if(ch!=2)return pulse[id];
    return low[id>13?id-12:id?1:0];
}
static void patch_input(void){
    uint8_t ch=PATCH_CH,n=ch==2?39:20,e=proedges,v=PATCH_ROW,*a;
    proarg=0;
    if(!e)return;
    dirty=1;
    if(e&J_B){proarg=b_used=1;return;}
    if(e&J_START){transport();return;}
    if(e&J_UP)v=(v+n-1)%n;
    if(e&J_DOWN)v=(v+1)%n;
    if(e&J_LEFT)v=v<5?0:v-5;
    if(e&J_RIGHT)v=v+5>=n?n-1:v+5;
    PATCH_ROW=v;
    if(e&J_A){
        if(patch_id(pattern,ch)!=v){
            remember_change();
            a=MIX->pat[pattern].automation[0]+2*ch;
            PRO_BANK(4);a[0]=(a[0]&31)|(v<<5);a[1]=(a[1]&31)|((v>>3)<<5);PRO_BANK(3);
            mark_changed();
        }
        proarg=1;
    }
}
static void patch_draw(uint8_t color){
    uint8_t ch=PATCH_CH,v=PATCH_ROW,max=ch==2?38:19;
    uint8_t i,x,first=v>2?v-2:0,active=patch_id(pattern,ch);
    if(first>max-4)first=max-4;
    if(color){
        memset(attributes+40,0,320);memset(attributes+40,9,20);
        memset(attributes+60,ch==2?5:ch+2,20);
        memset(attributes+100+40*(v-first),9,19);memset(attributes+300,8,60);
        return;
    }
    memset(screen+40,0,320);text(1,2,"PAT SOUND");text(15,2,"P");number(16,2,pattern+1+8*bank38);
    text(1,3,ch==2?"BASS":ch?"PU2":"PU1");text(7,3,"ONLY THIS PAT");
    for(i=0;i<5;i++){
        x=first+i;
        if(x==v)text(0,5+i*2,">");
        if(x==active)tile(2,5+i*2,7);
        text(4,5+i*2,patch_name(ch,x));
        if(ch==2&&x&&x<=13)number(8,5+i*2,x);
    }
    text(0,15,PAD_UD ":PICK " PAD_LR ":PAGE");
    text(0,16,"A:SET   B:BACK");
    text(0,17,"GLOBAL:USE CHANNEL");
}
// Install only around the note trigger. The envelope captures its settings
// before restoring the shared patch. A save never serializes a transient voice.
static void patch_trigger(uint8_t ch,uint8_t p,uint8_t x){
    static const uint8_t patches[][6]={
      {0,0,0,0,0,0},{1,0,0,0,0,0},{1,0,0,0,0,0},{2,0,0,0,0,0},
      {2,0,0,0,0,0},{2,8,0,4,12,4},{3,0,0,0,0,0},{2,0,0,0,0,0},
      {2,0,8,8,11,12},{0,0,0,9,2,7},{3,0,3,5,12,4},{1,0,0,3,0,1},
      {2,1,0,9,0,2},{1,2,0,5,0,1},{0,3,0,4,0,1},{3,4,0,6,0,2},
      {2,5,0,4,12,4},{0,6,0,6,8,2},{1,7,0,7,2,1}};
    uint8_t id=p==255?x:patch_id(p,ch),level,sample=project.song[8],old[5],*a=MIX->adsr[ch];
    Instrument *in=project.inst+ch,base;
    if(ch<2&&p<8&&x<16){
        uint8_t pick=pulse_get(p,ch,x);
        if(!playing&&!project.notes[p][ch][x]&&PU_PAINT(ch)<=19)pick=PU_PAINT(ch);
        if(pick)id=pick;
    }
    BEND_TIME(ch)=clock_read();BEND_TARGET(ch)=0;
    if(ch==2&&in->wave==3&&p<8){
        uint8_t lock;
        PRO_BANK(4);lock=EX[2178]&112;PRO_BANK(3);
        if(lock==80)id=0;
        if(lock==64&&x<16){
            PRO_BANK(2);lock=SML_ACTIVE[p*8+(x>>1)];PRO_BANK(3);
            lock=x&1?lock>>4:lock&15;
            if(lock&&lock<=13)id=lock;
        }
    }
    if(!id){trigger(ch,arpnote[ch]);return;}
    base=*in;
    PRO_BANK(4);level=MIX->level[ch];
    if(ch<2){
        const uint8_t *r=patches[id-1];
        memcpy(old,a,5);in->wave=0;in->duty=r[0];in->decay=id==1?5:id==3?2:id==5||id==7?1:0;
        MIX->level[ch]=(level&15)|(r[1]<<4);
        a[0]=id>8||id==6;
        memcpy(a+1,r+2,4);
    }else{
        MIX->level[ch]=level&207;
        if(id<=13){in->wave=3;project.song[8]=id-1;}
        else in->wave=id==14?31:id==15?1:id==16?0:id==17?2:id==38?9:id-8;
    }
    PRO_BANK(3);trigger(ch,arpnote[ch]);
    *in=base;project.song[8]=sample;
    PRO_BANK(4);MIX->level[ch]=level;if(ch<2)memcpy(a,old,5);PRO_BANK(3);
}

static void rack_names(void){
    uint8_t i,y;
            for(i=0;i<2;i++){
                uint8_t hit;
                PRO_BANK(4);hit=MIX->level[i]>>4;PRO_BANK(3);
                if(hit&&hit<=8&&!project.inst[i].wave){
                    y=4+i*3;
                    text(2,y,hit<3?"KICK   ":hit<5?"SNARE  ":"BASS   ");
                    text(10,y,hit==1?"DEEP  ":hit==2?"HARD  ":hit==3?"TAP   ":hit==4?"ZAP   ":hit==5?"SUB   ":hit==6?"BITE  ":hit==7?"PLUCK ":"CLASSIC");
                }
            }
            if(project.inst[2].wave==3){
                uint8_t chops;
                PRO_BANK(4);chops=EX[2178]&112;PRO_BANK(3);
                if(chops==80){text(2,10, "SPEECH ");text(10,10,"36 UNITS ");}
                else{chops=(chops&48)>>2;
                if(!chops&&run(25,0)){
                    text(2,10,"SAMPLER");text(10,10,"MELO   ");number(15,10,project.song[8]+1);
                }
                if(chops){text(2,10,"SAMPLER");text(10,10,"CHOPS    ");number(16,10,chops);}}
            }

    for(i=0;i<3;i++){
        uint8_t id=patch_id(pattern,i);
        if(!id||(i==2&&project.inst[2].wave==3&&run(25,216)==36))continue;
        y=4+i*3;
        memset(screen+20*y+2,0,17);
        text(2,y,i==2?"BASS":id==13||id==14?"KICK":id==15||id==16?"SNARE":id==6||id>16?"BASS":i?"MELODY":"HARMONY");
        tile(9,y,10);
        text(10,y,patch_name(i,id));
        if(i==2&&id<=13)number(14,y,id);
    }
}
// Palette 4 is percussion, 5 is bass. Pulse note overrides follow the
// attack through sustains, both zoom halves and the live playhead.
static uint8_t pulse_ink(uint8_t t,uint8_t id){
    if(id==6||id>=17)return 5;
    if(id>=13)return 4;
    return t+2;
}
static uint8_t base_ink(uint8_t t,uint8_t p){
    uint8_t v=patch_id(p,t);
    if(v)return pulse_ink(t,v);
    if(project.inst[t].wave)return 4;
    PRO_BANK(4);v=MIX->level[t]>>4;PRO_BANK(3);
    return v>=5&&v<=8?5:v&&v<5?4:t+2;
}
static void pulse_colors(uint8_t op){
    uint8_t t=track,x,i,h,n,j,base,c,z,start,len,id,p;
    uint16_t pos;
    if(op==66){
        if(t>=2)return;
        id=pulse_get(pattern,t,cursor);c=id?pulse_ink(t,id):base_ink(t,pattern);
        memset(attributes+44,c,3);memset(attributes+60,c,120);
        if(choice==11)memset(attributes+308,c+8,10);
        return;
    }
    if(op==67){
        if(staff<2){
            c=base_ink(staff,pattern);memset(attributes+41,c,3);
            memset(attributes+60,c,120);
        }
        return;
    }
    if(op==65||op==69){
        for(t=0;t<2;t++){
            if(TAKEN(t))continue;
            p=op==69?source_pat(t):pattern;
            if(p>=8)continue;
            base=base_ink(t,p);pos=80+60*t;
            if(op==65){
                memset(attributes+pos+1,8+base,9);
                if(track==t)memset(attributes+pos+10,8+base,10);
                memset(attributes+pos+20,base,3);
            }
            // Read the packed lane once. Decode with SRAM bank 3 restored.
            {
                uint8_t packed[10],*notes=project.notes[p][t],*ink=attributes+pos+23;
                PRO_BANK(1);memcpy(packed,PU_DATA+20*p+10*t,10);PRO_BANK(3);
                for(x=0;x<16;x++){
                    if(!notes[x]||(zone&&track==t&&cursor==x))continue;
                    id=packed[x>>1];id=(x&1)?id>>4:id&15;
                    if(packed[8+(x>>3)]&(1u<<(x&7)))id+=16;
                    ink[x]=id&&id<=19?pulse_ink(t,id):base;
                }
            }
        }
        return;
    }
    p=op==68?source_pat(t):pattern;if(p>=8||t>=2)return;
    base=base_ink(t,p);z=op!=68&&!playing&&EX[0x1f49]==1;
    start=z?cursor&8:0;
    for(h=0;h<16;h++){
        n=project.notes[p][t][h];if(!n)continue;
        id=pulse_get(p,t,h);c=id?pulse_ink(t,id):base;
        len=project.lengths[p][t][h];
        if(op!=68&&cursor>=h&&cursor<h+len)memset(attributes+40,c,4);
        if(n<floor_note||n>=floor_note+12)continue;
        for(x=h;x<h+len&&x<(z?start+8:16);x++){
            if(x!=h&&project.notes[p][t][x])break;
            if(x<start)continue;
            pos=(15+floor_note-n)*20u+4+(z?2*(x-start):x);
            for(j=0;j<=z;j++,pos++){
                i=screen[pos];
                if(attributes[pos]!=1&&(i==103||i==107||(i>=130&&i<=132)||(i>=160&&i<=164)||(i>=171&&i<=174)))attributes[pos]=c;
            }
        }
    }
}
void polish(uint8_t op){
    if(op==73){
        uint8_t c=base_ink(track,pattern);
        if(zone){uint8_t id=pulse_get(pattern,track,cursor);if(id)c=pulse_ink(track,id);}
        proarg=c;return;
    }
    if(op==70){
        uint8_t v=proarg;
        text(4,6,v?patch_name(track,v):"CHANNEL");
        if(track==2&&v&&v<=13)number(8,6,v);
        return;
    }
    if(op==71||op==72){
        uint8_t ch=op==71?track:2,old=arpnote[ch],v=proarg;
        if(!playing){
            silence();
            arpnote[ch]=op==72?v:ch==2?25:37;
            patch_trigger(ch,op==72?pattern:255,op==72?cursor:v);
            arpnote[ch]=old;preview_time=clock_read();
        }
        return;
    }
    if(op>=64&&op<=69){pulse_colors(op);return;}
    if(op==60||op==61||op==62||op==63){
        uint8_t x=cursor,id,old=arpnote[track],pitch=proarg;
        if(op==61||op==63){
            while(x&&!project.notes[pattern][track][x])--x;
            if(cursor>=x+project.lengths[pattern][track][x])x=cursor;
        }
        id=pulse_get(pattern,track,x);
        if(op==63){
            if(id){text(0,2,"I");number(1,2,id);tile(3,2,0);}else if(!project.notes[pattern][track][x])run(26,16);
            return;
        }
        if(op==62){
            text(2,15,"SOUND");text(8,15,id?patch_name(track,id):"AUTO");
            return;
        }
        if(op==60){
            if(!project.notes[pattern][track][cursor])return;
            if(proedges&(J_LEFT|J_RIGHT)){
                id=(id+(proedges&J_RIGHT?1:19))%20;
                remember_change();pulse_put(pattern,track,cursor,id);PU_PAINT(track)=id;mark_changed();
            }
            pitch=project.notes[pattern][track][cursor];
        }
        if(!playing&&pitch){
            silence();arpnote[track]=pitch;patch_trigger(track,pattern,x);
            arpnote[track]=old;preview_time=clock_read();
        }
        return;
    }
    if(op>=40&&op<=42){
        uint8_t x=play_step;
        if(play_pattern<8&&(op==42?(project.chain[play_pattern][1]&8):(project.mode[play_pattern]&64)))x>>=1;
        patch_trigger(op-40,play_pattern,x);return;
    }
    // REC has already quantized the destination, including half-speed tracks.
    if(op>=44&&op<60){
        if(track<2&&proarg<8&&!project.notes[proarg][track][op-44]&&PU_PAINT(track)<=19)
            pulse_put(proarg,track,op-44,PU_PAINT(track));
        patch_trigger(track,proarg,op-44);return;
    }
    if(op==36){
        PATCH_CH=proarg<2?proarg:2;
        PATCH_ROW=patch_id(pattern,PATCH_CH);
        return;
    }
    if(op==37){patch_input();return;}
    if(op==38||op==39){patch_draw(op==39);return;}
    if(op==43){text(0,propmode,arrangement_label(proarg));return;}
    if(op==35){rack_names();run(26,10);run(25,254);return;}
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
