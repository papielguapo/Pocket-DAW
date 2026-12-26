#pragma bank 31
#include "studio.h"
#define PULSE_ACCESS
#include "smp_save.h"
#include "bass.h"

#include "redo_store.h"
extern Project undo_project;
extern uint8_t drum_brush;
#include "brushes.h"

// The sequencer reads notes on the main thread. The timer only streams
// already triggered voices. Publish the entire event before the next
// transport checkpoint, then finish the usual full undo snapshot. A small
// before-image of this one cell repairs the snapshot before input resumes.
// Complex gestures and bar links use the regular copy-before-edit order.
static uint8_t immediate(void){
    return playing&&!edit_gesture&&!linkmode&&!live&&!dj_next&&
           (page==7||!baridx||baridx<bars());
}

// Acknowledge the edit directly in the focused tile while history is
// copied. Leave the full redraw in charge of tails, slides and palettes.
// If the old view has scrolled away, it has no cursor at this address.
static void paint_focus(uint8_t add,uint8_t roll){
    uint8_t y=row+4,x=cursor+4,old;
    if(page==7){
        x--;
        for(y=5;y<16;y+=2)if(screen[20u*(y-1)]==30)break;
        if(y>=16)return;
    }
    old=screen[20u*y+x];
    if(add){
        if(old!=98)return;
        set_bkg_tile_xy(x,y,roll?(page==7?129:17)+roll:104);
    }else if(old==104||(old>=18&&old<=20)||(old>=130&&old<=132)){
        set_bkg_tile_xy(x,y,98);
    }
}

static void melodic(uint8_t length){
    uint8_t p=pattern,t=track,x=cursor;
    uint8_t fresh=!project.notes[p][t][x]&&t<3;
    uint8_t first=fresh&&immediate();
    uint8_t old_length=project.lengths[p][t][x],vel=0,lock[10];
    uint16_t slides=0,offset=0;
    if(first){
        // flow op 22 resets a slide, writes the roll brush, and assigns
        // a packed pulse instrument or sample. Keep adjacent cells intact.
        GET_SLIDES(slides,p,t);
        PRO_BANK(4);vel=MIX->pat[p].velocity[t][x];
        if(t<2){
            offset=20*p+10*t;
            PRO_BANK(1);memcpy(lock,PU_DATA+offset,10);
        }else{
            offset=SML_PATTERN_BYTES*p+(x>>1);
            PRO_BANK(2);lock[0]=SML_ACTIVE[offset];
        }
        PRO_BANK(3);
    }else{
        remember_gesture();
        if(baridx)run(15,3);
    }
    if(fresh){run(18,22);if(EX[0x1f60+t]||EX[0x1f64+t])paint_motion(t,t,EX[0x1f84+t]);}
    project.lengths[p][t][x]=length;
    project.notes[p][t][x]=floor_note+11-row;
    if(!first)return;
    paint_focus(1,EX[0x1f84+t]&3);
    remember_gesture();
    undo_project.notes[p][t][x]=0;
    undo_project.lengths[p][t][x]=old_length;
    PRO_BANK(4);
    MIX[1].pat[p].velocity[t][x]=vel;
    if(t<2){
        MIX[1].pulseSlides[p][t]=slides;
        PRO_BANK(1);memcpy(PU_UNDO+offset,lock,10);
    }else{
        undo_project.fx[p][1]=slides;
        PRO_BANK(2);SML_UNDO[offset]=lock[0];
    }
    PRO_BANK(3);
}

static void drum(uint8_t add){
    uint8_t k=drum_piano?drum_kind:rack_row+(track==2?0:6);
    uint8_t motion=add&&drum_piano&&(EX[0x1f63]||EX[0x1f67]);
    uint8_t p=pattern,x=cursor,first=!motion&&immediate();
    uint8_t *cell=LANE(p,k)+x,old=*cell;
    uint16_t hits=project.hits[p][k],bit=1u<<x;
    if(!first){
        remember_gesture();
        if(drum_piano&&baridx&&add)run(15,3);
    }
    *cell=add?(drum_piano?(repeat_mode<<6)|(floor_note+11-row):(old&63)|(drum_brush<<6)):0;
    if(motion&&!(hits&bit))paint_motion(3,k+3,repeat_mode);
    project.hits[p][k]=add?hits|bit:hits&~bit;
    if(!first)return;
    paint_focus(add,*cell>>6);
    remember_gesture();
    undo_project.hits[p][k]=hits;
    cell[EXTRA]=old;
}

// Single-step drum notes have no sustain tails. Build the shaded columns
// once in the backing strip, then copy them behind all twelve pitches.
extern uint8_t piano_pitch[16];
static void drum_grid(void){
    static const uint8_t sharp[]={0,1,0,1,0,0,1,0,1,0,1,0};
    uint8_t x,y,idx=(floor_note+10)%12,*base=screen+304,*line=screen+80;
    for(x=0;x<16;x++){
        if(piano_pitch[x])base[x]=169;
        else if(x==cursor&&base[x])base[x]=170;
    }
    for(y=0;y<12;y++,line+=20){
        line[0]=101+sharp[idx];
        line[1]="CCDDEFFGGAAB"[idx]-32;
        line[2]=idx?(sharp[idx]?3:0):17+(floor_note+10-y)/12;
        if(y!=11)memcpy(line+4,base,16);
        if(y==row){
            line[3]=30;
            for(x=0;x<16;x++)if(line[4+x]&&line[4+x]!=169)line[4+x]=(x&3)?167:168;
            if(line[4+cursor])line[4+cursor]=98;
        }
        idx=idx?idx-1:11;
    }
    run(1,0);
    for(x=0;x<16;x++){
        y=floor_note+11-piano_pitch[x];
        if(y<12)screen[84+20u*y+x]=x==cursor&&y==row?104:171;
    }
}

// Drum hits have no ties or slide tails. During playback their final
// palette can be assigned from the completed tiles in a single pass.
static void drum_ink(void){
    uint8_t x,y,*s=screen+84,*a=attributes+84;
    for(y=0;y<12;y++,s+=4,a+=4){
        if(!(y&3))run(1,0);
        for(x=0;x<16;x++,s++,a++){
            uint8_t v=*s;
            *a=v==109||v==176||(uint8_t)(v-167)<3?6:4;
        }
    }
    attributes[84+20u*row+cursor]=1;
}

// Apply the backing palette in a single pass, before the overlay layers.
static void piano_ink(void){
    uint8_t *s=screen+84,*a=attributes+84,x,y,c=2+track;
    memset(attributes+80+20u*row,1,4);
    for(y=0;y<12;y++,s+=4,a+=4){
        for(x=0;x<16;x++,s++,a++){
            uint8_t v=*s;
            if(v==100||v==106)*a=6;
            else if(v!=107&&x==cursor&&y==row)*a=1;
            else if(v==109)*a=6;
            else if(v==110)*a=7;
            else *a=c;
        }
    }
}

// History slots are private while being copied. Keep active voices sounding
// across a live edit unless the snapshot changes their routing or mutes.
// Never advance the sequencer between restoring Mix, lanes and Project.
static void restore_change(uint8_t redo){
    Project *from=redo?REDO_IMAGE:&undo_project;
    Project *to=redo?&undo_project:REDO_IMAGE;
    uint8_t keep=playing&&!linkmode&&!live&&!dj_next&&nav!=27&&
        project.muted==from->muted&&project.inst[2].wave==from->inst[2].wave;
    dirty=1;
    if(!playing)silence();
    run(23,redo?4:2);
    if(playing)run(1,0);
    run(11,redo?3:4);
    if(playing)run(1,0);
    memcpy(redo?EXUNDO:EXREDO,EX,EXTRA);
    memcpy(to,&project,sizeof(Project));
    if(playing)run(1,0);
    if(!keep&&playing){silence();memset(remaining,0,sizeof(remaining));}
    run(11,redo?6:5);
    memcpy(EX,redo?EXREDO:EXUNDO,EXTRA);
    memcpy(&project,from,sizeof(Project));
    if(song_pos>=project.length)song_pos=0;
    if(redo){
        undo_was_dirty=project_dirty;project_dirty=redo_was_dirty;
    }else{
        redo_was_dirty=project_dirty;project_dirty=undo_was_dirty;
        selection_valid=selecting=phrase_place=0;
    }
    undo_valid=redo;redo_valid=!redo;
    if(playing)run(1,0);
    run(23,redo?5:3);
    dirty=1;
}

// Three tile rows per fader, with a continuous rail and a single handle.
static const uint8_t fader_art[]={
    0,127,127,127,127,127,127,0,15,3,15,3,15,3,15,3,
    0,254,254,254,254,254,254,0,240,192,240,192,240,192,240,192,
    15,3,15,3,15,3,15,3,15,3,15,3,15,3,15,3,
    240,192,240,192,240,192,240,192,240,192,240,192,240,192,240,192,
    15,3,15,3,15,3,15,3,15,3,15,3,15,3,15,3,
    240,192,240,192,240,192,240,192,240,192,240,192,240,192,240,192,
    12,3,12,3,12,3,12,3,12,3,12,3,12,3,12,3,
    48,192,48,192,48,192,48,192,48,192,48,192,48,192,48,192,
    12,3,12,3,0,127,127,127,127,127,127,0,15,3,15,3,
    48,192,48,192,0,254,254,254,254,254,254,0,240,192,240,192,
    15,3,15,3,15,3,15,3,15,3,15,3,15,3,15,3,
    240,192,240,192,240,192,240,192,240,192,240,192,240,192,240,192,
    12,3,12,3,12,3,12,3,12,3,12,3,12,3,12,3,
    48,192,48,192,48,192,48,192,48,192,48,192,48,192,48,192,
    12,3,12,3,12,3,12,3,12,3,12,3,12,3,0,127,
    48,192,48,192,48,192,48,192,48,192,48,192,48,192,0,254,
    127,127,127,127,127,0,15,3,15,3,15,3,15,3,15,3,
    254,254,254,254,254,0,240,192,240,192,240,192,240,192,240,192,
    12,3,12,3,12,3,12,3,12,3,12,3,12,3,12,3,
    48,192,48,192,48,192,48,192,48,192,48,192,48,192,48,192,
    12,3,12,3,12,3,12,3,12,3,12,3,12,3,12,3,
    48,192,48,192,48,192,48,192,48,192,48,192,48,192,48,192,
    12,3,12,3,12,3,12,3,0,127,127,127,127,127,127,0,
    48,192,48,192,48,192,48,192,0,254,254,254,254,254,254,0,
    98,98,100,100,8,8,16,16,38,38,70,70,0,0,0,0,
    // Tiles 205..211 show pulse widths and WAV oscillator shapes.
    128,128,192,192,192,192,192,192,192,192,192,192,127,127,0,0,
    192,192,96,96,96,96,96,96,96,96,96,96,63,63,0,0,
    240,240,24,24,24,24,24,24,24,24,24,24,15,15,0,0,
    252,252,6,6,6,6,6,6,6,6,6,6,3,3,0,0,
    16,16,40,40,40,40,68,68,68,68,130,130,1,1,0,0,
    96,96,80,80,144,144,153,153,9,9,10,10,6,6,0,0,
    3,3,5,5,9,9,17,17,33,33,65,65,129,129,0,0
};

// Faders and shapes are shared by both motion pages of the Sound Designer.
// The caller holds SRAM bank 4. Service playback between short VRAM copies.
static void motion_tiles(void){
    uint8_t i;
    for(i=0;i<sizeof(fader_art)/16;i+=8){
        MIX_AUDIO_YIELD();
        set_bkg_data(180+i,8,fader_art+16u*i);
    }
    MIX_AUDIO_YIELD();
}

// Bank 1 scratch follows the 16 pulse phrase locks and precedes
// the next song side block. The clipboard-valid bit stays in WRAM.
#define COPY_POS (0x510u+3u*PU_BYTES+20u+16u)
typedef char pattern_copy_fits[(COPY_POS+163u<=0x800u)?1:-1];
static void pattern_data(uint8_t paste){
    uint8_t p=paste?proarg:pattern;
    uint8_t *b=EX+COPY_POS;
    PRO_BANK(1);
    if(paste){
        project.mode[p]=b[0];
        memcpy(project.chain[p],b+1,8);
        memcpy(project.fx[p],b+9,6);
        memcpy(project.hits[p],b+15,20);
        memcpy(project.notes[p],b+35,64);
        memcpy(project.lengths[p],b+99,64);
    }else{
        b[0]=project.mode[p];
        memcpy(b+1,project.chain[p],8);
        memcpy(b+9,project.fx[p],6);
        memcpy(b+15,project.hits[p],20);
        memcpy(b+35,project.notes[p],64);
        memcpy(b+99,project.lengths[p],64);
    }
    PRO_BANK(3);
}

// Five tile rows in the existing waveform buffer. The hold is illustrative.
#define ENV_ROWS(n) wave_plot+n,wave_plot+n+2,wave_plot+n+4,wave_plot+n+6,\
                    wave_plot+n+8,wave_plot+n+10,wave_plot+n+12,wave_plot+n+14
static uint8_t * const scanline[40]={
    ENV_ROWS(0),ENV_ROWS(256),ENV_ROWS(512),ENV_ROWS(768),ENV_ROWS(1024)
};
static const uint8_t pixel_mask[]={128,64,32,16,8,4,2,1};
extern volatile uint8_t input_edges[16],input_read,input_write;
// A queued adjustment will draw the next graph. Only abandon an obsolete
// plot before the first VRAM write and with a complete ENV already on screen.
static uint8_t env_pending(void){
    uint8_t i=input_read,end=input_write;
    while(i!=end){
        if(input_edges[i]&(J_LEFT|J_RIGHT|J_UP|J_DOWN))return 1;
        i=(i+1)&15;
    }
    return 0;
}
// Rack colours are dead throughout Studio. A full ENV entry seeds
// these coordinates again after any editor, load, or history transition.
extern uint8_t rack_color[],osc_tail;
static void env_graph(uint8_t resident){
    uint8_t *a=MIX->adsr[staff],r=focus&7,c=staff==2?5:staff+2;
    uint8_t offset,bit,*dot,can_wait=playing&&resident;
    uint8_t px[5],py[5],i,x,y,j,k,v;
    int16_t h,inc;
    px[0]=2;px[1]=7+2*(a[1]&15);px[2]=px[1]+6+2*(a[2]&15);
    px[3]=119-2*(a[4]&15);px[4]=124;
    py[0]=py[4]=36;py[1]=3;py[2]=py[3]=34-2*(a[3]&15);
    MIX_AUDIO_YIELD();
    if(can_wait&&input_read!=input_write)goto pending;
    memset(wave_plot,0,640);MIX_AUDIO_YIELD();
    if(can_wait&&input_read!=input_write)goto pending;
    memset(wave_plot+640,0,640);MIX_AUDIO_YIELD();
    if(can_wait&&input_read!=input_write)goto pending;
    for(j=0;j<80;j++)wave_plot[16u*j+8]=8;
    if(_cpu!=CGB_TYPE)MIX_AUDIO_YIELD();
    for(i=1;i<=4;i++){
        if(i==3){
            // Sustain is horizontal. Plot eight columns together and
            // mask the two edges, preserving the alternating fill dots.
            y=py[2];
            for(x=px[2]&248;x<px[3];x+=8){
                if(can_wait&&input_read!=input_write)goto pending;
                if(!(x&31))MIX_AUDIO_YIELD();
                bit=x<px[2]?255>>(px[2]&7):255;
                if(x+8>px[3])bit&=(uint8_t)(255u<<(8-(px[3]&7)));
                offset=x<<1;
                for(j=y;j<=y+1;j++){
                    dot=scanline[j]+offset;dot[0]|=bit;dot[1]|=bit;
                }
                bit&=0xaa;
                for(j=y+3;j<38;j+=3)scanline[j][offset]|=bit;
            }
            continue;
        }
        h=py[i-1]*128;inc=((int16_t)py[i]-py[i-1])*128/(px[i]-px[i-1]);
        for(x=px[i-1];x<px[i];x++,h+=inc){
            if(!(x&7)){
                MIX_AUDIO_YIELD();
                if(can_wait&&input_read!=input_write)goto pending;
                if(playing&&resident==1&&env_pending())goto pending;
            }
            offset=(x&248)<<1;bit=pixel_mask[x&7];
            y=(h+64)>>7;
            if(!(x&1))for(j=y+3;j<38;j+=3)scanline[j][offset]|=bit;
            k=(h+inc+64)>>7;
            if(y>k){v=k;k=y;y=v;}
            // The stroke spans both endpoints plus one pixel. Adjacent
            // points share a row, so each bitplane needs just one write.
            ++k;
            do{dot=scanline[y]+offset;dot[0]|=bit;dot[1]|=bit;}while(++y<=k);
        }
    }
    for(i=1;i<=4;i++){
        MIX_AUDIO_YIELD();
        if(can_wait&&input_read!=input_write)goto pending;
        v=r==i?3:2;
        // A node spans at most two tiles. Composite each scanline once.
        for(x=(px[i]-v)&248;x<=px[i]+v;x+=8){
            uint8_t left=px[i]-v,right=px[i]+v,edge=0;
            bit=255;
            if(x<=left){bit>>=left&7;edge=pixel_mask[left&7];}
            if(x+8>right){bit&=(uint8_t)(255u<<(7-(right&7)));edge|=pixel_mask[right&7];}
            offset=x<<1;
            for(y=py[i]-v;y<=py[i]+v;y++){
                uint8_t rim=(y==py[i]-v||y==py[i]+v)?bit:edge;
                dot=scanline[y]+offset;
                dot[0]=(dot[0]&~bit)|rim;
                dot[1]=(dot[1]&~bit)|(r==i?bit:rim);
            }
        }
    }
    if(can_wait&&input_read!=input_write)goto pending;
    if(playing&&resident==1&&env_pending())goto pending;
    // Four 40-pixel sliders using a shared set of ten tile shapes.
    if(!resident){
        memset(wave_plot+1280,0,160);
        for(i=0;i<9;i++){
            uint8_t *p=wave_plot+1280+16*i;
            p[8]=255;
            if(i<8){
                v=128>>i;
                for(j=1;j<=6;j++)p[2*j+1]=v|(v>>1)|(v<<1);
                p[9]|=(uint8_t)(255u<<(7-i));
            }
        }
        wave_plot[1432]=wave_plot[1433]=255;
    }
    // Tiles are row-major, sixteen per row. The constant sustain
    // plateau and release survive attack/decay edits unchanged.
    rack_color[6]=16;
    if(resident&&!osc_tail&&rack_color[0]==r&&rack_color[3]==py[2]&&rack_color[4]==px[3]){
        uint8_t right=px[2]>rack_color[2]?px[2]:rack_color[2];
        rack_color[6]=1+((right+3)>>3);
    }
    rack_color[0]=r;rack_color[2]=px[2];rack_color[3]=py[2];rack_color[4]=px[3];
    if(resident){
        // Share the interruptible five-tile uploader with DMG. CGB also
        // needs the highlighted segment map after a change of focus.
        PRO_BANK(3);run(11,31);PRO_BANK(4);
        if(resident==2)return;
        goto layout;
    }
    for(i=0;i<(resident?80:90);i+=5){
        MIX_AUDIO_YIELD();
        set_bkg_data(128+i,5,wave_plot+16u*i);
    }
    goto layout;
pending:
    // The full panel clears the layout before entry. Never leave it blank.
    // A knob refresh can wait until the input queue drains.
    if(resident==2||screen[62]==128){
        extern uint8_t osc_pending;
        osc_pending=4;
        return;
    }
layout:
    MIX_AUDIO_YIELD();
    // Each row has one contiguous highlight between the two envelope nodes.
    {
        uint8_t *cells=screen+62,*ink=attributes+62;
        v=128;
        for(y=0;y<5;y++){
            for(x=0;x<16;x++)*cells++=v++;
            memset(ink,c,16);
            if(r){
                i=px[r-1]>>3;
                memset(ink+i,1,(px[r]>>3)-i+1);
            }
            cells+=4;ink+=20;
        }
    }
}

// Modal under Instrument. Reuse PAT SOUND's scratch bytes while the browser
// is closed. Freeze the pattern on entry, even if playback follows the song.
#define ONE_PAT EX[0x1f3c]
#define ONE_PATCH EX[0x1f3d]
#define ONE_SONG 32
#define ONE_REVIEW 64
#define ONE_OPEN 128
static uint8_t one_mode(void){
    uint8_t b;
    if(PU_LOCK&&track!=1-BPU)return 1;
    if(track!=2||project.inst[2].wave!=3)return 0;
    PRO_BANK(4);b=EX[2178]&112;PRO_BANK(3);
    return b;
}
static uint8_t sound_at(uint8_t p,uint8_t ch){
    uint8_t x=cursor<16?cursor:0,id=0,*a=MIX->pat[p].automation[0]+2*ch;
    while(x&&!project.notes[p][ch][x])--x;
    if(project.notes[p][ch][x]&&cursor<x+project.lengths[p][ch][x]){
        if(ch<2)id=pulse_get(p,ch,x);
        else if(one_mode()==64){
            PRO_BANK(2);id=SML_ACTIVE[8*p+(x>>1)];PRO_BANK(3);
            id=x&1?id>>4:id&15;
            if(id>13)id=0;
        }
    }
    if(!id){
        PRO_BANK(4);id=(a[0]>>5)|((a[1]>>5)<<3);PRO_BANK(3);
    }
    return id>(ch==2?38:19)?0:id;
}
// Only the upper three bits of each of these automation bytes hold a
// patch ID. An empty note lock inherits the patch, or the channel for 0.
static uint8_t one_write(uint8_t first,uint8_t last,uint8_t ch,uint8_t id,uint8_t apply){
    uint8_t p,i,changed=0,*a,n=ch==2?8:10;
    PRO_BANK(4);
    for(p=first;p<last;p++){
        a=MIX->pat[p].automation[0]+2*ch;
        if(((a[0]>>5)|((a[1]>>5)<<3))!=id){
            changed=1;
            if(apply){
                a[0]=(a[0]&31)|(id<<5);
                a[1]=(a[1]&31)|((id>>3)<<5);
            }
        }
    }
    if(ch==2){PRO_BANK(2);}else{PRO_BANK(1);}
    for(p=first;p<last;p++){
        a=ch==2?SML_ACTIVE+p*8:PU_DATA+p*20+ch*10;
        if(apply)memset(a,0,n);
        else for(i=0;i<n;++i)changed|=a[i];
    }
    PRO_BANK(3);
    return changed;
}
static void clear_sound_brush(uint8_t ch){
    if(ch<2)PU_PAINT(ch)=0;
    else{PRO_BANK(2);SML_BRUSH=0;PRO_BANK(3);}
}
// Sound Browser can be on the other pulse bank. Always address the
// highlighted bank, independently of the track the browser opened from.
static void apply_sound(uint8_t op){
    uint8_t ch=proarg<2?proarg:2,all=propmode==6,y=all?9:7;
    if(op==44){
        uint8_t brush;
        if(ch<2)brush=PU_PAINT(ch);
        else{PRO_BANK(2);brush=SML_BRUSH;PRO_BANK(3);}
        if(proarg==3){
            PRO_BANK(4);brush|=EX[2178]&48;PRO_BANK(3);
        }
        proarg=brush||one_write(0,PATTERNS,ch,0,0);
        return;
    }
    if(op==45){
        // The browser took one snapshot before changing the instrument.
        one_write(0,PATTERNS,ch,0,1);
        if(proarg==3){
            // Selecting a shared 808 must leave legacy cuts and speech.
            // Keep melodic sampler mode for projects that already use it.
            PRO_BANK(4);
            if(EX[2178]&48)EX[2178]&=143;
            PRO_BANK(3);
        }
        clear_sound_brush(ch);
        return;
    }
    if(op==47){
        memset(attributes+40,0,320);memset(attributes+40,9,20);
        memset(attributes+80,ch==2?5:ch+2,20);
        memset(attributes+20*y,9,20);memset(attributes+220,3,20);
        memset(attributes+320,8,40);return;
    }
    memset(screen+40,0,320);text(1,2,"APPLY SOUND");
    text(15,2,ch==2?"BASS":ch?"PU2":"PU1");
    text(3,7,"KEEP LOCKS");text(3,9,"FOR ALL");tile(1,y,30);
    text(1,11,all?"ALL 8 PATTERNS":"KEEP NOTE AND");
    text(1,12,all?"ONE SHARED SOUND":"PATTERN SOUNDS");
    text(1,13,all?"NOTES AND FX STAY":"CHANGE DEFAULT");
    text(1,14,"ONE UNDO STEP");
    text(0,16,PAD_UD ":CHOOSE  A:APPLY");
    text(0,17,"B:CANCEL  START:PLAY");
}
static void one_sound(uint8_t op){
    uint8_t ch=track,e=proedges,id,first,last,m,p,x,n=0,all=choice&ONE_SONG,review=choice&ONE_REVIEW;
    if(op==40){
        ONE_PAT=pattern;
        ONE_PATCH=sound_at(pattern,ch);
        choice|=ONE_OPEN;dirty=1;return;
    }
    id=ONE_PATCH;
    first=all?0:ONE_PAT;last=all?PATTERNS:first+1;m=one_mode();
    if(op==41){
        if(!e)return;
        dirty=1;
        if(e&J_B){
            b_used=1;
            if(review)choice&=~ONE_REVIEW;
            else choice&=15;
            return;
        }
        if(e&J_START){transport();return;}
        if(m==1||m==80)return;
        if(e&J_A){
            if(!review){choice|=ONE_REVIEW;return;}
            if(one_write(first,last,ch,id,0)){
                remember_change();
                one_write(first,last,ch,id,1);
                mark_changed();
            }
            clear_sound_brush(ch);
            choice&=15;return;
        }
        if(review)return;
        if(e&(J_UP|J_DOWN))choice^=ONE_SONG;
        if(e&J_LEFT)ONE_PATCH=id?id-1:ch==2?38:19;
        if(e&J_RIGHT)ONE_PATCH=id==(ch==2?38:19)?0:id+1;
        if((e&J_SELECT)&&!playing){proarg=ONE_PATCH;run(24,71);}
        return;
    }
    if(op==43){
        memset(attributes+40,0,320);
        memset(attributes+40,9,20);memset(attributes+60,ch==2?5:ch+2,20);
        if(m!=1&&m!=80){
            memset(attributes+120,9,20);
            memset(attributes+(all?200:180),9,20);
            memset(attributes+260,review?1:3,20);
        }
        if(m==1||m==80)memset(attributes+340,8,20);
        else if(review)memset(attributes+320,8,40);
        else memset(attributes+280,8,80);
        return;
    }
    memset(screen+40,0,320);
    text(1,2,"ONE SOUND");text(15,2,"P");number(16,2,ONE_PAT+1);
    text(1,3,ch==2?"BASS":ch?"PU2":"PU1");
    if(m==1||m==80){
        text(1,6,m==1?"PU1 BASS ACTIVE":"SPEECH ACTIVE");
        text(1,8,"CHOOSE WAV OR 808");
        text(1,10,"IN BASS SOUND");
        text(0,17,"B:BACK");return;
    }
    for(p=first;p<last;p++)for(x=0;x<16;x++)if(project.notes[p][ch][x])++n;
    text(7,3,"NOTES");
    if(n>=100)tile(14,3,17);
    number(15,3,n>=100?n-100:n);
    text(1,5,"SOUND BANK");
    if(!review){text(1,6,"<");text(18,6,">");}
    proarg=id;run(24,70);
    text(1,8,"APPLY TO");
    tile(1,all?10:9,30);
    text(3,9,"THIS PATTERN P");number(17,9,ONE_PAT+1);
    text(3,10,"ALL 8 PATTERNS");
    text(1,11,id?"KEEP NOTES AND FX":"FOLLOW CHANNEL");
    text(1,12,"CLEAR SOUND LOCKS");
    if(review){
        text(1,13,"REPLACE SOUNDS?");
        text(1,14,"ONE UNDO STEP");
        text(0,16,"A:APPLY  B:CANCEL");
    }else{
        text(0,14,PAD_LR ":SOUND  " PAD_UD ":SCOPE");
        text(0,15,"A:REVIEW  B:BACK");
        text(0,16,playing?"STOP TO AUDITION":"SELECT:HEAR");
    }
    text(0,17,"START:PLAY / STOP");
}


void audible_widths(void);
static void worm_menu_text(void){
    static const char * const maps[]={"CLASSIC","LINES","GATES","BEATS","CROSS","MAZE"};
    tile(1,8+2*wave_plot[492],30);
    if(wave_plot[472]==5){
        text(3,8,"START GAME");text(3,10,"RANKING");
        text(3,12,"OPTIONS");text(3,14,"EXIT TO DAW");
    }else{
        text(6,1,"OPTIONS");
        text(3,8,"NO WALLS");text(13,8,wave_plot[481]?"ON":"OFF");
        text(3,10,"SPEED");text(13,10,wave_plot[484]==1?"NORMAL":wave_plot[484]?"FAST":"SLOW");
        text(3,12,"MAP");text(12,12,maps[wave_plot[499]]);
        text(1,16,PAD_UD ":PICK " PAD_LR ":SET");text(1,17,"A:CHANGE  B:BACK");
    }
}
void live_edit(uint8_t op){
    if(op==49){worm_menu_text();return;}
    if(op>=50){brush_menu(op);return;}
    if(op==48){audible_widths();return;}
    if(op>=44&&op<=47){apply_sound(op);return;}
    if(op>=40&&op<=43){one_sound(op);return;}
    if(op==39){env_graph(2);return;}
    if(op==33||op==38){env_graph(op==33);return;}
    if(op==32){motion_tiles();return;}
    if(op==36||op==37){pattern_data(op==37);return;}
    if(op==34||op==35){restore_change(op==35);return;}
    if(op==21)drum_grid();
    else if(op==20){
        if(drum_piano&&playing&&!nav&&!selecting&&!phrase_place)drum_ink();
        else piano_ink();
    }
    else if(op==17||op==18)drum(op==17);
    else melodic(op);
}
