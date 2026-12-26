// Sound panels in bank 22. Navigation and input dispatch stay with the desktop.
uint8_t rack_voice(uint8_t k);
uint8_t noise_env(uint8_t k);
uint8_t noise_width(uint8_t k);
uint8_t noise_code(uint8_t k,uint8_t note);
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
    uint8_t pu=drum_pu(kind);
    uint8_t start=0,n=pu?2:noise?6-start:2,x,y,t,i,e=proedges,id=choice+start;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    if(!op){
        if(!e)return;
        if(e==J_A){if(!playing)audition_noise(kind);return;}
        dirty=1;EX[0x1f3e]=0;
        if(e&J_B){b_used=1;nav=0;choice=0;return;}
        if(e&J_START){transport();return;}
        if(e&J_UP)choice=choice?choice-1:n-1;
        if(e&J_DOWN)choice=(choice+1)%n;
        if(d&&(kind==4||(kind==1&&rack_voice(1)==1))&&(!id||pu)){
            proarg=kind;run(35,38+(d>0));
        }else if(d&&!id&&kind!=4){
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
    if(pu){
        proarg=kind;run(35,40);
        if(audition_after_plot){audition_after_plot=0;if(!playing)audition_noise(kind);}
        goto help;
    }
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
    help: text(1,15,PAD_UD ":ROW " PAD_LR ":CHANGE");text(1,16,"A:TEST START:PLAY");text(1,17,"B:BACK ALL PATTERNS");
}
static void bass_control(int8_t d){
    Instrument *in=project.inst+2;
    uint8_t w=in->wave,x;
    if(focus==7){
        if(w!=3&&w<PU_BASS)EX[0x1f40]=w;
        // Old sampler patches remain playable until the user changes engine.
        PRO_BANK(4);
        x=w==3?((EX[2178]&112)==80?2:0):w>=PU_BASS?w-PU_BASS+3:1;
        x=(x+5+d)%5;
        EX[2178]=(EX[2178]&143)|(x==2?80:0);
        PRO_BANK(3);
        silence();remaining[0]=remaining[1]=remaining[2]=0;
        in->wave=x==1?EX[0x1f40]:x>=3?PU_BASS+x-3:3;
    }else if(w==3){
        PRO_BANK(4);x=EX[2178]&112;PRO_BANK(3);
        if(x==80)voice_key=(voice_key+36+d)%36;
        else project.song[8]=(project.song[8]+13+d)%13;
    }
    else if(w>=PU_BASS)in->duty=(in->duty+4+d)&3;
    else{
        x=w==9?BASS_ROWS-1:w>=FIRST_BASS?w-FIRST_BASS+3:w==1?0:w==0?1:2;
        x=(x+BASS_ROWS+d)%BASS_ROWS;
        in->wave=x==0?1:x==1?0:x==2?2:x==BASS_ROWS-1?9:x+FIRST_BASS-3;
    }
}
