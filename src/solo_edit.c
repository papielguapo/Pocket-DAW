#pragma bank 37
#include "studio.h"
extern void music_deadline(void);
#include "bass.h"
#include "solo_palette.h"
#define PULSE_ACCESS
#include "smp_save.h"
extern uint8_t scope_kind;
// SRAM bank 3 session scratch. No WRAM allocation or saved song fields.
#define MODE EX[0x1ff4]
#define ACTIVE EX[0x1ff5]
#define RESUME EX[0x1ff6]
#define LOOPING EX[0x1ff7]
#define POS EX[0x1ff8]
#define DUE (*(uint16_t *)(EX+0x1ffa))
#define PANEL (EX+0x1ea0)
static const char * const mode_names[]={"LIVE","AUTO","SOLO"};
static void preferences(uint8_t color){
    static const char * const labels[]={"AUTO PREVIEW","PROFILE","START MENU","GUIDE","THEME","GHOST NOTES","LINK","SOUND EDIT","ABOUT"};
    static const char * const links[]={"OFF","MGB IN","LSDJ OUT","SYNC IN","GB HOST","GB FOLLOW"};
    static const uint8_t order[]={0,1,2,6,3,4,5,8,7};
    uint8_t i,y,pos=order[choice],first=pos>6?pos-6:0;
    if(color){
        memset(attributes+40,0,320);memset(attributes+40,8,20);
        run(32,70);memset(attributes+60,0,20);
        for(i=first;i<first+7;i++){
            y=3+2*(i-first);
            if(i==0||i==2||i==5)memset(attributes+20*y+15,3,3);
            else if(i!=8)memset(attributes+20*y+(i==7?14:10),3,i==7?4:8);
        }
        memset(attributes+20*(3+2*(pos-first))+1,9,18);
        memset(attributes+320,8,40);return;
    }
    memset(screen+40,0,320);text(1,2,"SETTINGS");text(11,2,"SEL:RAM");
    for(i=first;i<first+7;i++){
        y=3+2*(i-first);text(3,y,labels[i]);if(i==pos)tile(1,y,30);
        switch(i){
        case 0:case 2:text(15,y,options&(1<<i)?"ON":"OFF");break;
        case 1:text(11,y,options&2?"STUDIO":"LIVE");break;
        case 3:run(34,24);break;
        case 4:text(10,y,options&64?"DMG":options&32?"CLASSIC":"STUDIO");break;
        case 5:text(15,y,options&8?"OFF":"ON");break;
        case 6:text(10,y,links[linkmode]);break;
        case 7:text(14,y,mode_names[MODE%3]);break;
        default:tile(17,y,30);
        }
    }
    run(32,62+(pos*7+4)/8);
    text(1,16,choice==7?PAD_UD ":ROW   A:ABOUT":choice<3?PAD_UD ":ROW   A:TOGGLE":PAD_UD ":ROW    " PAD_LR ":SET");
    if(choice==4)run(34,21);else text(1,17,"START:PLAY  B:BACK");
}
// 1..3 synth, 4..13 drum row. External transport keeps ownership.
static uint8_t owner(void){
    if(!MODE||linkmode||live||dj_next)return 0;
    if(!nav&&studio&&tab==12&&staff<3)return staff+1;
    if(nav==6&&mixpage==2&&strip&&strip<=4)return strip==4?4+scope_kind:strip;
    if(nav==28)return 4+rack_row+(track==3?6:0);
    if(nav==25&&PANEL[3]==1&&(choice==17||choice==6||choice==18))return choice==17?3:1+PANEL[7];
    if(nav==25&&PANEL[3]==2&&PANEL[16]==4)return 4+PANEL[22];
    if(MODE==2&&nav==6&&mixpage==1&&strip&&strip<=3)return strip;
    return 0;
}
static uint8_t sound_at(uint8_t ch,uint8_t x){
    uint8_t id;
    if(ch<2)return pulse_get(pattern,ch,x);
    if(project.inst[2].wave!=3)return 0;
    PRO_BANK(4);id=EX[2178]&112;PRO_BANK(3);
    if(id!=64)return 0;
    PRO_BANK(2);id=SML_ACTIVE[pattern*8+(x>>1)];PRO_BANK(3);
    return x&1?id>>4:id&15;
}
static void audition(void){
    uint8_t ch=ACTIVE-1,n=0,i;
    uint16_t now=clock_read();
    if((int16_t)(now-DUE)<0)return;
    DUE=now+3840u/(project.bpm?project.bpm:120);
    if(ch<3){
        n=project.notes[pattern][ch][POS];
        if(n&&sound_at(ch,POS)!=sound_at(ch,cursor))n=0;
        if(!n&&!POS){
            for(i=1;i<16&&!project.notes[pattern][ch][i];i++);
            if(i==16)n=ch<2?37:project.inst[2].wave>=3&&project.inst[2].wave<=8?1:25;
        }
    }else{
        uint16_t hits=project.hits[pattern][ch-3];
        n=hits?!!(hits&((uint16_t)1<<POS)):!(POS&3);
    }
    POS=(POS+1)&15;
    if(n){silence();preview_time=now;if(ch<3)trigger(ch,n);else rack_fire(ch-3);}
}
extern uint8_t rack_map[],rack_color[];
// Fixed-size snapshot, 16 bursts of 20 bytes, including page crossings.
static void map_copy(uint8_t *dst,const uint8_t *src) __sdcccall(0) __naked {
    dst;src;
    __asm
        ldhl sp,#2
        ld a,(hl+)
        ld e,a
        ld a,(hl+)
        ld d,a
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        ld b,#16
00911$:
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        dec b
        jr nz,00911$
        ret
    __endasm;
}
// Single-map overlay. Never leave VBK set while servicing the sequencer.
static void panel_span(uint8_t x,uint8_t y,uint8_t width,uint8_t height){
    uint16_t at=20u*y+x;
    set_bkg_tiles(x,y,width,height,screen+at);
    if(_cpu==CGB_TYPE){
        VBK_REG=1;
        set_bkg_tiles(x,y,width,height,attributes+at);
        VBK_REG=0;
    }
}
uint8_t solo_edit(uint8_t op){
    uint8_t target;
    if(op==17){
        extern uint8_t rack_restore;
        // The ruler was cleared at entry. Cover the overlay, help and
        // live indicators. A bar change also invalidates role labels.
        panel_span(0,0,20,1);
        if(rack_restore==2)panel_span(0,2,20,1);
        if(rack_restore==2)panel_span(0,4,20,1);
        else panel_span(9,4,1,1);
        run(1,0);
        panel_span(3,5,16,1);
        panel_span(3,6,14,1);
        run(1,0);
        panel_span(0,7,20,1);
        panel_span(3,8,16,1);
        panel_span(3,9,14,1);
        panel_span(0,10,20,1);
        run(1,0);
        panel_span(3,11,16,1);
        panel_span(3,12,14,1);
        panel_span(0,13,20,1);
        panel_span(3,14,16,1);
        panel_span(0,16,20,2);
        run(1,0);
        return 0;
    }
    if(op==16){
        // Windows from a running, cached Rack has no editor chrome.
        extern uint8_t rack_restore;
        extern volatile uint8_t footer_line;footer_line=111;
        EX[0x1f82]=0;EX[0x1f71]=0;
        if(_cpu==CGB_TYPE){
            run(21,30);run(1,0);run(13,2);
        }
        rack_restore=4;
        return 0;
    }
    if(op==15){if(_cpu==CGB_TYPE){run(18,8);run(13,2);run(21,2);}return 0;}
    if(op==14){
        // Keep the live Rack under Home. The original lives in rack_map.
        static const uint8_t panel[8][14]={
            {13,0,48,47,35,43,37,52,0,36,33,55,0,13}, // - POCKET DAW -
            {0,0,0,35,47,46,52,41,46,53,37,0,0,0}, //    CONTINUE
            {0,0,0,46,37,55,0,51,47,46,39,0,0,0}, //    NEW SONG
            {0,0,0,47,48,37,46,0,51,47,46,39,0,0}, //    OPEN SONG
            {0,0,0,52,37,45,48,44,33,52,37,51,0,0}, //    TEMPLATES
            {0,0,0,51,37,52,52,41,46,39,51,0,0,0}, //    SETTINGS
            {0,0,0,0,0,0,0,0,0,0,0,0,0,0}, //
            {13,13,13,13,13,13,13,13,13,13,13,13,13,13}, // --------------
        };
        uint8_t y;
        // Outside the panel these cells are Rack spacers, never title text.
        if(screen[125]==48&&screen[126]==47){
            for(y=7;y<12;y++)if(screen[20u*y+4]==30)break;
            if(y<12){
                if(y!=7+choice){
                    tile(4,y,0);
                    if(_cpu==CGB_TYPE)memset(attributes+20u*y+3,0,14);
                    set_bkg_tile_xy(4,y,screen[20u*y+4]);
                    if(_cpu==CGB_TYPE){VBK_REG=1;set_bkg_tiles(3,y,14,1,attributes+20u*y+3);VBK_REG=0;}
                    y=7+choice;
                    tile(4,y,30);
                    if(_cpu==CGB_TYPE)memset(attributes+20u*y+3,12,14);
                    set_bkg_tile_xy(4,y,screen[20u*y+4]);
                    if(_cpu==CGB_TYPE){VBK_REG=1;set_bkg_tiles(3,y,14,1,attributes+20u*y+3);VBK_REG=0;}
                }
                return 0;
            }
        }
        // A live step marker exists only in VRAM. Remove it while paused visually.
        set_bkg_tiles(0,3,20,1,screen+60);
        for(y=6;y<=13;y++){
            uint16_t at=20u*y+3;
            uint8_t selected=y==choice+7;
            if(y==7||y==10||y==13)memset(screen+20u*y,0,20);
            memcpy(screen+at,panel[y-6],14);
            if(selected)screen[at+1]=30;
            if(_cpu==CGB_TYPE)memset(attributes+at,y==6||y==13?8:selected?12:0,14);
            if(y==7||y==10||y==13)panel_span(0,y,20,1);
            else panel_span(3,y,14,1);
            if(y==8)run(1,0);
        }
        memset(screen+320,0,40);
        if((options&144)!=144){
            text(1,16,PAD_UD ":CHOOSE  A:OPEN");
            text(0,17,"B:BACK  " PAD_RIGHT ":FIRST BEAT");
            if(_cpu==CGB_TYPE)memset(attributes+320,8,40);
        }
        panel_span(0,16,20,2);
        run(1,0);
        return 0;
    }
    if(op==13){
        // Strip the old position once, while the pinned menu is idle.
        extern uint8_t rack_cache_state;
        uint8_t i,x;
        for(i=0;i<4;i++)if(!TAKEN(i)){
            uint8_t *lane=rack_map+63+60*i;
            for(x=0;x<16;x++){
                if(zone&&i==track&&x==cursor)continue;
                if(lane[x]==99){
                    lane[x]=97;
                    if(i>=2)rack_color[63+60*i+x]=i==2?5:4;
                    break;
                }
                if(lane[x]==98){lane[x]=(x&4)?105:96;break;}
            }
        }
        rack_cache_state=255;
        return 0;
    }
    if(op==11){
        map_copy(rack_map,screen+40);
        if(_cpu==CGB_TYPE)map_copy(rack_color,attributes+40);
        return 0;
    }
    if(op==12){
        run(1,0);
        map_copy(screen+40,rack_map);
        if(_cpu==CGB_TYPE)map_copy(attributes+40,rack_color);
        return 0;
    }
    if(op==10){extern char name_buffer[12];extern uint8_t name_choice;memcpy(name_buffer,project.name,12);name_choice=38;page=6;tools_open=0;dirty=1;return 0;}
    if(op==4){base_palette();return 0;}
    if(op>=7){preferences(op==8);return 0;}
    if(op>=5){MODE=(MODE+(op==5?1:2))%3;dirty=1;return 0;}
    if(op==3){if((options&144)!=144)text(0,17,LOOPING?"SOLO START:STOP B:BK":"SOLO START:LOOP B:BK");return 0;}
    if(op==2){silence();LOOPING^=1;POS=0;DUE=clock_read();dirty=1;return 0;}
    target=owner();if(target>13)target=0;
    if(target!=ACTIVE){
        if(!ACTIVE){RESUME=playing;playing=0;}
        silence();env_active=0;memset(remaining,0,sizeof(remaining));
        ACTIVE=target;LOOPING=0;dirty=1;
        if(!target){playing=RESUME;return 1;}
    }
    if(ACTIVE&&LOOPING)audition();
    return 0;
}
