#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>
#define frequencies ((const uint16_t *)0xB800)
#define wave_frequencies ((const uint16_t *)0xB8C0)
#define pcm_tuning ((const uint16_t *)0xB980)
#define pcm_drum_tuning ((const uint16_t *)0xBA40)
#define EX ((uint8_t *)0xA000)
#define EXTRA 1284
#define EXUNDO (EX+EXTRA)
#define EXREDO (EXUNDO+EXTRA)
#define EXCLIP (EXREDO+EXTRA)
#define LANE(p,k) (EX+160u*(p)+16u*(k))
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
    uint8_t user_wave[16],arrangement[32]; char name[12]; uint16_t hits[8][10],fx[8][3]; uint8_t chain[8][8],mode[8];
} Project;

/* Extra SRAM bank 4: active settings, undo, redo and pattern clipboard. */
typedef struct {
    uint8_t velocity[13][16],automation[4][16];
} Changes;
typedef struct{
    Changes pat[8];
    uint8_t level[13],pan[13],mute[13];
    uint8_t swing,human,scale,root,drive,glide,decay;
    uint8_t adsr[3][5];
    uint8_t mod[3][4],colors[8],names[8][7],masterVol;
    // Optional label trailer fits inside the existing 0x980-byte slot.
    uint8_t labelTag[4];
    char labels[9][9];
    uint16_t pulseSlides[8][2];
    uint8_t motionClock; // two bits per melodic channel, zero = free-running


} Mix;
#define BASE_MIX 2314u
// Read while bank 3 is selected and always restore it after accessing Mix.
#define GET_SLIDES(out,p,t) do { if((t)==2){(out)=project.fx[p][1];}else{PRO_BANK(4);(out)=MIX->pulseSlides[p][t];PRO_BANK(3);} } while(0)
#define SET_SLIDES(p,t,bits) do { if((t)==2){project.fx[p][1]=(bits);}else{PRO_BANK(4);MIX->pulseSlides[p][t]=(bits);PRO_BANK(3);} } while(0)
#define OLD_MIX (BASE_MIX-77)
#define DRUM_LABEL(k) (MIX->labels[(k)-1])

#define MIX ((Mix *)0xA000)
#define PRO_BANK(n) (*(volatile uint8_t*)0x4000=(n))
// Only for display code entered with MIX in SRAM bank 4. The transport
// and its modulator require the live project scratch bank (3).
#define MIX_AUDIO_YIELD() do{if(playing){PRO_BANK(3);run(1,0);PRO_BANK(4);}}while(0)
extern Project project;
extern uint8_t floor_note,page,pattern,track,cursor,row,octave,playing,song_mode,play_pattern,play_step,song_pos;
extern uint8_t tools_open,confirm_action,sound_dialog,dirty,gate_closed,remaining[4],screen[360],attributes[360];
extern uint8_t drum_piano,drum_kind,repeat_mode,playing_mod,save_slot,rack_row,project_dirty,message;
// The scope owns 108 tiles and 144 raw PCM bytes only during render_scope().
// The timer uses pcm_blocks, never this staging buffer. The channel mixer
// and preset editor can therefore reuse its last 48 bytes between renders.
#define SCOPE_BYTES (108u*16u)
#define SCOPE_RAW (wave_plot+SCOPE_BYTES)
#define PLOT_BYTES (SCOPE_BYTES+144u)
#define MIX_STRIPS (SCOPE_RAW+96u)  // 1824..1839, rebuilt on mixer entry
#define PRESET_BUF (MIX_STRIPS+16u) // 1840..1871, above history and XY scratch
extern uint8_t wave_plot[PLOT_BYTES],undo_valid,redo_valid,selection_valid,bar,fx_row,duration,noise_choice_live,hit_count;
extern uint16_t message_time,step_limit;
extern volatile uint8_t borrowed[4],pcm_active[4],pcm_gain[4],pcm_kind[4],reps[5],pulse_wait[2],pulse_action[2],pulse_hi[2],roll_wait,cut_wait,slide_left,slide_voice;
extern volatile uint16_t pcm_stride[4],slide_delta;
extern volatile uint8_t active_wave[3];
extern uint8_t arpnote[3];
// Bank 3, shared by live input and sequencer onsets. Piano zoom owns 0x1f49.
#define BEND_TARGET(i) EX[0x1f45+(i)]
#define BEND_TIME(i) (*(uint16_t*)(EX+0x1f4a+2*(i)))
extern uint8_t studio,tab,selected,focus,staff,prokeys,proedges,proarg,live,gesture,studio_start,levels[13],swing,scale,root,drive,decay,glide,pan[13],slide;
extern volatile uint8_t tape;
void studio_bank(uint8_t op);
void play_bank(void);
uint8_t song_bank(uint8_t op);
uint8_t run(uint8_t bank,uint8_t op);
uint8_t source_pat(uint8_t ch);
uint8_t clip_get(uint8_t ch,uint8_t position);
void channel_off(uint8_t ch);
void trigger(uint8_t ch,uint8_t note);
void rack_fire(uint8_t kind);
void transport(void);
void silence(void);
void event_sound(void);
uint16_t clock_read(void);
void init_arrangement(void);
void remember_change(void);
void mark_changed(void);
void tile(uint8_t x,uint8_t y,uint8_t value);
void text(uint8_t x,uint8_t y,const char *s);
void number(uint8_t x,uint8_t y,uint8_t n);
extern uint8_t undo_was_dirty,redo_was_dirty;

extern uint8_t env_active,peaks[13],osc_note;
extern uint16_t preview_time;
void synth_bank(uint8_t op);

extern uint8_t nav,icon,cmd,field,choice,zone,tool_choice,sound_choice,b_used,genre,brush,bar_cursor,edit_gesture,selecting,phrase_place,old_keys;
extern uint8_t master,solo,strip,mixpage,options,propmode;
extern uint8_t barbase,baridx;
void desktop(uint8_t op);
void console_ui(uint8_t op);
void arrangement(uint8_t op);
void clip_set(uint8_t ch,uint8_t pos,uint8_t pat);
void remember_gesture(void);
void begin_name(void);
void make_trap_preset(void);
void fresh_project(void);
void undo_change(void);
void redo_change(void);
void request_load(void);
void request_save(void);
void copy_pattern(void);
void paste_pattern(uint8_t target);
uint8_t bars(void);
uint8_t part(uint8_t pos);

extern uint8_t mod_page;
void modulate(void);

extern volatile uint8_t linkmode,linkread,linkwrite,linkbuf[32],linkbusy,linklost;
extern uint8_t heldmidi[4],linkticks;
void link_send(uint8_t v);
void link_note(uint8_t c,uint8_t n);
void link_reset(uint8_t mode);
#define SLOTBANK (save_slot<7?0:save_slot-2)
#define SLOTPTR (save_slot<7?(0xA000+(uint16_t)save_slot*1152):0xB300)
#define SLOTCOUNT 17

extern volatile uint8_t dj_next,dj_track,dj_pat,dj_hold;

// Shortcut glyphs in the UI font. Keep PAN values and ordinary words textual.
#define PAD_UD ","
#define PAD_LR "="
#define PAD_LEFT  "\x61"
#define PAD_RIGHT "\x62"
#define PAD_UP    "\x63"
#define PAD_DOWN  "\x64"
