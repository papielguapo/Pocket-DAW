// Bank 10. The high bits of focus select a step, the low bits a lane.
// Store no extra song data: SEQ owns the envelopes and ARP owns pitch.
static uint8_t chord_id(uint8_t *m){
    return (m[2]&3)==3?1+((m[2]>>2)&3):0;
}
static void grid_test(void){
    if(playing)return;
    silence();preview_time=clock_read();trigger(staff,staff<2?37:25);
}
static void grid_edit(void){
    static const uint8_t seq_row[]={3,4,5,0,0,2};
    uint8_t e=proedges,r=focus&7,s=focus>>3,*m=MIX->mod[staff],v,k;
    if(e&J_SELECT){grid_test();return;}
    if(e&(J_UP|J_DOWN)){
        focus=s*8+((r+(e&J_DOWN?1:7))&7);return;
    }
    if(r<4&&(e&(J_LEFT|J_RIGHT))){
        focus=(((s+(e&J_RIGHT?1:3))&3)<<3)|r;return;
    }
    if(!(e&(J_A|J_LEFT|J_RIGHT)))return;
    if(r==7){run(16,44);grid_test();return;}
    if(r==3&&!s){grid_test();return;}
    if(r<6&&r!=3){
        // Reuse the step editor so masks, undo, WAV and PU1 stay identical.
        focus=8*s+seq_row[r];mod_page=5;
        proedges=(!r||(e&J_LEFT))?J_LEFT:J_RIGHT;
        run(19,6);
        proedges=e;mod_page=8;focus=8*s+r;
        return;
    }
    if(!gesture){remember_change();gesture=1;}mark_changed();
    PRO_BANK(4);
    if(r==6){
        v=(chord_id(m)+(e&J_LEFT?4:1))%5;
        if(!v)m[2]&=252;
        else{
            m[2]=(m[2]&240)|((v-1)<<2)|3;
            if(!(m[3]&252))m[3]|=228;
        }
    }else{
        if(!chord_id(m))m[2]=(m[2]&240)|3;
        k=2*s;v=((m[3]>>k)+1)&3;
        m[3]=(m[3]&~(3u<<k))|(v<<k);
    }
    cache_mod(staff);PRO_BANK(3);grid_test();
}
static void grid_view(void){
    static const char * const names[]={"LEVEL","PAN","DUTY","PITCH","MOTION","TIME","CHORD"};
    static const char * const duties[]={"1/8","1/4","1/2","3/4"};
    static const char * const waves[]={"BASE","SINE","SAW","SQR"};
    static const char * const pans[]={"BASE","L","R","CTR"};
    static const char * const chords[]={"OFF","MINOR","MAJOR","SUS 4","OPEN 7"};
    static const char * const rates[]={"1/32S","1/16S","1/8S","1/4S","1/16","1/8","1/4"};
    uint8_t *m=MIX->mod[staff],*a=MIX->adsr[staff],r=focus&7,s=focus>>3;
    uint8_t i,x,v,voice=staff<2||PU_LOCK,arp=chord_id(m),col=staff==2?5:staff+2;
    // Render SEQ's own faders, including its waveform glyphs and palettes.
    mod_page=5;focus=s*8;run(19,5);mod_page=8;focus=s*8+r;
    memset(screen+160,0,200);memset(attributes+160,0,200);
    text(10,2,"MOD TABLE");
    for(i=0;i<4;i++){
        x=i*5;
        v=(a[i+1]>>4)&3;
        text(x+(v==1||v==2),8,pans[v]);
        v=i?(a[0]>>(2*i))&3:0;
        text(x,9,voice?duties[(project.inst[staff].duty+v)&3]:waves[v]);
        if(arp){text(x,10,"+");number(x+1,10,table_pitch(m,i));}
        else text(x,10," --");
        memset(attributes+160+x,i==s?1:col,4);
        memset(attributes+180+x,i==s?1:col,4);
        memset(attributes+200+x,i==s?1:col,4);
    }
    if(r<4){
        v=7+r;x=s*5;
        memset(attributes+20*v+x,9,5);
        tile(x+4,v,28);
        text(1,11,r==2&&!voice?"WAVE":names[r]);
        text(10,11,r==3&&!s?"ROOT":"STEP");number(16,11,s+1);
    }else text(1,11,"ALL FOUR STEPS");
    memset(attributes+220,8,20);
    for(i=4;i<7;i++)text(2,8+i,names[i]);
    text(12,12,a[0]&2?"ON":"OFF");
    v=(MIX->motionClock>>(staff+staff))&3;
    text(12,13,rates[v?3+v:table_rate(m)]);
    text(12,14,arp?chords[arp]:(m[2]&3)?"MOD ARP":"OFF");
    text(2,15,"ROTATE VOL/PAN");
    if(r>=4){tile(0,8+r,30);memset(attributes+20*(8+r),9,20);}
    text(0,16,r>=4?PAD_UD ":ROW " PAD_LR ":SET A:NEXT":r==3&&!s?PAD_UD ":ROW " PAD_LR ":STEP ROOT":PAD_UD ":ROW " PAD_LR ":STEP A:SET");
    text(0,17,"SEL:TEST B:SEQ");
    memset(attributes+320,8,40);
}
