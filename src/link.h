/* External Link clock in all modes. The interrupt only moves bytes. */
volatile uint8_t linkmode,linkread,linkwrite,linkbuf[32],linkbusy,linklost;
uint8_t heldmidi[4],linkticks;
volatile uint8_t dj_next,dj_track,dj_pat,dj_hold;
static volatile uint16_t clockphase;
/* Called in timer context. Never use CRITICAL here: it ends with EI. */
static void link_clock(void){
    uint8_t n;
    uint16_t delta;
    if(!playing||(linkmode!=4&&linkmode!=2))return;
    delta=(uint16_t)project.bpm*24u;if(_cpu!=CGB_TYPE)delta<<=2;clockphase+=delta;
    if(clockphase>=15360){
        clockphase-=15360;
        if(linkmode==4){SB_REG=255;SC_REG=129;}
        else if(!linkbusy){linkbusy=1;SB_REG=255;SC_REG=128;}
        else{n=(linkwrite+1)&31;if(n!=linkread){linkbuf[linkwrite]=255;linkwrite=n;}else linklost=1;}
    }
}
void link_irq(void){
    uint8_t b=SB_REG,n;
    if(linkmode==2){
        if(linkread!=linkwrite){
            SB_REG=linkbuf[linkread];linkread=(linkread+1)&31;SC_REG=128;
        }else{SB_REG=0;linkbusy=0;}
    }else if(linkmode&&linkmode!=4){
        SB_REG=0;SC_REG=128;n=(linkwrite+1)&31;
        if(n==linkread)linklost=1;
        else{linkbuf[linkwrite]=b;linkwrite=n;}
    }
}
void link_send(uint8_t v){
    uint8_t n;
    if(linkmode!=2)return;
    CRITICAL {
        v|=128;
        if(!linkbusy){linkbusy=1;SB_REG=v;SC_REG=128;}
        else{n=(linkwrite+1)&31;if(n!=linkread){linkbuf[linkwrite]=v;linkwrite=n;}else linklost=1;}
    }
}
void link_note(uint8_t c,uint8_t n){
    if(linkmode!=2||c>3)return;
    if(!n&&!heldmidi[c])return;
    if(n>111)n=111;
    heldmidi[c]=n;link_send(112+c);link_send(n);
}
void link_reset(uint8_t mode){
    CRITICAL {
        SC_REG=0;SB_REG=0;linkbusy=linkread=linkwrite=linklost=linkticks=0;
        linkmode=mode;clockphase=0;dj_hold=dj_next=0;
        if(mode==1||mode==3||mode==5)SC_REG=128;
    }
    memset(heldmidi,0,4);
}
