/* Keep the hot undo in WRAM. Redo reuses the boot-only tile cache in
   SRAM bank 3, after both clipboards and before the frequency tables. */
Project undo_project;
uint8_t project_dirty;
uint8_t undo_valid,redo_valid,undo_was_dirty,redo_was_dirty,edit_gesture;
static uint8_t pattern_clipboard;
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
    uint8_t timed=playing&&((!nav&&(page==1||page==7||(studio&&tab==12)))||nav==7||(nav==5&&(choice&128)));
    uint8_t slicing=timed&&studio&&tab==12&&_cpu!=CGB_TYPE;
    if(timed)dirty=1;
    if(slicing)run(1,0);
    run(23,1);
    // Both history operations restore bank 3. Let live notes start between
    // the copies, before the editor writes the first byte of the new take.
    if(timed)run(1,0);
    run(11,3);
    if(timed)run(1,0);
    if(slicing){
        memcpy(EXUNDO,EX,EXTRA/2);
        run(1,0);
        memcpy(EXUNDO+EXTRA/2,EX+EXTRA/2,EXTRA-EXTRA/2);
        run(1,0);
        memcpy(&undo_project,&project,sizeof(Project)/2);
        run(1,0);
        memcpy((uint8_t*)&undo_project+sizeof(Project)/2,(const uint8_t*)&project+sizeof(Project)/2,sizeof(Project)-sizeof(Project)/2);
        run(1,0);
    }else{
        memcpy(EXUNDO,EX,EXTRA);
        if(timed&&studio)run(1,0);
        memcpy(&undo_project,&project,sizeof(Project));
    }
    undo_was_dirty=project_dirty;
    undo_valid=1;redo_valid=0;
}
void mark_changed(void){project_dirty=1;dirty=1;}
void remember_gesture(void){if(!edit_gesture){remember_change();edit_gesture=1;}mark_changed();}
void undo_change(void){if(undo_valid)run(31,34);}
void redo_change(void){if(redo_valid)run(31,35);}
uint8_t pattern_used(uint8_t target){
    uint8_t ch,s;for(s=0;s<3;s++)if(project.fx[target][s])return 1;for(s=0;s<10;s++)if(project.hits[target][s])return 1;for(ch=0;ch<4;++ch)for(s=0;s<16;++s)if(project.notes[target][ch][s])return 1;return 0;
}
void copy_pattern(void){
    run(11,7);memcpy(EXCLIP,LANE(pattern,0),160);
    run(31,36);pattern_clipboard=1;
}
void paste_pattern(uint8_t target){
    if(!pattern_clipboard)return;remember_change();
    proarg=target;run(11,8);memcpy(LANE(target,0),EXCLIP,160);
    run(31,37);
    pattern=target;mark_changed();
}
