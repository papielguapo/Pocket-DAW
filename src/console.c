#pragma bank 14
#include "studio.h"
static const char * const names[]={"MST","PU1","PU2","BAS","DRM"};
static const char * const fields[]={"VOLUME","PAN","MUTE","SOLO","SUBMIX","FX"};
static const char * const voices[]={"SOFT KEYS","LEAD","PLUCK","SQUARE","BELL","BASS","SHORT","ORGAN","SAW","TRIANGLE","SQUARE","DRAW WAVE"};
static const char * const cats[]={"PULSE 1","PULSE 2","BASS WAV","808 BASS","SNARE","HI-HAT","CLAP","PERC","CRASH","NOISE"};
static const char * const noise[]={"CLOSED HAT","SNARE","CLAP","CRASH"};
static uint8_t cat,index,waiting,bookmark;
static uint16_t since;
static uint8_t count(void){return cat<2?8:cat==2||cat==9?4:13;}
static const char *label(uint8_t v){
    if(cat<2)return voices[v];
    if(cat==2)return voices[v+8];
    if(cat==9)return noise[v];
    if(!v)return cats[cat];
    return (const char*)(0xBB00+144u*(cat-3)+12u*(v-1));
}
static uint8_t shape(void){
    if(cat==2)return index==0?1:index==1?0:index==2?2:9;
    if(cat<2)return index==0?0:index==1||index==2?1:index==6?3:2;
    return cat;
}
static void apply(uint8_t test){
    uint8_t ch=cat<2?cat:cat==9?3:2,kind=cat-3,w=shape(),prev=0;
    Instrument original=project.inst[ch],*in=project.inst+ch;
    if(!test){remember_change();mark_changed();}
    if(cat<2){in->wave=0;in->duty=w;in->decay=index==2?2:index==4?1:index==6?1:index==0?5:0;in->volume=index==4?8:12;}
    else if(cat==2)in->wave=w;
    else if(cat==9){in->decay=index+1;in->duty=index?0:1;}
    else{
        prev=project.song[kind+8];project.song[kind+8]=index;
        if(page!=7&&track!=3&&!drum_piano)in->wave=cat;
    }
    if(!playing&&(test||!(options&1))){
        silence();preview_time=clock_read();
        if(cat==9)rack_fire(6+index);
        else if(cat==3)trigger(2,1);
        else if(cat>3)rack_fire(kind);
        else trigger(ch,ch==2?25:37);
    }
    if(test){*in=original;if(cat>=3&&cat<9)project.song[kind+8]=prev;}
    else{
        PRO_BANK(15);EX[40+cat]=index+1;PRO_BANK(3);
        if(cat==9||(cat>=3&&(track==3||page==7||drum_piano))){
            track=cat==9?3:2;rack_row=cat==9?index:kind;drum_piano=0;page=7;
        }else track=ch;
        nav=0;dirty=1;
    }
}
static void browser_input(void){
    uint8_t e=proedges,k=prokeys;
    if(waiting==1&&!(k&J_A)){waiting=0;apply(0);return;}
    if(waiting==1&&(uint16_t)(clock_read()-since)>100){
        waiting=2;PRO_BANK(15);EX[10+cat]=EX[10+cat]==index+1?0:index+1;PRO_BANK(3);dirty=1;return;
    }
    if(waiting==2&&!(k&J_A))waiting=0;
    if(!e)return;dirty=1;
    if(e&J_B){nav=waiting=0;b_used=1;return;}
    if(e&J_START){transport();return;}
    if(e&J_SELECT){PRO_BANK(15);if(EX[10+cat])index=(EX[10+cat]-1)%count();PRO_BANK(3);}
    if(e&(J_LEFT|J_RIGHT)){
        int8_t d=e&J_LEFT?-1:1;
        if(cat<2)cat^=1;
        else if(page==7||track==3||drum_piano)cat=4+(cat-4+6+d)%6;
        else cat=5-cat;
        PRO_BANK(15);index=EX[40+cat]?(EX[40+cat]-1)%count():0;PRO_BANK(3);
        if(cat>=3&&cat<9)index=project.song[cat+5];
        if(cat==2&&project.inst[2].wave!=3){uint8_t w=project.inst[2].wave;index=w==1?0:w==0?1:w==2?2:3;}
    }
    if(e&J_UP)index=(index+count()-1)%count();
    if(e&J_DOWN)index=(index+1)%count();
    if(e&J_A){waiting=1;since=clock_read();return;}
    if(options&1)apply(1);
}
static void browser_draw(uint8_t c){
    uint8_t i,v,y,n=count(),first=index>2?index-2:0,w=shape();
    if(n>=5&&first>n-5)first=n-5;
    if(!c){
        memset(screen+40,0,320);text(1,2,"<");text(3,2,cats[cat]);text(12,2,">");number(15,2,index+1);tile(17,2,15);number(18,2,n);
        PRO_BANK(15);bookmark=EX[10+cat];PRO_BANK(3);
        if(cat>=3&&cat<9){proarg=cat;propmode=index;run(12,9);}
        else for(i=0;i<16;i++){
            if(cat<2)v=i<(2<<w)?1:14;
            else if(cat==9)v=(i*13+index*7+(i*i))&15;
            else v=w==0?(i<8?15-i*2:i*2-15):w==1?15-i:w==2?(i<8?0:15):15-(project.user_wave[i]>>4);
            for(y=0;y<2;y++)tile(i+2,4+y,(v>>3)==y?(_cpu==CGB_TYPE?112+(v&7):7):0);
        }
        for(i=0;i<5&&i<n;i++){
            y=7+2*i;v=i+first;tile(1,y,index==v?30:6);text(3,y,label(v));if(bookmark==v+1)tile(17,y,10);
        }
        text(0,16,"A:LOAD HOLD A:FAV");text(0,17,"LR:BANK SELECT:FAV");
    }else{
        memset(attributes+40,0,320);memset(attributes+40,8,20);
        memset(attributes+82,10,16);memset(attributes+102,10,16);
        memset(attributes+141+40*(index-first),9,18);memset(attributes+320,6,40);
    }
}
static uint8_t val(uint8_t i){return i?project.inst[i-1].volume:master;}
static void vumeters(uint8_t update){
    uint8_t i,x,y,v[5],j;
    memset(v,0,5);
    if(playing)for(i=0;i<13;i++){
        j=i<3?i+1:i==3?3:4;
        if(peaks[i]>v[j])v[j]=peaks[i];
        if(peaks[i]>v[0])v[0]=peaks[i];
    }
    for(i=0;i<5;i++){
        x=i*4;
        for(y=0;y<8;y++){
            uint8_t t=v[i]>2*y?9:8;
            if(update){if(screen[220-20*y+x]!=t)set_bkg_tile_xy(x,11-y,t);}
            tile(x,11-y,t);
        }
    }
}
static void mixer_draw(uint8_t c){
    uint8_t i,j,x,y,v;
    if(!c){
        memset(screen+40,0,320);text(0,2,"MIXER");text(9,2,fields[field]);number(17,2,val(strip));
        for(i=0;i<5;i++){
            x=4*i;text(x,3,names[i]);v=val(i);
            for(y=0;y<8;y++){tile(x+1,11-y,(v>>1)==y?7:92);tile(x+2,11-y,(v>>1)==y?7:0);}
            number(x+1,12,v);
            if(i){j=i-1;PRO_BANK(4);v=MIX->pan[j==3?4:j];PRO_BANK(3);
                text(x,13,project.muted&(1<<j)?"M":"-");text(x+1,13,v==1?"L":v==2?"R":"C");text(x+2,13,solo==i?"S":"-");}
        }
        vumeters(0);tile(4*strip+1,14,30);text(0,15,"LR:STRIP UD:VALUE");
        text(0,16,"A:NEXT CONTROL");text(0,17,"B:BACK START:PLAY");
    }else{
        memset(attributes+40,0,320);memset(attributes+40,8,20);
        for(i=0;i<5;i++){
            x=4*i;memset(attributes+60+x,i==strip?9:8,3);
            for(y=4;y<12;y++){attributes[20*y+x]=y==4?5:y<7?1:2;attributes[20*y+x+1]=attributes[20*y+x+2]=i==strip?1:0;}
        }
        attributes[281+4*strip]=1;
    }
}
static void mixer_input(void){
    uint8_t e=proedges,i,j,*p;
    int8_t d=e&J_UP?1:e&J_DOWN?-1:0;
    if(!e)return;dirty=1;
    if(e&J_B){nav=0;b_used=1;return;}
    if(e&J_START){transport();return;}
    if(e&(J_LEFT|J_RIGHT)){strip=(strip+5+(e&J_RIGHT?1:-1))%5;field=0;}
    if(e&J_A){if(strip)field=(field+1)%6;return;}
    if(!d)return;
    if(!strip){if((d>0&&master<15)||(d<0&&master))master+=d;return;}
    i=strip-1;
    if(field>=4){nav=0;studio=1;tab=field==4?5:10;selected=tab==5?5:10;staff=i==3?4:i;gesture=0;return;}
    if(field==3){solo=solo==strip?0:strip;return;}
    if(!gesture){remember_change();gesture=1;}mark_changed();
    if(!field){p=&project.inst[i].volume;if((d>0&&*p<15)||(d<0&&*p))*p+=d;}
    if(field==1){PRO_BANK(4);MIX->pan[i]=(MIX->pan[i]+d+3)%3;
        if(i==3)for(j=4;j<13;j++)MIX->pan[j]=MIX->pan[i];
        PRO_BANK(3);}
    if(field==2)project.muted^=1<<i;
}
#include "fruit.h"
void console_ui(uint8_t op){
    if(op==5){
        auto_worm=0;dj_next=0;nav=15;dj_hold=0;baridx=0;
        if(!song_mode){song_mode=1;song_pos=0;}
        if(!playing&&linkmode!=3&&linkmode!=5)transport();
        restart();return;
    }
    if(nav==15){if(op)fruit_draw(op);else fruit_update();return;}
    if(op==4){vumeters(1);return;}
    if(op==3){
        waiting=0;cat=page==7||drum_piano?track==3?9:3+rack_row:track==3?7:track==2?project.inst[2].wave==3?3:2:track;
        index=cat>=3&&cat<9?project.song[cat+5]:cat==9?rack_row:0;
        if(cat==2){uint8_t w=project.inst[2].wave;index=w==1?0:w==0?1:w==2?2:3;}
        return;
    }
    if(!op){if(!prokeys)gesture=0;if(nav==6)mixer_input();else browser_input();}
    else if(nav==6)mixer_draw(op==2);else browser_draw(op==2);
}


