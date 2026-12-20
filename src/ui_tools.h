/* Explicit edit menu, named songs and overwrite/discard dialogs. */
uint8_t tool_choice,confirm_yes,confirm_target,name_choice;
static char name_buffer[12];
static const char name_keys[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -<+";
static const char * const tool_names[13]={"UNDO","REDO","SELECT + COPY","COPY ROW","PASTE HERE","MOVE RANGE","COPY PATTERN","PASTE PATTERN","DUPLICATE PAT","NAME SONG","BEAT FX","COPY DRUMS","PASTE DRUMS"};
void make_trap_preset(void){
    uint8_t i;
    static const uint16_t bass[]={0x2441,0x4921,0x1111};
    static const uint16_t snares[]={0x0100,0x2100,0x4848};
    static const uint16_t hats[]={0x5555,0x4925,0x4444};
    remember_change();fresh_project();memset(project.hits,0,sizeof(project.hits));memset(project.notes,0,sizeof(project.notes));
    memset(project.lengths,1,sizeof(project.lengths));
    project.bpm=genre==0?140:genre==1?144:96;
    project.inst[2].wave=3;project.inst[2].volume=11;project.inst[3].volume=9;
    for(i=0;i<16;i++)if(bass[genre]&((uint16_t)1<<i)){
        project.notes[0][2][i]=i<8?1:i<12?4:6;
        project.lengths[0][2][i]=genre==2?2:3;
    }
    project.hits[0][1]=snares[genre];project.hits[0][6]=hats[genre];
    project.hits[0][4]=genre==2?0x2020:0x8000;
    project.fx[0][0]=genre==0?0x4080:genre==1?0x8080:0;
    project.fx[0][1]=genre==1?0x4020:genre==0?0x2000:0;
    project.fx[0][2]=genre==2?0x8080:0;
    pattern=0;song_mode=0;project.length=1;project.song[0]=0;init_arrangement();
    strcpy(project.name,styles[genre]);mark_changed();
}
uint8_t slot_occupied(void){
    uint8_t yes;volatile uint8_t *ram=(volatile uint8_t *)SLOTPTR;
    ENABLE_RAM_MBC5;SWITCH_RAM_MBC5(SLOTBANK);yes=ram[0]=='P'&&ram[1]=='D'&&ram[2]=='A';SWITCH_RAM_MBC5(3);return yes;
}
void ask_confirm(uint8_t action,uint8_t target){confirm_action=action;confirm_target=target;confirm_yes=0;dirty=1;}
void request_save(void){if(slot_occupied())ask_confirm(1,save_slot);else save_project();}
void request_load(void){if(project_dirty)ask_confirm(2,save_slot);else if(!playing&&load_project())event_sound();}
void begin_name(void){memcpy(name_buffer,project.name,12);name_choice=38;page=6;tools_open=0;dirty=1;}
void accept_name(void){
    if(!name_buffer[0])strcpy(name_buffer,"UNTITLED");
    if(strcmp(project.name,name_buffer)){remember_change();memcpy(project.name,name_buffer,12);mark_changed();}
    page=4;row=1;dirty=1;
}
static void clip_view(void){
    if(page==7){
        drum_kind=rack_row+(track==2?0:6);drum_piano=1;page=1;floor_note=19;row=5;
    }else if(page!=1)open_piano();
    paste_error=0;
}
void run_tool(void){
    uint8_t target;
    tools_open=0;
    switch(tool_choice){
    case 0:undo_change();break;
    case 1:redo_change();break;
    case 2:
        clip_view();selecting=selection_valid=1;sel_start=sel_end=cursor;sel_track=drum_piano?3+drum_kind:track;sel_pattern=pattern;break;
    case 3:selection_valid=0;run(10,2);break;
    case 4:if(phrase_count){clip_view();phrase_place=1;phrase_move=0;phrase_transpose=0;if(cursor>16-phrase_count)cursor=16-phrase_count;}break;
    case 5:clip_view();run(10,2);phrase_place=1;phrase_move=1;phrase_transpose=0;if(cursor>16-phrase_count)cursor=16-phrase_count;break;
    case 6:copy_pattern();break;
    case 7:if(pattern_clipboard){if(pattern_used(pattern))ask_confirm(4,pattern);else paste_pattern(pattern);}break;
    case 8:copy_pattern();target=(pattern+1)%8;if(pattern_used(target))ask_confirm(4,target);else paste_pattern(target);break;
    case 9:begin_name();break;
    case 10:page=8;drum_piano=fx_row=cursor=0;break;
    case 11:run(10,4);break;
    case 12:if(drums_clipboard)ask_confirm(5,pattern);break;
    }
    dirty=1;
}
void panel(void){
    uint8_t x,y;for(y=3;y<=15;++y)for(x=1;x<19;++x)tile(x,y,0);
    text(1,3,"+----------------+");text(1,15,"+----------------+");for(y=4;y<15;++y){text(1,y,"|");text(18,y,"|");}
}
void draw_tools(void){
    uint8_t i,n,first=(tool_choice/6)*6;panel();
    for(i=0;i<6;++i){n=first+i;if(n>=13)break;if(n==tool_choice)text(2,4+i*2,">");text(3,4+i*2,tool_names[n]);}
    text(0,16,"A:CHOOSE B:CANCEL");
    if((tool_choice==4&&!phrase_count)||(tool_choice==12&&!drums_clipboard))text(0,17,"COPY FIRST");
    else if(phrase_count&&tool_choice<=4){text(0,17,"CLIP");number(5,17,phrase_count);text(8,17,"STEPS");}
    else text(0,17,"UP/DOWN:EDIT TOOLS");
}
void draw_confirm(void){
    panel();text(3,5,confirm_action==1?"OVERWRITE SONG?":confirm_action==2?"DISCARD CHANGES?":confirm_action==3?"REPLACE SONG?":confirm_action==5?"REPLACE DRUMS?":"REPLACE PATTERN?");
    if(confirm_action==1||confirm_action==2){text(3,7,"SLOT");number(9,7,confirm_target+1);}
    if(confirm_action>=4){text(3,7,"PATTERN");number(12,7,confirm_target+1);}
    text(4,10,"CANCEL");text(4,12,"YES, CONTINUE");text(2,confirm_yes?12:10,">");
    text(0,16,"A:CONFIRM B:CANCEL");text(0,17,"UP/DOWN:CHOOSE");
}
uint8_t edit_tools(uint8_t keys,uint8_t pressed){
    uint8_t action,len;
    if(!keys)edit_gesture=0;
    if(confirm_action){
        if(pressed&J_B){confirm_action=0;b_used=1;dirty=1;return 1;}
        if(pressed&(J_UP|J_DOWN))confirm_yes=!confirm_yes;
        if(pressed&J_A){action=confirm_action;confirm_action=0;if(confirm_yes){
            if(action==1){save_slot=confirm_target;save_project();}
            else if(action==2){save_slot=confirm_target;if(!playing&&load_project())event_sound();}
            else if(action==3)make_trap_preset();else if(action==5)run(10,5);else paste_pattern(confirm_target);
        }}
        if(pressed)dirty=1;return 1;
    }
    if(tools_open){
        if(pressed&J_B){tools_open=0;b_used=1;dirty=1;return 1;}
        if(pressed&J_UP)tool_choice=(tool_choice+12)%13;
        if(pressed&J_DOWN)tool_choice=(tool_choice+1)%13;
        if((pressed&J_A)&&!((tool_choice==4&&!phrase_count)||(tool_choice==12&&!drums_clipboard)))run_tool();if(pressed)dirty=1;return 1;
    }
    if(page==6){
        if(pressed&J_B){page=4;row=1;b_used=1;dirty=1;return 1;}
        if(pressed&J_START){accept_name();return 1;}
        if(pressed&J_LEFT)name_choice=(name_choice+39)%40;
        if(pressed&J_RIGHT)name_choice=(name_choice+1)%40;
        if(pressed&J_UP)name_choice=(name_choice+32)%40;
        if(pressed&J_DOWN)name_choice=(name_choice+8)%40;
        if(pressed&J_A){len=strlen(name_buffer);if(name_choice==39)accept_name();else if(name_choice==38){if(len)name_buffer[len-1]=0;}else if(len<11){name_buffer[len]=name_keys[name_choice];name_buffer[len+1]=0;}}
        if(pressed)dirty=1;return 1;
    }
    if(!selecting&&!phrase_place&&(keys&J_B)&&(pressed&J_SELECT)){tools_open=1;tool_choice=0;b_used=1;dirty=1;return 1;}
    if(page==1&&selecting){
        if(pressed&J_B){selecting=selection_valid=0;b_used=1;dirty=1;return 1;}
        if(pressed&J_LEFT)cursor=(cursor+15)%16;if(pressed&J_RIGHT)cursor=(cursor+1)%16;
        sel_end=cursor;if(pressed&J_A){selecting=0;run(10,2);}if(pressed)dirty=1;return 1;
    }
    if(page==1&&phrase_place){
        if(pressed&J_B){phrase_place=0;b_used=1;dirty=1;return 1;}
        if(pressed&J_LEFT)cursor=(cursor+15)%16;if(pressed&J_RIGHT)cursor=(cursor+1)%16;
        if((pressed&J_UP)&&phrase_transpose<95)++phrase_transpose;
        if((pressed&J_DOWN)&&phrase_transpose>-95)--phrase_transpose;
        if(cursor>16-phrase_count)cursor=16-phrase_count;if(pressed)paste_error=0;if(pressed&J_A)run(10,3);if(pressed)dirty=1;return 1;
    }
    return 0;
}
void draw_name(void){
    uint8_t i,x,y;char label[2];label[1]=0;text(3,3,name_buffer);
    for(i=0;i<40;++i){x=2+(i%8)*2;y=5+(i/8)*2;if(i==name_choice)text(x,y,">");label[0]=name_keys[i];text(x+1,y,label);}
    text(1,15,"<:DELETE +:DONE");text(0,16,"A:TYPE B:CANCEL");text(0,17,"START:DONE");
}
