#pragma bank 12
#include "studio.h"
#include "bass.h"
void bass_gain(uint8_t vol);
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
        if(!ch||(ch==2&&PU_LOCK)){NR12_REG=v<<4;if(v)NR14_REG=q->hi;continue;}
        if(ch==1){NR22_REG=v<<4;if(v)NR24_REG=q->hi;}
        if(ch==2&&project.inst[2].wave==3){
            if(pcm_active[2]&&!borrowed[2]&&!pcm_kind[2])bass_gain(v);
            else if(!pcm_active[2])env_active&=~4;
            continue;
        }
        if(ch==2&&!pcm_active[0]&&!pcm_active[1]&&!pcm_active[2]&&!pcm_active[3])
            NR32_REG=v>10?32:v>5?64:v?96:0;
    }
}
static const char * const names[]={"PULSE 1","PULSE 2","WAV GB"};
static const char * const duty[]={"1/8","1/4","1/2","3/4"};
static const char * const waves[]={"TRI","SAW","SQR","808","SNARE","HAT","CLAP","PERC","CRASH","DRAW"};
static const char * const labels[]={"SHAPE","LEVEL","ADSR","ATTACK","DECAY","SUSTAIN","RELEASE"};
static const uint8_t widths[]={2,4,8,12};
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
static const char * const modnames[]={"VIBRATO","LFO RATE","ARP","OCTAVE","RANDOM","RESET","SAVE PRESET","LOAD PRESET","TONE","PWM","DETUNE"};
static const char * const tones[]={"CLEAN","SOFT","HOLLOW","PLUCK","BELL","ORGAN","LEAD","PAD","SUB","TICK","ACID","MIN ARP","MAJ ARP","GLASS","BRASS","WOBBLE"};
static const char * const arpnames[]={"OFF","MIN","MAJ"};
static void preset(uint8_t save){
    // Keep the 29-byte preset off the small DMG interrupt stack.
    uint8_t *buf=wave_plot+1984,*slot=EX+128+32*staff;
    if(save){
        memcpy(buf,project.inst+staff,4);memcpy(buf+4,project.user_wave,16);
        PRO_BANK(4);memcpy(buf+20,MIX->adsr[staff],5);memcpy(buf+25,MIX->mod[staff],4);PRO_BANK(15);
        memcpy(slot+1,buf,29);slot[0]=182;PRO_BANK(3);notice=1;
    }else{
        PRO_BANK(15);if(slot[0]!=181&&slot[0]!=182){PRO_BANK(3);notice=3;return;}
        memset(buf+25,0,4);memcpy(buf,slot+1,slot[0]==181?25:29);PRO_BANK(3);remember_change();mark_changed();
        memcpy(project.inst+staff,buf,4);if(staff==2)memcpy(project.user_wave,buf+4,16);
        PRO_BANK(4);memcpy(MIX->adsr[staff],buf+20,5);memcpy(MIX->mod[staff],buf+25,4);PRO_BANK(3);notice=2;
    }
}
static void mod_edit(int8_t dx){
    uint8_t e=proedges,*p,n,v;
    Instrument *in=project.inst+staff;
    notice=0;
    uint8_t count=staff<2?11:8,id;
    if(e&J_DOWN)focus=(focus+1)%count;
    if(e&J_UP)focus=(focus+count-1)%count;
    id=staff<2?(focus+8)%11:focus;
    if(id>=6&&id<8&&(e&J_A)){preset(id==6);return;}
    if(id>=8&&dx){
        if(!gesture){remember_change();gesture=1;}mark_changed();
        PRO_BANK(4);p=MIX->mod[staff]+(id==8?2:id-9);
        v=((*p>>4)+dx+(id==10?15:16))%(id==10?15:16);
        if(id==8){proarg=v;run(11,21);}else *p=(*p&15)|(v<<4);
        PRO_BANK(3);
    }
    if(id<4&&dx){
        if(!gesture){remember_change();gesture=1;}mark_changed();
        PRO_BANK(4);p=MIX->mod[staff]+id;n=id<2?8:3;
        if(staff==2&&in->wave==3&&id<3){
            p=id==0?&MIX->drive:id==1?&MIX->glide:&MIX->decay;
            n=id==0?8:id==1?9:13;
            if(id==2&&MIX->adsr[staff][0]){p=MIX->adsr[staff]+2;n=16;}
        }
        *p=(*p&240)|(((*p&15)+n+dx)%n);PRO_BANK(3);
    }
    if((e&J_A)&&(id==4||id==5)){
        remember_change();mark_changed();v=clock_read();
        in->duty=id==4?v&3:2;in->decay=id==4?(v>>2)&7:3;in->volume=12;
        in->wave=staff==2&&id==4?v%3:0;
        PRO_BANK(4);p=MIX->adsr[staff];memset(p,0,5);p[2]=3;p[3]=10;p[4]=3;
        memset(MIX->mod[staff],0,4);PRO_BANK(3);
    }
    if(!playing&&((e&J_A)||(dx&&staff<2))){silence();if(staff==2&&in->wave==3&&dx){notice=4;return;}preview_time=clock_read();trigger(staff,staff<2?37:in->wave==3?1:25);}
}
static void osc_panel(void){
    static uint8_t last_staff,last_shape,last_level,last_sample,last_drive;
    Instrument *in=project.inst+staff;
    uint8_t w=in->wave,sample=staff==2&&w>=4&&w<=8;
    uint8_t *env=MIX->adsr[staff],shape=staff<2?in->duty:w==PU_BASS?PU_BASS+in->duty:w,bank=staff==2&&w>=3&&w<=8?project.song[w+5]:0;
    uint8_t i,x,y,id,v,t=128,first=focus>2?focus-2:0,thumb=9+focus,fill;
    uint8_t *m=MIX->mod[staff],bass=staff==2&&w==3;
    if(mod_page){
        if(staff<2){if(first>7)first=7;thumb=9+(focus*6+5)/10;}
        else{if(first>4)first=4;thumb=9+(focus*6+3)/7;}
    }
    if(screen[21]!=(mod_page?45:47)||(mod_page&&notice==2)||screen[61]!=128||last_staff!=staff||last_shape!=shape||
       last_level!=in->volume||last_sample!=bank||last_drive!=MIX->drive){
        last_staff=staff;last_shape=shape;last_level=in->volume;last_sample=bank;last_drive=MIX->drive;
        proarg=staff;propmode=sample||bass?w-3:10;run(11,14);PRO_BANK(4);
    }
    run(13,4);
    memset(screen+20,0,340);memset(attributes+20,0,340);
    text(1,1,mod_page?"MOD / PRESET":"OSC / ADSR");number(13,1,focus+1);tile(15,1,15);number(16,1,mod_page?staff<2?11:8:sample?3:7);tile(19,1,5);
    if(staff==2&&!sample&&!mod_page){
        text(0,2,bass?"ENG:PCM":PU_LOCK?"ENG:PU1":"ENG:WAV");
        tile(8,2,focus==7?30:28);
    }else text(1,2,bass?"808 PCM":names[staff]);text(10,2,staff==2&&w==9?"SEL+A:DRAW":"SEL+A:WAVE");
    memset(attributes+20,9,20);memset(attributes+33,8,5);memset(attributes+41,3,9);
    if(!mod_page&&staff==2&&focus==7)memset(attributes+40,9,9);
    memset(attributes+50,1,10);memset(attributes+60,2,120);
    for(y=3;y<=8;y++)for(x=1;x<19;x++)tile(x,y,t++);
    if(mod_page||(!sample&&staff!=2)){
        for(y=9;y<17;y++){tile(19,y,y==9?248:y==16?249:245);attributes[20*y+19]=1;}
        tile(19,thumb,246);tile(19,thumb+1,247);
    }
    if(!mod_page&&first>3)first=3;
    if(!mod_page&&staff==2)first=0;
    for(i=0;i<(mod_page?4:sample?3:staff==2?7:4);i++){
        id=first+i;if(mod_page&&staff<2)id=(id+8)%11;y=9+(!mod_page&&staff==2?i:2*i);
        text(3,y,mod_page?(bass&&id<3?(id==0?"DRIVE":id==1?"GLIDE":"DECAY"):modnames[id]):!id&&bass?"SAMPLE":!id&&(staff<2||PU_LOCK)?"DUTY":sample&&id==2?"SAMPLE":labels[id]);
        if(first+i==focus){tile(1,y,30);memset(attributes+20*y+1,9,17);}
        else memset(attributes+20*y+13,3,5);
        if(mod_page){
            if(id==8){
                fill=m[2]>>4;text(11,y,tones[fill]);
            }else if(id>=9){
                v=m[id-9]>>4;fill=v;
                if(id==10){fill=v>7?v-8:v+7;text(14,y,v>7?"-":v?"+":" ");if(v>7)v=15-v;}
                number(15,y,v);
            }else if(id>=4){tile(17,y,30);continue;}
            else if(id==3){
                text(15,y,m[3]==1?"+1":m[3]==2?"-1":" 0");
                fill=m[3]==1?15:m[3]==2?0:8;
            }else if(!bass&&id==2){
                text(15,y,arpnames[(m[2]&3)%3]);fill=(m[2]&3)==2?15:(m[2]&1)*8;
            }else{
                v=bass?(id==0?MIX->drive:id==1?MIX->glide:env[0]?env[2]:MIX->decay):m[id]&7;
                number(15,y,v);
                fill=(15*v+3)/(bass&&id?(id==1?8:env[0]?15:12):7);
            }
        }else if(!id&&bass){
            number(15,y,bank+1);fill=(bank*15+6)/12;
        }else if(!id){
            if(staff==2&&w>=FIRST_BASS&&w!=PU_BASS)text(10,y,bass_names[w-FIRST_BASS]);else text(13,y,staff<2||w==PU_BASS?duty[in->duty]:waves[w]);
            fill=staff<2||w==PU_BASS?widths[in->duty]:w==9?15:w>=FIRST_BASS?((w-FIRST_BASS+3)*15)/(BASS_ROWS-1):w>=3?11:w*4;
        }else if(id==2&&!sample){
            tile(12,y,env[0]?243:241);tile(13,y,env[0]?244:242);
            text(15,y,env[0]?"ON":"OFF");continue;
        }else{
            v=id==1?in->volume:sample?bank:env[id-2];
            number(15,y,v+(sample&&id==2));fill=sample&&id==2?(v*15+6)/12:v;
        }
        if(!mod_page&&staff==2){if(i!=focus)continue;y=15;}
        for(x=0;x<16;x++){
            uint16_t pos=20*y+22+x;
            t=!x?250:x==15?251:(x%4==0?238:236)+(x<fill);
            if(x==fill)t=!x?252:x==15?253:240;
            screen[pos]=t;
            attributes[pos]=x==fill?(first+i==focus?1:3):x<fill&&first+i==focus?1:6;
        }
    }
    if(mod_page){
        text(1,17,notice==1?"SAVED       B:OSC":notice==2?"LOADED      B:OSC":notice==3?"EMPTY       B:OSC":focus>=(staff<2?7:4)?"A:USE       B:OSC":"LR:EDIT     B:OSC");
    }else{
    text(0,17,staff==2&&!sample&&focus==7?"LR:ENGINE A:TEST B:X":staff==2&&!sample&&!focus?"UP:ENGINE LR:SET B:X":"SEL:FX A:TEST B:BACK");
    }
    memset(attributes+340,8,20);
    // Finish copying the waveform to VRAM before starting the PCM timer workload.
    if(notice==4){
        notice=0;PRO_BANK(3);preview_time=clock_read();trigger(2,1);PRO_BANK(4);
    }
}
static void edit_osc(void){
    uint8_t e=proedges,k=prokeys;
    int8_t dx=(e&J_RIGHT)?1:(e&J_LEFT)?-1:0;
    Instrument *in=project.inst+staff;
    uint8_t w=in->wave,n=staff==2&&w>=4&&w<=8?3:7,*p;
    if(mod_page==2){
        if(dx)focus=(focus+13+dx)%13;
        if(e&J_A)run(11,20);
        return;
    }
    if((k&J_SELECT)&&dx){staff=(staff+3+dx)%3;focus=0;return;}
    if((k&J_SELECT)&&(e&J_A)){
        if(staff==2&&w==9){track=2;studio=drum_piano=mod_page=0;page=5;}
        else{mod_page=2;focus=0;}
        return;
    }
    if(e==J_SELECT){mod_page^=1;focus=notice=0;return;}
    if(mod_page){mod_edit(dx);return;}
    if(staff==2&&n==7)n=8;
    if(e&J_DOWN)focus=(focus+1)%n;
    if(e&J_UP)focus=(focus+n-1)%n;
    if(dx){
        if(!gesture){remember_change();gesture=1;}mark_changed();
        if(staff==2&&(focus==7||!focus)){run(20,dx>0?11:12);if(focus==7)return;}
        else if(!focus){
            in->wave=0;in->duty=(in->duty+4+dx)&3;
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
        silence();if(staff==2&&in->wave==3&&dx){notice=4;return;}preview_time=clock_read();trigger(staff,staff<2?37:in->wave==3?1:25);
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
    else if(op==2){if(mod_page==2)run(11,19);else osc_panel();}
    else if(op==3)edit_osc();
}

