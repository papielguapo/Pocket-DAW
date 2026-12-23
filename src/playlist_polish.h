// Playlist bar copies link to the same four patterns. SELECT+A remains
// the independent, single-clip duplicate. Bank 3 is active on entry.
enum { BAR_READY, BAR_OUT, BAR_EMPTY, BAR_LIMIT, BAR_HIDDEN };

static uint8_t bar_copy_state(uint8_t at,uint8_t end){
    uint8_t ch;
    if(at>=end)return BAR_OUT;
    if(end>=16)return BAR_LIMIT;
    for(ch=0;ch<4;ch++)if(clip_get(ch,at)<8)break;
    if(ch==4)return BAR_EMPTY;
    // Reducing the song length leaves the old clips in place. Never erase
    // them, or the repeat and section metadata of a hidden column.
    for(ch=0;ch<4;ch++)if(clip_get(ch,end)<8)return BAR_HIDDEN;
    PRO_BANK(4);
    for(ch=0;ch<3;ch++)if(MIX->pat[ch].velocity[3][end]&192)break;
    PRO_BANK(3);
    return ch<3?BAR_HIDDEN:BAR_READY;
}

static uint8_t section_bits(uint8_t bank,uint8_t pos){
    return MIX->pat[bank].velocity[3][pos]>>6;
}
// Four 8x8 tiles per clip, two pixels per step. The left edge of an
// onset is brighter than a held note, even at the same pitch.
static void clip_melody(uint8_t p,uint8_t ch){
    uint8_t *notes=project.notes[p][ch],*a=wave_plot;
    uint8_t j,n,lo=255,hi=0,row,t,b,m;
    for(j=0;j<16;j++){
        n=notes[j];if(!n)continue;
        if(n<lo)lo=n;if(n>hi)hi=n;
    }
    for(j=0;j<16;j++){
        n=notes[j];if(!n)continue;
        row=hi==lo?3:5-(n-lo)*4/(hi-lo);
        for(t=j;t<16;t++){
            if(t!=j&&(notes[t]||t-j>=project.lengths[p][ch][j]))break;
            b=(t>>2)*16+2*row;m=192>>(2*(t&3));
            a[b]|=m;a[b+1]|=m;
            // Keep the second row in shadow except for the attack pixel.
            a[b+2]|=m;
            if(t==j)a[b+3]|=m&(uint8_t)0xaa;
        }
    }
}

// Read the drum lanes once, then plot high, backbeat and low hits as
// separate rows. This includes legacy drum rolls and PCM hits.
static void clip_drums(uint8_t p){
    uint16_t *h=project.hits[p],bits;
    uint8_t lane,j,b,m,*a=wave_plot;
    for(lane=0;lane<3;lane++){
        if(!lane)bits=h[2]|h[5]|h[6]|h[9]|project.fx[p][0];
        else if(lane==1)bits=h[1]|h[3]|h[7]|h[8];
        else bits=h[0]|h[4];
        for(j=0;j<16;j++,bits>>=1){
            if(!(bits&1)&&(lane||!project.notes[p][3][j]))continue;
            b=(j>>2)*16+2+4*lane;m=128>>(2*(j&3));
            a[b]|=m;a[b+1]|=m;a[b+2]|=m;a[b+3]|=m;
        }
    }
}

// References are per track. A KEY and a BASS both called P01 are
// independent, as are clips in bars outside the active song length.
static uint8_t shared_patterns(uint8_t ch){
    uint8_t i,p,seen=0,shared=0;
    for(i=0;i<project.length;i++){
        p=clip_get(ch,i);
        if(p>=8)continue;
        p=1u<<p;shared|=seen&p;seen|=p;
    }
    return shared;
}

static void clip_previews(void){
    uint8_t x,y,b,p,k,pos,shared,link,first=cursor&12;
    uint8_t *entry=EX+0x1f72;
    for(y=0;y<4;y++){
        if(playing)run(1,0);
        shared=shared_patterns(y);
        for(x=0;x<4;x++,entry++){
            pos=first+x;p=clip_get(y,pos);
            if(p>=8){*entry=0;continue;}
            link=pos<project.length&&(shared&(1u<<p));
            if(pos==cursor&&y==track){
                if(pos<project.length)text(0,6+2*y,link?"LINK":"UNIQ");
            }else if(link)tile(4+4*x,5+2*y,138);
            k=164+16*y+4*x;
            for(b=0;b<4;b++)tile(4+4*x+b,6+2*y,k+b);
            if(EX[0x1f71]==first+1&&*entry==p+1)continue;
            *entry=p+1;
            memset(wave_plot,0,64);
            for(b=0;b<64;b+=16){
                wave_plot[b]=128;
                wave_plot[b+14]=127;
            }
            if(y==3)clip_drums(p);else clip_melody(p,y);
            set_bkg_data(k,4,wave_plot);
            if(playing)run(1,0);
        }
    }
    EX[0x1f71]=first+1;
}

static void playlist_polish(uint8_t op){
    static const char * const marks[]={"","INTRO","VERSE","HOOK","BREAK","OUTRO","BUILD","DROP"};
    static const char * const status[]={"SEL+" PAD_RIGHT ":+BAR","OUTSIDE","EMPTY BAR","SONG FULL","B+" PAD_UP ":SHOW"};
    uint8_t ch,at=cursor,end=project.length,state,rep,label;
    uint8_t *v;
    if(op==50){
        // D-pad auto-repeat is useful for navigation, never for appending.
        uint8_t count=1,dest=end;
        if(old_keys&(J_LEFT|J_RIGHT))return;
        dirty=1;
        if(bar_copy_state(at,end)!=BAR_READY)return;
        if(proedges&J_LEFT){
            // Extend through the next section boundary, including silent bars.
            PRO_BANK(4);
            while(at+count<end&&!section_bits(1,at+count)&&!section_bits(2,at+count))count++;
            PRO_BANK(3);
            if(end+count>16)return;
            for(ch=1;ch<count;ch++)if(bar_copy_state(at,end+ch)!=BAR_READY)return;
        }
        remember_change();
        do{
        for(ch=0;ch<4;ch++)clip_set(ch,end,clip_get(ch,at));
        PRO_BANK(4);
        for(ch=0;ch<3;ch++){
            v=MIX->pat[ch].velocity[3];
            v[end]=(v[end]&63)|(v[at]&192);
        }
        PRO_BANK(3);
        at++;end++;
        }while(--count);
        cursor=dest;project.length=end;mark_changed();
        return;
    }

    // Playback updates only the transport line on each new bar. Moving
    // the cursor pins this view and restores its detailed previews.
    if(op==52){
        at=song_pos;
        memset(screen+270,0,10);
    }else{
        memset(screen+266,0,14);
        tile(6,13,15);number(7,13,end);
        if(EX[0x1f88]&&song_mode){
            text(0,15,"B+START:OPEN CLIP");
            op=52;
        }else{
            clip_previews();
            state=bar_copy_state(at,end);
            text(10,13,status[state]);
        }
    }
    if(at>=end)return;
    PRO_BANK(4);
    rep=section_bits(0,at);
    label=section_bits(1,at)|(section_bits(2,at)<<2);if(label==8)label=4;else label&=7;
    // Keep the current section visible between markers while editing.
    if(op!=52&&!playing)while(at&&!label){
        --at;label=section_bits(1,at)|(section_bits(2,at)<<2);if(label==8)label=4;else label&=7;
    }
    PRO_BANK(3);
    if(op==52){
        text(10,13,label?marks[label]:"FOLLOW");
        if(rep){text(18,13,"X");tile(19,13,17+rep);}
        return;
    }
    if(label){
        // When the brush is named, keep its name beside the section
        // instead of letting it mask the section or the repeat count.
        if(screen[51]){
            memcpy(screen+40,screen+51,7);screen[47]=0;
            memset(screen+51,0,7);
        }
        text(10,2,marks[label]);
    }
    if(rep){text(18,2,"X");tile(19,2,17+rep);}
}
