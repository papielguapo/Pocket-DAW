/* The current undo and redo remain in WRAM. Older snapshots use free SRAM. */
Project undo_project,redo_project;
uint8_t project_dirty;
uint8_t undo_valid,redo_valid,undo_was_dirty,redo_was_dirty,edit_gesture;
static uint16_t pattern_hits[10],pattern_fx[3];
static uint8_t pattern_mode,pattern_chain[8];
static uint8_t pattern_notes[64],pattern_lengths[64],pattern_clipboard;
uint8_t phrase_notes[16],phrase_lengths[16],phrase_count;
uint8_t selection_valid,selecting,sel_start,sel_end,sel_track,sel_pattern;
uint8_t phrase_place,phrase_move,phrase_source_start,phrase_source_track,phrase_source_pattern;
int8_t phrase_transpose;
uint8_t paste_error,drums_clipboard;
void silence(void);
uint8_t clip_get(uint8_t ch,uint8_t position){
    uint8_t index=ch*16+position,value=project.arrangement[index>>1];
    return index&1?value&15:value>>4;
}
void clip_set(uint8_t ch,uint8_t position,uint8_t value){
    uint8_t index=ch*16+position,*packed=&project.arrangement[index>>1];
    if(index&1)*packed=(*packed&0xF0)|value;else *packed=(*packed&15)|(value<<4);
}
void init_arrangement(void){
    uint8_t ch,pos;
    for(ch=0;ch<4;++ch)for(pos=0;pos<16;++pos)clip_set(ch,pos,pos<project.length?project.song[pos]:15);
}
void remember_change(void){
    run(23,1);
    // Both history operations restore bank 3. Let live notes start between
    // the copies, before the editor writes the first byte of the new take.
    if((page==1||page==7)&&!nav&&playing){dirty=1;run(1,0);}
    run(11,3);
    if((page==1||page==7)&&!nav&&playing)run(1,0);
    memcpy(EXUNDO,EX,EXTRA);memcpy(&undo_project,&project,sizeof(Project));undo_was_dirty=project_dirty;
    undo_valid=1;redo_valid=0;
}
void mark_changed(void){project_dirty=1;dirty=1;}
void remember_gesture(void){if(!edit_gesture){remember_change();edit_gesture=1;}mark_changed();}
void undo_change(void){
    if(!undo_valid)return;silence();run(23,2);
    run(11,4);memcpy(EXREDO,EX,EXTRA);memcpy(&redo_project,&project,sizeof(Project));redo_was_dirty=project_dirty;redo_valid=1;
    run(11,5);memcpy(EX,EXUNDO,EXTRA);memcpy(&project,&undo_project,sizeof(Project));project_dirty=undo_was_dirty;undo_valid=0;
    run(23,3);selection_valid=selecting=phrase_place=0;dirty=1;
}
void redo_change(void){
    if(!redo_valid)return;silence();run(23,4);
    run(11,3);memcpy(EXUNDO,EX,EXTRA);memcpy(&undo_project,&project,sizeof(Project));undo_was_dirty=project_dirty;undo_valid=1;
    run(11,6);memcpy(EX,EXREDO,EXTRA);memcpy(&project,&redo_project,sizeof(Project));project_dirty=redo_was_dirty;redo_valid=0;run(23,5);dirty=1;
}
uint8_t pattern_used(uint8_t target){
    uint8_t ch,s;for(s=0;s<3;s++)if(project.fx[target][s])return 1;for(s=0;s<10;s++)if(project.hits[target][s])return 1;for(ch=0;ch<4;++ch)for(s=0;s<16;++s)if(project.notes[target][ch][s])return 1;return 0;
}
void copy_pattern(void){
    run(11,7);memcpy(EXCLIP,LANE(pattern,0),160);pattern_mode=project.mode[pattern];memcpy(pattern_chain,project.chain[pattern],8);memcpy(pattern_fx,project.fx[pattern],6);memcpy(pattern_hits,project.hits[pattern],20);memcpy(pattern_notes,project.notes[pattern],64);memcpy(pattern_lengths,project.lengths[pattern],64);pattern_clipboard=1;
}
void paste_pattern(uint8_t target){
    if(!pattern_clipboard)return;remember_change();
    proarg=target;run(11,8);memcpy(LANE(target,0),EXCLIP,160);project.mode[target]=pattern_mode;memcpy(project.chain[target],pattern_chain,8);memcpy(project.fx[target],pattern_fx,6);memcpy(project.hits[target],pattern_hits,20);memcpy(project.notes[target],pattern_notes,64);memcpy(project.lengths[target],pattern_lengths,64);
    pattern=target;mark_changed();
}
