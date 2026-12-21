/* mGB status/data and external sync, drained outside interrupt context. */
static uint8_t status,have,first;
static uint16_t lastclock;
static void link_input(void){
    uint8_t b,c,n,v,saved;
    if(linklost){
        silence();link_reset(linkmode);status=have=0;return;
    }
    while(linkread!=linkwrite){
        b=linkbuf[linkread];linkread=(linkread+1)&31;
        if(linkmode==3||linkmode==5){
            if(dj_hold)continue;
            lastclock=clock_read();
            if(!playing){linkticks=0;transport();dirty=0;set_bkg_tile_xy(0,0,95);}
            else linkticks++;
            continue;
        }
        if(b>=248)continue;
        if(b&128){status=b;have=0;continue;}
        if(!status)continue;
        if((status&240)==192||(status&240)==208)continue;
        if(!have){first=b;have=1;continue;}
        have=0;c=status&15;
        if(c>=4)continue;
        if(EX[0x1f02]==3){
            if(c&&c!=track)continue;
            c=track;
        }
        if((status&240)==176){
            if(first==123||first==120){channel_off(c);heldmidi[c]=0;env_active&=~(1<<c);}
            continue;
        }
        if((status&240)!=144&&(status&240)!=128)continue;
        if((status&240)==128||!b){
            if(heldmidi[c]==first){if(EX[0x1f02]==3)run(18,20);heldmidi[c]=0;env_active&=~(1<<c);channel_off(c);}
            continue;
        }
        n=first<24?1:first>119?96:first-23;
        if(c<2&&n<13)n+=12;
        heldmidi[c]=first;preview_time=clock_read();
        v=project.inst[c].volume;saved=levels[c];levels[c]=(v*b+126)/127;
        if(!playing)project.inst[c].volume=levels[c];
        channel_off(c);
        if(EX[0x1f02]==3){EX[0x1f5a]=n;EX[0x1f5b]=b;run(18,19);}
        else trigger(c,n);
        project.inst[c].volume=v;levels[c]=saved;
    }
    if((linkmode==3||linkmode==5)&&playing&&(uint16_t)(clock_read()-lastclock)>80){linkticks=0;transport();}
}


