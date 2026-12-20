#pragma bank 12
#include "studio.h"
uint8_t env_active,peaks[13],osc_note;
typedef struct {uint8_t a,d,s,r,top,hi,now,stage,base;uint16_t time;} Envelope;
static Envelope env[3];
static void begin(uint8_t ch){
    Envelope *q=env+ch;
    uint8_t *p=MIX->adsr[ch];
    PRO_BANK(4);
    if(p[0]){
        q->a=p[1]*6;q->d=p[2]*8;q->s=p[3];q->r=p[4]*8;
        PRO_BANK(3);
        q->top=playing?levels[ch]:project.inst[ch].volume;
        q->s=(q->top*q->s+7)/15;q->hi=128|(frequencies[osc_note-1]>>8);
        q->now=255;q->stage=0;q->time=clock_read();
        env_active|=1<<ch;
    }
    PRO_BANK(3);
}
static void release(uint8_t ch){
    Envelope *q=env+ch;
    if(q->stage)return;
    q->stage=1;q->time=clock_read();q->base=q->now==255?0:q->now;
}
static void tick(void){
    uint8_t ch,v;
    uint16_t now=clock_read(),dt;
    for(ch=0;ch<3;ch++)if(env_active&(1<<ch)){
        Envelope *q=env+ch;
        if(!playing&&(uint16_t)(now-preview_time)>180)release(ch);
        dt=now-q->time;
        if(q->stage){
            if(dt>=q->r){v=0;env_active&=~(1<<ch);}
            else v=q->base-(dt*q->base)/q->r;
        }else if(dt<q->a)v=(dt*q->top)/q->a;
        else if((dt-=q->a)<q->d)v=q->top-(dt*(q->top-q->s))/q->d;
        else v=q->s;
        if(v==q->now)continue;
        q->now=v;
        if(!ch){NR12_REG=v<<4;if(v)NR14_REG=q->hi;}
        if(ch==1){NR22_REG=v<<4;if(v)NR24_REG=q->hi;}
        if(ch==2&&!pcm_active[0]&&!pcm_active[1]&&!pcm_active[2]&&!pcm_active[3])
            NR32_REG=v>10?32:v>5?64:v?96:0;
    }
}
static const char * const names[]={"PULSE 1","PULSE 2","WAV GB"};
static const char * const duty[]={"1/8","1/4","1/2","3/4"};
static const char * const waves[]={"TRI","SAW","SQR","808","SNARE","HAT","CLAP","PERC","CRASH","DRAW"};
static const char * const labels[]={"SHAPE","LEVEL","ADSR","ATTACK","DECAY","SUSTAIN","RELEASE"};
static const uint8_t widths[]={2,4,8,12};
static uint8_t point(uint8_t x){
    Instrument *in=project.inst+staff;
    uint8_t w=in->wave;
    if(staff<2)return x<widths[in->duty]?14:1;
    if(!w)return x<8?2*x:30-2*x;
    if(w==1)return x;
    if(w==2)return x<8?15:0;
    if(w==9)return project.user_wave[x]>>4;
    return ((const uint8_t*)0x6400)[(w-3)*208+16*project.song[w+5]+x];
}
static void preview(void){
    uint8_t i,x,y,v,h,old=0,choice=0,shape;
    for(i=0;i<6;i++)if(screen[82+40*i]==30)choice=i;
    memset(screen+320,0,40);
    for(i=0;i<16;i++){
        if(track<2){
            shape=choice==4?project.inst[track].duty:choice==2?1:choice==3?0:2;
            v=i<widths[shape]?1:14;
        }else if(!choice)v=15-((const uint8_t*)0x6400)[16*project.song[8]+i];
        else if(choice==1)v=15-(project.user_wave[i]>>4);
        else if(choice==2)v=i<8?15-2*i:2*i-15;
        else if(choice==3)v=15-i;
        else v=i<8?0:15;
        y=16+(v>>3);x=2+i;
        for(h=16;h<=17;h++){
            uint8_t code=h==y?(v&7):8;
            if(i&&((old^v)&8))code=h==y?(v&7)+9:17;
            if(_cpu==CGB_TYPE)tile(x,h,code==17?94:code==16?95:112+code);
            else if(h==y)tile(x,h,7);
        }
        old=v;
    }
}
uint8_t mod_page;
static uint8_t notice;
static const char * const modnames[]={"VIBRATO","LFO RATE","ARP","OCTAVE","RANDOM","RESET","SAVE PRESET","LOAD PRESET"};
static const char * const arpnames[]={"OFF","MIN","MAJ"};
static void mod_draw(void){
    uint8_t i,y,*m=MIX->mod[staff],sample=staff==2&&project.inst[2].wave==3;
    text(3,1,"MOD / PRESET");
    for(i=0;i<8;i++){
        y=6+i;
        if(sample&&i<3){
            text(4,y,i==0?"DRIVE":i==1?"GLIDE":"DECAY");
            number(14,y,i==0?MIX->drive:i==1?MIX->glide:MIX->decay);
        }else{
            text(4,y,modnames[i]);
            if(i<2)number(14,y,m[i]);
            if(i==2)text(13,y,arpnames[m[i]%3]);
        }
        if(i==3)text(13,y,m[3]==1?"+1":m[3]==2?"-1":" 0");
        if(i==focus){tile(2,y,30);memset(attributes+20*y+2,9,16);}
    }
    text(3,14,notice==1?"SAVED":notice==2?"LOADED":notice==3?"EMPTY":"LR:EDIT A:USE");
    text(1,16,"SELECT:OSC / ENV");
}
static void preset(uint8_t save){
    uint8_t buf[28],*slot=EX+128+32*staff;
    if(save){
        memcpy(buf,project.inst+staff,4);memcpy(buf+4,project.user_wave,16);
        PRO_BANK(4);memcpy(buf+20,MIX->adsr[staff],5);PRO_BANK(15);
        memcpy(slot+1,buf,25);slot[0]=181;PRO_BANK(3);notice=1;
    }else{
        PRO_BANK(15);if(slot[0]!=181){PRO_BANK(3);notice=3;return;}
        memcpy(buf,slot+1,25);PRO_BANK(3);remember_change();mark_changed();
        memcpy(project.inst+staff,buf,4);if(staff==2)memcpy(project.user_wave,buf+4,16);
        PRO_BANK(4);memcpy(MIX->adsr[staff],buf+20,5);PRO_BANK(3);notice=2;
    }
}
static void mod_edit(int8_t dx){
    uint8_t e=proedges,*p,n,v;
    Instrument *in=project.inst+staff;
    notice=0;
    if(e&J_DOWN)focus=(focus+1)&7;
    if(e&J_UP)focus=(focus+7)&7;
    if(focus>=6&&(e&J_A)){preset(focus==6);return;}
    if(focus<4&&dx){
        if(!gesture){remember_change();gesture=1;}mark_changed();
        PRO_BANK(4);p=MIX->mod[staff]+focus;n=focus<2?8:3;
        if(staff==2&&in->wave==3&&focus<3){
            p=focus==0?&MIX->drive:focus==1?&MIX->glide:&MIX->decay;
            n=focus==0?8:focus==1?9:13;
        }
        *p=(*p+n+dx)%n;PRO_BANK(3);
    }
    if((e&J_A)&&(focus==4||focus==5)){
        remember_change();mark_changed();v=clock_read();
        in->duty=focus==4?v&3:2;in->decay=focus==4?(v>>2)&7:3;in->volume=12;
        in->wave=staff==2&&focus==4?v%3:0;
        PRO_BANK(4);p=MIX->adsr[staff];memset(p,0,5);p[2]=3;p[3]=10;p[4]=3;
        memset(MIX->mod[staff],0,4);PRO_BANK(3);
    }
    if(!playing&&(e&J_A)){silence();preview_time=clock_read();trigger(staff,staff<2?37:in->wave==3?1:25);}
}
static void render(void){
    uint8_t i,x,y,v,h,old=0,*p=MIX->adsr[staff];
    Instrument *in=project.inst+staff;
    uint8_t sample=staff==2&&in->wave>=3&&in->wave<=8;
    memset(screen+42,0,16);text(3,2,names[staff]);text(11,2,"SEL LR");
    for(i=0;i<16;i++){
        v=15-point(i);x=i+2;y=4+(v>>3);
        for(h=4;h<=5;h++){
            uint8_t code=h==y?(v&7):8;
            if(i&&((old^v)&8))code=h==y?(v&7)+9:17;
            if(_cpu==CGB_TYPE){tile(x,h,code==17?94:code==16?95:112+code);attributes[20*h+x]=10;}
            else if(h==y)tile(x,h,7);
        }
        old=v;
    }
    if(mod_page){mod_draw();return;}
    for(i=0;i<(sample?3:7);i++){
        y=7+i;text(4,y,!i&&staff<2?"DUTY":sample&&i==2?"SAMPLE":labels[i]);
        if(!i)text(12,y,staff==2?waves[in->wave]:duty[in->duty]);
        else if(i==1)number(13,y,in->volume);
        else if(sample)number(13,y,project.song[in->wave+5]+1);
        else if(i==2)text(12,y,p[0]?"ON":"OFF");
        else number(13,y,p[i-2]);
        if(i==focus){tile(2,y,30);memset(attributes+20*y+2,9,16);}
        else memset(attributes+20*y+2,i>2&&!p[0]?6:0,16);
    }
    if(sample){text(3,11,"SELECT FOR FX");text(3,12,"DRIVE GLIDE");text(3,13,"AND DECAY");}
    if(!sample&&p[0]&&_cpu==CGB_TYPE){
        uint8_t a=1+(p[1]>>2),d=1+(p[2]>>2),r=1+(p[4]>>2),s=p[3]>>1;
        for(i=0;i<16;i++){
            if(i<a)v=7*i/a;
            else if(i<a+d)v=7-(7-s)*(i-a)/d;
            else if(i<16-r)v=s;
            else v=s*(15-i)/r;
            tile(2+i,14,119-v);attributes[282+i]=11;
        }
    }
    if(staff==2&&in->wave==9)text(3,14,"SEL+A:DRAW");
    text(1,16,"A:TEST SELECT:MOD");
}
static void edit_osc(void){
    uint8_t e=proedges,k=prokeys;
    int8_t dx=(e&J_RIGHT)?1:(e&J_LEFT)?-1:0;
    Instrument *in=project.inst+staff;
    uint8_t w=in->wave,n=staff==2&&w>=3&&w<=8?3:7,*p;
    if((k&J_SELECT)&&dx){staff=(staff+3+dx)%3;focus=0;return;}
    if((k&J_SELECT)&&(e&J_A)&&staff==2&&w==9){studio=drum_piano=0;page=5;return;}
    if(e==J_SELECT){mod_page^=1;focus=notice=0;return;}
    if(mod_page){mod_edit(dx);return;}
    if(e&J_DOWN)focus=(focus+1)%n;
    if(e&J_UP)focus=(focus+n-1)%n;
    if(dx){
        if(!gesture){remember_change();gesture=1;}mark_changed();
        if(!focus){
            if(staff<2){in->wave=0;in->duty=(in->duty+4+dx)&3;}
            else{
                uint8_t shape=((w==9?4:w>2?3:w)+5+dx)%5;
                in->wave=shape==4?9:shape;
            }
        }else if(focus==1)in->volume=(in->volume+16+dx)&15;
        else if(n==3){p=&project.song[w+5];*p=(*p+13+dx)%13;}
        else{
            PRO_BANK(4);p=MIX->adsr[staff];
            if(focus==2)p[0]^=1;
            else{p[0]=1;p[focus-2]=(p[focus-2]+16+dx)&15;}
            PRO_BANK(3);
        }
    }
    if(!playing&&(dx||(e&J_A))){
        silence();preview_time=clock_read();trigger(staff,staff<2?37:in->wave==3?1:25);
    }
}
void synth_bank(uint8_t op){
    if(op==9){
        uint8_t i,v;
        const uint8_t *s=(const uint8_t*)0x6400+208u*(proarg-3)+16*propmode;
        for(i=0;i<16;i++){
            v=15-s[i];tile(i+2,4+(v>>3),_cpu==CGB_TYPE?112+(v&7):7);
        }
    }else if(!op){
        uint8_t j;
        for(j=0;j<3;j++){
            uint8_t *p=MIX->adsr[j];p[2]=3;p[3]=10;p[4]=3;
        }
    }else if(op==8){
        uint8_t i;
        const uint8_t *s=(const uint8_t*)0x6400+208u*rack_row+16*project.song[8+rack_row];
        for(i=0;i<16;i++)tile(i+3,2,112+((15-s[i])>>1));
    }else if(op>=10)begin(op-10);
    else if(op>=5)release(op-5);
    else if(op==4)preview();else if(op==1)tick();
    else if(op==2)render();
    else if(op==3)edit_osc();
}

