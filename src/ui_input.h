/* Button handling for the channel-first workflow. Included once. */
uint8_t tail(void){
    uint8_t x=cursor;
    if(project.notes[pattern][track][cursor])return 0;
    while(x){--x;if(project.notes[pattern][track][x])return x+project.lengths[pattern][track][x]>cursor;}
    return 0;
}
void drum_edit(uint8_t keys,uint8_t pressed){
    uint8_t *m=LANE(pattern,drum_kind)+cursor;
    uint16_t bit=(uint16_t)1<<cursor,*line=&project.hits[pattern][drum_kind];
    if(pressed&J_B)b_used=0;
    if(!(keys&J_B)&&(old_keys&J_B)&&!b_used){page=7;drum_piano=baridx=0;dirty=1;return;}
    if(!pressed)return;
    dirty=1;
    if(keys&J_B){
        if(pressed!=J_B)b_used=1;
        if(pressed&J_A){remember_gesture();*line&=~bit;*m=0;}
        if((pressed&J_START)&&track==3){remember_gesture();project.song[14+(rack_row>>1)]^=1<<(rack_row&1);}
    }else if(pressed&J_START){transport();return;}
    else if(keys&J_SELECT){
        if(pressed&(J_LEFT|J_RIGHT)){
            repeat_mode=(repeat_mode+((pressed&J_RIGHT)?1:3))&3;
            if(*line&bit){remember_gesture();*m=(*m&63)|(repeat_mode<<6);}
        }
        if((pressed&J_A)&&track==3){uint8_t *env=EX+1280+rack_row;remember_gesture();*env=((*env?*env:rack_row+1)%7)+1;}
    }else{
        if(pressed&J_RIGHT)cursor=(cursor+1)&15;
        if(pressed&J_LEFT)cursor=(cursor+15)&15;
        if(pressed&J_UP){if(row)row--;else if(floor_note<52)floor_note++;}
        if(pressed&J_DOWN){if(row<11)row++;else if(floor_note>1)floor_note--;}
        if(!(keys&J_A))return;
        scan_rack();if(!rack_free())return;
        remember_gesture();if(baridx)run(15,3);*line|=(uint16_t)1<<cursor;
        m=LANE(pattern,drum_kind)+cursor;*m=(repeat_mode<<6)|(floor_note+11-row);
    }
    if(!playing&&!(keys&J_B&&pressed&J_A)&&pressed!=J_B){
        silence();playing_mod=*m;rack_fire(drum_kind);playing_mod=0;preview_time=clock_read();
    }
}
void edit(uint8_t keys,uint8_t pressed){
    uint8_t *value,max,level;
    if(studio||(!sound_dialog&&!tools_open&&!confirm_action&&(page==0||page==1||page==7||page==2)&&(keys&J_SELECT)&&(pressed&J_START))){
        if(pressed&J_B)b_used=1;prokeys=keys;proedges=pressed;run(9,0);
        if(studio_start){studio_start=0;transport();}return;
    }
    if(!sound_dialog&&edit_tools(keys,pressed))return;
    if(drum_piano){if(!keys)edit_gesture=0;drum_edit(keys,pressed);return;}
    if(sound_dialog){
        if(pressed&J_START){transport();return;}
        if(pressed&J_B){sound_dialog=0;b_used=1;dirty=1;return;}
        if(pressed&J_UP)sound_choice=(sound_choice+choice_count()-1)%choice_count();
        if(pressed&J_DOWN)sound_choice=(sound_choice+1)%choice_count();
        if(pressed&J_A)choose_sound();
        if(pressed)dirty=1;return;
    }
    if(pressed&J_B)b_used=0;
    if((keys&J_B)&&(pressed&(J_UP|J_DOWN|J_LEFT|J_RIGHT|J_A|J_SELECT|J_START)))b_used=1;
    if(!(keys&J_B)&&(old_keys&J_B)&&!b_used&&(page==1||page==3||page==5)){
        page=0;row=0;dirty=1;return;
    }
    if(page==9){
        uint8_t *link=&project.chain[pattern][bar_cursor>>1];
        if(pressed&J_B){page=1;b_used=1;}
        if(pressed&J_START){if(!playing)song_mode=0;transport();}
        if(pressed&J_LEFT)bar_cursor=bar_cursor?bar_cursor-1:bars()-1;
        if(pressed&J_RIGHT)bar_cursor=bar_cursor+1>=bars()?0:bar_cursor+1;
        if(pressed&J_A){uint8_t b=bars();remember_gesture();project.mode[pattern]|=128;project.chain[pattern][0]=(project.chain[pattern][0]&240)|(b==1?1:b<=2?3:b<=4?7:b<=8?15:0);bar_cursor=0;}
        if((pressed&(J_UP|J_DOWN))&&(bar_cursor||!(project.mode[pattern]&128))){
            remember_gesture();level=(part(bar_cursor)-pattern+((pressed&J_UP)?1:7))&7;
            if(bar_cursor&1)*link=(*link&143)|(level<<4);else *link=(*link&248)|level;
        }
        if(pressed)dirty=1;return;
    }
    if(page==8){fx_input(keys,pressed);return;}
    if(page==7){rack_input(keys,pressed);return;}
    if(pressed&J_START){
        if(page==1&&(keys&J_B)){bar_cursor=0;page=9;dirty=1;return;}
        if(page==2&&(keys&J_B)){
            level=clip_get(track,cursor);if(level<8){pattern=level;if(track==3)open_drums(0);else open_piano();}return;
        }
        if(page==2&&!playing)song_mode=1;
        transport();return;
    }
    if(page==0){
        if(pressed&J_UP)track=(track+3)%4;
        if(pressed&J_DOWN)track=(track+1)%4;
        if(pressed&J_LEFT)pattern=(pattern+7)%8;
        if(pressed&J_RIGHT)pattern=(pattern+1)%8;
        if(pressed&J_B)b_used=1;
        if(pressed&J_B){sound_dialog=2;sound_choice=0;}
        if(pressed&J_A){if(track==3)open_drums(0);else open_piano();}
        if(pressed&J_SELECT){page=2;cursor=0;}
        if(pressed)dirty=1;return;
    }
    if(page==5){
        if(pressed&J_SELECT){open_piano();return;}
        level=wave_level(wave_cursor);
        if(pressed&J_LEFT){wave_cursor=(wave_cursor+31)%32;if(keys&J_A)wave_set(wave_cursor,level);}
        if(pressed&J_RIGHT){wave_cursor=(wave_cursor+1)%32;if(keys&J_A)wave_set(wave_cursor,level);}
        if((pressed&J_UP)&&level<15)wave_set(wave_cursor,level+1);
        if((pressed&J_DOWN)&&level>0)wave_set(wave_cursor,level-1);
        if(pressed&J_A)audition(25);
        if(pressed)dirty=1;return;
    }
    if(page==1&&(keys&J_SELECT)&&(pressed&(J_A|J_LEFT|J_RIGHT))){
        if(pressed&J_RIGHT)brush=brush==16?1:brush<<1;
        if(pressed&J_LEFT)brush=brush==1?16:brush>>1;
        if((pressed&J_A)&&track==2){
            remember_gesture();project.inst[2].wave=3;project.song[8]=(project.song[8]+1)%13;
            audition(1);
        }
        if((pressed&J_A)&&track<2){
            uint8_t mask=track?48:12;
            remember_gesture();level=project.mode[pattern];
            project.mode[pattern]=(level&~mask)|((level+(track?16:4))&mask);
        }
        dirty=1;return;
    }
    if(page==1&&(keys&J_SELECT)&&(pressed&(J_UP|J_DOWN))){
        if(pressed&J_UP)floor_note=floor_note<=73?floor_note+12:85;
        else floor_note=floor_note>12?floor_note-12:1;
        octave=(floor_note+10-row)/12;dirty=1;return;
    }
    if(pressed&J_SELECT){
        if(page==1)return;
        else if(page==2){page=4;row=0;}
        else{page=0;row=0;}
        dirty=1;return;
    }
    if(keys&J_B){
        if(pressed&J_LEFT)pattern=(pattern+7)%8;
        if(pressed&J_RIGHT)pattern=(pattern+1)%8;
        if(page==1){
            if(pressed&(J_A|J_UP|J_DOWN))remember_gesture();value=&project.lengths[pattern][track][cursor];
            if((pressed&J_UP)&&*value<16-cursor&&!(track==2&&(full&((uint16_t)1<<(cursor+*value))))&&!project.notes[pattern][track][cursor+*value])++*value;
            if((pressed&J_DOWN)&&*value>1)--*value;
            if(pressed&J_A)project.notes[pattern][track][cursor]=0;
        }else if(page==2){
            if(pressed&(J_UP|J_DOWN|J_A))remember_gesture();if(pressed&J_A)clip_set(track,cursor,15);if((pressed&J_UP)&&project.length<16)++project.length;
            if((pressed&J_DOWN)&&project.length>1)--project.length;
        }else if(page==4&&row==5&&(pressed&J_A)&&!playing){
            ask_confirm(3,0);
        }
        if(pressed)dirty=1;return;
    }
    if(page==1||page==2){
        if(page==1){
            max=pattern;level=cursor;
            do{scroll_step(pressed);}while((pressed&(J_RIGHT|J_LEFT))&&tail()&&!(cursor==15&&pattern==7));
            if(tail()&&cursor==15&&pattern==7){pattern=max;cursor=level;}
        }
        else{if(pressed&J_LEFT)cursor=(cursor+15)%16;if(pressed&J_RIGHT)cursor=(cursor+1)%16;}
        if(page==1){
            if(pressed&J_UP)move_pitch(1);
            if(pressed&J_DOWN)move_pitch(-1);
            octave=(floor_note+10-row)/12;
        }else if(pressed&(J_UP|J_DOWN))track=(track+((pressed&J_UP)?3:1))%4;
        if((pressed&J_A)||((keys&J_A)&&(pressed&(J_LEFT|J_RIGHT|J_UP|J_DOWN)))){
            if(page==1&&track==2){
                // The screen mask can still refer to the pattern we just left.
                full=0;for(level=0;level<6;level++)full|=project.hits[pattern][level];
                if(full&((uint16_t)1<<cursor))return;
            }
            if(page==1&&(!playable(floor_note+11-row)||tail()))return;remember_gesture();if(page==2){clip_set(track,cursor,pattern);if(cursor>=project.length)project.length=cursor+1;}
            else{
                if(baridx)run(15,3);
                max=floor_note+11-row;project.notes[pattern][track][cursor]=max;
                for(level=1;level<brush&&cursor+level<16&&!(track==2&&(full&((uint16_t)1<<(cursor+level))))&&!project.notes[pattern][track][cursor+level];level++);
                project.lengths[pattern][track][cursor]=level;
                audition(max);
            }
        }
    }else if(page==3){
        if(pressed&J_UP)row=(row+4)%5;
        if(pressed&J_DOWN)row=(row+1)%5;
        if((row<3&&(pressed&(J_A|J_LEFT|J_RIGHT)))||(row==4&&(pressed&J_A)))remember_gesture();if(row<3){
            value=((uint8_t *)&project.inst[track])+row;max=row==0?15:row==1?3:7;
            if((pressed&(J_RIGHT|J_A))&&*value<max)++*value;
            if((pressed&J_LEFT)&&*value>0)--*value;
        if(!playing&&(pressed&(J_LEFT|J_RIGHT|J_A)))audition(25);
        }else if(row==3&&(pressed&J_A)){sound_dialog=1;sound_choice=0;}
        else if(row==4&&(pressed&J_A)){project.muted^=1<<track;silence();}
    }else{
        if(pressed&J_UP)row=(row+5)%6;
        if(pressed&J_DOWN)row=(row+1)%6;
        if(row==5){if(pressed&J_RIGHT)genre=(genre+1)%3;if(pressed&J_LEFT)genre=(genre+2)%3;}
        if(row==0&&!playing){
            if(pressed&J_LEFT)save_slot=(save_slot+16)%17;
            if(pressed&J_RIGHT)save_slot=(save_slot+1)%17;
        }
        if(row==3){if(pressed&(J_A|J_LEFT|J_RIGHT))remember_gesture();
            if((pressed&J_LEFT)&&project.bpm>40)--project.bpm;
            if((pressed&(J_RIGHT|J_A))&&project.bpm<240)++project.bpm;
        }
        if(pressed&J_A){
            if(row==1)request_save();
            if(row==2&&!playing)request_load();
            if(row==4){song_mode=!song_mode;if(playing){transport();transport();}}
        }
    }
    if(pressed)dirty=1;
}
