// Bank 3 transient SRAM, outside song saves and the display caches.
// Snapshot navigation only. Never undo edits, tempo or transport on Back.
#define HIST (EX+0x1f90)
#define DEPTH EX[0x1f8f]
static uint8_t view_id(void){
    if(tools_open)return 60;
    if(studio)return 50;
    return nav?nav:32+page;
}
static void backstack(uint8_t after){
    uint8_t id=view_id(),*s=HIST,*f,from,back;
    if(!after){
        s[0]=id;s[1]=page;s[2]=icon;s[3]=choice;s[4]=field;s[5]=track;
        s[6]=cursor;s[7]=row;s[8]=floor_note;s[9]=octave;s[10]=zone;
        s[11]=rack_row;s[12]=drum_piano;s[13]=drum_kind;s[14]=repeat_mode;
        s[15]=tab;s[16]=focus;s[17]=staff;s[18]=mod_page;
        s[20]=pattern|(barbase<<3);s[21]=baridx;
        return;
    }
    from=s[0];
    if(DEPTH>4||((from==22||from==13||from==4)&&id>=32))DEPTH=0;
    if(id==from)return;
    // RENAME can close with A, bypassing normal Back. Retire only its
    // matching Instrument frame. A later Tools > Rename has its own return.
    if(from==17&&s[3]>=16){
        if(id==60)return;
        if(id>=32&&(proedges&J_A)&&DEPTH&&HIST[22*DEPTH+19]==17){
            --DEPTH;return;
        }
    }
    // B is also a modifier for tools, erasing, and opening drum piano.
    back=(prokeys==J_B&&(proedges&J_B))||(old_keys==J_B&&!prokeys&&!b_used);
    if(back){
        if(!DEPTH)return;
        f=HIST+22*DEPTH;
        if(f[19]!=from)return;
        --DEPTH;
        nav=f[0]<32?f[0]:0;page=f[1];icon=f[2];choice=f[3];field=f[4];
        if(!(from==28&&(page==7||drum_piano))){track=f[5];rack_row=f[11];}
        cursor=f[6];row=f[7];floor_note=f[8];octave=f[9];zone=f[10];
        drum_piano=f[12];if(from!=28||!drum_piano)drum_kind=f[13];repeat_mode=f[14];
        studio=f[0]==50;tab=f[15];focus=f[16];staff=f[17];mod_page=f[18];
        if((from==33||from==39)&&f[0]==34){
            pattern=f[20]&7;barbase=f[20]>>3;baridx=f[21];
        }
        if(studio)selected=2;
        if(nav==7)shown_cat=255; // The oscillator editor shares waveform tiles.
        if(nav==6)run(11,15);
        tools_open=0;b_used=dirty=1;return;
    }
    if(id==3){DEPTH=0;return;}
    if(from==10&&(id==33||id==39))from=s[0]=34;
    if((from==32&&(id==28||id==50))||(from==11&&(id==7||id==33||id==60))||(from==8&&id==50)||
       (from==24&&id==28)||(from==17&&id==28)||from==1||from==5||from==7||from==6||
       (from==9&&(id==12||id==19||id==14||id==50||id==60))||
       (from==50&&id==37)||(from==34&&(id==33||id==39))){
        if(DEPTH==4){
            uint8_t i;
            for(i=22;i<88;i++)HIST[i]=HIST[i+22];
            --DEPTH;
        }
        s[19]=id;++DEPTH;memcpy(HIST+22*DEPTH,s,22);
    }
}
