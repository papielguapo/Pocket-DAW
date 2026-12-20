/* Each rack has its own per-pattern lanes. */
void scroll_step(uint8_t pressed){
    if(pressed&J_RIGHT){
        if(cursor<15)cursor++;
        else if(pattern<7){pattern++;cursor=0;}
    }
    if(pressed&J_LEFT){
        if(cursor)cursor--;
        else if(pattern){pattern--;cursor=15;}
    }
}
/* A filled lane stays editable. Only empty conflicting pads are locked. */
static uint16_t full;
void scan_rack(void){
    uint8_t x,i,count;
    uint16_t bit=1;
    full=0;
    for(x=0;x<16;x++,bit<<=1){
        if(track==3){
            if(project.notes[pattern][3][x]||(project.fx[pattern][0]&bit))full|=bit;
            for(i=6;i<10;i++)full|=project.hits[pattern][i];
        }else{
            for(i=0;i<6;i++)full|=project.hits[pattern][i];
            if(project.notes[pattern][2][x]){
                for(count=x;count<16&&count<x+project.lengths[pattern][2][x];count++)
                    full|=(uint16_t)1<<count;
            }
        }
    }
}
uint8_t rack_free(void){
    return ((full&~project.hits[pattern][rack_row+(track==2?0:6)])&((uint16_t)1<<cursor))==0;
}
void align_rack(void){
    scan_rack();

}
void rack_input(uint8_t keys,uint8_t pressed){
    uint8_t rows=track==2?6:4,kind;
    uint16_t bit,*line;
    if((pressed&J_START)&&(keys&J_B)&&track==3){
        remember_change();mark_changed();
        project.song[14+(rack_row>>1)]^=1<<(rack_row&1);
        if(!playing){silence();rack_fire(rack_row+6);preview_time=clock_read();}
        return;
    }
    if((pressed&J_START)&&(keys&J_B)&&track==2){
        remember_change();mark_changed();
        project.song[8+rack_row]=(project.song[8+rack_row]+1)%13;
        if(!playing){silence();rack_fire(rack_row);preview_time=clock_read();}
        return;
    }
    if(pressed&J_START){transport();return;}
    if(!(keys&J_B)&&(old_keys&J_B)&&!b_used){track=3;page=0;dirty=1;return;}
    if(pressed&J_SELECT){open_drums(track==2);return;}
    if(!pressed)return;
    dirty=1;
    if(keys&J_B){
        if(pressed&J_LEFT)pattern=(pattern+7)%8;
        if(pressed&J_RIGHT)pattern=(pattern+1)%8;
        if(pressed&(J_UP|J_DOWN)){
            uint8_t from=rack_row+(track==2?0:6),to;
            remember_gesture();
            rack_row=(rack_row+((pressed&J_DOWN)?1:rows-1))%rows;
            to=rack_row+(track==2?0:6);
            memcpy(wave_plot,LANE(pattern,from),16);
            memcpy(LANE(pattern,from),LANE(pattern,to),16);memcpy(LANE(pattern,to),wave_plot,16);
            bit=project.hits[pattern][from];
            project.hits[pattern][from]=project.hits[pattern][to];
            project.hits[pattern][to]=bit;
            if(!playing&&bit){rack_fire(to);preview_time=clock_read();}
        }
        if(pressed&J_A){
            drum_kind=rack_row+(track==2?0:6);drum_piano=1;page=1;
            floor_note=19;row=5;repeat_mode=LANE(pattern,drum_kind)[cursor]>>6;
        }
        return;
    }
    if(pressed&(J_LEFT|J_RIGHT)){
        scroll_step(pressed);scan_rack();
    }
    if(pressed&J_DOWN)rack_row=(rack_row+1)%rows;
    if(pressed&J_UP)rack_row=(rack_row+rows-1)%rows;
    if(pressed&(J_UP|J_DOWN))align_rack();
    if(!rack_free())return;
    kind=rack_row+(track==2?0:6);
    line=&project.hits[pattern][kind];bit=(uint16_t)1<<cursor;
    if(keys&J_A){
        if(pressed&J_A)paint_on=(*line&bit)==0;
        remember_gesture();
        LANE(pattern,kind)[cursor]=0;
        if(paint_on){
            *line|=bit;
            if(!playing){rack_fire(kind);preview_time=clock_read();}
        }else *line&=~bit;
    }
}
void draw_rack(void){
    uint8_t i,x,kind,y,v;
    align_rack();
    text(3,3,"1   2   3   4");
    
    for(i=0;i<(track==2?6:4);i++){
        y=4+i*2;kind=i+(track==2?0:6);
        if(i==rack_row)tile(0,y,30);
        text(2,y,track==2?kit_name(i):noise_choices[i]);
        if(track==2)number(16,y,project.song[8+i]+1);
        else if(alt_noise(i))text(15,y,"ALT");
        tile(1,y+1,project.hits[pattern][kind]?97:96);
        for(x=0;x<16;x++){
            v=(project.hits[pattern][kind]&((uint16_t)1<<x))?97:((x/4)&1)?105:96;
            if(v!=97&&(full&((uint16_t)1<<x))){if(x==cursor&&i==rack_row)tile(3+x,y+1,13);continue;}
            if(x==cursor&&i==rack_row)v=v==97?104:98;
            tile(3+x,y+1,v);
        }
    }
}
void fx_input(uint8_t keys,uint8_t pressed){
    uint16_t bit,*line;
    if(pressed&J_START){transport();return;}
    if(!(keys&J_B)&&(old_keys&J_B)&&!b_used){page=0;dirty=1;return;}
    if(!pressed)return;
    dirty=1;
    if(keys&J_B){
        if(pressed&J_LEFT)pattern=(pattern+7)%8;
        if(pressed&J_RIGHT)pattern=(pattern+1)%8;
        return;
    }
    scroll_step(pressed);
    if(pressed&J_DOWN)fx_row=(fx_row+1)%3;
    if(pressed&J_UP)fx_row=(fx_row+2)%3;
    if(keys&J_A){
        line=&project.fx[pattern][fx_row];bit=(uint16_t)1<<cursor;
        if(pressed&J_A)paint_on=(*line&bit)==0;
        remember_gesture();
        if(paint_on)*line|=bit;else *line&=~bit;
    }
}
void draw_fx(void){
    static const char *names[]={"HAT ROLL  1/32","808 SLIDE +7","HALF STEP CUT"};
    uint8_t r,x,y,v;
    text(3,3,"1   2   3   4");
    
    for(r=0;r<3;r++){
        y=4+r*3;text(2,y,names[r]);if(r==fx_row)tile(0,y,30);
        for(x=0;x<16;x++){
            v=(project.fx[pattern][r]&((uint16_t)1<<x))?97:((x/4)&1)?105:96;
            if(x==cursor&&r==fx_row)v=v==97?104:98;
            tile(3+x,y+1,v);
        }
    }
    text(1,14,"UP/DOWN:CHOOSE FX");
}
