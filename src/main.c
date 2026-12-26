#include "studio.h"
#include "production.h"
#include <gb/isr.h>
#include "bass.h"
#include "bass_tables.h"
static const uint16_t ui_palette[]={RGB(2,3,5),RGB(8,10,12),RGB(14,17,18),RGB(28,29,30),RGB(2,3,5),RGB(8,10,12),RGB(14,17,18),RGB(31,18,4)};
uint8_t wave_plot[PLOT_BYTES];
uint8_t drum_piano,drum_kind,repeat_mode,playing_mod;
uint8_t roll_triggered;
volatile uint8_t delays[5],reloads[5],reps[5];
uint8_t duration;



Project project;
uint8_t floor_note=1;
uint8_t page, pattern, track, cursor, row, octave = 2;
uint8_t playing, song_mode, play_pattern, play_step, song_pos;
uint8_t tools_open,confirm_action,sound_dialog;
uint8_t dirty = 1, old_keys, repeat_count, gate_closed;
uint16_t phase, consumed;
volatile uint16_t ticks;
uint8_t message;
uint16_t message_time;
uint16_t preview_time;
uint8_t screen[360];
uint8_t attributes[360];
uint8_t remaining[4];
// Display scratch, filled before each piano draw. FFD0..DB holds the scale map.
__at (0xFFDC) uint8_t piano_pitch[16];
uint8_t save_slot,rack_row,paint_on;
volatile uint8_t borrowed[4];
uint8_t hit_count,noise_choice_live;
volatile uint8_t sound_events;
volatile uint8_t pcm_bank[4];volatile uint16_t pcm_index[4];
volatile uint8_t pcm_active[4], pcm_kind[4], pcm_gain[4];
volatile uint16_t pcm_position[4];
volatile uint16_t pcm_stride[4];
volatile uint8_t pcm_fraction[4];
volatile uint8_t pcm_was_active;
// 0 = bass, 4 = drum. A ramp changes by one quarter per PCM buffer.
volatile uint8_t cross_mix,cross_target,native_ramp,native_level;
uint8_t bypass_duck,instant_duck;

uint8_t pcm_blocks[4][16];
/* Capture transitions during VBlank so rendering cannot swallow short presses. */
volatile uint8_t input_keys[16],input_edges[16],input_read,input_write;
uint8_t input_previous,input_repeat;
volatile uint8_t bus=1;uint8_t studio,tab,selected,focus,staff,prokeys,proedges,proarg,live,gesture;
uint8_t guide_off;
uint8_t levels[13],swing,scale,root,drive,decay,glide,pan[13],slide,studio_start;
uint16_t step_limit=15360;
volatile uint8_t bass_env,bass_age,amp[16],tape,porta;
volatile uint16_t target,prev_pitch;
#include "link.h"
/* Both interrupt handlers and this trampoline stay in the fixed 16 KiB. */
void monitor(uint8_t op);
#include "detail.h"
volatile int8_t roll_slope[2],note_slope[3];
volatile uint8_t pitch_drop[2];
uint8_t drum_brush,hat_lag;
void workflow(uint8_t op);
void polish(uint8_t op);
uint8_t sampler_bank(uint8_t op);
void worm_bank(uint8_t op);
void pcm_fx_bank(uint8_t op);
void wave_pro(uint8_t op);
void live_edit(uint8_t op);
void flow_bank(uint8_t op);
void library_bank(uint8_t op);
void create_bank(uint8_t op);
void perform_bank(uint8_t op);
void visuals(uint8_t op);
uint8_t production(uint8_t op);
void personal(uint8_t op);
uint8_t storage38(uint8_t op);
void transform(uint8_t op);
uint8_t cycle_no,loop_in,loop_out;
static void service_display(void);
uint8_t solo_edit(uint8_t);
#define EDIT_MODE EX[0x1ff4]
#define IN_EDIT EX[0x1ff5]
uint8_t run(uint8_t bank,uint8_t op){
    uint8_t prev=bus,result=0;
    CRITICAL {bus=bank;*(volatile uint8_t*)0x2000=bank;}
    if(bank==33)personal(op);else if(bank==32)result=production(op);else if(bank==1)service_display();else if(bank==26)worm_bank(op);else if(bank==25)result=sampler_bank(op);else if(bank==24)polish(op);else if(bank==23)workflow(op);else if(bank==22)pcm_fx_bank(op);else if(bank==21)visuals(op);else if(bank==19)create_bank(op);else if(bank==20)perform_bank(op);else if(bank==18)flow_bank(op);else if(bank==17)library_bank(op);else if(bank==16)detail(op);else if(bank==9)studio_bank(op);
    else if(bank==10){if(op>=6)monitor(op);else if(op)modulate();else play_bank();}
    else if(bank==12)synth_bank(op);else if(bank==13)desktop(op);else if(bank==14)console_ui(op);else if(bank==15)arrangement(op);else if(bank==31)live_edit(op);else if(bank==30)wave_pro(op);else if(bank==34)result=storage38(op);else if(bank==35)transform(op);else if(bank==37)result=solo_edit(op);else result=song_bank(op);
    CRITICAL {bus=prev;*(volatile uint8_t*)0x2000=prev;}
    return result;
}
#include "project_edit.h"
/* Called in fixed ROM, before enabling interrupts. */
void read_cache(void){
    HIT_LAG=SLICE_KEY=ACTIVE_TABLES=0;
    uint8_t *d=(uint8_t *)0xB000;const uint8_t *s=(const uint8_t *)0x4000;
    ENABLE_RAM_MBC5;SWITCH_RAM_MBC5(3);
    *(volatile uint8_t *)0x2000=8;
    if(_cpu==CGB_TYPE){
        // VRAM bank 1 tiles 160..223 hold the seamless footer font.
        s=(const uint8_t *)0x5a00;
        while(d<(uint8_t *)0xB400)*d++=*s++;
        *(volatile uint8_t *)0x2000=1;
        VBK_REG=1;set_bkg_data(160,64,(uint8_t *)0xB000);VBK_REG=0;
        *(volatile uint8_t *)0x2000=8;d=(uint8_t *)0xB000;
        s=(const uint8_t *)0x5000;
        while(d<(uint8_t *)0xB800)*d++=*s++;
        *(volatile uint8_t *)0x2000=1;
        VBK_REG=1;set_bkg_data(0,128,(uint8_t *)0xB000);VBK_REG=0;
        *(volatile uint8_t *)0x2000=8;
        s=(const uint8_t *)0x4000;d=(uint8_t *)0xB000;
    }
    while(d<(uint8_t *)0xBE60)*d++=*s++;
    *(volatile uint8_t *)0x2000=1;
    memset(d,0,320);
}
// The DMG split must be callable even with an unmirrored PCM bank
// selected. Keep both the STAT vector and its leaf ISR in fixed ROM.
volatile uint8_t footer_line=127;
// Save only AF. The last wait keeps the path from the STAT read to the
// interrupted VRAM instruction shorter than mode 2, even at the end of HBlank.
void band_lcd(void) __naked {
    __asm
        push af
        ldh a, (_LYC_REG)
        cp #15
        jr nz, 00002$
00001$:
        ldh a, (_STAT_REG)
        and #2
        jr nz, 00001$
        ld a, #0xe4
        ldh (_BGP_REG), a
        ld a, (#_footer_line)
        jr 00003$
00002$:
00005$:
        ldh a, (_STAT_REG)
        and #2
        jr nz, 00005$
        ld a, #0xe5
        ldh (_BGP_REG), a
        ld a, #15
00003$:
        ldh (_LYC_REG), a
00004$:
        ldh a, (_STAT_REG)
        and #2
        jr nz, 00004$
        pop af
        reti
    __endasm;
}
ISR_VECTOR(VECTOR_STAT,band_lcd)
void sample_input(void){
    // VBlank can interrupt a DMG sample bank. Read P1 here because the
    // GBDK joypad routine is in the switchable part of this cartridge.
    uint8_t dpad,keys,edges,next;
    P1_REG=0x20;
    (void)P1_REG;dpad=P1_REG&15;
    P1_REG=0x10;
    (void)P1_REG;(void)P1_REG;(void)P1_REG;(void)P1_REG;(void)P1_REG;
    keys=~((P1_REG<<4)|dpad);
    P1_REG=0x30;
    edges=keys&~input_previous;
    if(_cpu!=CGB_TYPE){
        // A delayed VBlank must not overwrite an already active body shade.
        if(nav==15){BGP_REG=0xe4;LYC_REG=footer_line;}
        else if(LY_REG>=144){BGP_REG=0xe5;LYC_REG=15;}
    }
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
extern volatile uint8_t gate_shift[4],trim_start[4];
extern volatile uint8_t reversed[4],drum_amp[16],drum_sat;
volatile __at (0xFFCF) uint8_t drum_fades;
// Stream one block with the caller's sample bank still mapped. Keep the
// source position in DE and destination in BC throughout the 16-byte run.
// SDCC stack ABI (little endian, after the return address): source +2,
// destination +4, gain +6, size +8, position +10, stride +12, fraction +14,
// reverse +15. Only the by-value fraction argument is scratch storage.
static void pcm_decode(const uint8_t *src, uint8_t *dst, const uint8_t *lut,
                       uint16_t size, uint16_t pos, uint16_t stride,
                       uint8_t fraction, uint8_t reverse) __sdcccall(0) __naked {
    src; dst; lut; size; pos; stride; fraction; reverse;
    __asm
        ldhl sp,#4
        ld a,(hl+)
        ld c,a
        ld b,(hl)
        ldhl sp,#10
        ld a,(hl+)
        ld e,a
        ld d,(hl)
        ; Reuse the consumed position argument as a local mode byte.
        ; At stride < 1024 the last pair reads at most 61 bytes ahead.
        ldhl sp,#10
        ld (hl),#0
        ldhl sp,#15
        ld a,(hl)
        or a,a
        jr nz,00801$
        dec hl
        dec hl
        ld a,(hl)
        cp a,#4
        jr nc,00801$
        ldhl sp,#8
        ld a,(hl+)
        sub a,e
        ld a,(hl)
        sbc a,d
        jr c,00801$
        jr nz,00821$
        ldhl sp,#8
        ld a,(hl)
        sub a,e
        cp a,#64
        jr c,00801$
00821$:
        ldhl sp,#10
        inc (hl)
        ldhl sp,#2
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        add hl,de
        ld d,h
        ld e,l
00822$:
        push bc
        ldhl sp,#16
        bit 7,(hl)
        ld a,(de)
        jp z,00807$
        ld b,a
        inc de
        ld a,(de)
        jp 00806$
00801$:
        ldhl sp,#8
        ld a,e
        sub a,(hl)
        inc hl
        ld a,d
        sbc a,(hl)
        ld a,#0x88
        jp nc,00804$
        ldhl sp,#2
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        push hl
        ldhl sp,#17
        ld a,(hl)
        or a,a
        pop hl
        jr z,00802$
        ld a,l
        sub a,e
        ld l,a
        ld a,h
        sbc a,d
        ld h,a
        ld a,(hl)
        swap a
        jr 00803$
00802$:
        add hl,de
        ld a,(hl)
00803$:
        push bc
        ; One byte holds TWO samples. At odd sample phases take the
        ; second nibble and the first of the next byte in play order.
        ld b,a
        ldhl sp,#16
        bit 7,(hl)
        jr z,00807$
        inc hl
        ld c,(hl)
        inc de
        ldhl sp,#10
        ld a,e
        sub a,(hl)
        inc hl
        ld a,d
        sbc a,(hl)
        ld a,#0x88
        jr nc,00806$
        ldhl sp,#4
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        ld a,c
        or a,a
        jr z,00805$
        ld a,l
        sub a,e
        ld l,a
        ld a,h
        sbc a,d
        ld h,a
        ld a,(hl)
        swap a
        jr 00806$
00805$:
        add hl,de
        ld a,(hl)
00806$:
        dec de
        and a,#0xf0
        ld c,a
        ld a,b
        and a,#15
        or a,c
        swap a
00807$:
        push de
        ld d,a
        and a,#0x0f
        ld e,a
        ld a,d
        swap a
        and a,#0x0f
        ld c,a
        ; Each nibble can cross the page independently.
        ldhl sp,#10
        ld a,(hl+)
        ld h,(hl)
        ld b,a
        add a,c
        ld l,a
        jr nc,00841$
        inc h
        ld a,(hl)
        dec h
        jr 00842$
00841$:
        ld a,(hl)
00842$:
        swap a
        ld c,a
        ld a,b
        add a,e
        jr nc,00843$
        inc h
00843$:
        ld l,a
        ld a,(hl)
        or a,c
        pop de
        pop bc
00804$:
        ld (bc),a
        inc bc
        ldhl sp,#12
        ld a,(hl+)
        inc hl
        add a,(hl)
        ld (hl-),a
        ld a,(hl)
        adc a,e
        ld e,a
        ; High byte changes only on a low-byte carry.
        jr nc,00844$
        inc d
00844$:
        ldhl sp,#4
        ld a,c
        sub a,(hl)
        cp a,#16
        ret z
        ldhl sp,#10
        bit 0,(hl)
        jp nz,00822$
        jp 00801$
    __endasm;
}
// Add the four high and low nibbles independently. Each voice is
// centred at 8, so subtract 24 and saturate each sum to a four-bit DAC.
static void pcm_mix(void) __naked {
    __asm
        ld hl,#_pcm_blocks
        ld c,#0x30
00811$:
        ; Four contiguous 16-byte buffers, asserted in build.ps1.
        push bc
        ld bc,#16
        ld a,(hl)
        and a,#0x0f
        ld e,a
        ld a,(hl)
        swap a
        and a,#0x0f
        ld d,a
        add hl,bc
        ld a,(hl)
        and a,#0x0f
        add a,e
        ld e,a
        ld a,(hl)
        swap a
        and a,#0x0f
        add a,d
        ld d,a
        add hl,bc
        ld a,(hl)
        and a,#0x0f
        add a,e
        ld e,a
        ld a,(hl)
        swap a
        and a,#0x0f
        add a,d
        ld d,a
        add hl,bc
        ld a,(hl)
        and a,#0x0f
        add a,e
        ld e,a
        ld a,(hl)
        swap a
        and a,#0x0f
        add a,d
        ld d,a
        pop bc
        sub a,#24
        jr nc,00812$
        xor a,a
00812$:
        cp a,#16
        jr c,00813$
        ld a,#15
00813$:
        swap a
        ld b,a
        ld a,e
        sub a,#24
        jr nc,00814$
        xor a,a
00814$:
        cp a,#16
        jr c,00815$
        ld a,#15
00815$:
        or a,b
        ldh (c),a
        ld a,l
        sub a,#47
        ld l,a
        inc c
        ld a,c
        cp a,#0x40
        jr nz,00811$
        ret
    __endasm;
}
// SDCC sm83 passes dst in DE. Keep inactive voices neutral for the
// mixer, scope and retrigger history without three libc fills per solo tick.
static void pcm_neutral(uint8_t *dst) __naked {
    dst;
    __asm
        ld h,d
        ld l,e
        ld a,#0x88
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl),a
        ret
    __endasm;
}
void pcm_tick(void) {
    uint8_t i,ch,a,b,any=0,fraction;
    uint16_t position,stride,size,position_start;
    const uint8_t *source,*gain; const Slot *slot;
    volatile uint8_t *ram=(volatile uint8_t *)0xFF30;
    if(cross_mix<cross_target)++cross_mix;
    else if(cross_mix>cross_target){
        if(!--cross_mix)pcm_active[3]=0;
    }
    // Resolve silence and solo paths without indexing four voices in the timer.
    // At full crossfade only the drum survives when both pulse slots are idle.
    if(pcm_active[0])any=(pcm_active[1]|pcm_active[2]|pcm_active[3])?5:1;
    else if(pcm_active[1])any=(pcm_active[2]|pcm_active[3])?5:2;
    else if(pcm_active[3])any=pcm_active[2]&&cross_mix!=4?5:4;
    else if(pcm_active[2])any=3;
    if(!any){
        if(!pcm_was_active)return;
        NR30_REG=0;
        // A forced note-off can leave a non-centred final nibble. Once
        // the DAC is off, wave RAM is readable on both DMG and CGB.
        a=ram[15]&15;
        if(a>=7&&a<=9){pcm_was_active=0;return;}
        // Keep stores volatile. The DAC is off only until play_block.
        for(i=2;i<16;++i)ram[i]=0x88;
        b=(a+8)>>1;
        ram[0]=(a<<4)|b;
        ram[1]=(b<<4)|((b+8)>>1);
        goto play_block;
    }
    for(ch=0;ch<4;++ch) {
        if(!pcm_active[ch]) { pcm_neutral(pcm_blocks[ch]); continue; }
        uint8_t last=pcm_blocks[ch][15]&15;
        position_start=position=pcm_position[ch];fraction=pcm_fraction[ch];stride=pcm_stride[ch];
        // SDCC may call its multiply helper in the mirrored ROM tail.
        // Resolve gain before paging in a PCM bank. It has no code mirror.
        if(cross_mix&&ch>=2){
            uint8_t level=(pcm_gain[ch]>>4)*(ch==2?4-cross_mix:cross_mix);
            gain=(const uint8_t *)(pcm_bank[ch]==8?0x5800:0x4080)+((level>>2)<<4);
        }else if(ch==3&&drum_sat)gain=drum_amp;else gain=(ch==2&&!borrowed[ch]&&pcm_kind[ch]==0&&drive)?amp:(const uint8_t *)(pcm_bank[ch]==8?0x5800:0x4080)+pcm_gain[ch];
        *(volatile uint8_t *)0x2000=pcm_bank[ch];
        slot=(const Slot *)pcm_index[ch];
        source=(const uint8_t *)(0x4000+slot->offset);size=slot->size;
        {
            uint16_t skip=trim_start[ch]?size>>(trim_start[ch]==1?4:3):0;
            if(reversed[ch])source+=size-1-skip;else source+=skip;
            if(gate_shift[ch])size>>=gate_shift[ch];
            size-=skip;
            if(ch==3&&SLICE_KEY){
                uint16_t span=size>>(SLICE_KEY>>4),offset=0;
                uint8_t key=SLICE_KEY&15;
                if(span){
                    // Slot samples are packed in bytes. Partition before
                    // decoding to keep reverse and retriggers in the slice.
                    i=key;while(i--)offset+=span;
                    if(reversed[ch])source-=offset;else source+=offset;
                    size=key==((1<<(SLICE_KEY>>4))-1)?size-offset:span;
                }
            }
        }
        if(ch==2&&cross_mix==4){
            *(volatile uint8_t *)0x2000=bus;
            memset(pcm_blocks[2],0x88,16);
        }else{
            // Unity gain and native rate: copy a complete, aligned block.
            // Keep drive, fades, final partial blocks and reverse on their paths.
            if(stride==256&&!fraction&&!reversed[ch]&&position+16<=size&&
               (gain==(const uint8_t *)0x4170||gain==(const uint8_t *)0x58f0))
            {
                // PCM banks cannot call the switchable libc memcpy helper.
                uint8_t *dst=pcm_blocks[ch];
                source+=position;
                for(i=16;i;--i)*dst++=*source++;
            }
            else pcm_decode(source,pcm_blocks[ch],gain,size,position,stride,fraction,reversed[ch]);
            *(volatile uint8_t *)0x2000=bus;
        }
        // Advance the same 16 fixed-point increments even during full ducking.
        position+=(stride>>4)+(((stride&15)+(fraction>>4))>>4);
        pcm_position[ch]=position;pcm_fraction[ch]=fraction+(stride<<4);
        if(ch==3&&drum_fades){
            // Evaluate both edges from the trimmed block midpoint. Scale
            // packed samples around 0x88 after saturation and crossfade.
            uint16_t at=(position+position_start)>>1,edge=size;
            if(drum_fades&1)edge=at;
            if((drum_fades&2)&&at<=size&&size-at<edge)edge=size-at;
            if(edge<(size>>2)){
                if(edge<(size>>3)){
                    for(i=0;i<16;i++)pcm_blocks[3][i]=0x66+((pcm_blocks[3][i]>>2)&0x33);
                }else for(i=0;i<16;i++)pcm_blocks[3][i]=0x44+((pcm_blocks[3][i]>>1)&0x77);
            }
        }
        // Taper only the outer four samples, after trim, reverse and
        // gain. Do not touch the interior or add work to the sample loop.
        if(!position_start){
            pcm_blocks[ch][0]=0x66+((pcm_blocks[ch][0]>>2)&0x33);
            pcm_blocks[ch][1]=0x44+((pcm_blocks[ch][1]>>1)&0x77);
            if(pcm_was_active){
                // Blend the outgoing voice into the new onset without
                // shifting the sample position or scheduling another tick.
                a=pcm_blocks[ch][0];
                b=(last+(a&15))>>1;
                pcm_blocks[ch][0]=(((last+b)>>1)<<4)|b;
            }
        }
        if(position>=size){
            uint8_t *tail=pcm_blocks[ch];
            i=15;
            while(i&&tail[i]==0x88)--i;
            tail[i]=0x66+((tail[i]>>2)&0x33);
            if(i){--i;tail[i]=0x44+((tail[i]>>1)&0x77);}
            pcm_active[ch]=0;
        }
    }
    NR30_REG=0;
    // A single active voice is already centred. Mixing three silent voices
    // produces identical bytes and wastes time in the timer interrupt.
    if(any<=4)memcpy((void*)ram,pcm_blocks[any-1],16);
    else pcm_mix();
play_block:
    NR30_REG=0x80; NR32_REG=0x20;
    NR33_REG=0;NR34_REG=_cpu==CGB_TYPE?0x86:0x84; /* 4096Hz CGB, 2048Hz DMG. */
    pcm_was_active=1;
}

uint8_t bar,brush=1,bar_cursor;
const uint8_t spans[]={1,4,8,16};
uint8_t bars(void){
    uint8_t base=(page==1&&baridx)?barbase:pattern;
    if(project.mode[base]&128)return 1+(project.chain[base][0]&15);
    return spans[project.mode[base]&3];
}
uint8_t part(uint8_t pos){
    uint8_t base=(page==1&&baridx)?barbase:pattern;uint8_t b=project.chain[base][pos>>1];
    if(!pos&&(project.mode[base]&128))return base;return (base+((pos&1)?b>>4:b))&7;
}
uint8_t source_pat(uint8_t ch){return song_mode?clip_get(ch,song_pos):part(bar<bars()?bar:0);}
volatile uint8_t pulse_wait[2],pulse_action[2],pulse_hi[2];
volatile uint8_t roll_wait,cut_wait,slide_left,slide_voice;
volatile uint16_t slide_delta;
uint8_t genre,fx_row;
/* Schedule subdivisions independently of the display loop. */
volatile uint8_t wave_hi;
void retrigger(uint8_t v){
    if(!--delays[v]){
        if(reps[v]&128)reps[v]&=127;
        else if(v>=3){
          if(pitch_drop[v-3]){
            if(v==4){if(NR43_REG<0xd0)NR43_REG+=16;}
            else if(pcm_stride[3]>8)pcm_stride[3]-=pcm_stride[3]>>3;
          }
          if(roll_slope[v-3]){
            int8_t next=(v==4?NR42_REG:pcm_gain[3])>>4;
            next+=roll_slope[v-3];if(next<1)next=1;if(next>15)next=15;
            if(v==4)NR42_REG=(next<<4)|(NR42_REG&15);else pcm_gain[3]=next<<4;
        }
        }
        else if(note_slope[v]){
            // Native WAV has three nonzero gain steps. Pulse and sample
            // voices can follow the same 2-level increments as drums.
            int8_t delta=note_slope[v],next;
            uint8_t pcm=borrowed[v]||(uint8_t)(active_wave[v]-3)<=5;
            if(v==2&&!pcm){
                if(!pcm_was_active&&(NR30_REG&128)){
                    uint8_t gain=NR32_REG&96;
                    if(delta>0&&gain>32)gain-=32;
                    if(delta<0&&gain&&gain<96)gain+=32;
                    NR32_REG=gain;
                }
            }else{
                uint8_t old=pcm?pcm_gain[v]:v?NR22_REG:NR12_REG;
                next=(old>>4)+delta;
                if(next<1)next=1;if(next>15)next=15;
                if(pcm)pcm_gain[v]=next<<4;
                else if(v)NR22_REG=(next<<4)|(old&15);
                else NR12_REG=(next<<4)|(old&15);
            }
        }
        if(v==4)NR44_REG=0x80;
        else if(v<3&&!borrowed[v]&&(uint8_t)(active_wave[v]-3)>5){
            if(!v)NR14_REG=pulse_hi[0];
            else if(v==1)NR24_REG=pulse_hi[1];
            else if(!pcm_was_active&&NR30_REG&128)NR34_REG=wave_hi;
        }else{pcm_position[v]=0;pcm_fraction[v]=0;pcm_active[v]=1;}
        --reps[v];delays[v]=reloads[v];roll_triggered++;
    }
}
void timer_tick(void) {
    uint8_t v,mask=0;
    // On DMG, keep the display split and VBlank input on time during PCM.
    // Leave pending timer/serial requests intact. Never re-enter PCM.
    if(_cpu!=CGB_TYPE){
        mask=IE_REG;IE_REG=mask&(LCD_IFLAG|VBL_IFLAG);
        enable_interrupts();
    }
    if(linkmode)link_clock();
    if(playing){
        if(native_ramp&&!--native_ramp&&!pcm_active[3]&&remaining[2])NR32_REG=native_level;
        if(tape){
            if(!--tape){NR51_REG=0;NR12_REG=NR22_REG=NR30_REG=NR42_REG=0;}
            else if(!(tape&3)){
                for(v=0;v<4;v++)if(pcm_active[v])pcm_stride[v]-=pcm_stride[v]>>3;
                
            }
        }
        if(porta&&pcm_active[2]&&!borrowed[2]){
            uint16_t cur=pcm_stride[2];
            if(!--porta)pcm_stride[2]=target;
            else if(cur<target)pcm_stride[2]=cur+((target-cur+7)>>3);
            else pcm_stride[2]=cur-((cur-target+7)>>3);
        }
        if(bass_env&&pcm_active[2]&&!borrowed[2]&&!--bass_age){
            bass_age=bass_env;
            if(pcm_gain[2])pcm_gain[2]-=16;
            if(drive)for(v=0;v<16;v++){if(amp[v]>8)--amp[v];else if(amp[v]<8)++amp[v];}
        }
        // Skip the indexed voice walk on ticks without active rolls.
        if(reps[0]|reps[1]|reps[2]|reps[3]|reps[4])
            for(v=0;v<5;v++)if(reps[v])retrigger(v);
        if(pulse_wait[0]&&!--pulse_wait[0]){if(pulse_action[0]==1)NR12_REG=0;else NR14_REG=pulse_hi[0];}
        if(pulse_wait[1]&&!--pulse_wait[1]){if(pulse_action[1]==1)NR22_REG=0;else NR24_REG=pulse_hi[1];}
        if(roll_wait&&!--roll_wait){NR42_REG=0x81;NR43_REG=0x28;NR44_REG=0x80;}
        if(cut_wait&&!--cut_wait){for(v=0;v<5;v++)reps[v]=0;
            pcm_active[0]=pcm_active[1]=pcm_active[2]=pcm_active[3]=0;
            NR12_REG=NR22_REG=NR30_REG=NR42_REG=0;
        }
        if(slide_left){
            --slide_left;
            if(pcm_active[slide_voice]&&pcm_kind[slide_voice]==0)pcm_stride[slide_voice]+=slide_delta;
        }
    }
    if(_cpu==CGB_TYPE) { ++ticks;if(!(ticks&1))pcm_tick(); }
    else {
        ticks+=4;pcm_tick();
        disable_interrupts();IE_REG=mask;
    }
}
uint16_t clock_read(void) {
    uint16_t result;
    CRITICAL { result = ticks; }
    return result;
}
// DMG PCM has one interrupt per 64 TIMA counts (four transport ticks).
// Sample the sub-tick without increasing ISR load or retiming PCM and MIDI.
// At overflow the counter briefly reads zero. Pin to the end of the old
// period until the interrupt has advanced ticks, so time never goes backwards.
static uint16_t transport_time(void){
    uint16_t base;
    uint8_t t;
    if(_cpu==CGB_TYPE)return clock_read();
    CRITICAL {
        base=ticks;
        t=TIMA_REG;
        if(t<192||(IF_REG&TIM_IFLAG))t=255;
    }
    return base+((t-192u)>>4);
}
void tile(uint8_t x, uint8_t y, uint8_t value) { screen[(uint16_t)y*20+x]=value; }
// SDCC SM83 ABI: x in A, y in E, third argument on stack (callee cleanup).
// Compute the row address once and write the label or both digits directly.
void text(uint8_t x, uint8_t y, const char *s) __naked {
    x; y; s;
    __asm
        ld c,a
        ld b,#0
        ld d,b
        ld h,b
        ld l,e
        add hl,hl
        add hl,hl
        add hl,de
        add hl,hl
        add hl,hl
        add hl,bc
        ld de,#_screen
        add hl,de
        ld a,#20
        sub c
        pop de
        pop bc
        push de
        ret c
        ret z
        ld d,a
00001$:
        ld a,(bc)
        or a
        ret z
        inc bc
        sub #32
        ld (hl+),a
        dec d
        jr nz,00001$
        ret
    __endasm;
}
void number(uint8_t x, uint8_t y, uint8_t n) __naked {
    x; y; n;
    __asm
        ld c,a
        ld b,#0
        ld d,b
        ld h,b
        ld l,e
        add hl,hl
        add hl,hl
        add hl,de
        add hl,hl
        add hl,hl
        add hl,bc
        ld de,#_screen
        add hl,de
        ld b,h
        ld c,l
        ldhl sp,#2
        ld a,(hl)
        ld d,#15
00001$:
        inc d
        sub #10
        jr nc,00001$
        add a,#26
        ld e,a
        ld a,d
        ld (bc),a
        inc bc
        ld a,e
        ld (bc),a
        pop hl
        inc sp
        jp (hl)
    __endasm;
}
void silence(void) {
    uint8_t j;HIT_LAG=SLICE_KEY=0;env_active=0;porta=tape=bass_env=0;prev_pitch=0;NR51_REG=255;for(j=0;j<5;j++)reps[j]=0;
    CRITICAL { pulse_wait[0]=pulse_wait[1]=roll_wait=cut_wait=slide_left=0;pcm_active[0]=pcm_active[1]=pcm_active[2]=pcm_active[3]=0; pcm_was_active=cross_mix=cross_target=native_ramp=0; }
    NR12_REG=0; NR22_REG=0; NR30_REG=0; NR42_REG=0;
}
void transport(void);

// Drum lane identity stays fixed for hits, velocities, pan and automation.
// mute bits 0/1 = mute/removed, 2..4 = sound family, 5..7 = rack order.
uint8_t rack_plus,rack_preview;
uint8_t rack_voice(uint8_t k){
    uint8_t f;
    if(!k||k>9||rack_preview)return k;
    PRO_BANK(4);f=(MIX->mute[3+k]>>2)&7;PRO_BANK(3);
    return !f?k:k<6?(f<=5?f:k):(f<=4?5+f:k);
}
uint8_t rack_list(uint8_t *out){
    static const uint8_t defaults[]={4,1,3,7,5,2,6,8,9};
    uint8_t i,j,k,n=1,m;
    out[0]=4;PRO_BANK(4);
    for(i=1;i<9;i++){
        k=defaults[i];m=MIX->mute[3+k];
        if(m&2)continue;
        j=n++;
        while(j>1&&(MIX->mute[3+out[j-1]]>>5)>(m>>5)){
            out[j]=out[j-1];j--;
        }
        out[j]=k;
    }
    PRO_BANK(3);return n;
}
void rack_rank(uint8_t *list,uint8_t n){
    uint8_t i;
    PRO_BANK(4);
    for(i=1;i<n;i++)MIX->mute[3+list[i]]=(MIX->mute[3+list[i]]&31)|((i-1)<<5);
    PRO_BANK(3);
}
// These labels are read from the rack, mixer and piano in separate ROM
// banks. Keep the actual bytes in fixed ROM, not just the pointers.
const char kit_labels[6][8]={"808","SNARE","HI-HAT","CLAP","PERC","CRASH"};
const char *kit_name(uint8_t kind){
    uint8_t variant=project.song[kind+8];kind=rack_voice(kind);
    if(kind>=6)return kit_labels[0];
    return variant&&variant<=12?(const char *)(0xBB00+144u*kind+12u*(variant-1)):kit_labels[kind];
}
void set_sample(uint8_t voice,uint8_t kind){
    uint8_t variant=kind==6?0:project.song[8+kind];
    trim_start[voice]=gate_shift[voice]=reversed[voice]=0;
    if(voice==3){SLICE_KEY=0;drum_fades=drum_sat=0;kind=rack_voice(kind);}
    pcm_kind[voice]=kind;
    if(!variant){
        pcm_bank[voice]=2;pcm_index[voice]=0x4008+6*(kind+(_cpu==CGB_TYPE?0:7));
    }else{
        --variant;pcm_bank[voice]=3+(variant>>1);
        pcm_index[voice]=(variant>=10?0x5900:0x4180)+6*(kind+(variant&1?6:0)+(_cpu==CGB_TYPE?0:12));
    }
}
// This reader must stay in fixed ROM while a sample bank is visible.
uint16_t bass_offset;
uint16_t bass_sample_size(void){
    uint8_t v=project.song[8],bank=2;
    uint16_t address=0x4008+(_cpu==CGB_TYPE?0:42),length;
    if(v){
        --v;bank=3+(v>>1);
        address=(v>=10?0x5900:0x4180)+(v&1?36:0)+(_cpu==CGB_TYPE?0:72);
    }
    CRITICAL {
        *(volatile uint8_t*)0x2000=bank;
        bass_offset=((const volatile Slot*)address)->offset;
        length=((const volatile Slot*)address)->size;
        *(volatile uint8_t*)0x2000=bus;
    }
    return length;
}
// Read the actual kit in short bursts. Restore the code bank before
// enabling timer interrupts, since the ISR also needs the library mirror.
void scope_bytes(uint8_t kind){
    uint8_t v=project.song[8+kind],bank=2,i,left;
    uint16_t addr=0x4008+6u*(rack_voice(kind)+(_cpu==CGB_TYPE?0:7)),n;
    const volatile Slot *slot;
    const volatile uint8_t *src;
    uint8_t *dst=SCOPE_RAW;
    if(v){
        --v;bank=3+(v>>1);
        addr=(v>=10?0x5900:0x4180)+6u*(rack_voice(kind)+(v&1?6:0)+(_cpu==CGB_TYPE?0:12));
    }
    slot=(const volatile Slot*)addr;
    CRITICAL {
        *(volatile uint8_t*)0x2000=bank;
        src=(const volatile uint8_t*)(0x4000+slot->offset);n=slot->size;
        *(volatile uint8_t*)0x2000=bus;
    }
    if(mixpage==2){
        uint16_t step=n/144,rem=n%144,acc=0;
        for(i=0;i<144;i++){
            CRITICAL {
                *(volatile uint8_t*)0x2000=bank;
                *dst++=n?*src:0x88;
                *(volatile uint8_t*)0x2000=bus;
            }
            src+=step;acc+=rem;if(acc>=144){acc-=144;++src;}
            if((i&31)==31&&playing&&nav==6)run(1,0);
        }
        return;
    }
    left=n>144?144:n;
    if(left<144)memset(dst+left,0x88,144-left);
    while(left){
        i=left>12?12:left;left-=i;
        CRITICAL {
            *(volatile uint8_t*)0x2000=bank;
            do{*dst++=*src++;}while(--i);
            *(volatile uint8_t*)0x2000=bus;
        }
    }
}
void event_sound(void){
    ++sound_events;
    if(playing)transport();
    silence();
    CRITICAL { set_sample(0,6);pcm_stride[0]=256;pcm_fraction[0]=0;pcm_position[0]=0;pcm_gain[0]=240;pcm_active[0]=1; }
    preview_time=clock_read();
}
void channel_off(uint8_t ch) {
    if(!borrowed[ch])pcm_active[ch]=0;
    if(ch==0||(ch==2&&TAKEN(0))) NR12_REG=0;
    else if(ch==1||(ch==2&&TAKEN(1))) NR22_REG=0;
    else if(ch==2){if(!pcm_was_active)NR30_REG=0;}
    else NR42_REG=0;
}
void route(uint8_t ch,uint8_t pos){
    uint8_t mask=0x11<<ch;
    NR51_REG=(NR51_REG&~mask)|((pos==1?16:pos==2?1:17)<<ch);
}

void wave_load(uint8_t kind){run(22,32+kind);}
// Update the 808 gain table without changing the PCM playhead.
void bass_gain(uint8_t vol){
    uint8_t i;
    pcm_gain[2]=vol<<4;
    if(drive)for(i=0;i<16;i++){
        int16_t n=((int16_t)i-8)*(drive+2);
        if(n>14)n=14;if(n< -16)n=-16;
        amp[i]=8+((n*vol)>>5);
    }
}
void trigger(uint8_t ch, uint8_t note) {
    uint8_t pulse=ch==2&&PU_LOCK;
    if(TAKEN(ch))return;
    if(pulse&&note&&note<13)note+=12;
    Instrument *in = &project.inst[ch];
    uint16_t f;uint8_t vol=playing?levels[ch]:in->volume;
    if(!note || note>96 || (project.muted & (1<<ch)) || !vol || (ch<2&&note<13)) return;
    if(ch==2&&!pulse&&(in->wave<3||in->wave>8)&&(pcm_active[0]||pcm_active[1]))return;
    // Reject low-priority hats before touching the wave DAC or either tail.
    if(_cpu!=CGB_TYPE&&in->wave==5){
        uint8_t other;
        for(other=0;other<4;++other)if(pcm_active[other]&&(pcm_kind[other]==1||pcm_kind[other]==3))return;
    }
    if(ch==2&&!pulse){
        NR30_REG=0;
        CRITICAL { pcm_active[2]=pcm_active[3]=0;pcm_was_active=cross_mix=cross_target=native_ramp=0; }
    }
    if(ch<3)env_active&=~(1<<ch);
    if(ch<3)active_wave[ch]=in->wave;
    if(in->wave>=3 && in->wave<=8) {
        /* DMG budget: one bass sample plus one drum sample. Snare/clap outrank hats. */
        if(_cpu!=CGB_TYPE) {
            uint8_t other;
            // The timer may retrigger a voice but cannot replace its kind.
            // A single atomic byte clears it without blocking the LCD split.
            uint8_t bass=in->wave==3;
            for(other=0;other<4;++other){
                if(other!=ch&&bass==(pcm_kind[other]==0))pcm_active[other]=0;
            }
        }
        route(pulse?BPU:ch,pan[ch]);
        osc_note=note;
        // A bank call ends with EI. Hold the replacement voice inactive
        // until its descriptor, gain and envelope are all ready for the ISR.
        CRITICAL {reps[ch]=0;pcm_active[ch]=0;}
        borrowed[ch]=0;set_sample(ch,in->wave-3);
        pcm_position[ch]=0;pcm_fraction[ch]=0;
        pcm_stride[ch]=in->wave==3?pcm_tuning[note-1]:pcm_drum_tuning[note-1];
        pcm_gain[ch]=vol<<4;
        if(ch==2&&in->wave==3){
            run(22,0);
            run(12,12);
            target=pcm_stride[2];
            if(glide&&prev_pitch&&target!=prev_pitch){pcm_stride[2]=prev_pitch;porta=glide<<2;}
            prev_pitch=target;bass_env=bass_age=(env_active&4)?0:decay;
            bass_gain((env_active&4)?0:vol);
        }
        pcm_active[ch]=!HIT_LAG;
        return;
    }
    route(pulse?BPU:ch,pan[ch]);
    if(ch<3&&(ch==2||note>=13)){osc_note=note;run(12,10+ch);}
    f = frequencies[note-1];
    switch(pulse?BPU:ch) {
    case 0:
        NR10_REG=0; NR11_REG=in->duty<<6;
        NR12_REG=(env_active&(pulse?4:1))?8:(vol<<4)|in->decay;
        NR13_REG=(uint8_t)f; if(!HIT_LAG)NR14_REG=0x80|(f>>8); break;
    case 1:
        NR21_REG=in->duty<<6; NR22_REG=(env_active&(pulse?4:2))?8:(vol<<4)|in->decay;
        NR23_REG=(uint8_t)f; if(!HIT_LAG)NR24_REG=0x80|(f>>8); break;
    case 2:
        wave_load(in->wave); NR30_REG=0x80;
        NR32_REG=(env_active&4)?0:vol>10?0x20:vol>5?0x40:0x60;
        /* Wave generator frequency is half the pulse generator frequency. */
        f = wave_frequencies[note-1];
        NR33_REG=(uint8_t)f; wave_hi=0x80|(f>>8); if(!HIT_LAG)NR34_REG=wave_hi; break;
    case 3:
        NR41_REG=0; NR42_REG=(vol<<4)|in->decay;
        NR43_REG=((note%8)<<4)|((in->duty&1)<<3)|((note/8)&7);
        NR44_REG=0x80; break;
    }
}
/* Let one-shots ring across steps. A melodic PCM voice owns its slot. */
uint8_t alt_noise(uint8_t lane){return project.song[14+(lane>>1)]&(1<<(lane&1));}
uint8_t mod_note(uint8_t mod){return (mod&63)?mod&63:25;}
uint8_t schedule_hit(uint8_t v){
    uint8_t count=playing_mod>>6;
    uint8_t lag=playing&&v>=3?hat_lag:0;
    if(playing&&(count||lag)){
        uint8_t gap=(duration-lag)/(count+1);
        reloads[v]=gap?gap:1;delays[v]=lag?lag:reloads[v];reps[v]=lag?129+count:count;
    }
    return lag;
}
// The fixed kick never uses rank bits. Old saves have them clear.
// Keep its original sample and all note data intact when routing to NR43.
uint8_t drum_pu(uint8_t k){
    uint8_t m;
    if((k!=4&&k!=1)||rack_preview)return 0;
    PRO_BANK(4);m=MIX->mute[k==4?0:1]>>6;PRO_BANK(3);
    return m==3?0:m;
}
uint8_t is_noise(uint8_t k){
    uint8_t m;
    if(k!=4||rack_preview)return k>=6;
    PRO_BANK(4);m=MIX->mute[k+3]&128;PRO_BANK(3);return m!=0;
}
uint8_t noise_env(uint8_t k){
    uint8_t v;
    if(k!=4)return EX[1280+k-6];
    PRO_BANK(4);v=(MIX->mute[k-1]>>2)|((MIX->mute[k+3]&96)<<1);PRO_BANK(3);return v;
}
uint8_t noise_width(uint8_t k){
    uint8_t v;
    if(k!=4)return alt_noise(k-6)!=0;
    PRO_BANK(4);v=MIX->mute[k-2]&4;PRO_BANK(3);return v!=0;
}
uint8_t noise_code(uint8_t k,uint8_t note){
    static const uint8_t timbre[]={0x28,0x63,0x54,0x16};
    uint8_t env=noise_env(k),freq=k==4?0x75:timbre[rack_voice(k)-6];
    int8_t shift=(freq>>4)+((env>>3)&7);
    if(env&32)shift-=8;
    freq^=(env>>6)^(noise_width(k)?8:0);
    shift+=((25-(int8_t)note)>>2);
    if(shift<0)shift=0;if(shift>13)shift=13;
    return (shift<<4)|(freq&15);
}
void rack_fire(uint8_t kind){
    uint8_t voice=kind?3:2,noisy=is_noise(kind);
    Instrument *in=&project.inst[3];
    uint8_t vol=playing?levels[3+kind]:in->volume;
    if(!playing&&kind&&(drum_piano||page==7)){
        uint8_t a;
        PRO_BANK(4);a=MIX->pat[pattern].velocity[3+kind][cursor];
        pan[3+kind]=(a>>6)==3?0:(a>>6)?(a>>6):(MIX->pan[3+kind]&3);
        PRO_BANK(3);
        vol=(vol*VEL(a)+7)/15;
    }
    if(!vol||(project.muted&(kind?8:4)))return;peaks[3+kind]=peaks[kind?3:2]=vol;
    if(drum_pu(kind)){run(35,64+kind*16+vol);return;}
    if(kind&&playing){
        uint8_t p=source_pat(3),mode=0,r=playing_mod>>6;
        uint8_t fx=p<8?project.chain[p][3]:0;
        pitch_drop[noisy]=r&&p<8&&(project.chain[p][2]&8);
        if(p<8&&r){PRO_BANK(4);mode=MODE(MIX->pat[p].velocity[3+kind][project.chain[p][1]&128?play_step>>1:play_step]);PRO_BANK(3);}
        if(!mode&&fx&136)mode=fx&8?2:3;
        roll_slope[noisy]=mode==2?2:mode==3?-2:0;
        if(mode==2)vol=vol>2*r?vol-2*r:1;
    }
    if(noisy){
        uint8_t decay=noise_env(kind)&7;
        run(22,16+kind);
        if(!decay)decay=kind==4?1:rack_voice(kind)-5;
        route(3,pan[3+kind]);noise_choice_live=kind;
        NR41_REG=0;NR42_REG=(vol<<4)|decay;
        NR43_REG=noise_code(kind,mod_note(playing_mod));if(!schedule_hit(4))NR44_REG=0x80;
        return;
    }
    route(2,pan[3+kind]);
    // Build the new drum gain table with interrupts enabled. The old
    // retrigger must not re-arm this slot while its bank is being changed.
    CRITICAL {reps[voice]=0;pcm_active[voice]=0;}
    borrowed[voice]=1;set_sample(voice,kind);
    pcm_position[voice]=0;pcm_fraction[voice]=0;
    if(voice==3){
        uint8_t div;
        PRO_BANK(1);div=SLICE_DIV;
        if(SLICE_ROW==kind&&div<3)SLICE_KEY=((div+2)<<4)|((mod_note(playing_mod)-25)&((4<<div)-1));
        PRO_BANK(3);
    }
    pcm_stride[voice]=pcm_drum_tuning[voice==3&&SLICE_KEY?24:mod_note(playing_mod)-1];
    pcm_gain[voice]=vol<<4;
    if(kind)run(22,kind);
    CRITICAL {
        if(!bypass_duck&&kind&&playing&&pcm_active[2]&&!borrowed[2]&&pcm_kind[2]==0&&remaining[2]){
            cross_target=4;if(instant_duck)cross_mix=4;
        }else cross_target=cross_mix=0;
        native_ramp=0;
        pcm_active[voice]=!schedule_hit(voice);
    }
    hit_count++;
}
void step_play(void){ run(10,0); }
void transport(void) {
    uint8_t c;
    playing=!playing;EX[0x1f87]=0;
    if(linkmode==4){
        CRITICAL {clockphase=0;if(playing){SB_REG=0;SC_REG=129;}}
    }
    if(linkmode==2){
        for(c=0;c<4;c++)link_note(c,0);
        link_send(playing?125:126);clockphase=0;
    }
    silence(); memset(remaining,0,sizeof(remaining)); phase=0; consumed=transport_time(); play_step=0; cycle_no=0; song_pos=bar=0;EX[0x1e60]=0;
    if(nav==25&&EX[0x1ea3]==2&&EX[0x1eb0]==1&&EX[0x1eb5]&&song_mode&&EX[0x1eb3]<project.length)song_pos=EX[0x1eb3];
    if(song_mode&&nav!=45&&loop_out&&loop_out<=project.length)song_pos=loop_in;
    play_pattern=song_mode?project.song[song_pos]:pattern;
    if(playing) step_play();
    dirty=1;
}
void fresh_project(void){run(11,0);}
void save_project(void){run(11,1);}
uint8_t load_project(void){uint8_t ok=run(11,2);if(ok&&page==4)run(13,8);return ok;}
// Called by multiple switchable banks, so keep this in the fixed area.
uint8_t rack_hidden(uint8_t kind){
    uint8_t h;
    PRO_BANK(4);h=MIX->mute[3+kind]&2;PRO_BANK(3);
    return h;
}
#include "ui_sound.h"
#include "ui_tools.h"
#include "rack.h"
// Pitch IDs start at C=1. Keep the first four indices compatible with v9.
static uint8_t playable(uint8_t pitch){
    static const uint16_t masks[]={4095,0x5ad,0xab5,0x4a9,0x9ad,0x5ab,0x5b3};
    if(guide_off||!scale||scale>6||drum_piano||track>=3)return 1;
    if(track==2&&run(25,216))return 1;
    return (masks[scale] & (1u<<((pitch+11-root)%12)))!=0;
}
static void move_pitch(int8_t direction){
    uint8_t pitch=floor_note+11-row;
    do{
        if((direction>0&&pitch==96)||(direction<0&&pitch==1))return;
        pitch+=direction;
    }while(!playable(pitch));
    if(pitch<floor_note)floor_note=pitch;
    if(pitch>floor_note+11)floor_note=pitch-11;
    row=floor_note+11-pitch;
}
static void advance_transport(void) {
    uint16_t now=transport_time();
    while(consumed!=now||((linkmode==3||linkmode==5)&&linkticks>=6)) {
        if(linkmode==3||linkmode==5){
            consumed=now;if(linkticks<6)break;
            linkticks-=6;phase=step_limit;
        }else ++consumed;
        if(playing) {
            if(linkmode!=3&&linkmode!=5)phase+=((uint16_t)project.bpm*4);
            if(phase>=step_limit) {
                phase-=step_limit;if(live!=1)++play_step;
                if(play_step==16) {
                    ++cycle_no;
                    play_step=0;
                    if(dj_next){
                        EX[0x1e60]=0;
                        if(dj_next>8){song_pos=(dj_next-9)%project.length;song_mode=1;play_pattern=project.song[song_pos];}
                        else{pattern=dj_next-1;song_mode=0;}
                        dj_next=baridx=bar=0;dirty=1;
                    }else if(song_mode) { run(20,4);play_pattern=project.song[song_pos]; }
                    else if(++bar>=bars())bar=0;
                }
                step_play();
            }
        }
    }
}

static uint8_t last_mod_frame;
// These views can spend many timer ticks rasterizing a graph. Schedule
// the envelope and pitch updates by VBlank even while the frame is built.
static uint8_t timed_view(void){
    return nav==25||nav==7||nav==18||nav==31||(nav==6&&mixpage)||(studio&&tab==12)||(!nav&&page==5);
}
// Only at bank-neutral boundaries, with VBK=0. Dirty prevents sequencer
// marker writes while the new frame is incomplete. Keep clock owners and
// screens with step callbacks on their original path.
static void service_display(void) {
    if(!playing||!dirty||linkmode||live||dj_next||nav==27)return;
    // A linked bar may have temporarily replaced the loop base for display.
    if(EX[0x1f88]&&!song_mode&&pattern!=EX[0x1f8a])return;
    // advance_transport samples its own deadline; do not read TIMA twice.
    advance_transport();
    // Keep envelopes and pitch tables moving through long wave previews.
    // Rate-limit by VBlank, not by the number of columns or CPU speed.
    if(timed_view()&&
       (uint8_t)(sys_time-last_mod_frame)>=(_cpu==CGB_TYPE?1:2)){
        last_mod_frame=(uint8_t)sys_time;
        if(env_active)run(12,1);
        run(10,1);
        if(_cpu!=CGB_TYPE)advance_transport();
    }
    // A pending step can come before the next timer interrupt. Bound the
    // wait to one transport tick and give queued input priority.
    if(_cpu!=CGB_TYPE && step_limit-phase<=((uint16_t)project.bpm<<2)){
        uint8_t attempts=40;
        while(transport_time()==consumed&&input_read==input_write&&--attempts);
        advance_transport();
    }
}
// Full-width strips only. All editor maps start at $9800, X=0 and use
// raw tiles. Unlike the generic GBDK copier no horizontal wrap is needed.
// Keep the STAT test immediately before each byte, including attribute writes.
// No DI/EI: PCM, VBlank and the DMG palette split retain priority.
static void draw_rows(const uint8_t *src,uint8_t row,uint8_t count) __sdcccall(0) __naked {
    src;row;count;
    __asm
        ldhl sp,#4
        ld a,(hl+)
        ld b,(hl)
        ; Rotate row 0..17 into tile offset and map page.
        rrca
        rrca
        rrca
        ld e,a
        and #3
        or #0x98
        ld d,a
        ld a,e
        and #0xe0
        ld e,a
        ; Keep the Rack resident at 9800 while Home uses 9c00.
        ld a,(_nav)
        cp #3
        jr nz,00948$
        set 2,d
00948$:
        ldhl sp,#2
        ld a,(hl+)
        ld h,(hl)
        ld l,a
00001$:
        ld c,#5
00002$:
00003$:
        ldh a, (_STAT_REG)
        and #2
        jr nz, 00003$
        ld a,(hl+)
        ld (de),a
        inc e
00004$:
        ldh a, (_STAT_REG)
        and #2
        jr nz, 00004$
        ld a,(hl+)
        ld (de),a
        inc e
00005$:
        ldh a, (_STAT_REG)
        and #2
        jr nz, 00005$
        ld a,(hl+)
        ld (de),a
        inc e
00006$:
        ldh a, (_STAT_REG)
        and #2
        jr nz, 00006$
        ld a,(hl+)
        ld (de),a
        inc e
        dec c
        jr nz,00002$
        ld a,e
        add #12
        ld e,a
        jr nc,00007$
        inc d
00007$:
        dec b
        jr nz,00001$
        ret
    __endasm;
}
void draw(void) {
    uint8_t x,y,v,n,idx,k,valid;
    static const char * const names[]={"CHANNEL RACK","","PLAYLIST","SOUND SETTINGS","PROJECT","DRAW WAVE","NAME SONG","STEP RACK","PATTERN FX","PATTERN BARS"};
    // Menus own the whole screen. Commit their upper half while we have
    // the tile map, before building the fader and the lower help panel.
    uint8_t sent=0,frame;
    extern uint8_t rack_restore,rack_cache_state;
    if(page||studio||nav>3){rack_restore=rack_cache_state=0;}
    else{valid=rack_cache_state==254;run(22,148);if(rack_restore){
        if(rack_restore==3){dirty=0;return;}
        if(rack_restore==2){
            // A different playing clip changes preset and role labels.
            // Reuse the cached shell, ruler, help panel and prepared steps.
            run(30,47);
            for(y=0;y<3;y++){
                text(2,4+y*3,roles[y]);text(10,4+y*3,sound_label(y));
            }
            service_display();run(24,35);
            if(PU_LOCK)run(35,36);
            if(_cpu==CGB_TYPE)run(26,11);
        }
        if(valid){run(37,17);dirty=0;return;}
        goto transfer;
    }}
    if(nav==15)goto paint;if(studio){run(9,1);goto paint;}if(nav){if(nav>=3&&nav!=7)memset(screen,0,360);goto paint;}
    memset(screen,0,sizeof(screen));
    // desktop.header replaces the first three rows of all four editors.
    // Avoid building a second keyboard and tempo display underneath it.
    if(sound_dialog||(page>2&&page!=7)){
        text(0,0,"POCKET DAW");text(15,0,playing?"PLAY":"STOP");
        if(project_dirty)text(12,0,"*");text(0,1,names[page]);
        text(15,1,"P");number(16,1,pattern+1);
        text(0,2,"BPM");tile(4,2,16+project.bpm/100);number(5,2,project.bpm%100);
        text(10,2,song_mode?"SONG":"LOOP");text(16,2,channel_names[track]);
    }
    if(page==0) {
        for(y=0;y<4;++y) {
            if(y==2)service_display();
            if(y==track)text(0,4+y*3,">");
            text(2,4+y*3,roles[y]);text(10,4+y*3,y==3?"STEP RACK":sound_label(y));
            // Follow mode draws the four lanes from their playing patterns
            // in live_rows(). Avoid generating and discarding the editor grid.
            if(!EX[0x1f88]||!playing||TAKEN(y)){
                uint16_t active=0;
                uint8_t *notes=project.notes[pattern][y],*out=screen+103+60u*y;
                if(y>=2)for(k=y==2?0:1;k<(y==2?1:10);k++)active|=project.hits[pattern][k];
                // Advance one hit bit with each cell. The transport runs
                // outside this loop, so its marker can be applied once.
                for(x=0;x<16;++x){
                    out[x]=(*notes++||(active&1))?97:(x&4)?105:96;
                    active>>=1;
                }
                if(playing&&play_step<16&&source_pat(y)==pattern)
                    out[play_step]=out[play_step]==97?99:98;
            }
        }
    } else if(page==1) {
        if(!drum_piano&&project.inst[track].wave==3){text(0,3,"808");text(12,2,"S");number(13,2,project.song[8]+1);}
        text(4,3,"1   2   3   4");
        n=0;k=0;
        for(x=0;x<16;++x) {
            if(drum_piano){
                piano_pitch[x]=(project.hits[pattern][drum_kind]&((uint16_t)1<<x))?mod_note(LANE(pattern,drum_kind)[x]):0;
                continue;
            }
            if(project.notes[pattern][track][x]) { n=project.notes[pattern][track][x]; k=x+project.lengths[pattern][track][x]; }
            piano_pitch[x]=x<k?n:0;
        }
        if(drum_piano)scan_rack();
        else{
            run(35,30);
        }
        // The 12 rows share one backing strip. Build it in the bottom
        // row, copy it before adding notes, then finish that row last.
        // No extra WRAM, and only 16 collision tests instead of 192.
        {
        uint8_t *base=screen+304,*line=screen+84;
        uint16_t bit=1;
        for(x=0;x<16;x++,bit<<=1){
            base[x]=piano_pitch[x]?(x%4?100:106):
                (full&bit)?0:!(x%4)?111:(x&4)?108:109;
        }
        if(drum_piano&&playing&&!nav&&!selecting&&!phrase_place)run(31,21);
        else{
        // Adjacent keys descend by one semitone. Only wrap once per octave.
        if(_cpu!=CGB_TYPE)service_display();
        idx=(floor_note+10)%12;
        for(y=0;y<12;++y) {
            if(y==6&&_cpu!=CGB_TYPE)service_display();
            n=floor_note+11-y;valid=playable(n);
            tile(0,4+y,(idx==1||idx==3||idx==6||idx==8||idx==10)?102:101);
            tile(1,4+y,(uint8_t)("CCDDEFFGGAAB"[idx]-32));
            tile(2,4+y,idx==0?17+(n-1)/12:(idx==1||idx==3||idx==6||idx==8||idx==10)?3:0);tile(3,4+y,y==row?30:0);
            if(valid){
                if(y!=11)memcpy(line,base,16);
                if(y==row&&line[cursor])line[cursor]=98;
            }else if(y==11)memset(line,0,16);
            line+=20;idx=idx?idx-1:11;
        }
        service_display();
        // Existing notes stay visible on scale-locked rows.
        for(x=0;x<16;x++){
            y=floor_note+11-piano_pitch[x];
            if(y>=12)continue;
            if(drum_piano||project.notes[pattern][track][x])v=103;
            else v=(full&((uint16_t)1<<x))?13:107;
            if(x==cursor&&y==row&&v!=107&&playable(piano_pitch[x])){
                v=v==103?104:98;
            }
            tile(4+x,4+y,v);
        }
        }
        }
    } else if(page==2) {
        run(9,2);
    } else if(page==3) {
        text(2,3,track<2?"PULSE OSC":"WAVE OSC");text(2,5,"VOLUME"); number(15,5,project.inst[track].volume);
        text(2,7,"WIDTH"); number(15,7,project.inst[track].duty);
        text(2,9,"DECAY"); number(15,9,project.inst[track].decay);
        text(2,11,"SOUND");text(8,11,sound_label(track));
        text(2,13,(project.muted&(1<<track))?"MUTED":"ACTIVE");
        tile(0,5+row*2,30);

    }
    if(page==9)run(32,9);
    // drum_grid builds both occupancy masks. Editing checks collisions separately.
    if(page==8)draw_fx();if(page==7){service_display();run(15,4);}
    if(page==5)run(32,5);
    // Rack, Piano Roll, Playlist and Drums supply their own context guides.
    if(page<=2||page==7){}
    else if(page==3){text(0,16,PAD_LR ":EDIT B:CHANNELS");text(0,17,PAD_UD ":CONTROL");}
    else if(page==9){text(0,16,PAD_LR ":BAR B:PIANO");text(0,17,"START:PLAY CHAIN");}
    else if(page==8){text(0,16,"A:STEP B:BACK");text(0,17,"B+" PAD_LR ":PAT START:PLAY");}
    else {text(0,16,"A:HEAR B:CHANNELS");text(0,17,"SEL:PIANO A+" PAD_LR ":DRAW");}
    if(page==1){
        for(x=0;x<16;x++)if(phrase_place?(x>=cursor&&x<cursor+phrase_count):(selection_valid&&(drum_piano?3+drum_kind:track)==sel_track&&pattern==sel_pattern&&((x>=sel_start&&x<=sel_end)||(x>=sel_end&&x<=sel_start))))tile(4+x,3,97);
        if(phrase_place||selecting){text(0,16,PAD_LR ":SPAN A:OK B:EXIT");text(0,17,phrase_place?PAD_UD ":PITCH       ":"SELECT PHRASE       ");}
    }
    
    if(drum_piano&&!selecting&&!phrase_place){
        uint8_t m=LANE(pattern,drum_kind)[cursor];
        memset(screen+48,0,12);text(8,2,"ROLL X");tile(14,2,17+(m>>6));
        text(16,2,"NEW");tile(19,2,17+repeat_mode);
        text(0,16,"A:HIT SEL+" PAD_LR ":ROLL  ");text(0,17,"B+A:DEL B:RACK      ");
        if(track==3){
            text(0,16,"SEL+A:DECAY  SEL+" PAD_LR);tile(11,16,16+((EX[1280+rack_row]&7)?EX[1280+rack_row]&7:rack_row+1));
            text(0,17,"B+START:WIDTH B:BACK");tile(13,17,alt_noise(rack_row)?18:17);
        }
    }
    if(sound_dialog||tools_open||confirm_action||page==6){memset(screen+320,0,40);memset(screen+60,0,260);}
    if(page==6)draw_name();if(sound_dialog){draw_sound_dialog();if(sound_dialog==2)text(3,3,roles[track]);else text(3,3,track==2?"BASS OSC":"PULSE OSC");}
    if(tools_open)draw_tools();
    if(confirm_action)draw_confirm();
paint:
    if(!nav){service_display();run(9,4);}
    service_display();
    run(13,1);
    service_display();
    if(playing&&nav==1&&rack_cache_state>=2){
        run(37,16);goto transfer;
    }
    run(16,10);service_display();run(21,1);
    if(tools_open==2)run(35,2);
    if((options&144)==144)run(35,22);else if(_cpu==CGB_TYPE)run(21,30);
    if(IN_EDIT)run(37,3);
    service_display();
transfer:
    // Resume at the next strip after servicing a crossed VBlank. Do not
    // force an extra frame of latency when the whole map fits in one.
    frame=(uint8_t)sys_time;
    for(y=sent;y<18;y+=3){
        draw_rows(screen+20u*y,y,3);
        if(playing&&(_cpu!=CGB_TYPE||frame!=(uint8_t)sys_time)){
            service_display();
            frame=(uint8_t)sys_time;
        }
    }
    if(_cpu==CGB_TYPE) {
        service_display();
        if(rack_restore)goto send_attributes;
        if(!studio&&!nav)run(37,4);
        if(!nav)run(9,5);
        service_display();
        run(13,2);service_display();run(16,11);run(21,2);if(tools_open==2)run(35,3);if((options&144)==144)run(35,23);
        service_display();
send_attributes:
        frame=(uint8_t)sys_time;
        for(y=0;y<18;y+=3){
            VBK_REG=1; draw_rows(attributes+20u*y,y,3); VBK_REG=0;
            if(frame!=(uint8_t)sys_time){
                service_display();
                frame=(uint8_t)sys_time;
            }
        }
    }
    // The final map transfer can cross a sequencer boundary. Check
    // before waiting for VBlank, with VBK restored and dirty still set.
    service_display();
    // Only the BG map bit belongs to Home. Leave window and tile modes intact.
    __asm
        ldh a,(_LCDC_REG)
        res 3,a
        ld b,a
        ld a,(_nav)
        cp #3
        ld a,b
        jr nz,00949$
        set 3,a
00949$:
        ldh (_LCDC_REG),a
    __endasm;
    dirty=0;
}
#include "ui_input.h"
void startup_image(void){
    // Bank 36 holds the title and a mirror of the GBDK graphics helpers.
    disable_interrupts();
    *(volatile uint8_t *)0x2000=36;
    set_bkg_data(0,128,(const uint8_t *)0x4000);
    set_bkg_data(128,128,(const uint8_t *)0x4800);
    set_bkg_tiles(0,0,20,18,(const uint8_t *)0x5000);
    if(_cpu==CGB_TYPE){
        set_bkg_palette(0,8,(const uint16_t *)0x52d0);
        VBK_REG=1;set_bkg_tiles(0,0,20,18,(const uint8_t *)0x5168);VBK_REG=0;
    }else BGP_REG=0x1B;
    *(volatile uint8_t *)0x2000=1;
    enable_interrupts();SHOW_BKG;DISPLAY_ON;
    input_previous=cmd=0;
    do{
        wait_vbl_done();prokeys=joypad();proedges=prokeys&~input_previous;input_previous=prokeys;
        if(proedges)run(13,6);else run(35,41);
    }while(!cmd&&!(prokeys&(J_START|J_A)));
    input_previous=cmd;
    DISPLAY_OFF;
}

void main(void) {
    uint8_t keys, pressed;
    uint16_t now;
    DISPLAY_OFF;startup_image();
    disable_interrupts();read_cache();set_bkg_data(0,128,(uint8_t *)0xB000);enable_interrupts();
    BGP_REG=0xE4;
    if(_cpu==CGB_TYPE) { cpu_fast();set_bkg_palette(0,2,ui_palette);
        {static const uint16_t colors[]={RGB(2,3,5),RGB(7,9,11),RGB(12,15,17),RGB(17,31,10),RGB(2,3,5),RGB(7,9,11),RGB(12,15,17),RGB(13,25,31),RGB(2,3,5),RGB(7,9,11),RGB(12,15,17),RGB(31,21,5),RGB(2,3,5),RGB(7,9,11),RGB(12,15,17),RGB(25,15,31)};
        set_bkg_palette(2,4,colors);}
        {static const uint16_t shade[]={RGB(2,3,5),RGB(4,5,8),RGB(9,12,14),RGB(19,23,26),RGB(2,3,5),RGB(7,9,11),RGB(14,9,7),RGB(31,18,6)};
        set_bkg_palette(6,2,shade);} }
    NR52_REG=0x80; NR50_REG=0x77; NR51_REG=0xFF;
    fresh_project();run(13,3);load_project();message=0;nav=(options&4)?3:0;
    TMA_REG=_cpu==CGB_TYPE?224:192; TIMA_REG=TMA_REG; TAC_REG=0x04;
    add_VBL(sample_input);add_TIM(timer_tick);add_SIO(link_irq);
    // The DAW uses background tiles. Only Pocket Worm needs sprite DMA.
    if(_cpu!=CGB_TYPE){DISABLE_OAM_DMA;LYC_REG=15;STAT_REG=0x40;}
    set_interrupts(VBL_IFLAG|TIM_IFLAG|SIO_IFLAG|(_cpu==CGB_TYPE?0:LCD_IFLAG)); enable_interrupts();
    EDIT_MODE=IN_EDIT=0;cmd=input_previous;run(13,7);if(nav!=15)run(20,7);
    EX[0x1f02]=0;input_read=input_write=0;input_previous=joypad();input_repeat=0;
    draw();SHOW_BKG; DISPLAY_ON;
    consumed=transport_time();
    while(1) {
        // Wake on the timer between VBlanks for a fresh piano attack.
        // Leave repeats, chords, transport and link timing on the frame clock.
        if(page==1&&!nav&&!studio&&!playing&&!linkmode&&!old_keys&&!dirty){
            uint8_t frame=(uint8_t)sys_time;
            while((uint8_t)sys_time==frame&&input_read==input_write){
                __asm
                    halt
                    nop
                __endasm;
                CRITICAL {if(!input_previous&&joypad()==J_A)sample_input();}
            }
        }else if(input_read==input_write&&(!playing||linkmode||(uint16_t)(transport_time()-consumed)<5)){
            // A step can fall between refreshes. Only wake the *sequencer*
            // early, so envelopes, arps and input repeats keep their cadence.
            if(playing&&!linkmode&&!live&&!dj_next){
                uint8_t frame=(uint8_t)sys_time;
                uint16_t left=step_limit-phase,per=(uint16_t)project.bpm*4;
                if(left<=per*9u){
                    uint16_t until=consumed;
                    until++;while(left>per&&per){left-=per;++until;}
                    while((uint8_t)sys_time==frame&&input_read==input_write){
                        int16_t ahead=(int16_t)(until-transport_time());
                        if(ahead<=0){advance_transport();break;}
                        // DMG may have no interrupt before the step. Only
                        // poll the last few milliseconds of a pending beat.
                        if(_cpu!=CGB_TYPE&&ahead<4)continue;
                        __asm
                            halt
                            nop
                        __endasm;
                    }
                }
                if((uint8_t)sys_time!=frame||input_read!=input_write){
                    // The preceding beat wait already woke us.
                }else if(_cpu==CGB_TYPE&&!input_previous&&(nav==6||(studio&&tab==12))){
                    // Poll a new gesture on timer wakeups, no extra repeats.
                    while((uint8_t)sys_time==frame&&input_read==input_write){
                        __asm
                            halt
                            nop
                        __endasm;
                        CRITICAL {if(!input_previous)sample_input();}
                    }
                }else wait_vbl_done();
            }else wait_vbl_done();
        }
        if(linkmode==1||linkmode==3||linkmode==5)run(11,10);
        advance_transport();
        if(env_active)run(12,1);
        if(playing&&(_cpu==CGB_TYPE||!(ticks&4))&&
           (!timed_view()||last_mod_frame!=(uint8_t)sys_time)){
            last_mod_frame=(uint8_t)sys_time;
            run(10,1);
        }
        // Drain after synthesis so an edge received during the tick is
        // handled before starting a potentially expensive chart refresh.
        keys=old_keys;pressed=0;
        CRITICAL {
            // Catch a fresh edge that arrived during synthesis, never repeat a held key.
            if(playing&&!input_previous&&(nav==6||(studio&&tab==12))&&(_cpu==CGB_TYPE||(uint8_t)(LYC_REG-LY_REG)>3))sample_input();
            if(input_read!=input_write){keys=input_keys[input_read];pressed=input_edges[input_read];input_read=(input_read+1)&15;}
        }
        prokeys=keys;proedges=pressed;cmd=0;
        run(18,18);if(cmd)continue;
        if(pressed||keys!=old_keys)run(17,15);
        if(pressed==J_START && keys==J_START && IN_EDIT){run(37,2);cmd=255;}
        else run(13,0);
        if(cmd==1)open_piano();
        else if(cmd==2)open_drums(0);
        else if(cmd==3)open_drums(1);
        else if(!cmd)edit(prokeys,proedges);
        if(pressed||keys!=old_keys)run(17,16);
        if((dirty||!playing) && EDIT_MODE && run(37,1))consumed=transport_time();
        old_keys=keys; now=clock_read();
        // A short tap in PCM FX must play the whole selected window.
        // Leave the last wave block enabled until the audio ISR retires it.
        if(!playing && !(nav==6&&mixpage==2&&pcm_was_active) && !(linkmode==1&&(heldmidi[0]||heldmidi[1]||heldmidi[2]||heldmidi[3])) && !(studio&&tab==12&&(uint16_t)(now-preview_time)<384) && !(pcm_active[0]&&pcm_kind[0]==6) && !keys && (uint16_t)(now-preview_time)>64) silence();
        if(message && (uint16_t)(now-message_time)>512) { message=0; dirty=1; }
        // Coalesce intermediate sequencer redraws during bursts of input.
        // Process each edge (including releases) and keep the playback clock live.
        // Consume queued edges in order before repainting a transient FX
        // page. Repeated A/B otherwise fills the 16-entry queue on DMG.
        if(dirty&&playing&&input_read!=input_write&&
           (nav==7||nav==5||(nav==6&&mixpage==2)))continue;
        if(dirty&&!nav&&input_read!=input_write&&(studio?playing&&tab==12:page<=2||page==7))continue;
        if(dirty){service_display();run(21,27);draw();run(21,28);run(20,8);}else run(20,9);
    }
}
