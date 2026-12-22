/* Channel-first sound selection. Included once after the engine declarations. */
uint8_t sound_choice, b_used, wave_cursor;

static const char * const channel_names[4]={"HAR","MEL","BAS","DRM"};
static const char * const roles[4]={"HARMONY","MELODY","BASS","DRUMS"};
static const char * const pulse_choices[5]={"BASS","LEAD","PLUCK","SOFT","PULSE OSC"};
static const char * const noise_choices[5]={"CLOSED HAT","SNARE","CLAP","CRASH","PULSE OSC"};
static const char * const wav_choices[11]={"808 BASS","SNARE","HI-HAT","CLAP","PERC","CRASH","DRAW WAVE","GB TRIANGLE","GB SAW","GB SQUARE","WAVE LEVEL"};
static uint8_t wave_level(uint8_t point) {
    uint8_t packed=project.user_wave[point>>1];
    return (point&1)?packed&15:packed>>4;
}
static void wave_set(uint8_t point,uint8_t value) {
    uint8_t *packed=&project.user_wave[point>>1];
    remember_gesture();if(point&1)*packed=(*packed&0xF0)|value;
    else *packed=(*packed&15)|(value<<4);
}
static const char *sound_label(uint8_t ch) {
    Instrument *in=&project.inst[ch];
    if(in->wave>=3&&in->wave<=8)return kit_name(in->wave-3);
    if(ch==2) {
        if(PU_LOCK)return "PU1 BASS";
        if(in->wave==9)return "YOUR WAVE";
        if(in->wave>=FIRST_BASS&&in->wave<BASS_END)return bass_names[in->wave-FIRST_BASS];
        return in->wave==1?"SAW":in->wave==2?"SQUARE":"TRIANGLE";
    }
    if(ch==3)return in->decay==1?"CLOSED HAT":in->decay==2?"SNARE":in->decay==3?"CLAP":"CRASH";
    return in->decay==0?"BASS":in->duty==1?"PLUCK":in->duty==0?"SOFT":"LEAD";
}
static void open_drums(uint8_t noise){
    track=noise?3:2;page=7;cursor=0;rack_row=noise?0:4;dirty=1;
}
static void open_piano(void) {
    uint8_t note=project.notes[pattern][track][0];
    if(!note)note=project.inst[track].wave==3?1:25;
    page=1;cursor=0;floor_note=note>6?note-6:1;if(floor_note>85)floor_note=85;row=floor_note+11-note;octave=(note-1)/12;
    sound_dialog=0;dirty=1;
}
static void audition(uint8_t note) {
    if(!playing){
        if(page==1&&track<2&&!drum_piano){proarg=note;run(24,61);return;}
        if(page==1&&track==2&&!drum_piano){run(25,112+note);return;}
        silence();trigger(track,note);preview_time=clock_read();
    }
}
static const char * const quick_items[]={"SOUND / OSC","PIANO ROLL","PATTERN BARS","BEAT FX","PLAYLIST","PROJECT"};
static uint8_t choice_count(void){if(sound_dialog==2)return 6;return track==2?6:5;}
static const char *choice_label(uint8_t choice){
    if(sound_dialog==2){
        if(choice==3)return "STUDIO / FX";
        if(track==3&&choice<3)return choice==0?"SAMPLE RACK":choice==1?"NOISE OSC":"HAT TRIPLETS";
        return quick_items[choice];
    }
    return track==2?(choice?wav_choices[choice+5]:kit_name(0)):track==3?noise_choices[choice]:pulse_choices[choice];}
static void choose_sound(void) {
    Instrument *in=&project.inst[track];
    uint8_t selected=sound_choice;
    if(sound_dialog==2){
        sound_dialog=0;dirty=1;
        if(selected==5){page=4;row=0;}
        else if(selected==4){page=2;cursor=0;}
        else if(selected==3){prokeys=proedges=0;run(9,0);}
        else if(track==3){
            open_drums(selected!=0);
            if(selected){drum_piano=1;drum_kind=6;page=1;floor_note=19;row=5;repeat_mode=selected==2?2:0;}
        }
        else if(selected==0){sound_dialog=1;sound_choice=0;}
        else {open_piano();if(selected==2){bar_cursor=0;page=9;}}
        return;
    }
    if(selected==choice_count()-1){sound_dialog=0;page=3;row=0;dirty=1;return;}
    remember_change();mark_changed();if(track==2) {
        if(selected)selected+=5;
        if(selected<6)in->wave=selected+3;
        else if(selected==6){
            if(playing)transport();silence();in->wave=9;sound_dialog=0;page=5;wave_cursor=0;dirty=1;return;
        }else in->wave=selected-7;
        open_piano();audition(in->wave==3?1:25);
    }else if(track==3){
        in->wave=0;in->volume=12;in->duty=selected==0?1:0;in->decay=selected+1;
        open_piano();audition(selected==0?42:selected==1?38:selected==2?39:49);
    }else{
        in->wave=0;in->volume=selected==3?10:12;
        in->duty=selected==2?1:selected==3?0:2;
        in->decay=selected==0?0:selected==1?3:selected==2?1:5;
        open_piano();audition(25);
    }
}
static void plot_wave(void){
    uint8_t col,y,left,right,a,b,grid,base;
    uint8_t *dst;
    // Render one 16-tile row (256 bytes) at a time. The entire
    // 2048-byte grid would overwrite project notes past PLOT_BYTES.
    for(base=0;base<64;base+=8){
        dst=wave_plot;
        for(col=0;col<16;++col){
            a=63-wave_level(col*2)*4;b=63-wave_level(col*2+1)*4;
            for(y=base;y!=(uint8_t)(base+8);++y){
                grid=(y%16)==15?1:0;
                left=y>=a?(wave_cursor==(uint8_t)(col*2)?3:2):grid;
                right=y>=b?(wave_cursor==(uint8_t)(col*2+1)?3:2):grid;
                *dst++=((left&1)?0xF0:0)|((right&1)?15:0);
                *dst++=((left&2)?0xF0:0)|((right&2)?15:0);
            }
        }
        set_bkg_data(128+base*2,16,wave_plot);
    }
}
static void draw_sound_dialog(void){
    uint8_t x,y,first=(sound_choice/6)*6,item;
    for(y=3;y<=15;++y)for(x=1;x<19;++x)tile(x,y,0);
    text(1,3,"+----------------+");text(1,15,"+----------------+");
    for(y=4;y<15;++y){text(1,y,"|");text(18,y,"|");}
    for(y=0;y<6;++y){
        item=first+y;if(item>=choice_count())break;
        if(item==sound_choice)text(2,4+y*2,">");
        text(3,4+y*2,choice_label(item));
    }
    text(0,16,"A:CHOOSE B:CANCEL");text(0,17,sound_dialog==2?PAD_UD ":OPTIONS":PAD_UD ":SOUNDS");
}
