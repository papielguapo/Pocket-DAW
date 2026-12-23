#pragma bank 14
#include "studio.h"
#include "bass.h"
#include "lanes.h"
static const char * const names[]={"MST","PU1","PU2","BAS","DRM"};
static const char * const fields[]={"VOLUME","PAN","MUTE","SOLO","SUBMIX","FX"};
static const char * const noise[]={"CLOSED HAT","SNARE","CLAP","CRASH"};
static void scroll_rail(uint8_t rows,uint8_t sel,uint8_t count){
    uint8_t i,at=9+((rows-2)*sel+(count>>1))/(count-1);
    tile(19,9,248);tile(19,rows+8,249);
    for(i=10;i<rows+8;i++)tile(19,i,245);
    tile(19,at,246);tile(19,at+1,247);
}
static uint8_t val(uint8_t i){return i?project.inst[i-1].volume:master;}
extern volatile uint8_t input_read,input_write;
static void vumeters(uint8_t update){
    uint8_t i,x,y,v[5],j,*last=wave_plot+1400,now=clock_read();
    // Mixer owns this scratch space while the instrument panel is closed.
    uint8_t fall=!update||(uint8_t)(now-last[5])>=8;
    if(fall)last[5]=now;
    memset(v,0,5);
    if(playing)for(i=0;i<13;i++){
        j=i<3?i+1:i==3?3:4;
        if(peaks[i]>v[j])v[j]=peaks[i];
        if(peaks[i]>v[0])v[0]=peaks[i];
    }
    for(i=0;i<5;i++){
        x=i*4;
        if(update){
            if(v[i]<last[i])v[i]=last[i]-fall;
            if(v[i]==last[i])continue;
        }
        last[i]=v[i];
        for(y=0;y<8;y++){
            uint8_t t=136+(v[i]>2*y)+(v[i]>2*y+1);
            if(update){if(screen[220-20*y+x]==t)continue;set_bkg_tile_xy(x,11-y,t);}
            tile(x,11-y,t);
        }
    }
}
// Keep the scope resident in VRAM while the four-row viewport scrolls.
extern uint8_t bypass_duck,instant_duck;
const char *kit_name(uint8_t kind);
extern uint8_t mixer_holding,scope_kind,scope_cursor[4];
#define holding mixer_holding
static uint8_t scope_top[4],replot,last_control;
static uint16_t last_edit;
// Treat a burst on a single control as one undoable live gesture.
static uint8_t mix_change(uint8_t control){
    uint16_t now=clock_read();
    uint8_t first=!gesture||control!=last_control||(uint16_t)(now-last_edit)>128;
    if(first){remember_change();gesture=1;}
    last_control=control;last_edit=clock_read();mark_changed();return first;
}

// OSC and ENV edit the same four ADSR nibbles. Publish the change before
// copying history, then repair just those two bytes of the undo image.
static void live_envelope(void){
    static const char initials[]="ADSR";
    uint8_t env=mod_page==4,r=env?focus:focus-2;
    uint8_t x=env?16:15,y=env?9+r:staff==2?9+focus:focus==6?15:13;
    uint8_t id=64+staff*8+r,old,flags,value,*a=MIX->adsr[staff];
    uint8_t first=!gesture||last_control!=id||(uint16_t)(clock_read()-last_edit)>128;
    PRO_BANK(4);flags=a[0];old=a[r];
    value=(old+((proedges&J_RIGHT)?1:15))&15;
    a[0]=flags|1;a[r]=(old&240)|value;
    PRO_BANK(3);
    // A queued row change can precede its redraw. Only patch a matching row.
    if(screen[env?24:20]==30&&screen[20u*y+(env?2:3)]==initials[r-1]-32){
        number(x,y,value);set_bkg_tiles(x,y,2,1,screen+20u*y+x);
    }
    if(first){
        remember_change();
        PRO_BANK(4);a=(MIX+1)->adsr[staff];a[0]=flags;a[r]=old;PRO_BANK(3);
    }
    gesture=1;last_control=id;last_edit=clock_read();mark_changed();
    // If the same envelope row is already on screen, publish the local
    // slider now. Defer the full graph until the gesture settles.
    if(env&&screen[24]==30&&screen[20u*y]==30&&screen[20u*y+2]==initials[r-1]-32){
        extern uint8_t osc_pending;
        uint8_t pos=2+(value*7)/3,i,*t=screen+20u*y+10;
        if(screen[19]!=10){screen[19]=10;set_bkg_tile_xy(19,0,10);}
        if(!(flags&1)){text(15,9,"ON ");set_bkg_tiles(15,9,3,1,screen+195);}
        for(i=0;i<5;i++)t[i]=i<(pos>>3)?217:i==(pos>>3)?208+(pos&7):216;
        set_bkg_tiles(10,y,5,1,t);
        osc_pending=14;dirty=0;
    }
}
static uint16_t pressed_at;
enum { VOL, PAN, DRIVE, GLIDE, DUCK, FADE, AUTO, DECAY, SAMPLE, MUTE, SOLO, DUTY, ENV, ATT, DEC, SUS, REL, REV, OFFSET, GATE, CUT, FIN, FOUT };
static const char * const controls[]={"VOLUME","PAN","DRIVE","GLIDE","DUCKING","CROSSFADE","AUTOMATION","DECAY","SAMPLE","MUTE","SOLO","DUTY","ADSR","ATTACK","DECAY","SUSTAIN","RELEASE","REVERSE","SAMPLE START","GATE","CUT BY","FADE IN","FADE OUT"};
static const uint8_t limits[]={15,2,7,8,1,1,0,12,12,1,1,3,1,15,15,15,15,1,2,2,5,1,1};
static const uint8_t bass_menu[]={VOL,PAN,DRIVE,GLIDE,DUCK,FADE,AUTO,DECAY,SAMPLE,MUTE,SOLO};
static const uint8_t pcm_fx[]={DRIVE,REV,OFFSET,GATE,GLIDE,DECAY,DUCK,FADE,ENV,ATT,REL};
static const uint8_t drum_fx[]={DRIVE,REV,OFFSET,GATE,CUT,VOL,PAN,FIN,FOUT};
static const uint8_t noi_fx[]={CUT,VOL,PAN,MUTE};
uint8_t is_noise(uint8_t k);
static const uint8_t wav_fx[]={DRIVE,DEC,ATT,SUS,REL};
static const uint8_t pu_fx[]={DUTY,DEC,ATT,SUS,REL};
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
    if(d&&!(playing&&id==DRIVE))mix_change(id);
    if(id==MUTE&&strip!=4){if(d)project.muted^=1<<ch;return (project.muted>>ch)&1;}
    PRO_BANK(4);
    if(id==FIN||id==FOUT){
        // Bits 3..7 in the first two melodic mute bytes store PCM lanes 1..5.
        uint8_t bit=4u<<scope_kind;
        p=MIX->mute+(id-FIN);
        if(d)*p^=bit;
        v=(*p&bit)!=0;PRO_BANK(3);return v;
    }
    if(id>=OFFSET){
        uint8_t a=id==CUT?9:id==GATE?3:1;
        p=&MIX->pan[lane];v=((*p>>2)/a)%(limits[id]+1);
        if(d){
            if(d>0?v<limits[id]:v){*p+=d*(a<<2);v+=d;}
        }
        PRO_BANK(3);return v;
    }
    if(id==REV||(strip==4&&(id==DRIVE||id==VOL))){
        p=MIX->level+lane;
        if(id==REV){if(d)*p^=128;v=*p>>7;}
        else{
            v=id==VOL?*p&15:(*p>>4)&7;
            if(d&&(d>0?v<limits[id]:v)){
                v+=d;*p=id==VOL?(*p&240)|v:(*p&143)|(v<<4);
            }
        }
        PRO_BANK(3);return v;
    }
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
        else if(id==PAN)*p=(*p&252)|(((*p&3)+3+d)%3);
        else if(id>=ATT){if(d>0?(*p&15)<15:(*p&15)>0)*p+=d;}
        else if((d>0&&*p<limits[id])||(d<0&&*p)) *p+=d;
        if(id>=ATT)MIX->adsr[ch][0]|=1;
    }
    v=id==PAN?*p&3:id==MUTE||id==ENV?(*p&1):id>=ATT?(*p&15):*p;PRO_BANK(3);
    return v;
}
uint8_t fader_row,fader_fill;
static void draw_fader(uint8_t id,uint8_t v,uint8_t y){
    uint8_t fill;
    fill=id==PAN?(v==1?0:v==2?15:8):id==DUTY?(v==0?2:v==1?4:v==2?8:12):(15*v+(limits[id]>>1))/limits[id];
    if(id==GATE)fill=v==0?15:v==1?7:3;
    fader_row=y;fader_fill=fill;run(11,27);
}
// On live scalar edits the label, wave tiles and other rows stay in VRAM.
static void live_fader(uint8_t id,uint8_t y){
    uint8_t v=panel_value(id,0);
    if(id==PAN)text(15,y,v==1?"L":v==2?"R":"C");
    else if(id==GATE)text(14,y,v==0?"100%":v==1?" 50%":" 25%");
    else number(id==OFFSET?16:15,y,v);
    draw_fader(id,v,y);
    run(11,28);
}
static void panel_draw(uint8_t color){
    static const char * const waves[]={"TRIANGLE","SAW","SQUARE","DRAWN WAVE"};
    static const char * const widths[]={"1/8","1/4","1/2","3/4"};
    uint8_t ch=strip-1,sel=scope_cursor[ch],first=scope_top[ch],i,x,y,v,id,t=128;
    uint8_t shape=project.inst[ch].wave;
    if(!color){
        memset(screen+20,0,340);
        tile(0,1,2);text(1,1,mixpage==2?(strip==4?"DRUM FX":"BASS FX"):strip==1?"PU1 MIXER":strip==2?"PU2 MIXER":strip==4?"DRUM MIXER":scope_kind?"WAV MIXER":"808 MIXER");
        number(13,1,sel+1);tile(15,1,15);number(16,1,total);tile(19,1,5);
        text(1,2,scope_kind<6?kit_name(scope_kind):scope_kind<10?noise[scope_kind-6]:
             strip<3?strip==1?"HARMONY":"MELODY":shape==PU_BASS?"PU1 BASS":shape>=FIRST_BASS?bass_names[shape-FIRST_BASS]:waves[shape>2?3:shape]);
        if(strip<3&&scope_kind>=10)run(26,19);
        text(16,2,scope_kind<6?"PCM":scope_kind<10?"NOI":"OSC");
        if(replot&&(!playing||replot==1)){
            proarg=ch;propmode=scope_kind;
            // Keep the live transport call stack shallow on the PCM FX page.
            if(mixpage==2&&(menu==pcm_fx||menu==drum_fx))run(22,120);
            else run(11,14);
            replot=0;
        }
        {
            uint8_t *out=screen+61;
            for(y=0;y<6;++y){
                for(x=0;x<18;++x)*out++=t++;
                out+=2;
            }
        }
        // Scope upload and control rows share this redraw. Service
        // playback here, with bank 3 restored and VBK still zero.
        if(playing)run(1,0);
        scroll_rail(8,sel,total);
        for(i=0;i<4;i++){
            if(playing&&i)run(1,0);
            y=9+i*2;id=menu[first+i];v=panel_value(id,0);
            tile(1,y,first+i==sel?30:0);text(3,y,menu==pcm_fx&&id==ATT?"FADE IN":menu==pcm_fx&&id==REL?"FADE OUT":controls[id]);
            if(id==AUTO){text(14,y,"EDIT>");continue;}
            if(id==FADE&&bypass_duck){text(15,y,"---");continue;}
            if(id==CUT){if(!v||v==5)text(14,y,v?"SELF":"OFF");else number(15,y,v);continue;}
            if(id==GATE)text(14,y,v==0?"100%":v==1?" 50%":" 25%");
            else if(id==PAN)text(15,y,v==1?"L":v==2?"R":"C");
            else if(id==DUTY)text(15,y,widths[v&3]);
            else if(limits[id]==1)text(15,y,v?"ON":"OFF");
            else number(id==OFFSET?16:15,y,v+(id==SAMPLE));
            if(limits[id]==1){
                tile(12,y,v?243:241);tile(13,y,v?244:242);
                continue;
            }
            draw_fader(id,v,y);
        }
        text(0,17,menu==pcm_fx&&menu[sel]==REL?"ON RELEASE    B:BACK":menu[sel]==GATE?PAD_LEFT ":- " PAD_RIGHT ":+ A:TRY B:BACK":mixpage==2?"A:TEST SEL:FX B:BACK":menu[sel]==AUTO?"A:EDIT      B:BACK":PAD_LR ":SET A:TRY B:BACK");
    }else{
        memset(attributes+20,0,340);
        memset(attributes+20,9,20);memset(attributes+33,8,5);
        memset(attributes+41,3,14);memset(attributes+56,1,3);
        memset(attributes+60,strip==4?4:strip==3?5:strip+1,120);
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
    uint8_t refresh=dirty;
    if(!e)return;dirty=1;
    if(mixpage==2&&(e&(J_B|J_SELECT))){
        mixpage=0;run(11,15);b_used=1;
        if(e&J_B){nav=5;choice=3;}
        else{nav=0;page=8;drum_piano=fx_row=cursor=0;}
        return;
    }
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
        // Stored as a right shift: zero is full length, two is a quarter.
        // Match the horizontal fader and do not spend undo at its stops.
        if(id==GATE){
            uint8_t shift=panel_value(GATE,0);
            if(d<0?shift==2:!shift)return;
            d=-d;
        }
        // Drive changes one byte. As in live_envelope, publish the edit
        // before taking history, then restore that byte in the undo image.
        uint8_t old_drive=0;
        if(playing&&id==DRIVE){
            PRO_BANK(4);old_drive=strip==4?MIX->level[3+scope_kind]:MIX->drive;PRO_BANK(3);
        }
        panel_value(id,d);
        // A queued edit may precede the very first paint of the panel.
        if(replot!=1&&(id==VOL||id==DRIVE||id==SAMPLE||id==DUTY||id>=REV))replot=2;
        if(playing&&!refresh&&(e==J_LEFT||e==J_RIGHT)&&
            (id==VOL||id==PAN||id==DRIVE||id==GLIDE||id==DECAY||id==OFFSET||id==GATE)){
            // The first edit only adds the dirty star. Do not spend a
            // full panel redraw on top of the undo snapshot at high BPM.
            if(project_dirty&&screen[19]!=10){screen[19]=10;set_bkg_tile_xy(19,0,10);}
            live_fader(id,9+2*(*s-*top));dirty=0;
        }
        if(playing&&id==DRIVE){
            uint8_t redraw=dirty;
            if(mix_change(id)){
                PRO_BANK(4);
                if(strip==4)(MIX+1)->level[3+scope_kind]=old_drive;
                else (MIX+1)->drive=old_drive;
                PRO_BANK(3);
            }
            if(!redraw&&screen[19]!=10){screen[19]=10;set_bkg_tile_xy(19,0,10);}
            dirty=redraw;
        }
    }
    if(!playing&&((e&J_A)||(d&&(id==SAMPLE||(id==GATE&&(options&1)))))){
        silence();preview_time=clock_read();
        pan[strip==4?3+scope_kind:ch]=panel_value(PAN,0);
        drive=strip==3?panel_value(DRIVE,0):0;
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
        memset(screen+40,0,320);text(0,2,"MIXER");text(9,2,fields[field]);
        if(!field)number(17,2,val(strip));
        else if(field==1){
            PRO_BANK(4);v=MIX->pan[strip-1]&3;PRO_BANK(3);
            text(15,2,v==1?"LEFT":v==2?"RIGHT":"CTR");
        }else if(field<4)text(17,2,(field==2?(project.muted&(1u<<(strip-1))):(solo==strip))?"ON":"OFF");
        else text(16,2,"OPEN");
        for(i=0;i<5;i++){
            if(playing)run(1,0);
            x=4*i;text(x,3,names[i]);v=val(i);
            for(y=0;y<8;y++){
                uint8_t t=(v>>1)==y?(v&1?130:132):y<(v>>1)?134:128;
                tile(x+1,11-y,t);tile(x+2,11-y,t+1);
            }
            number(x+1,12,v);
            if(i){j=i-1;PRO_BANK(4);v=MIX->pan[j]&3;PRO_BANK(3);
                tile(x,13,project.muted&(1<<j)?45:139);text(x+1,13,v==1?"L":v==2?"R":"C");tile(x+2,13,solo==i?51:139);}
        }
        run(26,14);if(playing)run(1,0);
        vumeters(0);tile(4*strip,12,30);text(0,15,field>=4?PAD_LR ":STRIP " PAD_UD ":OPEN":field>=2?PAD_LR ":STRIP " PAD_UD ":SWITCH":PAD_LR ":STRIP " PAD_UD ":VALUE");
        text(0,16,strip?"A:NEXT HOLD A:EDIT":"A:MONITOR");text(0,17,"B:BACK START:PLAY");
    }else{
        memset(attributes+40,0,320);memset(attributes+40,8,20);
        for(i=0;i<5;i++){
            x=4*i;memset(attributes+60+x,i==strip?1:0,3);
            for(y=4;y<12;y++){attributes[20*y+x]=y==4?5:y<7?1:2;attributes[20*y+x+1]=attributes[20*y+x+2]=i==strip?1:6;}
        }
        run(26,15);memset(attributes+320,8,20);
        for(i=0;i<5;i++){
            x=4*i;memset(attributes+240+x,strip==i?1:3,3);
            attributes[260+x]=5;attributes[262+x]=2;
            if(i==strip&&field>=1&&field<=3)attributes[260+x+(field==1?1:field==2?0:2)]=9;
        }
    }
}
static void mixer_input(void){
    uint8_t e=proedges,i,j,*p;
    int8_t d=e&J_UP?1:e&J_DOWN?-1:0;
    if(mixpage){panel_input();if(!playing&&replot)dirty=1;return;}
    if(!e&&playing&&!dirty&&(options&2)&&input_read==input_write)vumeters(1);
    if(holding){
        if(!(prokeys&J_A)){holding=0;field=(field+1)%6;dirty=1;}
        else if((uint16_t)(clock_read()-pressed_at)>=84){holding=0;open_panel();}
        return;
    }
    if(!e)return;dirty=1;
    if(e&J_B){nav=0;b_used=1;return;}
    if(e&J_START){transport();return;}
    if(e&(J_LEFT|J_RIGHT)){strip=(strip+5+(e&J_RIGHT?1:-1))%5;field=0;}
    if(e&J_A){if(strip){holding=1;pressed_at=clock_read();}else{nav=16;run(10,9);}return;}
    if(!d)return;
    if(!strip){if((d>0&&master<15)||(d<0&&master))master+=d;return;}
    i=strip-1;
    if(field>=4){nav=0;studio=1;tab=field==4?5:10;selected=tab==5?5:10;staff=i==3?4:i;gesture=0;return;}
    if(field==3){solo=solo==strip?0:strip;return;}
    mix_change(32+strip*4+field);
    if(!field){p=&project.inst[i].volume;if((d>0&&*p<15)||(d<0&&*p))*p+=d;}
    if(field==1){PRO_BANK(4);MIX->pan[i]=(MIX->pan[i]&252)|(((MIX->pan[i]&3)+d+3)%3);
        if(i==3)for(j=4;j<13;j++)MIX->pan[j]=(MIX->pan[j]&252)|(MIX->pan[i]&3);
        PRO_BANK(3);}
    if(field==2)project.muted^=1<<i;
}

// The lane editor supplies one row of current values and one of proposed
// values. Preview draws only. No project changes until the player presses A.
static void batch_preview(uint8_t color){
    uint8_t x,a,b,t=wave_plot[32],status=wave_plot[33],n=0;
    if(color){
        memset(attributes+20,0,340);memset(attributes+20,9,20);
        memset(attributes+40,3,20);memset(attributes+80,8,20);
        memset(attributes+120,3,20);memset(attributes+180,2,20);
        memset(attributes+220,2,20);memset(attributes+280,3,20);
        for(x=0;x<16;x++){
            attributes[122+x]=wave_plot[x]?3:6;
            attributes[222+x]=wave_plot[x+16]==255?1:wave_plot[x+16]?2:6;
        }
        attributes[82+cursor]=9;return;
    }
    text(2,4,"1   2   3   4");tile(2+cursor,4,30);
    text(1,5,"NOW");text(1,9,"PREVIEW");
    for(x=0;x<16;x++){
        a=wave_plot[x];b=wave_plot[x+16];
        if(a!=b&&b!=255)n++;
        tile(2+x,6,a?a:(x&4?105:96));tile(2+x,11,b==255?56:b?b:(x&4?105:96));
    }
    if(t==9){text(1,13,PAD_LR ":PAN L/C/R");text(1,14,"A:AUTO  C:CENTER");}
    else{text(1,13,"EVERY");tile(7,13,16+(2<<(t-6)));text(9,13,"STEPS");text(1,14,"X : BUSY");}
    if(status)text(1,15,status==2?"BUSY STEPS SKIPPED":status==1?"APPLIED":"NO CHANGE");
    else{number(1,15,n);text(4,15,t==9?"PAN CHANGES":"NEW HITS");}
    text(1,16,"A:APPLY " PAD_LR ":STEP");text(1,17,"SEL:NEXT B:BACK");
}
static const uint8_t note_tiles[]={
    0,0,126,126,126,126,126,126,126,126,126,126,126,126,0,0,
    0,0,127,127,127,127,127,127,127,127,127,127,127,127,0,0,
    0,0,0,255,255,255,255,255,255,255,255,255,0,255,0,0,
    0,0,0,254,254,254,254,254,254,254,254,254,0,254,0,0,
    0,0,128,128,128,128,128,128,128,128,128,128,128,128,0,0,
    0,0,192,192,192,192,192,192,192,192,192,192,192,192,0,0,
    0,0,224,224,224,224,224,224,224,224,224,224,224,224,0,0,
    0,0,240,240,240,240,240,240,240,240,240,240,240,240,0,0,
    0,0,248,248,248,248,248,248,248,248,248,248,248,248,0,0,
    0,0,252,252,252,252,252,252,252,252,252,252,252,252,0,0,
    0,0,254,254,254,254,254,254,254,254,254,254,254,254,0,0
};
static void note_label(uint8_t x,uint8_t y,uint8_t n){
    uint8_t p=(n-1)%12;
    tile(x,y,"CCDDEFFGGAAB"[p]-32);
    if(p==1||p==3||p==6||p==8||p==10)tile(x+1,y,3);
    tile(x+2,y,17+(n-1)/12);
}
static void slide_panel(uint8_t color){
    uint8_t x,y,i,end,head=wave_plot[34],*notes=project.notes[pattern][track],h=notes[head],p;
    if(color){
        memset(attributes+20,0,340);memset(attributes+20,9,20);memset(attributes+40,3,20);
        memset(attributes+80,8,20);memset(attributes+100,6,120);
        for(y=5;y<=10;y++)for(x=0;x<16;x++)
            if(screen[2+x+20*y]>=146)attributes[2+x+20*y]=x==head?1:2;
        memset(attributes+240,3,20);memset(attributes+260,2,20);
        attributes[82+cursor]=9;return;
    }
    uint8_t pcm=track==2&&run(25,224+head)!=255;
    uint16_t bits;GET_SLIDES(bits,pattern,track);
    if(track==2)run(17,12);
    else for(x=0;x<16;x++)wave_plot[50+x]=project.lengths[pattern][track][x]*8;
    if(playing)run(1,0);
    set_bkg_data(146,sizeof(note_tiles)/16,note_tiles);
    memset(screen+20,0,340);
    text(1,1,"NOTE LANES");text(13,1,"STEP");number(17,1,cursor+1);
    text(1,2,track==0?"PU1 SLIDE":track==1?"PU2 SLIDE":pcm?"808 SLIDE":"BASS SLIDE");text(13,2,!h?"EMPTY":(bits&(1u<<head))?"ON":"OFF");
    text(2,4,"1   2   3   4");tile(2+cursor,4,30);
    for(x=0;x<16;x++){
        if(playing&&!(x&3))run(1,0);
        for(y=5;y<=10;y++)tile(x+2,y,x==cursor?130:(x&3)?128:129);
    }
    for(x=0;x<16;x++){
        if(!(p=notes[x]))continue;
        y=p>h+3?5:p+2<h?10:8+h-p;
        end=wave_plot[50+x];
        for(i=x;i<16&&end;i++){
            tile(i+2,y,end<8?149+end:i==x?(end==8?146:147):end==8?149:148);
            end=end>8?end-8:0;
        }
        if(bits&(1u<<x))tile(2+x,11,30);
    }
    if(h){
        end=head+project.lengths[pattern][track][head];
        text(1,12,"FROM");number(6,12,head+1);text(10,12,"TO");number(13,12,end);
        text(1,13,"NOTE");number(6,13,end-head);
        if(pcm){
            uint8_t w=wave_plot[50+head];
            text(10,13,"EST");number(14,13,w>>3);tile(16,13,14);
            tile(17,13,16+(((w&7)*10+4)>>3));
        }
        note_label(1,15,h);text(5,15,">");
        for(i=head+1;i<16&&!notes[i];i++);
        if(i<16)note_label(7,15,notes[i]);else text(7,15,"FREE RISE");
    }else text(2,13,"SELECT A NOTE");
    PRO_BANK(4);p=MIX->motionClock>>6;PRO_BANK(3);
    text(1,14,"SEL+" PAD_LR ":RATE");text(12,14,p==1?"FAST":p==2?"SLOW":"NORM");
    text(1,16,PAD_LR ":STEP " PAD_UD ":SLIDE");text(0,17,playing?"A:STOP SEL:FX B:BACK":"A:LOOP SEL:FX B:BACK");
}

// A 32-sample cycle and a four-frame morph use existing v9 patch fields.
static void wavemaker(uint8_t op,uint8_t *p,Mix *mix){
    static const char * const rows[]={"SOURCE","HARMONIC","BLEND","MORPH TO","CLOCK"};
    static const char * const rates[]={"1/32S","1/16S","1/8S","1/4S"};
    uint8_t i,r=EX[0x1ea5],e=proedges,a,b,v,t,w,x,*m,*env;
    if(op==21){
        if(e&15)EX[0x1ea2]=0;
        if(e&J_UP)EX[0x1ea5]=(r+4)%5;
        if(e&J_DOWN)EX[0x1ea5]=(r+1)%5;
        if(e&(J_LEFT|J_RIGHT)){
            v=r==2||r==3?5:r==4?4:20;
            p[r]=(p[r]+v+(e&J_LEFT?-1:1))%v;
        }
        if(!(e&J_A))return;
        if(playing){EX[0x1ea2]=4;return;}
        if(EX[0x1ea2]!=1){EX[0x1ea2]=1;return;}
        remember_change();
    }else if(op==23){
        memset(attributes,0,360);memset(attributes,9,20);memset(attributes+40,5,100);
        memset(attributes+160+r*20,9,20);memset(attributes+300,8,60);return;
    }
    for(i=0;i<16;i++){
        a=bass_cycles[p[0]][i];b=bass_cycles[p[1]][(i*2)&15]>>4;
        t=p[2];x=((a>>4)*(4-t)+b*t)>>2;
        w=((a&15)*(4-t)+b*t)>>2;
        if(op==21)project.user_wave[i]=(x<<4)|w;
        else wave_plot[1280+i]=(x<<4)|w;
    }
    if(op==21){
        project.inst[2].wave=9;v=p[3];t=p[4];
        PRO_BANK(4);m=mix->mod[2];env=mix->adsr[2];
        m[0]=(m[0]&7)|(v<<4)|((t&1)<<3);m[1]=(m[1]&247)|((t&2)<<2);
        env[0]=(env[0]&1)|(v?230:0);mix->motionClock&=207;
        PRO_BANK(3);mark_changed();EX[0x1ea2]=2;silence();preview_time=clock_read();trigger(2,25);return;
    }
    run(25,213);text(1,0,"WAVE SYNTH");
    for(i=0;i<5;i++)text(2,8+i,rows[i]);
    tile(0,8+r,30);
    for(i=0;i<2;i++)text(11,8+i,bass_names[p[i]]);
    number(12,10,p[2]);text(14,10,"/04");
    text(12,11,p[3]?bass_names[p[3]-1]:"OFF");text(12,12,rates[p[4]]);
    v=EX[0x1ea2];text(1,14,v==1?"REPLACE WAVE?":v==2?"APPLIED":v==4?"STOP PLAYBACK":"32 X 4 BIT");
    text(1,15,PAD_UD ":ROW " PAD_LR ":EDIT");text(1,16,"A:APPLY");text(1,17,"B:BACK START:PLAY");
}
void console_ui(uint8_t op){
    if(op>=21&&op<=23){wavemaker(op,EX+0x1eb1,MIX);return;}
    if(op==12){live_envelope();return;}
    if(op==13){
        extern Project undo_project;
        Instrument *in=project.inst+staff;
        uint8_t old=in->volume;
        in->volume=(old+((proedges&J_RIGHT)?1:15))&15;
        if(screen[20]==30&&screen[61]==128){
            uint8_t y=staff==2?10:11;
            if(screen[20*y+1]==30){
                number(15,y,in->volume);set_bkg_tiles(15,y,2,1,screen+20*y+15);
            }
        }
        if(mix_change(32+staff*8+1))undo_project.inst[staff].volume=old;
        run(25,215);return;
    }
    if(op==11){mix_change(32+staff*8+focus);return;}
    if(op==10){
        scope_cursor[strip-1]=scope_top[strip-1]=0;open_panel();
        menu=strip==4?(is_noise(scope_kind)?noi_fx:drum_fx):!scope_kind?pcm_fx:project.inst[2].wave==PU_BASS?pu_fx:wav_fx;
        total=strip==4?(menu==noi_fx?4:sizeof(drum_fx)):!scope_kind?sizeof(pcm_fx):5;mixpage=2;return;
    }
    if(op>=8){slide_panel(op==9);return;}
    if(op>=6){batch_preview(op==7);return;}
    if(op==4){if(!mixpage)vumeters(1);return;}
    if(op==3){run(17,9);return;}
    if(!op){if(!prokeys&&(!playing||nav!=6))gesture=0;if(nav==6)mixer_input();else run(17,6);}
    else if(nav==6){if(mixpage)panel_draw(op==2);else mixer_draw(op==2);}else run(17,6+op);
}


