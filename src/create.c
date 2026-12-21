#pragma bank 19
#include "studio.h"
#include "detail.h"
// The cache ends at BE60. This area is UI scratch only.
static uint8_t *scratch(void){return EX+0x1ea0;}
#define C (scratch())
#define target C[0]
#define variant C[1]
#define alert C[2]
#define section C[3]
#define tone C[4]
#define value C[5]
#define fxPick C[6]
#define channel C[7]
#define seed C[8]
#define theme C[9]
#define lead C[10]
#define base C[11]
#define selectedRow C[12]
static const char * const items[]={"PLUGG TRAP","CHORD STAMP","STRUM","VARIATION","STEP FX","GROOVE","SOUND LAB","SONG FORM","LIVE SET","GUIDE","THEME","CREDITS","UNDO","REDO"};
static const char * const fxnames[]={"ECHO","REVERSE","REPEAT","HALF TIME","STUTTER","CUT","AUTO PAN","FADE IN","FADE OUT","PUMP","REORDER","PITCH FALL"};
static const char * const styles[]={"PLUGG","TRAP","DRILL","JERSEY","REGGAETON","BOOM BAP"};
static const char * const tones[]={"MINOR","MAJOR","MIN 7","MAJ 7","SUS 2","SUS 4"};
static const char * const modes[]={"FULL","DRUMS","BASS","KEYS"};
static const char * const names[]={"HARMONY","MELODY","BASS","DRUMS"};
static const char * const problems[]={"","A AGAIN:REPLACE","APPLIED","CHOOSE KEY OR PLK","PICK A MELODY","DRUM ROWS ONLY","NO FREE STEPS","NEEDS BASS","A AGAIN:ALL TRACKS","PU1 USED BY BASS"};
static const uint8_t offsets[][4]={{0,3,7,12},{0,4,7,12},{0,3,7,10},{0,4,7,11},{0,2,7,12},{0,5,7,12}};
static uint8_t wrap(uint8_t a,int8_t d,uint8_t n){return (a+n+d)%n;}
static uint8_t toss(void){seed=seed*73+19;return seed;}
static void note(uint8_t t,uint8_t i,uint8_t n,uint8_t len){
    project.notes[target][t][i]=n;project.lengths[target][t][i]=len;
}
static void wipe(uint8_t t){
    uint8_t pat=target;
    uint8_t *v;
    memset(project.notes[pat][t],0,16);memset(project.lengths[pat][t],1,16);
    PRO_BANK(4);v=MIX->pat[pat].velocity[t];if(t<3)memset(v,0,16);
    memset(MIX->pat[pat].automation[t],0,16);PRO_BANK(3);
    if(t==2)project.fx[pat][1]=0;
}
static void drums(uint8_t s){
    uint8_t pat=target;
    static const uint16_t kicks[]={0x0481,0x4209,0x2481,0x1495,0x1111,0x0541};
    static const uint16_t snares[]={0x0100,0x0100,0x4100,0x1010,0x4848,0x1010};
    static const uint16_t hats[]={0x5555,0x5755,0x4949,0x4444,0x2222,0x5555};
    static const uint8_t swing[]={2,0,3,1,1,6};
    uint8_t x,k,fill=variant&1?13:14;
    uint16_t *h=project.hits[pat];
    wipe(3);memset(h,0,20);memset(LANE(pat,0),0,160);
    project.fx[pat][0]=project.fx[pat][2]=0;
    h[4]=kicks[s]^(variant&2?0x2020:0);h[7]=snares[s];
    h[6]=(hats[s]|(1u<<fill))&~h[7];
    LANE(pat,6)[fill]=variant&1?208:150;
    PRO_BANK(4);MIX->swing=swing[s];MIX->human=1;
    for(k=4;k<13;k++)memset(MIX->pat[pat].velocity[k],0,16);
    for(k=7;k<=10;k++)if(k!=8)MIX->mute[k]&=224;
    for(x=0;x<16;x++)if(h[6]&(1u<<x))MIX->pat[pat].velocity[9][x]=(x&2?10:14)|(x&4?128:64);
    PRO_BANK(3);
}
static uint8_t fit(uint8_t n){
    static const uint16_t masks[]={4095,0x5ad,0xab5,0x4a9,0x9ad,0x5ab,0x5b3};
    if(scale&&scale<=6)while(n>13&&!(masks[scale]&(1u<<((n+11-root)%12))))n--;
    return n;
}
static void plugg(void){
    uint8_t pat=target;
    static const uint8_t steps[]={0,3,6,9,12,14};
    static const uint8_t riffs[][6]={{7,10,14,12,10,7},{15,14,10,7,3,5},{12,15,19,17,14,10},{19,15,14,10,7,2}};
    uint8_t i,r=root+37;
    if(!lead||lead==3){
        wipe(0);wipe(1);
        for(i=0;i<4;i++)note(0,i*4,fit(r+offsets[2][(i+variant)&3]),3);
        for(i=0;i<6;i++)note(1,steps[i],fit(r+12+riffs[variant][i]),i==5?1:2);
        PRO_BANK(4);MIX->pat[pat].velocity[1][14]=141;PRO_BANK(3);
    }
    if(!lead||lead==2){
        wipe(2);
        note(2,1,fit(r-24),4);note(2,6,fit(r-17),1);
        note(2,8,fit(r-24),2);note(2,11,fit(r-21),2);note(2,15,fit(r-17),1);
        if(variant&1)project.fx[pat][1]=1u<<11;
    }
    if(!lead||lead==1)drums(0);
}
static void chord(uint8_t strum){
    uint8_t i,n=base+root,t,x;
    for(i=0;i<4;i++){
        x=cursor+i*(strum?1:2);t=i&1;
        if(x>=16)break;
        note(t,x,n+offsets[tone][i],strum?2:3);
    }
}
static void step_fx(void){
    uint8_t pat=target;uint8_t effect=fxPick;
    uint8_t i,j,t=channel,*notes=project.notes[pat][t],*length=project.lengths[pat][t],*v;
    if(effect==3){
        if(t<2)project.mode[pat]^=64;else project.chain[pat][1]^=t==2?8:128;
        return;
    }
    if(effect==6){
        for(j=1;j<10;j++){
            uint8_t side=64;
            PRO_BANK(4);v=MIX->pat[pat].velocity[3+j];
            for(i=0;i<16;i++)if(project.hits[pat][j]&(1u<<i)){v[i]=(v[i]&63)|side;side^=192;}
            PRO_BANK(3);
        }
        return;
    }
    if(effect==11){project.chain[pat][2]^=8;return;}
    PRO_BANK(4);v=MIX->pat[pat].velocity[t];
    if(effect>=7&&effect<=9){
        for(i=0;i<16;i++)MIX->pat[pat].automation[t][i]=effect==7?i+1:effect==8?16-i:4+(i&3)*4;
    }else if(effect==1||effect==10){
        uint16_t slides=0;
        memcpy(wave_plot,notes,16);memcpy(wave_plot+16,length,16);memcpy(wave_plot+32,v,16);
        memset(notes,0,16);memset(length,1,16);memset(v,0,16);
        for(i=0;i<16;i++)if(wave_plot[i]){
            uint8_t l=wave_plot[16+i];if(!l||l>16-i)l=1;
            j=effect==1?16-i-l:(i^4);
            if(effect==10&&l>4-(j&3))l=4-(j&3);
            notes[j]=wave_plot[i];length[j]=l;v[j]=wave_plot[32+i];
            if(t==2&&(project.fx[pat][1]&(1u<<i)))slides|=1u<<j;
        }
        if(t==2)project.fx[pat][1]=slides;
    }else if(!effect){
        for(i=14;i;i--)if(notes[i-1]&&!notes[i+1]&&!notes[i]&&length[i-1]<=2){
            notes[i+1]=notes[i-1];length[i+1]=1;v[i+1]=7;
        }
    }else for(i=0;i<16;i++)if(notes[i]){
        if(effect==5)length[i]=1;
        else if(effect==2||(i&3)==2)v[i]=(v[i]&63)|(effect==2?64:192);
    }
    PRO_BANK(3);
}
static const char * const envs[]={"ATTACK","DECAY","SUSTAIN","RELEASE","PITCH LFO","VOL LFO","MACRO"};
static void sound_edit(int8_t d){
    uint8_t pat=target;uint8_t ch=channel,id=value,depth=C[13],macro=C[14];
    uint8_t i,x,*p;
    remember_gesture();PRO_BANK(4);p=MIX->adsr[ch];p[0]=1;
    if(id<4)p[id+1]=wrap(p[id+1],d,16);
    else if(id==4){p=MIX->mod[ch];p[0]=(p[0]&240)|wrap(p[0]&7,d,8);}
    else if(id==5){
        depth=wrap(depth,d,8);
        for(i=0;i<16;i++){
            x=i&7;if(x>4)x=8-x;
            MIX->pat[pat].automation[ch][i]=16-(x*depth/2);
        }
    }else{
        macro=wrap(macro,d,16);p[2]=macro;p[4]=macro>>1;
        if(ch==2)MIX->drive=macro>>1;else project.inst[ch].duty=macro>>2;
    }
    PRO_BANK(3);C[13]=depth;C[14]=macro;mark_changed();
}
static void env_draw(void){
    uint8_t ch=channel,id=value,depth=C[13],macro=C[14];
    uint8_t i,y,x,a,d,s,r,*p;
    PRO_BANK(4);p=MIX->adsr[ch];
    a=1+(p[1]>>2);d=1+(p[2]>>2);s=p[3]>>2;r=1+(p[4]>>2);
    for(i=0;i<16;i++){
        if(i<=a)y=(i*4)/a;
        else if(i<a+d)y=4-(i-a)*(4-s)/d;
        else if(i<16-r)y=s;
        else y=(15-i)*s/r;
        for(x=0;x<=y;x++)tile(2+i,7-x,x==y?97:96);
    }
    text(2,9,envs[id]);number(15,9,id<4?p[id+1]:id==4?MIX->mod[ch][0]&7:id==5?depth:macro);
    PRO_BANK(3);text(1,11,"UD:PARAM LR:CHANGE");text(1,12,"A:TEST  START:PLAY");
    text(1,13,id==5?"WRITES AUTOMATION":id==6?"DECAY RELEASE TONE":"");
}
static void paint_theme(uint8_t v){
    static const uint16_t colors[]={RGB(2,3,5),RGB(8,10,12),RGB(14,17,18),RGB(28,29,30),
     RGB(1,4,5),RGB(4,10,12),RGB(8,16,19),RGB(26,31,30),
     RGB(4,2,6),RGB(10,6,14),RGB(16,12,21),RGB(31,28,30)};
    if(_cpu==CGB_TYPE)set_bkg_palette(0,1,colors+v*4);
}
static void act(void){
    uint8_t i;
    if(!alert){alert=choice==1||choice==2?8:1;return;}
    if(choice==3&&channel==3){alert=4;return;}
    if(choice==4&&channel==3&&(fxPick<3||fxPick==4||fxPick==5||fxPick==10)){alert=4;return;}
    if(choice==4&&(fxPick==6||fxPick==11)&&channel!=3){alert=5;return;}
    if(project.inst[2].wave==30&&((!choice&&(!lead||lead==3))||choice==1||choice==2||((choice==3||choice==4)&&!channel))){alert=9;return;}
    remember_change();
    if(!choice)plugg();
    if(choice==1||choice==2)chord(choice==2);
    if(choice==3){
        uint8_t *p=project.notes[target][channel];
        for(i=0;i<16;i++)if(p[i]){
            int8_t n=p[i]+((toss()>>5)-3);if(n>=13&&n<=96)p[i]=fit(n);
        }
    }
    if(choice==4)step_fx();
    if(choice==5)drums(C[15]);
    pattern=barbase=target;baridx=song_mode=0;mark_changed();alert=2;
}
static void input(void){
    uint8_t e=proedges;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0,dy=e&J_UP?-1:e&J_DOWN?1:0;
    if(!e)return;dirty=1;
    if(e&J_B){if(section)section=alert=0;else nav=0;b_used=1;return;}
    if(e&J_START){transport();return;}
    if(!section){
        if(dy)choice=wrap(choice,dy,14);
        if(d)target=wrap(target,d,8);
        if(!(e&J_A))return;
        if(choice==7||choice==8){
            nav=26;run(20,choice==8?6:3);
            return;
        }
        if(choice==12){undo_change();return;}
        if(choice==13){redo_change();return;}
        section=1;alert=value=0;if(choice==6&&channel==3)channel=0;
        return;
    }
    if(d||dy)alert=0;
    if(choice==6){
        if(dy)value=wrap(value,dy,7);
        if(d)sound_edit(d);
        if((e&J_A)&&!playing){silence();trigger(channel,channel==2?13:37);preview_time=clock_read();}
        return;
    }
    if(choice==9){if(d||dy||(e&J_A))value=wrap(value,d?d:dy?dy:1,6);return;}
    if(choice==10){if(d||dy||(e&J_A)){theme=wrap(theme,d?d:dy?dy:1,3);paint_theme(theme);}return;}
    if(choice==11)return;
    if(!choice){if(d)variant=wrap(variant,d,4);if(dy)lead=wrap(lead,dy,4);}
    if(choice==1||choice==2){
        if(d)tone=wrap(tone,d,6);
        if(dy)base=base==37?25:37;
    }
    if(choice==3||choice==4){if(dy)channel=wrap(channel,dy,4);if(d&&choice==4)fxPick=wrap(fxPick,d,12);}
    if(choice==5&&d)C[15]=wrap(C[15],d,6);
    if(e&J_A){if(alert!=1&&alert!=8)alert=0;act();}
}
static const char * const guide[][4]={
 {"CREATE A BEAT","PICK PLUGG TRAP","LR:VARIANT UD:PART","A TWICE THEN START"},
 {"MAKE A MELODY","RACK:RIGHT THEN A","TAP A TO PAINT","HOLD A TO EDIT"},
 {"ROLL A NOTE","HOLD SELECT THEN B","DRUMS:SELECT LR","808:SEL+A SLIDE"},
 {"ARRANGE","PLAYLIST:HOLD A","PAINT TRACK OR ALL","SEL THEN B:FORM"},
 {"SAVE A SONG","SELECT THEN PROJECT","CHOOSE A FREE SLOT","SAVE SONG WITH A"},
 {"PLAY LIVE","LIVE SET:LR PICK","QUEUE THEN A","SEL:ARM START:PLAY"}};
static void draw(uint8_t color){
    uint8_t i,first=choice>9?choice-9:0;
    if(color){
        memset(attributes,0,360);memset(attributes,9,20);memset(attributes+20,3,20);
        memset(attributes+280,8,80);
        if(!section)memset(attributes+60+20*(choice-first),9,20);
        else{memset(attributes+60,2,100);memset(attributes+180,9,20);memset(attributes+260,1,20);}
        return;
    }
    text(1,0,section?items[choice]:"CREATE");text(16,0,"P");number(17,0,target+1);
    text(1,1,names[channel]);
    if(!section){
        for(i=0;i<10;i++){text(3,i+3,items[first+i]);tile(18,i+3,30);}
        tile(1,3+choice-first,30);text(1,14,"UD:CHOOSE LR:PAT");text(1,15,"A:OPEN  B:BACK");
    }else{
        if(!choice){
            text(2,4,"VARIATION");number(15,4,variant+1);text(2,6,"PART");text(12,6,modes[lead]);
            text(2,9,"LR:VARIANT UD:PART");text(1,11,"KEEPS KEY AND BPM");
        }else if(choice<3){
            text(2,4,tones[tone]);text(2,6,"ROOT");number(8,6,base+root);
            text(2,9,"START STEP");number(14,9,cursor+1);text(1,11,"LR:TYPE UD:OCTAVE");text(1,12,"USES BOTH PULSES");
        }else if(choice<=5){
            text(2,5,choice==3?"SCALE RANDOM":choice==4?fxnames[fxPick]:styles[C[15]]);
            text(2,9,choice==5?"REPLACE DRUMS":"UD:CHANNEL");text(1,11,"LR:CHOOSE");
        }else if(choice==6)env_draw();
        else if(choice==9){for(i=0;i<4;i++)text(0,3+2*i,guide[value][i]);text(1,12,"LR:LESSON");number(14,12,value+1);}
        else if(choice==10){text(2,5,theme==1?"LAGOON":theme?"PLUM":"STUDIO");text(1,9,"LR:THEME  CGB");}
        else{text(2,4,"POCKET DAW");text(2,6,"BY PAPIELGUAPO");text(2,9,"GBDK / GAME BOY");}
        if(alert)text(0,13,problems[alert]);
        text(1,14,choice<=5?"A:APPLY  B:BACK":"B:BACK");
    }
    text(1,17,"START:PLAY / STOP");
}
extern Project undo_project;
extern uint8_t undo_was_dirty;
// Each free high slot has a mixer area at A980 and room after its
// untouched eight-byte header for a Project and its extra step data.
// A real save always wins. Check the header on both push and pop.
static void history(uint8_t pop){
    uint8_t *stack=EX+0x1f45,b,top,older;
    uint16_t off,n;
    if(!pop&&(!undo_valid||playing)){stack[0]=stack[1]=0;return;}
    top=stack[0];older=stack[1];
    if(pop){
        stack[0]=older;stack[1]=0;
        b=top;
        if(b!=13&&b!=14)return;
        PRO_BANK(b);
        if(EX[0x1300]=='P'||(EX[0x1301]=='D'&&EX[0x1302]=='A')){PRO_BANK(3);stack[0]=0;return;}
    }else{
        b=top==13?14:13;PRO_BANK(b);
        if(EX[0x1300]=='P'||(EX[0x1301]=='D'&&EX[0x1302]=='A')){
            b=27-b;PRO_BANK(b);
            if(EX[0x1300]=='P'||(EX[0x1301]=='D'&&EX[0x1302]=='A')){PRO_BANK(3);stack[0]=stack[1]=0;return;}
        }
        PRO_BANK(3);stack[1]=b==top?0:top;stack[0]=b;
        PRO_BANK(b);
    }
    if(pop)memcpy(&undo_project,EX+0x1308,sizeof(Project));
    else memcpy(EX+0x1308,&undo_project,sizeof(Project));
    // Copy between SRAM banks through the existing waveform scratch buffer.
    for(off=0;off<sizeof(Mix);off+=1024){
        n=sizeof(Mix)-off;if(n>1024)n=1024;
        PRO_BANK(pop?b:4);memcpy(wave_plot,(pop?EX+0x980:(uint8_t*)(MIX+1))+off,n);
        PRO_BANK(pop?4:b);memcpy((pop?(uint8_t*)(MIX+1):EX+0x980)+off,wave_plot,n);
    }
    PRO_BANK(pop?b:3);memcpy(wave_plot,pop?EX+0x1900:EXUNDO,EXTRA);
    PRO_BANK(pop?3:b);memcpy(pop?EXUNDO:EX+0x1900,wave_plot,EXTRA);
    PRO_BANK(3);
    if(pop)undo_valid=undo_was_dirty=1;
}
void create_bank(uint8_t op){
    if(op==10||op==11){history(op==11);return;}
    if(op==3){choice=section=alert=value=0;variant&=3;lead&=3;tone%=6;fxPick%=12;C[15]%=6;target=pattern;channel=track;base=37;seed=(uint8_t)clock_read();return;}
    if(!op)input();else draw(op==2);
}
