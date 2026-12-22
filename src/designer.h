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
    if(mod_page==5&&r==1&&d){focus=(((step+d)&3)<<3)|1;return;}
    if(mod_page==6){
        if(!(e&J_A))return;
    }else if(!d){if(e&J_A)design_test();return;}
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
// Three tile rows per fader, with a continuous rail and a single handle.
static const uint8_t fader_art[]={
    0,127,127,127,127,127,127,0,15,3,15,3,15,3,15,3,
    0,254,254,254,254,254,254,0,240,192,240,192,240,192,240,192,
    15,3,15,3,15,3,15,3,15,3,15,3,15,3,15,3,
    240,192,240,192,240,192,240,192,240,192,240,192,240,192,240,192,
    15,3,15,3,15,3,15,3,15,3,15,3,15,3,15,3,
    240,192,240,192,240,192,240,192,240,192,240,192,240,192,240,192,
    12,3,12,3,12,3,12,3,12,3,12,3,12,3,12,3,
    48,192,48,192,48,192,48,192,48,192,48,192,48,192,48,192,
    12,3,12,3,0,127,127,127,127,127,127,0,15,3,15,3,
    48,192,48,192,0,254,254,254,254,254,254,0,240,192,240,192,
    15,3,15,3,15,3,15,3,15,3,15,3,15,3,15,3,
    240,192,240,192,240,192,240,192,240,192,240,192,240,192,240,192,
    12,3,12,3,12,3,12,3,12,3,12,3,12,3,12,3,
    48,192,48,192,48,192,48,192,48,192,48,192,48,192,48,192,
    12,3,12,3,12,3,12,3,12,3,12,3,12,3,0,127,
    48,192,48,192,48,192,48,192,48,192,48,192,48,192,0,254,
    127,127,127,127,127,0,15,3,15,3,15,3,15,3,15,3,
    254,254,254,254,254,0,240,192,240,192,240,192,240,192,240,192,
    12,3,12,3,12,3,12,3,12,3,12,3,12,3,12,3,
    48,192,48,192,48,192,48,192,48,192,48,192,48,192,48,192,
    12,3,12,3,12,3,12,3,12,3,12,3,12,3,12,3,
    48,192,48,192,48,192,48,192,48,192,48,192,48,192,48,192,
    12,3,12,3,12,3,12,3,0,127,127,127,127,127,127,0,
    48,192,48,192,48,192,48,192,0,254,254,254,254,254,254,0,
    98,98,100,100,8,8,16,16,38,38,70,70,0,0,0,0,
};
// Five tile rows in the existing waveform buffer. The hold is illustrative.
static void env_dot(uint8_t x,uint8_t y,uint8_t ink){
    uint8_t *p=wave_plot+((uint16_t)(y>>3)<<8)+((uint16_t)(x&248)<<1)+((y&7)<<1);
    static const uint8_t mask[]={128,64,32,16,8,4,2,1};
    uint8_t b=mask[x&7];
    if(ink&1)p[0]|=b;else p[0]&=~b;
    if(ink&2)p[1]|=b;else p[1]&=~b;
}
static void env_graph(uint8_t *a,uint8_t r,uint8_t c){
    uint8_t px[5],py[5],i,x,y,j,k,v;
    int16_t h,inc;
    px[0]=2;px[1]=7+2*(a[1]&15);px[2]=px[1]+6+2*(a[2]&15);
    px[3]=119-2*(a[4]&15);px[4]=124;
    py[0]=py[4]=36;py[1]=3;py[2]=py[3]=34-2*(a[3]&15);
    MIX_AUDIO_YIELD();
    memset(wave_plot,0,1280);
    for(j=0;j<80;j++)wave_plot[16u*j+8]=8;
    for(i=1;i<=4;i++){
        h=py[i-1]*128;inc=((int16_t)py[i]-py[i-1])*128/(px[i]-px[i-1]);
        for(x=px[i-1];x<px[i];x++,h+=inc){
            if(!(x&7))MIX_AUDIO_YIELD();
            y=(h+64)>>7;
            if(!(x&1))for(j=y+3;j<38;j+=3)env_dot(x,j,1);
            k=(h+inc+64)>>7;
            if(y>k){v=k;k=y;y=v;}
            do{env_dot(x,y,3);env_dot(x,y+1,3);}while(++y<=k);
        }
    }
    for(i=1;i<=4;i++){
        MIX_AUDIO_YIELD();
        v=r==i?3:2;
        for(x=px[i]-v;x<=px[i]+v;x++)for(y=py[i]-v;y<=py[i]+v;y++)
            env_dot(x,y,x==px[i]-v||x==px[i]+v||y==py[i]-v||y==py[i]+v?3:r==i?2:0);
    }
    // Four 40-pixel sliders using a shared set of ten tile shapes.
    memset(wave_plot+1280,0,160);
    for(i=0;i<9;i++){
        uint8_t *p=wave_plot+1280+16*i;
        p[8]=255;
        if(i<8){
            v=128>>i;
            for(j=1;j<=6;j++)p[2*j+1]=v|(v>>1)|(v<<1);
            p[9]|=(uint8_t)(255u<<(7-i));
        }
    }
    wave_plot[1432]=wave_plot[1433]=255;
    for(i=0;i<90;i+=15){
        MIX_AUDIO_YIELD();
        set_bkg_data(128+i,15,wave_plot+16u*i);
    }
    MIX_AUDIO_YIELD();
    for(y=0;y<5;y++)for(x=0;x<16;x++){
        tile(x+2,y+3,128+16*y+x);
        attributes[62+20*y+x]=r&&x*8<=px[r]&&x*8+7>=px[r-1]?1:c;
    }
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
    run(13,4);memset(screen+20,0,340);memset(attributes+20,0,340);
    designer_tabs();
    text(1,2,staff==0?"PU1":staff==1?"PU2":PU_LOCK?"BASS PU1":designer_pcm()?"808 PCM":"BASS WAV");
    memset(attributes+40,c,9);
    if(mod_page==4){
        text(11,2,"ENVELOPE");
        env_graph(a,r,c);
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
        // One glyph per motion step. Pulse width and WAV changes follow the same
        // encoded offsets as the audio routine, including the base oscillator.
        static const uint8_t shapes[]={
            128,128,192,192,192,192,192,192,192,192,192,192,127,127,0,0,
            192,192,96,96,96,96,96,96,96,96,96,96,63,63,0,0,
            240,240,24,24,24,24,24,24,24,24,24,24,15,15,0,0,
            252,252,6,6,6,6,6,6,6,6,6,6,3,3,0,0,
            16,16,40,40,40,40,68,68,68,68,130,130,1,1,0,0,
            96,96,80,80,144,144,153,153,9,9,10,10,6,6,0,0,
            3,3,5,5,9,9,17,17,33,33,65,65,129,129,0,0
        };
        set_bkg_data(205,7,shapes);
        set_bkg_data(180,sizeof(fader_art)/16,fader_art);
        for(i=0;i<4;i++){
            uint8_t level=a[i+1]>>6,ink=mod_page==5&&step==i?1:c;
            x=1+i*5;
            number(x,3,i+1);
            v=i?(a[0]>>(2*i))&3:0;
            if(pulse_lane())v=(project.inst[staff].duty+v)&3;
            else if(v)v=v==3?2:v+4;
            else{v=project.inst[2].wave;v=v==0?4:v==1?6:v==2?2:v==FIRST_BASS?5:7;}
            tile(x+2,3,v==7?10:205+v);attributes[62+x]=ink;
            for(y=0;y<3;y++){
                v=180+level*6+y*2;
                tile(x,4+y,v);tile(x+1,4+y,v+1);
                memset(attributes+80+20*y+x,ink,2);
            }
            text(x-1,7,level==0?"100":level==1?" 50":level==2?" 25":"  0");
            tile(x+2,7,204);
            tile(x,8,"-LRC"[(a[i+1]>>4)&3]-32);
            memset(attributes+60+x,ink,2);memset(attributes+139+x,ink,4);
            attributes[160+x]=ink;
        }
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
