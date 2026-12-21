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
static void playlist_polish(uint8_t op){
    static const char * const marks[]={"","INTRO","VERSE","HOOK","BREAK","OUTRO","BUILD","DROP"};
    static const char * const status[]={"SEL+R:+BAR","OUTSIDE","EMPTY BAR","SONG FULL","B+UP:SHOW"};
    uint8_t ch,at=cursor,end=project.length,state,rep,label;
    uint8_t *v;
    if(op==50){
        // D-pad auto-repeat is useful for navigation, never for appending.
        if(old_keys&J_RIGHT)return;
        dirty=1;
        if(bar_copy_state(at,end)!=BAR_READY)return;
        remember_change();
        for(ch=0;ch<4;ch++)clip_set(ch,end,clip_get(ch,at));
        PRO_BANK(4);
        for(ch=0;ch<3;ch++){
            v=MIX->pat[ch].velocity[3];
            v[end]=(v[end]&63)|(v[at]&192);
        }
        PRO_BANK(3);
        cursor=end;project.length=end+1;mark_changed();
        return;
    }

    // Follow mode updates just the bar number on the fast path. Keep its
    // screen free of stale per-bar labels until the user pins the cursor.
    if(playing&&song_mode&&!EX[0x1f87])return;
    state=bar_copy_state(at,end);
    memset(screen+266,0,14);
    tile(6,13,15);number(7,13,end);text(10,13,status[state]);
    if(at>=end)return;
    PRO_BANK(4);
    rep=section_bits(0,at);
    label=section_bits(1,at)|((section_bits(2,at)&1)<<2);
    PRO_BANK(3);
    if(!screen[51]&&label)text(10,2,marks[label]);
    if(rep){text(18,2,"X");tile(19,2,17+rep);}
}
