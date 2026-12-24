#pragma bank 19
#include "studio.h"
#include "detail.h"
#include "bass.h"
extern uint8_t rack_plus;
#define LAB(i) EX[0x1ea0u+(i)]
static void production(uint8_t op){

    static const char *const styles[]={"BROKEN","SPARSE","STRAIGHT","OFFBEAT","PAIRS","SYNCOPATED","BOOM BAP","DEMBOW","DNB BREAK"};
    static const char *const title[]={"DRUM KITS","INSTRUMENTS","RIFF MACHINE","WAVE SYNTH","MOD TABLE"};
    static const char *const chs[]={"HARMONY","MELODY","BASS"};
    uint8_t m=choice-14,e=proedges,v=LAB(5),ch=LAB(7),i,f;
    if(m==3){run(30,op);return;}
    if(op==20){
        if(ch==3)LAB(7)=0;
        return;
    }

    if(op==21){
        uint8_t n=!m?10:m==1?15:m==2?9:3;
        if(e&15)LAB(2)=0;
        if(m==1){
            if(e&(J_UP|J_DOWN))v=(v+(e&J_UP?14:2))&15;
            if(e&(J_LEFT|J_RIGHT))v^=1;
            LAB(5)=v;
            if(v==15&&(e&J_A)){LAB(7)=(ch+1)%3;return;}
        }else if(e&(J_UP|J_DOWN))LAB(5)=v=(v+(e&J_UP?n-1:1))%n;
        if(e&(J_LEFT|J_RIGHT)){
            if(!m)LAB(16)^=1;

            if(m==2)LAB(1)=(LAB(1)+(e&J_LEFT?3:1))&3;
        }
        if(!(e&J_A))return;
        if(!m||m==2){
            if(playing){LAB(2)=4;return;}
            if(m==2&&((!ch&&PU_LOCK)||(ch==2&&project.inst[2].wave==3&&run(25,216)))){LAB(2)=5;return;}
            if(LAB(2)!=1){LAB(2)=1;return;}
            if(!m)LAB(2)=run(25,255)?2:3;
            else{run(19,7);LAB(2)=2;}
            return;
        }
        if(m==4){
            ch=v;
            if((!ch&&PU_LOCK)||(ch==2&&project.inst[2].wave>=3&&project.inst[2].wave<=8)){LAB(2)=5;return;}
        }else if(v<9&&ch==2)ch=0;
        else if(v==9||v==10)ch=2;
        else if(v==11||v==12)ch=3;
        track=ch;page=drum_piano=rack_plus=0;
        if(m==4||v==14){
            studio=1;nav=0;staff=ch;selected=2;tab=12;focus=gesture=0;mod_page=8;
            if(v==14)run(12,16);
        }else{nav=7;proarg=v;run(17,20);}
        return;
    }
    f=v&8;
    if(op==23){
        memset(attributes,0,360);memset(attributes,9,20);
        memset(attributes+20,3,20);memset(attributes+280,2,20);
        memset(attributes+300,8,60);
        if(m==1){
            for(i=0;i<8;i++){
                uint8_t a=61+(i>>1)*60+(i&1)*10;
                memset(attributes+a+20,i+f==v?9:8,9);
                attributes[a+4]=i+f==v?1:2+(i&3);
            }
            for(i=2;i<15;i++){
                attributes[19+20*i]=1;
            }
        }else memset(attributes+60+20*v,9,20);
        return;
    }
    text(1,0,title[m]);text(16,0,"P");number(17,0,LAB(0)+1);
    if(!m){
        text(1,1,LAB(16)?"SAVE CURRENT KIT":"LOAD / KEEP BEAT");
        PRO_BANK(5);
        for(i=0;i<10;i++){
            PRO_BANK(5+i);number(2,3+i,i+1);
            if(EX[0x1f70]==213){memcpy(wave_plot,EX+0x1fe6,11);wave_plot[11]=0;text(6,3+i,(char*)wave_plot);}
            else text(6,3+i,"EMPTY");
        }
        PRO_BANK(3);
    }else{
        if(m==1){
            run(33,32);
        }else text(1,1,m==4?"CHOOSE VOICE":chs[ch]);
        if(m!=1)for(i=0;i<(m==2?9:3);i++)text(3,i+3,m==2?styles[i]:chs[i]);
        if(m==2){text(2,13,"VARIATION");number(15,13,LAB(1)+1);}
    }
    if(m==1)tile((v&1)*10,4+((v&6)>>1)*3,30);else tile(0,3+v,30);
    i=LAB(2);
    if(i)text(1,14,i==1?"A AGAIN TO REPLACE":i==2?"DONE":i==3?"EMPTY OR DAMAGED":i==4?"STOP PLAYBACK":"USE NATIVE SYNTH");
    text(1,15,m==1?PAD_LR ":COLUMN":m==2?PAD_LR ":VARIATION":!m?PAD_LR ":LOAD / SAVE":"LEVEL PAN TONE");
    text(1,16,PAD_UD ":PICK A:OK");
    text(1,17,"B:BACK START:PLAY");
}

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
static const uint8_t create_order[]={0,1,2,3,16,5,4,14,15,6,17,18,7,8,12,13,9,10,11};
static uint8_t create_pos(void){
    uint8_t i;for(i=0;i<19;i++)if(create_order[i]==choice)return i;
    return 0;
}
static const char * const items[]={"PLUGG TRAP","CHORD STAMP","STRUM","VARIATION","STEP FX","GROOVE","SOUND LAB","SONG FORM","LIVE SET","GUIDE","THEME","CREDITS","UNDO","REDO","DRUM KITS","INSTRUMENTS","RIFF MACHINE","WAVE SYNTH","MOD TABLE"};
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
    if(t==2)run(25,104+pat);
    memset(project.notes[pat][t],0,16);memset(project.lengths[pat][t],1,16);
    PRO_BANK(4);v=MIX->pat[pat].velocity[t];if(t<3)memset(v,0,16);
    memset(MIX->pat[pat].automation[t],0,16);PRO_BANK(3);
    if(t<3)SET_SLIDES(pat,t,0);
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
        x=cursor+i*(strum?1+(value>>1):2);t=i&1;
        if(x>=16)break;
        note(t,x,n+offsets[tone][strum&&(value&1)?3-i:i],strum?2:3);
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
        for(i=0;i<16;i++)MIX->pat[pat].automation[t][i]=(MIX->pat[pat].automation[t][i]&224)|(effect==7?i+1:effect==8?16-i:4+(i&3)*4);
    }else if(effect==1||effect==10){
        uint16_t slides=0,old=t<2?MIX->pulseSlides[pat][t]:project.fx[pat][1];
        if(t==2){proarg=pat;run(25,effect==1?13:14);}
        memcpy(wave_plot,notes,16);memcpy(wave_plot+16,length,16);memcpy(wave_plot+32,v,16);
        memset(notes,0,16);memset(length,1,16);memset(v,0,16);
        for(i=0;i<16;i++)if(wave_plot[i]){
            uint8_t l=wave_plot[16+i];if(!l||l>16-i)l=1;
            j=effect==1?16-i-l:(i^4);
            if(effect==10&&l>4-(j&3))l=4-(j&3);
            notes[j]=wave_plot[i];length[j]=l;v[j]=wave_plot[32+i];
            if(t<3&&(old&(1u<<i)))slides|=1u<<j;
        }
        if(t==2)project.fx[pat][1]=slides;else if(t<2)MIX->pulseSlides[pat][t]=slides;
    }else if(!effect){
        for(i=14;i;i--)if(notes[i-1]&&!notes[i+1]&&!notes[i]&&length[i-1]<=2){
            if(t==2){proarg=(pat<<4)|i;run(25,217);}
            notes[i+1]=notes[i-1];length[i+1]=1;v[i+1]=7;
        }
    }else for(i=0;i<16;i++)if(notes[i]){
        if(effect==5)length[i]=1;
        else if(effect==2||(i&3)==2)v[i]=(v[i]&63)|(effect==2?64:192);
    }
    PRO_BANK(3);
}
static const char * const envs[]={"ATTACK","DECAY","SUSTAIN","RELEASE","PITCH LFO","VOL LFO","MACRO"};
// A macro and a volume LFO are recipes, not extra fields in the save.
// Recognise their results on this channel and pattern. Never rewrite a
// hand-drawn lane just because the user opened the editor.
static void lab_sync(void){
    uint8_t pat=target,ch=channel,v,d,i,x,*p,*lane;
    PRO_BANK(4);p=MIX->adsr[ch];lane=MIX->pat[pat].automation[ch];
    v=p[2]&15;
    if((p[4]&15)!=(v>>1)||(ch==2?MIX->drive!=(v>>1):project.inst[ch].duty!=(v>>2)))v=0;
    x=lane[4]&31;d=x<=16?(16-x)>>1:0;
    if(d>7)d=0;
    for(i=0;i<16&&d;i++){
        x=i&7;if(x>4)x=8-x;
        if((lane[i]&31)!=16-x*d/2)d=0;
    }
    PRO_BANK(3);C[13]=d;C[14]=v;
}
static void sound_edit(int8_t d){
    uint8_t pat=target;uint8_t ch=channel,id=value,depth=C[13],macro=C[14];
    uint8_t i,x,*p;
    remember_gesture();PRO_BANK(4);p=MIX->adsr[ch];p[0]|=1;
    if(id<4)p[id+1]=(p[id+1]&240)|wrap(p[id+1]&15,d,16);
    else if(id==4){p=MIX->mod[ch];p[0]=(p[0]&248)|wrap(p[0]&7,d,8);}
    else if(id==5){
        depth=wrap(depth,d,8);
        for(i=0;i<16;i++){
            x=i&7;if(x>4)x=8-x;
            MIX->pat[pat].automation[ch][i]=(MIX->pat[pat].automation[ch][i]&224)|(16-(x*depth/2));
        }
    }else{
        macro=wrap(macro,d,16);p[2]=(p[2]&240)|macro;p[4]=(p[4]&240)|(macro>>1);
        if(ch==2)MIX->drive=macro>>1;else project.inst[ch].duty=macro>>2;
    }
    PRO_BANK(3);C[13]=depth;C[14]=macro;mark_changed();
}
// Use the same envelope and slider tiles as the Sound Designer. Capture
// the Lab state before selecting the mixer bank, then restore both cursors.
static void env_draw(void){
    uint8_t ch=channel,id=value,depth=C[13]&7,macro=C[14]&15;
    uint8_t was_staff=staff,was_focus=focus,i,x,v,pos,*p;
    memset(attributes+60,0,100);
    staff=ch;focus=id<4?id+1:0;
    PRO_BANK(4);p=MIX->adsr[ch];
    run(31,38);
    staff=was_staff;focus=was_focus;
    text(11,1,p[0]&1?"ADSR ON":"ADSR OFF");
    if(id==5)text(1,2,"WRITES AUTOMATION");
    if(id==6)text(1,2,"DECAY RELEASE TONE");
    for(i=0;i<7;i++){
        v=i<4?p[i+1]&15:i==4?MIX->mod[ch][0]&7:i==5?depth:macro;
        pos=2+((i==4||i==5)?v*5:(v*7)/3);
        text(2,8+i,envs[i]);number(17,8+i,v);
        for(x=0;x<5;x++)tile(11+x,8+i,x<(pos>>3)?217:x==(pos>>3)?208+(pos&7):216);
        if(i==3)MIX_AUDIO_YIELD();
    }
    PRO_BANK(3);tile(0,8+id,30);text(1,15,PAD_UD ":ROW " PAD_LR ":CHANGE");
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
        if(e&J_SELECT){if(create_pos()<7)choice=14;else run(32,3);return;}
        if(dy)choice=create_order[wrap(create_pos(),dy,19)];
        if(d)target=wrap(target,d,8);
        if(!(e&J_A))return;
        if(choice>=14){
            section=1;alert=value=0;C[16]=0;
            run(10,20);
            return;
        }
        if(choice==7||choice==8){
            nav=26;run(20,choice==8?6:3);
            return;
        }
        if(choice==12){undo_change();return;}
        if(choice==13){redo_change();return;}
        section=1;alert=value=0;if(choice==6){if(channel==3)channel=0;lab_sync();}
        return;
    }
    if(choice>=14){run(10,21);return;}
    if(d||dy)alert=0;
    if(choice==6){
        if(dy)value=wrap(value,dy,7);
        if(d){sound_edit(d);if(value==1||value==3)lab_sync();}
        if((e&J_A)&&!playing){silence();trigger(channel,channel==2?13:37);preview_time=clock_read();}
        return;
    }
    if(choice==9){if(d||dy||(e&J_A))value=wrap(value,d?d:dy?dy:1,6);return;}
    if(choice==10){if(d||dy||(e&J_A)){run(21,(d?d:dy)<0?4:3);}return;}
    if(choice==11)return;
    if(!choice){if(d)variant=wrap(variant,d,4);if(dy)lead=wrap(lead,dy,4);}
    if(choice==1||choice==2){
        if(choice==2&&(e&J_SELECT)){value=(value+1)%6;alert=0;return;}
        if(d)tone=wrap(tone,d,6);
        if(dy)base=base==37?25:37;
    }
    if(choice==3||choice==4){if(dy)channel=wrap(channel,dy,4);if(d&&choice==4)fxPick=wrap(fxPick,d,12);}
    if(choice==5&&d)C[15]=wrap(C[15],d,6);
    if(e&J_A){if(alert!=1&&alert!=8)alert=0;act();}
}
static const char * const guide[][4]={
 {"CREATE A BEAT","PICK PLUGG TRAP",PAD_LR ":VAR " PAD_UD ":PART","A TWICE THEN START"},
 {"MAKE A MELODY","RACK:" PAD_RIGHT " THEN A","TAP A TO PAINT","HOLD A TO EDIT"},
 {"ROLL A NOTE","HOLD SELECT THEN B","DRUMS:SELECT " PAD_LR,"808:SEL+A SLIDE"},
 {"ARRANGE","PLAYLIST:HOLD A","PAINT TRACK OR ALL","SEL THEN B:FORM"},
 {"SAVE A SONG","SELECT THEN PROJECT","CHOOSE A FREE SLOT","SAVE SONG WITH A"},
 {"PLAY LIVE","LIVE SET:" PAD_LR " PICK","QUEUE THEN A","SEL:ARM START:PLAY"}};
extern uint8_t bank38;
static void draw(uint8_t color){
    static const char *const groups[]={"COMPOSE","PATTERN","SOUND","SONG","LIVE","HISTORY","OPTIONS"};
    static const uint8_t group[]={0,0,0,0,0,1,1,2,2,2,2,2,3,4,5,5,6,6,6};
    uint8_t i,pos=section?0:create_pos(),first=pos>4?pos-4:0;
    if(first>9)first=9;
    if(section&&choice>=14){run(10,color?23:22);return;}
    if(color){
        if(section&&choice==6){
            // Preserve the graph's colour-coded segments on rows 3..7.
            memset(attributes,9,20);memset(attributes+20,0,40);
            memset(attributes+21,channel==2?5:channel+2,8);
            memset(attributes+31,3,8);memset(attributes+160,0,200);
            for(i=0;i<7;i++)memset(attributes+177+20*i,3,2);
            memset(attributes+160+20*value,9,20);
            // Sliders live in VRAM bank 0, even on a highlighted row.
            memset(attributes+171+20*value,1,5);
            return;
        }
        memset(attributes,0,360);memset(attributes,9,20);memset(attributes+20,3,20);
        if(!section){memset(attributes,8,20);memset(attributes+20,0,20);memset(attributes+21,channel<2?channel+2:channel==2?5:4,9);memset(attributes+60+20*(pos-first),9,20);}
        else{memset(attributes+60,2,100);memset(attributes+180,9,20);memset(attributes+260,1,20);}
        return;
    }
    text(1,0,section?items[choice]:"CREATE");text(16,0,"P");number(17,0,target+1+8*bank38);
    text(1,1,names[channel]);
    if(!section){
        for(i=0;i<10;i++){text(3,i+3,items[create_order[first+i]]);tile(18,i+3,30);}
        text(11,1,groups[group[pos]]);text(1,13,pos<7?"SEL:DRUM KITS":"SEL:PRODUCTION");tile(1,3+pos-first,30);text(1,15,PAD_UD ":CHOOSE " PAD_LR ":PAT");text(1,16,"A:OPEN  B:BACK");
    }else{
        if(!choice){
            text(2,4,"VARIATION");number(15,4,variant+1);text(2,6,"PART");text(12,6,modes[lead]);
            text(2,9,PAD_LR ":VAR " PAD_UD ":PART");text(1,11,"KEEPS KEY AND BPM");
        }else if(choice<3){
            text(2,4,tones[tone]);text(2,6,"ROOT");number(8,6,base+root);
            if(choice==2){text(2,7,"SEL:");text(6,7,value&1?"DOWN":"UP");text(11,7,"GAP");tile(15,7,17+(value>>1));}
            text(2,9,"START STEP");number(14,9,cursor+1);text(1,11,PAD_LR ":TYPE " PAD_UD ":OCTAVE");text(1,12,"USES BOTH PULSES");
        }else if(choice<=5){
            text(2,5,choice==3?"SCALE RANDOM":choice==4?fxnames[fxPick]:styles[C[15]]);
            text(2,9,choice==5?"REPLACE DRUMS":PAD_UD ":CHANNEL");text(1,11,PAD_LR ":CHOOSE");
        }else if(choice==6)env_draw();
        else if(choice==9){for(i=0;i<4;i++)text(0,3+2*i,guide[value][i]);text(1,15,PAD_LR ":LESSON");number(14,15,value+1);}
        else if(choice==10){text(2,5,(options&64)?"DMG":(options&32)?"CLASSIC":"STUDIO");text(1,9,PAD_LR ":THEME  CGB");}
        else{text(2,4,"POCKET DAW");text(2,6,"BY PAPIELGUAPO");text(2,9,"GBDK / GAME BOY");}
        if(alert)text(0,13,problems[alert]);
        text(1,16,choice<=5?"A:APPLY  B:BACK":choice==6&&!playing?"A:TEST   B:BACK":"B:BACK");
    }
    text(1,17,"START:PLAY / STOP");
}
// Clip action IDs stay stable when the destructive action moves to the end.
static uint8_t clip_slot(uint8_t id){return id==6?11:id==11?6:id;}
static const char * const clips[]={"PAINT TRACK","PAINT ALL","SPLIT BY CHANNEL","COPY","MOVE","PASTE","DELETE","OPEN CLIP","LENGTH","NAME","COLOR","MAKE UNIQUE"};
static void clip_sheet(uint8_t color){
    uint8_t i,n=12,clipmode=proarg&3,letter=(proarg>>2)&7,block=proarg>>5;
    {
        if(color){
            memset(attributes+60,0,300);memset(attributes+60,8,20);
            memset(attributes+116,3,2);memset(attributes+208,3,8);memset(attributes+276,3,2);memset(attributes+290,3,8);memset(attributes+316,3,2);memset(attributes+101+20*clip_slot(choice),9,18);memset(attributes+340,8,20);return;
        }
        memset(screen+60,0,300);text(2,3,"CLIP");number(15,3,cursor+1);
        for(i=0;i<n;i++){tile(1,clip_slot(i)+5,i==choice?30:0);text(2,clip_slot(i)+5,clips[i]);}
        text(8,10,clipmode==3?"NEW COPY":clipmode==2?"MOVE":clipmode?"LINKED":"-");
        number(16,5,pattern+1+8*bank38);number(16,13,project.length);
        PRO_BANK(4);text(10,14,(char*)MIX->names[pattern]);number(16,15,MIX->colors[pattern]);PRO_BANK(3);
        if(choice==9)number(16,14,letter+1);
        text(0,17,block==4?"NO EMPTY BAR":block==1?"PATTERN POOL FULL":block==2?"EMPTY CLIP":choice==5&&clipmode!=2&&clipmode?PAD_LR ":LINK/NEW A:PASTE":PAD_LR ":EDIT A:OK B:BACK");return;
    }
}
void create_bank(uint8_t op){
    if(op==8||op==9){clip_sheet(op-8);return;}
    if(op==7){
        uint8_t i,x,n,ch=channel;
        static const uint16_t beat[]={0x5295,0xa449,0x5555,0xaaaa,0x9999,0x4a95,0x1451,0x4949,0x9251};
        remember_change();wipe(ch);
        for(i=0;i<16;i++)if(beat[value]&(1u<<i)){
            x=(i*5+variant*3+value)&7;
            n=root+(ch==2?13:37)+(i?offsets[value%4][x&3]+(x>=4?12:0):0);
            note(ch,i,fit(n),i==15||(beat[value]&(1u<<(i+1)))?1:2);
        }
        pattern=barbase=target;baridx=song_mode=0;mark_changed();return;
    }
    if(op>=20){production(op);return;}
    if(op>=4&&op<=6){run(32,op+10);return;}

    if(op==3){choice=section=alert=value=0;variant&=3;lead&=3;tone%=6;fxPick%=12;C[15]%=6;target=pattern;channel=track;base=37;seed=(uint8_t)clock_read();return;}
    if(section==2){run(32,op);return;}
    if(!op)input();else draw(op==2);
}
