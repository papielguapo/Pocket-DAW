#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>
#include "theme.h"
#include "notes.h"
#include "pitch.h"
#include "splash.h"

#define PATTERNS 8
#define STEPS 16
#define TRACKS 4
#define EMPTY 0
typedef struct { uint8_t volume, duty, decay, wave; } Instrument;
typedef struct {
    uint8_t notes[PATTERNS][TRACKS][STEPS];
    uint8_t lengths[PATTERNS][TRACKS][STEPS];
    Instrument inst[TRACKS];
    uint8_t song[16], length, bpm, muted;
    uint8_t user_wave[16],arrangement[32]; char name[12];
} Project;
Project project;
uint8_t floor_note=1;
uint8_t page, pattern, track, cursor, row, octave = 2;
uint8_t playing, song_mode, play_pattern, play_step, song_pos;
static uint8_t dirty = 1, old_keys, repeat_count, gate_closed;
static uint16_t phase, consumed;
volatile uint16_t ticks;
static uint8_t message;
static uint16_t message_time;
static uint16_t preview_time;
static uint8_t screen[360];
static uint8_t attributes[360];
static uint8_t remaining[4];
static uint8_t piano_pitch[16];
static uint8_t save_slot;
static volatile uint8_t pcm_active[4], pcm_kind[4], pcm_gain[4];
static volatile uint16_t pcm_position[4];
static volatile uint16_t pcm_stride[4];
static volatile uint8_t pcm_fraction[4];
static uint8_t pcm_was_active;
static uint8_t pcm_blocks[4][16];
static const char *sample_names[6]={"808","SNARE","HI-HAT","CLAP","PERC","CRASH"};
/* Capture transitions during VBlank so rendering cannot swallow short presses. */
static volatile uint8_t input_keys[16],input_edges[16],input_read,input_write;
static uint8_t input_previous,input_repeat;
#include "project_edit.h"
void sample_input(void){
    uint8_t keys=joypad(),edges=keys&~input_previous,next;
    if(keys==input_previous&&(keys&(J_UP|J_DOWN|J_LEFT|J_RIGHT))){
        if(++input_repeat>18&&(input_repeat%4)==0)edges|=keys&(J_UP|J_DOWN|J_LEFT|J_RIGHT);
    }else input_repeat=0;
    if(keys!=input_previous||edges){
        next=(input_write+1)&15;
        if(next!=input_read){input_keys[input_write]=keys;input_edges[input_write]=edges;input_write=next;}
    }
    input_previous=keys;
}

/* Four software PCM voices share the hardware wave channel. 32 samples per tick. */
typedef struct {uint16_t offset,size,capacity;} Slot;
void pcm_tick(void) {
    uint8_t i,ch,a,b,c,d,any=0,fraction,hi,lo;
    uint16_t advance,position,stride,size;
    const uint8_t *source,*gain; const Slot *slot;
    volatile uint8_t *ram=(volatile uint8_t *)0xFF30;
    for(ch=0;ch<4;++ch) if(pcm_active[ch]) any=1;
    if(!any) { if(pcm_was_active) NR30_REG=0; pcm_was_active=0; return; }
    for(ch=0;ch<4;++ch) {
        if(!pcm_active[ch]) { memset(pcm_blocks[ch],0x88,16); continue; }
        position=pcm_position[ch];fraction=pcm_fraction[ch];stride=pcm_stride[ch];
        *(volatile uint8_t *)0x2000=2;
        slot=((const Slot *)0x4008)+pcm_kind[ch]+(_cpu==CGB_TYPE?0:7);
        source=(const uint8_t *)(0x4000+slot->offset);size=slot->size;
        gain=(const uint8_t *)0x4080+pcm_gain[ch];
        for(i=0;i<16;++i) {
            a=position<size?source[position]:0x88;
            pcm_blocks[ch][i]=(gain[a>>4]<<4)|gain[a&15];
            advance=fraction+stride;position+=advance>>8;fraction=(uint8_t)advance;
        }
        *(volatile uint8_t *)0x2000=1;pcm_position[ch]=position;pcm_fraction[ch]=fraction;
        if(position>=size) pcm_active[ch]=0;
    }
    NR30_REG=0;
    for(i=0;i<16;++i) {
        a=pcm_blocks[0][i];b=pcm_blocks[1][i];c=pcm_blocks[2][i];d=pcm_blocks[3][i];
        hi=(a>>4)+(b>>4)+(c>>4)+(d>>4);lo=(a&15)+(b&15)+(c&15)+(d&15);
        hi=hi<24?0:hi>39?15:hi-24;lo=lo<24?0:lo>39?15:lo-24;
        ram[i]=(hi<<4)|lo;
    }
    NR30_REG=0x80; NR32_REG=0x20;
    NR33_REG=0;NR34_REG=_cpu==CGB_TYPE?0x86:0x84; /* 4096Hz CGB, 2048Hz DMG. */
    pcm_was_active=1;
}

void timer_tick(void) {
    if(_cpu==CGB_TYPE) { ++ticks;if(!(ticks&1))pcm_tick(); }
    else { ticks+=4;pcm_tick(); }
}
uint16_t clock_read(void) {
    uint16_t result;
    CRITICAL { result = ticks; }
    return result;
}
void tile(uint8_t x, uint8_t y, uint8_t value) { screen[(uint16_t)y*20+x]=value; }
void text(uint8_t x, uint8_t y, const char *s) {
    while (*s && x < 20) tile(x++, y, (uint8_t)(*s++ - 32));
}
void number(uint8_t x, uint8_t y, uint8_t n) {
    tile(x,y,16 + n / 10); tile(x+1,y,16 + n % 10);
}
void silence(void) {
    CRITICAL { pcm_active[0]=pcm_active[1]=pcm_active[2]=pcm_active[3]=0; pcm_was_active=0; }
    NR12_REG=0; NR22_REG=0; NR30_REG=0; NR42_REG=0;
}
void transport(void);
void event_sound(void){
    if(playing)transport();
    silence();
    CRITICAL { pcm_kind[0]=6;pcm_stride[0]=256;pcm_fraction[0]=0;pcm_position[0]=0;pcm_gain[0]=240;pcm_active[0]=1; }
    preview_time=clock_read();
}
void channel_off(uint8_t ch) {
    pcm_active[ch]=0;
    if(ch==0) NR12_REG=0;
    else if(ch==1) NR22_REG=0;
    else if(ch==2) NR30_REG=0;
    else NR42_REG=0;
}
void wave_load(uint8_t kind) {
    uint8_t i, a, b;
    volatile uint8_t *ram = (volatile uint8_t *)0xFF30;
    NR30_REG=0;
    for(i=0;i<16;++i) {
        if(kind==9){ram[i]=project.user_wave[i];continue;}
        if(kind==0) { a = i<8 ? i*2 : 30-i*2; b=a; }
        else if(kind==1) { a=i; b=i; }
        else { a=i<8?15:0; b=a; }
        ram[i]=(a<<4)|b;
    }
}
void trigger(uint8_t ch, uint8_t note) {
    Instrument *in = &project.inst[ch];
    uint16_t f;
    if(!note || note>96 || (project.muted & (1<<ch)) || !in->volume) return;
    if(in->wave>=3 && in->wave<=8) {
        /* DMG budget: one bass sample plus one drum sample. Snare/clap outrank hats. */
        if(_cpu!=CGB_TYPE) {
            uint8_t other;
            if(in->wave==5){
                for(other=0;other<4;++other)if(pcm_active[other]&&(pcm_kind[other]==1||pcm_kind[other]==3))return;
            }
            CRITICAL {
                for(other=0;other<4;++other)if(other!=ch&&pcm_active[other]){
                    if((in->wave==3&&pcm_kind[other]==0)||(in->wave!=3&&pcm_kind[other]!=0))pcm_active[other]=0;
                }
            }
        }
        CRITICAL { pcm_kind[ch]=in->wave-3; pcm_position[ch]=0; pcm_fraction[ch]=0; pcm_stride[ch]=in->wave==3?pcm_tuning[note-1]:pcm_drum_tuning[note-1]; pcm_gain[ch]=in->volume<<4; pcm_active[ch]=1; }
        return;
    }
    f = frequencies[note-1];
    switch(ch) {
    case 0:
        if(note<13)return;
        NR10_REG=0; NR11_REG=in->duty<<6;
        NR12_REG=(in->volume<<4)|in->decay;
        NR13_REG=(uint8_t)f; NR14_REG=0x80|(f>>8); break;
    case 1:
        if(note<13)return;
        NR21_REG=in->duty<<6; NR22_REG=(in->volume<<4)|in->decay;
        NR23_REG=(uint8_t)f; NR24_REG=0x80|(f>>8); break;
    case 2:
        if(pcm_active[0]||pcm_active[1]||pcm_active[2]||pcm_active[3]) return;
        wave_load(in->wave); NR30_REG=0x80;
        NR32_REG=in->volume>10?0x20:in->volume>5?0x40:0x60;
        /* Wave generator frequency is half the pulse generator frequency. */
        f = wave_frequencies[note-1];
        NR33_REG=(uint8_t)f; NR34_REG=0x80|(f>>8); break;
    case 3:
        NR41_REG=0; NR42_REG=(in->volume<<4)|in->decay;
        NR43_REG=((note%8)<<4)|((in->duty&1)<<3)|((note/8)&7);
        NR44_REG=0x80; break;
    }
}
void step_play(void) {
    uint8_t i;
    for(i=0;i<4;++i) {
        if(remaining[i]) { --remaining[i]; if(!remaining[i]) channel_off(i); }
        play_pattern=song_mode?clip_get(i,song_pos):pattern;
        if(play_pattern==15){channel_off(i);remaining[i]=0;continue;}
        if(project.notes[play_pattern][i][play_step]) {
            channel_off(i); trigger(i,project.notes[play_pattern][i][play_step]);
            remaining[i]=project.lengths[play_pattern][i][play_step];
        }
    }
    gate_closed=0; dirty=1;
}
void transport(void) {
    playing=!playing;
    silence(); memset(remaining,0,sizeof(remaining)); phase=0; consumed=clock_read(); play_step=0; song_pos=0;
    play_pattern=song_mode?project.song[0]:pattern;
    if(playing) step_play();
    dirty=1;
}
void fresh_project(void) {
    uint8_t p,s;
    memset(&project,0,sizeof(project));
    memset(project.lengths,1,sizeof(project.lengths));
    project.bpm=100; project.length=4;
    for(p=0;p<16;++p){s=p<8?p*2:30-p*2;project.user_wave[p]=(s<<4)|s;}
    for(p=0;p<4;++p) {
        project.inst[p].volume=12; project.inst[p].duty=2;
        project.inst[p].decay=p==3?1:3;
    }
    for(s=0;s<16;++s) {
        if(s%4==0) project.notes[0][2][s]=13;
        if(s%2==0) project.notes[0][3][s]=42;
    }
    project.notes[0][0][0]=25; project.notes[0][0][4]=29;
    project.notes[0][0][2]=27;project.notes[0][0][7]=28;project.notes[0][0][10]=29;project.notes[0][0][15]=25;project.notes[0][0][8]=32; project.notes[0][0][12]=36;
    project.lengths[0][0][0]=2; project.lengths[0][0][4]=2;
    project.lengths[0][0][8]=2; project.lengths[0][0][12]=3;
    for(s=0;s<16;++s) if(s%4==0) project.lengths[0][2][s]=4;
    for(p=1;p<3;++p) {
        memcpy(project.notes[p],project.notes[0],64);
        memcpy(project.lengths[p],project.lengths[0],64);
        for(s=0;s<16;++s) if(project.notes[p][0][s]) project.notes[p][0][s]-=p;
    }
    project.song[0]=0;project.song[1]=1;project.song[2]=0;project.song[3]=2;init_arrangement();strcpy(project.name,"UNTITLED");
}
/* A single project in battery-backed MBC5 RAM. Header committed last. */
uint16_t checksum(const uint8_t *bytes, uint16_t size) {
    uint16_t sum=0x1234;
    while(size--) sum=(sum<<1 | sum>>15) ^ *bytes++;
    return sum;
}
uint8_t valid_project(const Project *candidate){
    uint8_t p,ch,step;
    if(candidate->bpm<40||candidate->bpm>240||!candidate->length||candidate->length>16)return 0;
    for(p=0;p<16;++p)if(candidate->song[p]>=PATTERNS)return 0;
    for(ch=0;ch<4;++ch){
        if(candidate->inst[ch].volume>15||candidate->inst[ch].duty>3||candidate->inst[ch].decay>7||candidate->inst[ch].wave>9)return 0;
        for(p=0;p<PATTERNS;++p)for(step=0;step<STEPS;++step){
            if(candidate->notes[p][ch][step]>96||candidate->lengths[p][ch][step]<1||candidate->lengths[p][ch][step]>16)return 0;
        }
    }
    return 1;
}
void save_project(void) {
    uint16_t i, sum=checksum((uint8_t *)&project,sizeof(project));
    volatile uint8_t *ram=(volatile uint8_t *)(0xA000+(uint16_t)save_slot*1152);
    ENABLE_RAM_MBC5; SWITCH_RAM_MBC5(0);
    ram[0]=0;
    for(i=0;i<sizeof(project);++i) ram[8+i]=((uint8_t *)&project)[i];
    ram[1]='D'; ram[2]='A'; ram[3]=4;
    ram[4]=(uint8_t)sum; ram[5]=sum>>8;
    ram[6]=(uint8_t)sizeof(project); ram[7]=sizeof(project)>>8;
    ram[0]='P'; DISABLE_RAM_MBC5;
    project_dirty=0;undo_was_dirty=redo_was_dirty=1;event_sound();message=1; message_time=clock_read();
}
uint8_t load_project(void) {
    uint16_t i, sum, size;
    volatile uint8_t *ram=(volatile uint8_t *)(0xA000+(uint16_t)save_slot*1152);
    uint8_t ok=0;
    ENABLE_RAM_MBC5; SWITCH_RAM_MBC5(0);
    size=ram[6]|((uint16_t)ram[7]<<8);
    if(ram[0]=='P' && ram[1]=='D' && ram[2]=='A' && ((ram[3]==4 && size==sizeof(project)) || (ram[3]==3 && size==1075) || (ram[3]==2 && size==1059))) {
        sum=checksum((const uint8_t *)(ram+8),size);
        if(ram[3]==4){
            if(ram[8+1118])ok=2;
            for(i=0;i<32;i++){uint8_t v=ram[8+1075+i];if(((v&15)>7&&(v&15)!=15)||((v>>4)>7&&(v>>4)!=15))ok=2;}
        }
        if(ok==2)ok=0;else if(sum==(ram[4]|((uint16_t)ram[5]<<8))&&valid_project((const Project *)(ram+8))) {
            for(i=0;i<size;++i) ((uint8_t *)&project)[i]=ram[8+i];
            if(ram[3]==2)for(i=0;i<16;++i){uint8_t level=i<8?i*2:30-i*2;project.user_wave[i]=(level<<4)|level;}
            if(ram[3]<4){init_arrangement();strcpy(project.name,"IMPORTED");}
            project_dirty=undo_valid=redo_valid=selection_valid=0;ok=1;
        }
    }
    DISABLE_RAM_MBC5;
    message=ok?2:3; message_time=clock_read(); return ok;
}
#include "ui_sound.h"
#include "ui_tools.h"
void draw(void) {
    uint8_t x,y,v,n,idx,k,base;
    static const char *names[]={"CHANNEL RACK","PIANO ROLL","SONG ARRANGE","SOUND SETTINGS","PROJECT","DRAW WAVE","NAME SONG"};
    for(y=0;y<18;++y) for(x=0;x<20;++x) tile(x,y,0);
    text(0,0,"POCKET DAW"); text(15,0,playing?"PLAY":"STOP");
    if(project_dirty)text(12,0,"*");text(0,1,names[page]); text(15,1,"P"); number(16,1,pattern+1);
    text(0,2,"BPM"); tile(4,2,16+project.bpm/100); number(5,2,project.bpm%100);
    text(10,2,song_mode?"SONG":"LOOP"); text(16,2,channel_names[track]);
    if(page==1) {
        idx=(floor_note+10-row)%12;
        text(0,2,"KEY      ");tile(4,2,"CCDDEFFGGAAB"[idx]-32);
        if(idx==1||idx==3||idx==6||idx==8||idx==10)tile(5,2,3);
        tile(6,2,17+octave);
    }
    if(page==0) {
        for(y=0;y<4;++y) {
            if(y==track)text(0,4+y*3,">");
            text(2,4+y*3,channel_names[y]);text(6,4+y*3,sound_label(y));
            for(x=0;x<16;++x){
                v=project.notes[pattern][y][x]?97:((x/4)&1)?105:96;
                if(playing&&(song_mode?clip_get(y,song_pos):pattern)==pattern&&play_step==x)v=project.notes[pattern][y][x]?99:98;
                tile(x+3,5+y*3,v);
            }
        }
    } else if(page==1) {
        if(project.inst[track].wave==3)text(0,3,"808");
        text(4,3,"1   2   3   4");if(playing)tile(4+play_step,3,97);
        n=0;k=0;
        for(x=0;x<16;++x) {
            if(project.notes[pattern][track][x]) { n=project.notes[pattern][track][x]; k=x+project.lengths[pattern][track][x]; }
            piano_pitch[x]=x<k?n:0;
        }
        /* Keyboard + 12 semitones, high notes at the top. */
        for(y=0;y<12;++y) {
            n=floor_note+11-y;
            idx=(n-1)%12;
            tile(0,4+y,(idx==1||idx==3||idx==6||idx==8||idx==10)?102:101);
            tile(1,4+y,(uint8_t)("CCDDEFFGGAAB"[idx]-32));
            tile(2,4+y,idx==0?17+(n-1)/12:(idx==1||idx==3||idx==6||idx==8||idx==10)?3:0);tile(3,4+y,y==row?30:0);
            for(x=0;x<16;++x) {
                v=(x%4==0)?111:((x/4)&1)?108:109;
                if(piano_pitch[x]==n) v=107;
                if(project.notes[pattern][track][x]==n) v=103;
                if(x==cursor && y==row) v=project.notes[pattern][track][x]==n?104:98;
                tile(4+x,4+y,v);
            }
        }
        for(k=0;k<3;k++)if(k!=track)for(x=0;x<16;x++){
            n=project.notes[pattern][k][x];
            if(n>=floor_note&&n<floor_note+12){
                y=15-(n-floor_note);
                if(screen[(uint16_t)y*20+x+4]>=108)tile(x+4,y,110);
            }
        }
    } else if(page==2) {
        base=(cursor/8)*8;
        tile(3+(cursor%8)*2,3,30);
        for(x=0;x<8;++x) {
            idx=base+x; number(3+x*2,4,idx+1);
            for(y=0;y<4;++y) {
                text(0,6+y*2,channel_names[y]);
                v=clip_get(y,idx);
                tile(3+x*2,6+y*2,x==cursor%8&&y==track?30:idx<project.length?97:96);tile(4+x*2,6+y*2,v==15?13:17+v);
            }
        }
        text(0,14,"B+A:CLEAR CLIP");
        text(0,15,"LENGTH"); number(7,15,project.length);
    } else if(page==3) {
        text(2,5,"VOLUME"); number(15,5,project.inst[track].volume);
        text(2,7,"DUTY"); number(15,7,project.inst[track].duty);
        text(2,9,"DECAY"); number(15,9,project.inst[track].decay);
        text(2,11,"SOUND");text(8,11,sound_label(track));
        text(2,13,(project.muted&(1<<track))?"MUTED":"ACTIVE");
        tile(0,5+row*2,30);
    } else if(page==4) {
        text(2,3,project.name);text(2,4,"SONG SLOT");number(15,4,save_slot+1);
        text(2,6,"SAVE SONG"); text(2,8,"LOAD SONG");
        text(2,10,"BPM - / +"); text(2,12,song_mode?"MODE: SONG":"MODE: LOOP");
        text(2,14,"B+A: TRAP PRESET"); tile(0,4+row*2,30);
        if(message) text(0,15,message==1?"SAVED":message==2?"LOADED":"EMPTY / INVALID SLOT");
    }
    if(page==5){
        plot_wave();
        for(y=0;y<8;++y)for(x=0;x<16;++x)tile(x+2,y+4,128+y*16+x);
        text(2,3,"YOUR WAVE - 32PT");
        text(2,13,"PT");number(5,13,wave_cursor+1);text(9,13,"LEVEL");number(15,13,wave_level(wave_cursor));
        text(1,14,"LEFT/RIGHT:POINT");text(1,15,"UP/DOWN:DRAW");
    }
    if(page==0){text(0,16,"A:SOUND B:PIANO");text(0,17,"LR:PAT SEL:SONG");}
    else if(page==1){text(0,16,"A:DRAW B+SEL:TOOLS");text(0,17,"B+UD:LEN B+A:ERASE");}
    else if(page==2){text(0,16,"A:PAINT SEL:PROJECT");text(0,17,"B+LR:PAT B+UD:LEN");}
    else if(page==3){text(0,16,"A:CHANGE B:CHANNELS");text(0,17,"UP/DOWN:CONTROL");}
    else if(page==4){text(0,16,"A:OK SEL:CHANNELS");text(0,17,"B+SEL:EDIT / NAME");}
    else {text(0,16,"A:HEAR B:CHANNELS");text(0,17,"SEL:PIANO A+LR:PAINT");}
    if(page==1){
        for(x=0;x<16;x++)if(phrase_place?(x>=cursor&&x<cursor+phrase_count):(selection_valid&&track==sel_track&&pattern==sel_pattern&&((x>=sel_start&&x<=sel_end)||(x>=sel_end&&x<=sel_start))))tile(4+x,3,97);
        if(phrase_place||selecting){text(0,16,"LR:RANGE A:OK B:EXIT");text(0,17,phrase_place?"UP/DOWN:PITCH       ":"SELECT PHRASE       ");}
    }
    
    if(sound_dialog||tools_open||confirm_action||page==6){memset(screen+320,0,40);memset(screen+60,0,260);}
    if(page==6)draw_name();if(sound_dialog)draw_sound_dialog();
    if(tools_open)draw_tools();
    if(confirm_action)draw_confirm();
    set_bkg_tiles(0,0,20,18,screen);
    if(_cpu==CGB_TYPE) {
        memset(attributes,0,sizeof(attributes));
        for(x=0;x<20;++x) attributes[x]=1;
        for(x=0;x<20;x++)attributes[20+x]=2;
        if(!tools_open&&!sound_dialog&&!confirm_action){
            for(y=0;y<4;y++)for(x=0;x<20;x++){
                if(page==0){attributes[(4+y*3)*20+x]=2+y;attributes[(5+y*3)*20+x]=2+y;}
                if(page==2)attributes[(6+y*2)*20+x]=2+y;
            }
            if(page==1)for(y=4;y<16;y++){
                if(y==row+4)memset(attributes+y*20,1,4);
                for(x=4;x<20;x++){
                    uint16_t cell=(uint16_t)y*20+x;
                    attributes[cell]=x==cursor+4&&y==row+4?1:screen[cell]==109?6:screen[cell]==110?7:2+track;
                }
            }
        }
        VBK_REG=1; set_bkg_tiles(0,0,20,18,attributes); VBK_REG=0;
    }
    dirty=0;
}
#include "ui_input.h"
void startup_image(void) {
    uint8_t x,y,keys;
    if(!splash_enabled){
        memset(screen,0,sizeof(screen));
        text(5,4,"POCKET DAW");text(3,6,"BY PAPIELGUAPO");
        for(y=0;y<4;y++)for(x=0;x<16;x++)tile(2+x,8+y,project.notes[0][y][x]?97:((x/4)&1)?105:96);
        text(4,14,"PRESS START");
        set_bkg_tiles(0,0,20,18,screen);
        if(_cpu==CGB_TYPE){
            memset(attributes,0,360);memset(attributes+80,1,20);memset(attributes+280,1,20);
            for(y=0;y<4;y++)memset(attributes+160+y*20,2+y,20);
            VBK_REG=1;set_bkg_tiles(0,0,20,18,attributes);VBK_REG=0;
        }
        SHOW_BKG;DISPLAY_ON;
        do{wait_vbl_done();}while(!(joypad()&(J_START|J_A)));
        event_sound();while(joypad()&(J_START|J_A))wait_vbl_done();
        return;
    }
    set_bkg_data(128,120,splash_tiles);
    memset(screen,0,sizeof(screen));
    for(y=0;y<12;++y)for(x=0;x<10;++x)tile(x+5,y+1,128+y*10+x);
    text(5,14,"POCKET DAW");text(4,16,"PRESS START");
    set_bkg_tiles(0,0,20,18,screen);
    if(_cpu==CGB_TYPE) {
        set_bkg_palette(2,1,splash_palette);memset(attributes,2,sizeof(attributes));
        VBK_REG=1;set_bkg_tiles(0,0,20,18,attributes);VBK_REG=0;
    }else BGP_REG=0x1B;
    SHOW_BKG;DISPLAY_ON;
    do { wait_vbl_done();keys=joypad(); } while(!(keys&(J_A|J_START)));
    do { wait_vbl_done(); } while(joypad()&(J_A|J_START));
    DISPLAY_OFF;BGP_REG=0xE4;
    if(_cpu==CGB_TYPE) {
        memset(attributes,0,sizeof(attributes));VBK_REG=1;
        set_bkg_tiles(0,0,20,18,attributes);VBK_REG=0;
    }
}
void main(void) {
    uint8_t keys, pressed;
    uint16_t now;
    DISPLAY_OFF;
    set_bkg_data(0,112,ui_tiles);
    BGP_REG=0xE4;
    if(_cpu==CGB_TYPE) { cpu_fast();set_bkg_palette(0,2,ui_palette);
        {static const uint16_t colors[]={RGB(3,4,5),RGB(6,8,10),RGB(12,15,17),RGB(14,29,18),RGB(3,4,5),RGB(6,8,10),RGB(12,15,17),RGB(13,25,31),RGB(3,4,5),RGB(6,8,10),RGB(12,15,17),RGB(31,17,9),RGB(3,4,5),RGB(6,8,10),RGB(12,15,17),RGB(29,15,23)};
        set_bkg_palette(2,4,colors);}
        {static const uint16_t shade[]={RGB(3,4,5),RGB(4,6,7),RGB(9,12,14),RGB(19,23,26),RGB(3,4,5),RGB(6,8,10),RGB(13,16,19),RGB(18,21,24)};
        set_bkg_palette(6,2,shade);} }
    NR52_REG=0x80; NR50_REG=0x77; NR51_REG=0xFF;
    fresh_project(); load_project(); message=0;
    TMA_REG=_cpu==CGB_TYPE?224:192; TIMA_REG=TMA_REG; TAC_REG=0x04;
    add_VBL(sample_input);add_TIM(timer_tick); set_interrupts(VBL_IFLAG|TIM_IFLAG); enable_interrupts();
    startup_image();
    input_read=input_write=0;input_previous=joypad();input_repeat=0;
    SHOW_BKG; DISPLAY_ON;
    consumed=clock_read();
    while(1) {
        wait_vbl_done(); now=clock_read();
        while(consumed!=now) {
            ++consumed;
            if(playing) {
                phase+=((uint16_t)project.bpm*4);
                if(phase>=15360u) {
                    phase-=15360u; ++play_step;
                    if(play_step==16) {
                        play_step=0;
                        if(song_mode) { song_pos=(song_pos+1)%project.length; play_pattern=project.song[song_pos]; }
                        else play_pattern=pattern;
                    }
                    step_play();
                }
            }
        }
        keys=old_keys;pressed=0;
        CRITICAL {
            if(input_read!=input_write){keys=input_keys[input_read];pressed=input_edges[input_read];input_read=(input_read+1)&15;}
        }
        edit(keys,pressed); old_keys=keys; now=clock_read();
        if(!playing && !(pcm_active[0]&&pcm_kind[0]==6) && !keys && (uint16_t)(now-preview_time)>64) silence();
        if(message && (uint16_t)(now-message_time)>512) { message=0; dirty=1; }
        if(dirty) draw();
    }
}
