#pragma bank 23
#include "studio.h"
#include "bass.h"
#include "detail.h"
extern Project undo_project,redo_project;
extern uint8_t undo_was_dirty,redo_was_dirty;
// Two stacks share the unused upper halves of save banks 5..14.
// Never use the header itself, even as a temporary marker.
static uint8_t vacant(uint8_t bank){
    PRO_BANK(bank);
    // Uninitialized cartridge RAM contains arbitrary bytes. Protect even
    // partial PDA signatures, using the same rule as the save browser.
    return EX[0x1300]!='P'&&(EX[0x1301]!='D'||EX[0x1302]!='A');
}
static void history(uint8_t op){
    uint8_t redo=op==2||op==5,pop=op==3||op==5,b,i;
    uint8_t *list=wave_plot+1500,*s=list+(redo?11:0),*extra=redo?EXREDO:EXUNDO;
    uint8_t *mix=(uint8_t*)(MIX+(redo?2:1)),*d=redo?&redo_was_dirty:&undo_was_dirty;
    Project *p=redo?&redo_project:&undo_project;
    uint16_t off,n;
    PRO_BANK(4);memcpy(list,EX+0x1fe0,22);
    if(list[0]>10||list[11]>10)memset(list,0,22);
    if(op==1)list[11]=0;
    if(!pop&&!(redo?redo_valid:undo_valid)){s[0]=0;goto done;}
    if(pop){
        if(!s[0])goto done;
        b=s[s[0]--];
        if(b<5||b>14||!vacant(b)){s[0]=0;goto done;}
        memcpy(p,EX+0x1308,sizeof(Project));*d=EX[0x1e10];
        if(redo)redo_valid=1;else undo_valid=1;
    }else{
        for(b=14;b>=5;--b){
            if(!vacant(b))continue;
            for(i=1;i<=list[0]&&list[i]!=b;++i);
            if(i<=list[0])continue;
            for(i=1;i<=list[11]&&list[i+11]!=b;++i);
            if(i>list[11])break;
        }
        if(b<5||s[0]>=10){
            if(!s[0])goto done;
            b=s[1];
            if(b<5||b>14||!vacant(b)){s[0]=0;goto done;}
            for(i=1;i<s[0];++i)s[i]=s[i+1];
            --s[0];
        }
        s[++s[0]]=b;
        memcpy(EX+0x1308,p,sizeof(Project));EX[0x1e10]=*d;
    }
    for(off=0;off<sizeof(Mix);off+=1024){
        n=sizeof(Mix)-off;if(n>1024)n=1024;
        PRO_BANK(pop?b:4);memcpy(wave_plot,(pop?EX+0x980:mix)+off,n);
        PRO_BANK(pop?4:b);memcpy((pop?mix:EX+0x980)+off,wave_plot,n);
    }
    PRO_BANK(pop?b:3);memcpy(wave_plot,pop?EX+0x1900:extra,EXTRA);
    PRO_BANK(pop?3:b);memcpy(pop?extra:EX+0x1900,wave_plot,EXTRA);
done:
    PRO_BANK(4);memcpy(EX+0x1fe0,list,22);PRO_BANK(3);
}
// Only the selected lane, automation and motion settings can change.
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
    if(TARGET>=2&&SHAPE)return SHAPE==1?(phase<8?15:0):phase;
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
static void join_points(void){
    uint8_t a=PIN,b=POS,x,tmp,first,len,u;
    int16_t delta;
    if(a==16){PIN=b;return;}
    PIN=16;if(a==b)return;
    if(a>b){tmp=a;a=b;b=tmp;}
    first=level_at(a);delta=(int16_t)level_at(b)-first;len=b-a;
    if(len<2)return;
    remember_change();
    for(x=a+1;x<b;x++){
        u=((x-a)*32+len/2)/len;
        if(CURVE==1)u=u*u/32;
        if(CURVE==2)u=32-(32-u)*(32-u)/32;
        put(x,first+(delta*u+(delta<0?-16:16))/32);
    }
    mark_changed();
}
static void controls(void){
    uint8_t e=proedges,v,t=TRACK_ID,d=e&J_LEFT?255:1;
    if(!e)return;dirty=1;UI[11]=0;
    if(e&J_B){
        b_used=1;
        if(POINTS&&PIN<16){PIN=16;return;}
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
        else if(TARGET>=2)SHAPE=(SHAPE+(d==1?1:2))%3;
    }
}
static const char * const names[]={"PITCH","DUTY","VOLUME","PAN"};
static const char * const forms[]={"TRIANGLE","SQUARE","SAW"};
static const char * const curves[]={"LINEAR","EASE IN","EASE OUT"};
static void draw(uint8_t color){
    uint8_t x,y,v;
    if(color){
        memset(attributes+20,0,340);memset(attributes+20,8,20);
        memset(attributes+280,8,80);
        if(!POINTS)memset(attributes+200+20*ROW,9,20);
        for(x=0;x<16;x++)for(y=3;y<=9;y++)attributes[y*20+x+2]=POINTS&&x==POS?1:POINTS&&x==PIN?3:2;
        return;
    }
    memset(screen+20,0,340);
    text(1,1,POINTS?"VOLUME CURVE":"LFO");text(14,1,"PAT");number(17,1,pattern+1);
    for(x=0;x<16;x++){
        v=POINTS?level_at(x):15-((15-shape_at(x))*DEP+3)/7;
        y=8-v/3;tile(2+x,y,97);
        if(POINTS&&(x==POS||x==PIN))tile(2+x,9,x==POS?30:27);
    }
    if(POINTS){
        text(1,10,"STEP");number(6,10,POS+1);text(10,10,"VOL");number(15,10,level_at(POS));
        text(1,12,curves[CURVE]);if(PIN<16){text(11,12,"FROM");number(16,12,PIN+1);}
        text(0,14,"L/R:STEP U/D:VALUE");text(0,15,PIN<16?"A:JOIN B:UNPIN":"A:PIN B:BACK");
        text(0,16,"SEL:CURVE START:PLAY");text(0,17,"VOLUME / 16 STEPS");
    }else{
        text(1,2,UI[11]?"APPLIED":TARGET<2?"SYNTH / SHARED RATE":"WRITE 16 STEPS");
        text(2,10,"TARGET");text(2,11,"DEPTH");text(2,12,"RATE");text(2,13,"SHAPE");
        tile(0,10+ROW,30);text(10,10,names[TARGET]);number(10,11,DEP);number(10,12,TARGET<2?RATE+1:1<<RATE);
        text(10,13,forms[TARGET<2?0:SHAPE]);
        text(0,14,"U/D:ROW L/R:SET");text(0,15,"A:APPLY START:PLAY");text(0,16,"B:BACK");
        text(0,17,TARGET<2?"TRIANGLE LOCKED":"CYCLES / 16 STEPS");
    }
}
#include "piano_polish.h"
#include "playlist_polish.h"
void workflow(uint8_t op){
    if(op>=40&&op<50){piano_polish(op);return;}
    if(op==50||op==51){playlist_polish(op);return;}
    if(op<6){history(op);return;}
    if(op<=7){audition(op==7);return;}
    if(op==8){
        // A successful save moves the clean point. Old clean snapshots
        // now represent unsaved changes in either history direction.
        uint8_t i,b,*s=wave_plot+1500;
        PRO_BANK(4);memcpy(s,EX+0x1fe0,22);PRO_BANK(3);
        if(undo_valid||redo_valid)for(i=1;i<=10;i++){
            if(undo_valid&&i<=s[0]){b=s[i];if(b>=5&&b<=14&&vacant(b))EX[0x1e10]=1;}
            if(redo_valid&&i<=s[11]){b=s[i+11];if(b>=5&&b<=14&&vacant(b))EX[0x1e10]=1;}
        }
        PRO_BANK(3);return;
    }
    if(op<=21){
        memset(UI,0,12);POINTS=op==21;TARGET=2;DEP=4;POS=cursor&15;PIN=16;
        LANE_ID=drum_piano?drum_kind:page==7?rack_row+(track==2?0:6):0;
        TRACK_ID=LANE_ID?3:track;
    }else if(op==22)controls();else draw(op==24);
}
