#pragma bank 31
#include "studio.h"
#include "smp_save.h"

extern Project undo_project;
extern uint8_t drum_brush;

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
    if(fresh)run(18,22);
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
    uint8_t p=pattern,x=cursor,first=immediate();
    uint8_t *cell=LANE(p,k)+x,old=*cell;
    uint16_t hits=project.hits[p][k],bit=1u<<x;
    if(!first){
        remember_gesture();
        if(drum_piano&&baridx&&add)run(15,3);
    }
    *cell=add?(drum_piano?(repeat_mode<<6)|(floor_note+11-row):(old&63)|(drum_brush<<6)):0;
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

void live_edit(uint8_t op){
    if(op==21)drum_grid();
    else if(op==20){
        if(drum_piano&&playing&&!nav&&!selecting&&!phrase_place)drum_ink();
        else piano_ink();
    }
    else if(op==17||op==18)drum(op==17);
    else melodic(op);
}
