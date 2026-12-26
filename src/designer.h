// Bank 19. Called from the synth editor with bank 4 for drawing, 3 for input.
#include "bass.h"
static uint8_t designer_pcm(void){
    uint8_t w=project.inst[2].wave;
    return staff==2&&w>=3&&w<=8;
}
static void designer_tabs(void){
    uint8_t index=mod_page==4?1:mod_page==1?2:mod_page==5?3:mod_page==6?4:0;
    uint8_t x=index*4;
    text(0,1," OSC ENV MOD SEQ FX ");
    memset(attributes+20,8,20);
    if(designer_pcm())memset(attributes+32,6,8);
    tile(x,1,30);memset(attributes+20+x,9,4);
}
static uint8_t pulse_lane(void){return staff<2||PU_LOCK;}
static void design_test(void){
    if(playing)return;
    silence();preview_time=clock_read();
    trigger(staff,staff<2?37:designer_pcm()?1:25);
}
static void design_edit(void){
    uint8_t e=proedges,*a=MIX->adsr[staff],*m=MIX->mod[staff],i,v,step=focus>>3,r=focus&7;
    int8_t d=e&J_RIGHT?1:e&J_LEFT?-1:0;
    uint8_t count=mod_page==4?5:mod_page==6?8:6;
    if(e&J_DOWN)r=(r+1)%count;
    if(e&J_UP)r=(r+count-1)%count;
    focus=(step<<3)|r;
    // During playback only the two row markers need to change immediately.
    // The existing delayed refresh updates the coloured segment and nodes.
    if(playing&&mod_page==4&&(e==J_UP||e==J_DOWN)&&screen[24]==30&&screen[62]==128){
        uint8_t prev=(r+(e==J_UP?1:4))%5;
        if(screen[180+20*prev]==30){
            extern uint8_t osc_pending;
            tile(0,9+prev,0);tile(0,9+r,30);
            set_bkg_tile_xy(0,9+prev,0);set_bkg_tile_xy(0,9+r,30);
            if(_cpu==CGB_TYPE){
                memset(attributes+180+20*prev,0,20);
                memset(attributes+180+20*r,9,20);
                if(prev)memset(attributes+190+20*prev,1,5);
                if(r)memset(attributes+190+20*r,1,5);
                VBK_REG=1;
                set_bkg_tiles(0,9+prev,20,1,attributes+180+20*prev);
                set_bkg_tiles(0,9+r,20,1,attributes+180+20*r);
                VBK_REG=0;
            }
            osc_pending=14;dirty=0;return;
        }
    }
    if(mod_page==5&&r==1&&d){focus=(((step+d)&3)<<3)|1;return;}
    if(mod_page==6){
        if(!(e&J_A))return;
    }else if(!d){if(e&J_A)design_test();return;}
    if((playing||EX[0x1ff5])&&mod_page==4&&r){run(14,12);return;}
    if(!gesture){remember_change();gesture=1;}mark_changed();
    PRO_BANK(4);
    if(mod_page==4){
        if(!r)a[0]^=1;
        else{a[0]|=1;a[r]=(a[r]&240)|((a[r]+d)&15);}
    }else if(mod_page==6){
        // FX stamps are editable motion patterns, not audio buffers.
        static const uint8_t fx[8][5]={
            {2,16,32,16,32},{2,0,192,0,192},{2,128,64,0,0},
            {2,0,80,96,128},{0,0,0,0,0},
            {110,0,64,0,128},{146,16,96,32,144},{194,0,64,128,64}
        };
        a[0]=(a[0]&1)|fx[r][0];
        if(r==3)a[0]|=228;
        if(r>=5){
            Instrument *in=project.inst+staff;
            if(pulse_lane())in->duty=r==5?0:r==6?1:2;
            else in->wave=r==5?1:r==6?0:FIRST_BASS;
            m[0]=(m[0]&247)|(r==6?8:0);m[1]=(m[1]&247)|(r==7?8:0);
        }
        for(i=1;i<=4;i++)a[i]=(a[i]&15)|fx[r][i];
    }else if(!r)a[0]^=2;
    else{
        a[0]|=2;
        if(r==2){
            v=(((m[0]>>3)&1)|((m[1]>>2)&2));
            i=2*staff;
            if((MIX->motionClock>>i)&3)v=3+((MIX->motionClock>>i)&3);
            v=(v+7+d)%7;
            MIX->motionClock=(MIX->motionClock&~(3u<<i))|((v>=4?v-3:0)<<i);
            if(v>=4)v=2;
            m[0]=(m[0]&247)|((v&1)<<3);m[1]=(m[1]&247)|((v&2)<<2);
        }else if(r==3)a[1+step]-=d*64;
        else if(r==4){v=a[1+step];a[1+step]=(v&207)|((v+d*16)&48);}
        else if(!step){
            if(pulse_lane())project.inst[staff].duty=(project.inst[staff].duty+d)&3;
            else{v=project.inst[staff].wave;project.inst[staff].wave=d>0?(v==0?FIRST_BASS:v==FIRST_BASS?1:v==1?2:0):(v==0?2:v==2?1:v==1?FIRST_BASS:0);}
        }
        else{
            i=2*step;v=((a[0]>>i)+d)&3;
            a[0]=(a[0]&~(3u<<i))|(v<<i);
        }
    }
    PRO_BANK(3);design_test();
}
static void design_panel(void){
    static const char * const env_names[]={"ADSR","ATTACK","DECAY","SUSTAIN","RELEASE"};
    static const char * const fx_names[]={"PING PONG","CHOP","PUMP","ORBIT","CLEAR SEQ","ACID BASS","PLUGG KEY","TRAP SUB"};
    static const char * const seq_names[]={"MOTION","TABLE A","TIME","LEVEL","PAN","DUTY"};
    static const char * const times[]={"1/32S","1/16S","1/8S","1/4S","1/16","1/8","1/4"};
    static const char * const vols[]={"FULL","HALF","1/4","CUT"};
    static const char * const pans[]={"BASE","LEFT","RIGHT","CTR"};
    static const char * const wave_names[]={"BASE","SINE","SAW","SQR"};
    static const char * const duty_names[]={"12.5%","25%","50%","75%"};
    uint8_t r=focus&7,step=focus>>3,i,x,y,v,c=staff==2?5:staff+2;
    uint8_t *a=MIX->adsr[staff],*m=MIX->mod[staff];
    uint8_t resident=screen[24]==30&&screen[62]==128&&screen[157]==207;
    // FX and SEQ share the same 32 tiles. All four percent signs identify
    // the previous complete bank-0 panel before the header clears its rows.
    if(mod_page!=4&&(screen[143]!=204||screen[148]!=204||screen[153]!=204||screen[158]!=204))run(31,32);
    run(13,4);memset(screen+20,0,340);memset(attributes+20,0,340);
    designer_tabs();
    text(1,2,staff==0?"PU1":staff==1?"PU2":PU_LOCK?BPU?"BASS PU2":"BASS PU1":designer_pcm()?"808 PCM":"BASS WAV");
    memset(attributes+40,c,9);
    if(mod_page==4){
        text(11,2,"ENVELOPE");
        run(31,resident?33:38);
        MIX_AUDIO_YIELD();
        for(i=0;i<5;i++){
            y=9+i;text(2,y,env_names[i]);v=a[i]&15;
            if(!i)text(15,y,v&1?"ON":"OFF");
            else{
                uint8_t pos=2+(v*7)/3;
                number(16,y,v);
                for(x=0;x<5;x++)tile(10+x,y,x<(pos>>3)?217:x==(pos>>3)?208+(pos&7):216);
            }
        }
    }else{
        text(10,2,mod_page==6?"SEQ STAMP":"4 STEPS");
        for(i=0,x=1;i<4;i++,x+=5){
            uint8_t level=a[i+1]>>6,ink=mod_page==5&&step==i?1:c;
            uint8_t *t=screen+60+x,*p=attributes+60+x;
            if(!(i&1))MIX_AUDIO_YIELD();
            t[0]=16;t[1]=17+i;
            v=i?(a[0]>>(2*i))&3:0;
            if(pulse_lane())v=(project.inst[staff].duty+v)&3;
            else if(v)v=v==3?2:v+4;
            else{v=project.inst[2].wave;v=v==0?4:v==1?6:v==2?2:v==FIRST_BASS?5:7;}
            t[2]=v==7?10:205+v;p[0]=p[1]=p[2]=ink;
            v=180+level*6;
            for(y=0;y<3;y++){
                t+=20;p+=20;
                t[0]=v++;t[1]=v++;p[0]=p[1]=ink;
            }
            text(x-1,7,level==0?"100":level==1?" 50":level==2?" 25":"  0");
            t[22]=204;t[40]="-LRC"[(a[i+1]>>4)&3]-32;
            memset(p+19,ink,4);p[40]=ink;
        }
        MIX_AUDIO_YIELD();
        if(mod_page==6){
            uint8_t first=r>4?r-4:0;
            for(i=0;i<5;i++)text(3,i+9,fx_names[first+i]);
            number(15,9,r+1);text(17,9,"/8");r-=first;
            text(1,14,a[0]&2?"MOTION ON":"MOTION OFF");
        }else{
            for(i=0;i<6;i++)text(2,i+9,i==5&&!pulse_lane()?"WAVE":seq_names[i]);
            text(13,9,a[0]&2?"ON":"OFF");number(13,10,step+1);
            v=(MIX->motionClock>>(staff+staff))&3;
            text(13,11,times[v?3+v:((m[0]>>3)&1)|((m[1]>>2)&2)]);
            text(13,12,vols[a[step+1]>>6]);text(13,13,pans[(a[step+1]>>4)&3]);
            v=step?(a[0]>>(step*2))&3:0;
            if(pulse_lane())text(13,14,duty_names[(project.inst[staff].duty+v)&3]);
            else text(13,14,step?wave_names[v]:project.inst[2].wave==FIRST_BASS?"SINE":project.inst[2].wave==0?"TRI":project.inst[2].wave==1?"SAW":project.inst[2].wave==2?"SQR":"OSC");
        }
    }
    tile(0,9+r,30);memset(attributes+180+20*r,9,20);
    if(mod_page==4&&r)memset(attributes+190+20*r,1,5);
    text(0,16,mod_page==4?PAD_UD ":ROW " PAD_LR ":SET":mod_page==6?PAD_UD ":PICK A:STAMP":PAD_UD ":ROW " PAD_LR ":SET A:GO");
    text(0,17,mod_page==4?"A:TEST SEL:TAB B:OSC":mod_page==6?"SEL:LAB    B:OSC":"SEL:TAB    B:OSC");memset(attributes+320,8,40);
}
