#pragma bank 14
#include "studio.h"
#include "lanes.h"
static const char * const names[]={"MST","PU1","PU2","BAS","DRM"};
static const char * const fields[]={"VOLUME","PAN","MUTE","SOLO","SUBMIX","FX"};
static const char * const voices[]={"SOFT KEYS","LEAD","PLUCK","SQUARE","BELL","BASS","SHORT","ORGAN","SAW","TRIANGLE","SQUARE","DRAW WAVE"};
static const char * const cats[]={"PULSE 1","PULSE 2","BASS WAV","808 BASS","SNARE","HI-HAT","CLAP","PERC","CRASH","NOISE"};
static const char * const noise[]={"CLOSED HAT","SNARE","CLAP","CRASH"};
static uint8_t cat,index,waiting,bookmark,no_room;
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
    if((page==7||drum_piano)&&cat>=4){
        if(!test){
            proarg=cat==9?6+index:kind;propmode=index;run(9,7);
            no_room=!proarg;dirty=1;return;
        }
        rack_preview=1;
    }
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
    if(test){rack_preview=0;*in=original;if(cat>=3&&cat<9)project.song[kind+8]=prev;}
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
    no_room=0;
    if(e&J_B){nav=waiting=0;b_used=1;return;}
    if(e&J_START){transport();return;}
    if(e&J_SELECT){PRO_BANK(15);if(EX[10+cat])index=(EX[10+cat]-1)%count();PRO_BANK(3);}
    if(e&(J_LEFT|J_RIGHT)){
        int8_t d=e&J_LEFT?-1:1;
        if(cat<2)cat^=1;
        else if((page==7||drum_piano)&&!rack_plus)cat=track==3?9:4+(cat-4+5+d)%5;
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
static uint8_t shown_cat,shown_index;
static void browser_scope(void){
    uint8_t old=0,w=shape();
    if(shown_cat==cat&&shown_index==index)return;
    shown_cat=cat;shown_index=index;
    proarg=cat<2?cat:cat<4?2:3;
    propmode=cat<3?10:cat==9?6+index:cat-3;
    // Show the candidate sound, retaining the current kit until A is released.
    if(cat<2){old=project.inst[cat].duty;project.inst[cat].duty=w;}
    else if(cat==2){old=project.inst[2].wave;project.inst[2].wave=w;}
    else if(cat<9){old=project.song[cat+5];project.song[cat+5]=index;}
    rack_preview=1;run(11,14);rack_preview=0;
    if(cat<2)project.inst[cat].duty=old;
    else if(cat==2)project.inst[2].wave=old;
    else if(cat<9)project.song[cat+5]=old;
}
static void scroll_rail(uint8_t rows,uint8_t sel,uint8_t count){
    uint8_t i,at=9+((rows-2)*sel+(count>>1))/(count-1);
    tile(19,9,248);tile(19,rows+8,249);
    for(i=10;i<rows+8;i++)tile(19,i,245);
    tile(19,at,246);tile(19,at+1,247);
}
static void browser_draw(uint8_t c){
    uint8_t i,x,v,y,n=count(),first=index>1?index-1:0,t=128;
    if(first>n-4)first=n-4;
    if(!c){
        memset(screen+40,0,320);text(1,2,"<");text(3,2,cats[cat]);text(12,2,">");number(15,2,index+1);tile(17,2,15);number(18,2,n);
        PRO_BANK(15);bookmark=EX[10+cat];PRO_BANK(3);
        browser_scope();
        for(y=3;y<=8;y++)for(x=1;x<19;x++)tile(x,y,t++);
        if(n>4)scroll_rail(7,index,n);
        for(i=0;i<4;i++){
            y=9+2*i;v=i+first;tile(1,y,index==v?30:6);text(3,y,label(v));if(bookmark==v+1)tile(17,y,10);
        }
        text(0,16,no_room?"BANK FULL":rack_plus?"A:ADD  B:CANCEL":page==7?"A:REPLACE B:BACK":"A:LOAD HOLD A:FAV");
        text(0,17,no_room?"LR:SWITCH BANK":"LR:BANK SELECT:FAV");
    }else{
        memset(attributes+40,0,320);memset(attributes+40,8,20);
        memset(attributes+60,2,120);
        for(y=9;y<=15;y++)attributes[20*y+19]=1;
        memset(attributes+181+40*(index-first),9,17);memset(attributes+320,6,40);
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
            uint8_t t=136+(v[i]>2*y)+(v[i]>2*y+1);
            if(update){if(screen[220-20*y+x]!=t)set_bkg_tile_xy(x,11-y,t);}
            tile(x,11-y,t);
        }
    }
}
// Keep the scope resident in VRAM while the four-row viewport scrolls.
extern uint8_t bypass_duck,instant_duck;
const char *kit_name(uint8_t kind);
static uint8_t holding,scope_kind,scope_cursor[4],scope_top[4],replot;
static uint16_t pressed_at;
enum { VOL, PAN, DRIVE, GLIDE, DUCK, FADE, AUTO, DECAY, SAMPLE, MUTE, SOLO, DUTY, ENV, ATT, DEC, SUS, REL };
static const char * const controls[]={"VOLUME","PAN","DRIVE","GLIDE","DUCKING","CROSSFADE","AUTOMATION","DECAY","SAMPLE","MUTE","SOLO","DUTY","ADSR","ATTACK","DECAY","SUSTAIN","RELEASE"};
static const uint8_t limits[]={15,2,7,8,1,1,0,12,12,1,1,3,1,15,15,15,15};
static const uint8_t bass_menu[]={VOL,PAN,DRIVE,GLIDE,DUCK,FADE,AUTO,DECAY,SAMPLE,MUTE,SOLO};
static const uint8_t synth_menu[]={VOL,PAN,DUTY,ENV,ATT,DEC,SUS,REL,AUTO,MUTE,SOLO};
static const uint8_t wave_menu[]={VOL,PAN,ENV,ATT,DEC,SUS,REL,AUTO,MUTE,SOLO};
static const uint8_t drum_menu[]={VOL,PAN,SAMPLE,MUTE,SOLO,AUTO};
static const uint8_t noise_menu[]={VOL,PAN,MUTE,SOLO,AUTO};
static const uint8_t *menu;
static uint8_t total;
static void open_panel(void){
    uint8_t ch=strip-1;
    scope_kind=10;
    if(strip<3){menu=synth_menu;total=sizeof(synth_menu);}
    else if(strip==3&&project.inst[2].wave==3){scope_kind=0;menu=bass_menu;total=sizeof(bass_menu);}
    else if(strip==3){menu=wave_menu;total=sizeof(wave_menu);}
    else{
        scope_kind=drum_piano?drum_kind:page==7?rack_row+(track==2?0:6):4;
        if(scope_kind<6){menu=drum_menu;total=sizeof(drum_menu);}
        else{menu=noise_menu;total=sizeof(noise_menu);}
    }
    if(scope_cursor[ch]>=total)scope_cursor[ch]=0;
    if(scope_top[ch]+4>total||scope_cursor[ch]<scope_top[ch])scope_top[ch]=0;
    if(scope_cursor[ch]>=scope_top[ch]+4)scope_top[ch]=scope_cursor[ch]-3;
    mixpage=replot=dirty=1;gesture=0;
}
static uint8_t panel_value(uint8_t id,int8_t d){
    uint8_t ch=strip-1,lane=strip==4?3+scope_kind:ch,v,*p;
    Instrument *in=&project.inst[ch];
    if(id==AUTO)return 0;
    if(id==DUCK){if(d)bypass_duck^=1;return !bypass_duck;}
    if(id==FADE){if(d&&!bypass_duck)instant_duck^=1;return !instant_duck;}
    if(id==SOLO){if(d)solo=solo==strip?0:strip;return solo==strip;}
    if(d){if(!gesture){remember_change();gesture=1;}mark_changed();}
    if(id==MUTE&&strip!=4){if(d)project.muted^=1<<ch;return (project.muted>>ch)&1;}
    PRO_BANK(4);
    if(id==VOL)p=strip==4?&MIX->level[lane]:&in->volume;
    else if(id==PAN)p=&MIX->pan[lane];
    else if(id==DRIVE)p=&MIX->drive;
    else if(id==GLIDE)p=&MIX->glide;
    else if(id==DECAY)p=&MIX->decay;
    else if(id==SAMPLE)p=&project.song[8+scope_kind];
    else if(id==MUTE)p=&MIX->mute[lane];
    else if(id==DUTY)p=&in->duty;
    else p=MIX->adsr[ch]+(id-ENV);
    if(d){
        if(limits[id]==1)*p^=1;
        else if(id==PAN)*p=(*p+3+d)%3;
        else if((d>0&&*p<limits[id])||(d<0&&*p)) *p+=d;
        if(id>=ATT)MIX->adsr[ch][0]=1;
    }
    v=id==MUTE?(*p&1):*p;PRO_BANK(3);
    return v;
}
static void panel_draw(uint8_t color){
    static const char * const waves[]={"TRIANGLE","SAW","SQUARE","DRAWN WAVE"};
    static const char * const widths[]={"1/8","1/4","1/2","3/4"};
    uint8_t ch=strip-1,sel=scope_cursor[ch],first=scope_top[ch],i,x,y,v,id,fill,t=128;
    uint8_t shape=project.inst[ch].wave;
    if(!color){
        memset(screen+20,0,340);
        tile(0,1,2);text(1,1,strip==1?"PU1 MIXER":strip==2?"PU2 MIXER":strip==4?"DRUM MIXER":scope_kind?"WAV MIXER":"808 MIXER");
        number(13,1,sel+1);tile(15,1,15);number(16,1,total);tile(19,1,5);
        text(1,2,scope_kind<6?kit_name(scope_kind):scope_kind<10?noise[scope_kind-6]:
             strip<3?strip==1?"HARMONY":"MELODY":waves[shape>2?3:shape]);
        text(16,2,scope_kind<6?"PCM":scope_kind<10?"NOI":"OSC");
        if(replot){proarg=ch;propmode=scope_kind;run(11,14);replot=0;}
        for(y=3;y<=8;y++)for(x=1;x<19;x++)tile(x,y,t++);
        scroll_rail(8,sel,total);
        for(i=0;i<4;i++){
            y=9+i*2;id=menu[first+i];v=panel_value(id,0);
            tile(1,y,first+i==sel?30:0);text(3,y,controls[id]);
            if(id==AUTO){text(14,y,"EDIT>");continue;}
            if(id==FADE&&bypass_duck){text(15,y,"---");continue;}
            if(id==PAN)text(15,y,v==1?"L":v==2?"R":"C");
            else if(id==DUTY)text(15,y,widths[v&3]);
            else if(limits[id]==1)text(15,y,v?"ON":"OFF");
            else number(15,y,v+(id==SAMPLE));
            if(limits[id]==1){
                tile(12,y,v?243:241);tile(13,y,v?244:242);
                continue;
            }
            fill=id==PAN?(v==1?0:v==2?15:8):id==DUTY?(v==0?2:v==1?4:v==2?8:12):(15*v+(limits[id]>>1))/limits[id];
            for(x=0;x<16;x++){
                uint8_t track_tile=x==0?250:x==15?251:(x%4==0?238:236)+(x<fill);
                if(x==fill)track_tile=!x?252:x==15?253:240;
                tile(2+x,y+1,track_tile);
            }
        }
        text(1,17,menu[sel]==AUTO?"A:EDIT      B:BACK":"A:TEST LR:SET B:X");
    }else{
        memset(attributes+20,0,340);
        memset(attributes+20,9,20);memset(attributes+33,8,5);
        memset(attributes+41,3,14);memset(attributes+56,1,3);
        memset(attributes+60,2,120);
        for(i=0;i<4;i++){
            y=9+i*2;
            if(first+i==sel)memset(attributes+20*y+1,9,17);
            else memset(attributes+20*y+15,3,3);
            for(x=2;x<18;x++){
                uint16_t pos=20*y+20+x;
                v=screen[pos];
                if(v==240||v>=252)attributes[pos]=first+i==sel?1:3;
                else if(v==237||v==239||v==250)attributes[pos]=first+i==sel?1:6;
                else attributes[pos]=6;
            }
            if(limits[menu[first+i]]==1)memset(attributes+20*y+12,first+i==sel?1:2,2);
            attributes[20*y+19]=attributes[20*y+39]=1;
            if(menu[first+i]==FADE&&bypass_duck)memset(attributes+20*y+2,6,16);
        }
        memset(attributes+340,8,20);
    }
}
static void panel_input(void){
    uint8_t e=proedges,ch=strip-1,*s=scope_cursor+ch,*top=scope_top+ch,id;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    if(!e)return;dirty=1;
    if(e&J_B){mixpage=0;run(11,15);b_used=1;return;}
    if(e&J_START){transport();return;}
    if(e&J_UP&&*s)--*s;
    if(e&J_DOWN&&*s+1<total)++*s;
    if(*s<*top)*top=*s;
    if(*s>*top+3)*top=*s-3;
    id=menu[*s];
    if(id==AUTO){
        if(e&J_A){studio=1;tab=selected=9;staff=ch;focus=gesture=0;nav=0;}
        return;
    }
    if(d){
        panel_value(id,d);
        if(id==VOL||id==DRIVE||id==SAMPLE||id==DUTY)replot=1;
    }
    if(!playing&&((e&J_A)||(d&&id==SAMPLE))){
        silence();preview_time=clock_read();
        pan[strip==4?3+scope_kind:ch]=panel_value(PAN,0);
        drive=strip==3&&!scope_kind?panel_value(DRIVE,0):0;
        decay=strip==3&&!scope_kind?panel_value(DECAY,0):0;
        if(!panel_value(MUTE,0)){
            if(strip==4){
                uint8_t old=project.inst[3].volume;
                project.inst[3].volume=(old*panel_value(VOL,0)+7)/15;
                rack_fire(scope_kind);project.inst[3].volume=old;
            }else trigger(ch,ch==2?scope_kind?13:1:37);
        }
    }
}
static void mixer_draw(uint8_t c){
    uint8_t i,j,x,y,v;
    if(!c){
        memset(screen+40,0,320);text(0,2,"MIXER");text(9,2,fields[field]);number(17,2,val(strip));
        for(i=0;i<5;i++){
            x=4*i;text(x,3,names[i]);v=val(i);
            for(y=0;y<8;y++){
                uint8_t t=(v>>1)==y?(v&1?130:132):y<(v>>1)?134:128;
                tile(x+1,11-y,t);tile(x+2,11-y,t+1);
            }
            number(x+1,12,v);
            if(i){j=i-1;PRO_BANK(4);v=MIX->pan[j==3?4:j];PRO_BANK(3);
                tile(x,13,project.muted&(1<<j)?45:139);text(x+1,13,v==1?"L":v==2?"R":"C");tile(x+2,13,solo==i?51:139);}
        }
        vumeters(0);tile(4*strip,12,30);text(0,15,"LR:STRIP UD:VALUE");
        text(0,16,"A:NEXT HOLD A:EDIT");text(0,17,"B:BACK START:PLAY");
    }else{
        memset(attributes+40,0,320);memset(attributes+40,8,20);
        for(i=0;i<5;i++){
            x=4*i;memset(attributes+60+x,i==strip?1:0,3);
            for(y=4;y<12;y++){attributes[20*y+x]=y==4?5:y<7?1:2;attributes[20*y+x+1]=attributes[20*y+x+2]=i==strip?1:6;}
        }
        memset(attributes+320,8,20);
        for(i=0;i<5;i++){
            x=4*i;memset(attributes+240+x,strip==i?1:3,3);
            attributes[260+x]=5;attributes[262+x]=2;
            if(field==1&&i==strip)attributes[261+x]=9;
        }
    }
}
static void mixer_input(void){
    uint8_t e=proedges,i,j,*p;
    int8_t d=e&J_UP?1:e&J_DOWN?-1:0;
    if(mixpage){panel_input();return;}
    if(holding){
        if(!(prokeys&J_A)){holding=0;field=(field+1)%6;dirty=1;}
        else if((uint16_t)(clock_read()-pressed_at)>=84){holding=0;open_panel();}
        return;
    }
    if(!e)return;dirty=1;
    if(e&J_B){nav=0;b_used=1;return;}
    if(e&J_START){transport();return;}
    if(e&(J_LEFT|J_RIGHT)){strip=(strip+5+(e&J_RIGHT?1:-1))%5;field=0;}
    if(e&J_A){if(strip){holding=1;pressed_at=clock_read();}return;}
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
    if(op==4){if(!mixpage)vumeters(1);return;}
    if(op==3){
        shown_cat=255;waiting=no_room=0;cat=page==7||drum_piano?track==3?9:3+rack_row:track==3?7:track==2?project.inst[2].wave==3?3:2:track;
        index=cat>=3&&cat<9?project.song[cat+5]:cat==9?rack_row:0;
        if(page==7||drum_piano){
            uint8_t f=rack_voice(rack_row+(track==2?0:6));
            cat=f<6?3+f:9;index=f<6?project.song[8+rack_row]:f-6;
            if(rack_plus){cat=4;index=0;}
        }
        if(cat==2){uint8_t w=project.inst[2].wave;index=w==1?0:w==0?1:w==2?2:3;}
        return;
    }
    if(!op){if(!prokeys)gesture=0;if(nav==6)mixer_input();else browser_input();}
    else if(nav==6){if(mixpage)panel_draw(op==2);else mixer_draw(op==2);}else browser_draw(op==2);
}


