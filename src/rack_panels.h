// Sound panels in bank 22. Navigation and input dispatch stay with the desktop.
uint8_t noise_env(uint8_t k);
uint8_t noise_width(uint8_t k);
uint8_t noise_code(uint8_t k,uint8_t note);
static const char * const actions[]={"PIANO ROLL","CHANGE SOUND","OSC / ADSR","EFFECTS","MIXER","VELOCITY","AUTOMATION","GROOVE / SCALE","LIVE FX","EDIT TOOLS","PATTERN BARS","DELETE CHANNEL"};
static void instrument_list(uint8_t color){
    uint8_t melodic=proarg==1,drum=page==7||drum_piano;
    uint8_t alias=melodic&&run(25,240);
    uint8_t total=melodic?14+alias:proarg?13:12,first=choice>2?choice-2:0,i,y,j,thumb=4+(choice*9+5)/(total-1);
    if(first>total-6)first=total-6;
    if(color){
        memset(attributes+60,0,300);memset(attributes+60,8,20);
        memset(attributes+73,11,5);memset(attributes+320,8,40);
        memset(attributes+40,drum||track==3?4:track==2?5:track+2,20);
        for(y=4;y<15;y++)attributes[20*y+19]=1;
        for(i=0;i<6;i++){
            y=4+2*i;
            if(first+i==choice)memset(attributes+20*y+1,9,17);
            else attributes[20*y+17]=3;
        }
        return;
    }
    memset(screen+40,0,320);
    uint8_t noise=drum&&(track==3||is_noise(drum_piano?drum_kind:rack_row));
    text(1,2,drum?noise?"DRUM / NOISE":"DRUM / WAV":track==3?"DRUMS":track==2?"BASS":track==1?"MELODY":"HARMONY");
    if(melodic)text(14,2,!track?"PU1":track==1?"PU2":PU_LOCK?"PU1":alias?"WAV":run(25,216)==36?"SPEECH":"PCM");
    if(drum){text(14,2,"S");number(15,2,cursor+1);}
    text(1,3,"INSTRUMENT");number(13,3,choice+1);
    tile(15,3,15);number(16,3,total);tile(19,3,5);
    for(y=4;y<=14;y++)tile(19,y,y==4?248:y==14?249:245);
    tile(19,thumb,246);tile(19,thumb+1,247);
    for(i=0;i<6;i++){
        const char *s;
        j=first+i;y=4+2*i;s=melodic&&j==total-1?"ONE SOUND":j==(melodic?total-2:total-1)?"PRODUCE FX":alias&&j==10?"RENAME":melodic&&j==6?"SLIDE":actions[j-(melodic&&j>6)-(alias&&j>10)];
        if(track==3&&!j&&page!=7&&!drum_piano)s="DRUM RACK";
        if(track==2&&page!=7&&!drum_piano&&j==1)s="BASS SOUND";
        if(j==1&&track==3&&!drum)s="+ ADD DRUM";
        if(j==3)s=drum?"DRUM FX":"BEAT FX";
        if(j==3&&track==2&&melodic)s="BASS FX";
        if(j==2)s=page==7||drum_piano?"ENGINE/EDIT":track==3?"DRUM ENGINE":track==2?"WAVE / ADSR":s;
        if(j==choice)tile(1,y,30);
        text(3,y,s);tile(17,y,30);
    }
    text(0,15,choice==(melodic?7:6)?"SEL+A:STEP EDITOR":PAD_UD ":ROW  " PAD_LEFT ":PAGE");
    text(0,16,"B:BACK    START:PLAY");
    text(0,17,!choice?(track==3&&!drum?"A:RACK  " PAD_RIGHT ":ADD DRUM":"A:PIANO " PAD_RIGHT ":SOUNDS"):
              melodic&&choice==1?"A:SOUND " PAD_RIGHT ":ONE SOUND":choice==2?"A:EDIT  " PAD_RIGHT ":LFO":choice==(melodic?7:6)?"A:MENU  " PAD_RIGHT ":CURVE":
              choice==3?"A:OPEN  " PAD_RIGHT ":PRODUCE FX":proarg==2&&choice==11?"A:CONFIRM DELETE":"A:OPEN  " PAD_RIGHT ":OPEN");
}
static void save_noise(uint8_t kind,uint8_t env,uint8_t width){
    if(kind==4){
        PRO_BANK(4);
        MIX->mute[kind-1]=(MIX->mute[kind-1]&3)|(env<<2);
        MIX->mute[kind+3]=(MIX->mute[kind+3]&159)|((env>>1)&96);
        MIX->mute[kind-2]=(MIX->mute[kind-2]&251)|(width<<2);
        PRO_BANK(3);
    }else{
        uint8_t lane=kind-6,mask=1<<(lane&1),*p=project.song+14+(lane>>1);
        EX[1280+lane]=env;*p=(*p&~mask)|(width?mask:0);
    }
}
#define audition_after_plot EX[0x1f3b]
static void audition_noise(uint8_t kind){
    silence();playing_mod=LANE(pattern,kind)[cursor]&63;
    rack_fire(kind);playing_mod=0;preview_time=clock_read();
}
static void noise_panel(uint8_t op){
    static const char * const labels[]={"ENGINE","PITCH","TEXTURE","WIDTH","DECAY","AIR"};
    uint8_t kind=track==3?rack_row+6:rack_row,noise=is_noise(kind),env=noise?noise_env(kind):0,width=noise?noise_width(kind):0;
    uint8_t start=0,n=noise?6-start:2,x,y,t,i,e=proedges,id=choice+start;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    if(!op){
        if(!e)return;
        if(e==J_A){if(!playing)audition_noise(kind);return;}
        dirty=1;EX[0x1f3e]=0;
        if(e&J_B){b_used=1;nav=0;choice=0;return;}
        if(e&J_START){transport();return;}
        if(e&J_UP)choice=choice?choice-1:n-1;
        if(e&J_DOWN)choice=(choice+1)%n;
        if(d&&!id&&kind!=4){
            uint8_t dest=run(11,26);
            if(!dest){EX[0x1f3e]=1;return;}
            kind=dest;
        }else if(d){
            remember_change();
            if(!id){PRO_BANK(4);MIX->mute[3+kind]^=128;PRO_BANK(3);}
            else if(!noise)project.song[8+kind]=(project.song[8+kind]+13+d)%13;
            else{
                if(id==1)env=(env&199)|((env+d*8)&56);
                if(id==2)env+=d*64;
                if(id==3)width^=1;
                if(id==4)env=(env&248)|((env+d)&7);
                if(id==5){
                    uint8_t mode=texture(kind,d);
                    if(mode){env=mode==1?0x45:0xc7;width=(noise_code(kind,25)&8)?!width:width;}
                }
                save_noise(kind,env,width);
            }
            mark_changed();
        }
        audition_after_plot=!playing&&d;
        return;
    }
    if(op==2){
        memset(attributes,0,360);memset(attributes,8,40);memset(attributes+40,4,120);
        memset(attributes+160+20*choice,9,20);memset(attributes+300,8,60);
        memset(attributes+16,1,4);return;
    }
    memset(screen,0,360);
    text(1,0,kind==4?"KICK ENGINE":noise?"NOISE OSC":"DRUM SAMPLE");text(16,0,noise?"NOI":"WAV");
    text(1,1,noise?"NOISE / PREVIEW":"SAMPLE / PREVIEW");
    proarg=3;propmode=kind;run(11,14);
    if(audition_after_plot){audition_after_plot=0;if(!playing)audition_noise(kind);}
    t=128;for(y=2;y<8;y++)for(x=1;x<19;x++)tile(x,y,t++);
    for(i=0;i<n;i++){
        id=i+start;y=i+8;
        text(2,y,!noise&&id?"SAMPLE":labels[id]);
        if(choice==i)tile(0,y,30);
        if(!id)text(14,y,noise?"NOI":"WAV");
        else if(!noise)number(14,y,project.song[8+kind]+1);
        else if(id==1){t=(env>>3)&7;text(14,y,t>=4?"+":"-");tile(15,y,16+(t>=4?8-t:t));}
        else if(id==2)number(14,y,1+(env>>6));
        else if(id==3)text(14,y,(noise_code(kind,25)&8)?"7BIT":"15BIT");
        else if(id==5){t=texture(kind,0);text(6,y,t==1?"VINYL CRACKLE":t==2?"WIND":"OFF");}
        else if(env&7)number(14,y,env&7);else text(14,y,"AUTO");
    }
    id=choice+start;
    if(id&&id<5){
        t=!noise?project.song[8+kind]*15/12:id==1?(7-(((env>>3)+4)&7))*2:id==2?(env>>6)*5:id==3?width*15:(env&7)*2;
        for(x=0;x<16;x++)tile(x+2,14,x==t?240:x<t?237:236);
    }
    if(!id||id==5)text(1,14,EX[0x1f3e]?"OTHER BANK FULL":noise?"SHARES NOISE":"SHARES BASS WAV");
    text(1,15,PAD_UD ":ROW " PAD_LR ":CHANGE");text(1,16,"A:TEST START:PLAY");text(1,17,"B:BACK ALL PATTERNS");
}
static void bass_control(int8_t d){
    Instrument *in=project.inst+2;
    uint8_t w=in->wave,x;
    if(focus==7){
        if(w!=3&&w!=PU_BASS)EX[0x1f40]=w;
        // Old sampler patches remain playable until the user changes engine.
        PRO_BANK(4);
        x=w==3?((EX[2178]&112)==80?2:0):w==PU_BASS?3:1;
        x=(x+4+d)%4;
        EX[2178]=(EX[2178]&143)|(x==2?80:0);
        PRO_BANK(3);
        silence();remaining[0]=remaining[2]=0;
        in->wave=x==1?EX[0x1f40]:x==3?PU_BASS:3;
    }else if(w==3){
        PRO_BANK(4);x=EX[2178]&112;PRO_BANK(3);
        if(x==80)voice_key=(voice_key+36+d)%36;
        else project.song[8]=(project.song[8]+13+d)%13;
    }
    else if(w==PU_BASS)in->duty=(in->duty+4+d)&3;
    else{
        x=w==9?BASS_ROWS-1:w>=FIRST_BASS?w-FIRST_BASS+3:w==1?0:w==0?1:2;
        x=(x+BASS_ROWS+d)%BASS_ROWS;
        in->wave=x==0?1:x==1?0:x==2?2:x==BASS_ROWS-1?9:x+FIRST_BASS-3;
    }
}
