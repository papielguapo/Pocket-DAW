#pragma bank 26
#include "studio.h"
#include "worm_tiles.h"
/* Hidden performance screen. The waveform editor scratch space is free here. */
#define BODY wave_plot
#define USED (wave_plot+256)
#define BOARD 216
// Keep the game state with its board, outside the playback stack.
#define moved (*(uint16_t *)(wave_plot+496))
#define worm_level (wave_plot[499]) // 0 = classic, 1..5 = challenge
#define WALL 149
#define TARGET (10u*worm_level)
#define no_walls wave_plot[481]
#define NEXT_DELAY 640u // 2.5 seconds at the shared 256 Hz clock
#define unlocked wave_plot[478]
#define locked_hint wave_plot[479]
#define level_up wave_plot[480]
#define pace wave_plot[484]
#define sparkle wave_plot[485]
#define lap (*(uint16_t *)(wave_plot+486))
#define lap_tick (*(uint16_t *)(wave_plot+488))
#define personal_best (*(uint16_t *)(wave_plot+490))
#define CLEARED 3
#define WON 4
#define wormlen (wave_plot[500])
#define dir (wave_plot[501])
#define turn (wave_plot[502])
#define food (wave_plot[503])
#define over (wave_plot[504])
#define paused (wave_plot[505])
#define best (wave_plot[506])
#define fruitseed (wave_plot[507])
#define auto_worm (wave_plot[508])
#define beat (wave_plot[509])
#define queued (wave_plot[510])
static const uint8_t worm_art[]={
    0,0,0,0,0,0,0,0,0xff,0xff,0,0,0,0,0,0,
    8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
    0,0,0,0,0,0,0,0,15,15,8,8,8,8,8,8,
    0,0,0,0,0,0,0,0,248,248,8,8,8,8,8,8,
    8,8,8,8,8,8,8,8,15,15,0,0,0,0,0,0,
    8,8,8,8,8,8,8,8,248,248,0,0,0,0,0,0,
    0,0,60,126,255,255,255,255,255,255,126,255,0,126,0,0,
    12,12,24,24,102,102,223,255,191,255,126,255,60,126,0,60,
    60,60,126,126,255,255,255,255,255,255,126,255,60,126,0,60,
    102,102,255,255,153,153,0,24,126,126,126,126,60,126,0,60,
    102,102,51,51,51,51,102,126,126,126,126,126,60,126,0,60,
    0,0,153,153,255,255,102,126,126,126,126,126,60,126,0,60,
    24,60,124,126,124,126,124,126,124,126,124,126,56,126,24,60,
    0,0,7,7,31,31,127,127,127,127,0,31,0,7,0,0,
    0,0,24,24,24,24,60,60,60,60,0,126,0,126,0,126,
    0,0,224,224,248,248,254,254,254,254,0,248,0,224,0,0,
    126,126,126,126,126,126,60,60,60,60,0,24,0,24,0,0,
    0,0,31,31,63,63,127,127,127,127,127,127,0,127,0,126,
    126,126,127,127,127,127,127,127,127,127,63,63,0,31,0,0,
    0,0,248,248,252,252,254,254,254,254,254,254,0,254,0,126,
    126,126,254,254,254,254,254,254,254,254,252,252,0,248,0,0,
    // 149: inset square with a bright lip, distinct from round fruit.
    0,126,0,255,126,129,126,129,126,129,126,129,255,0,126,0,
    // Crown fruit and its two twinkling companions.
    16,16,56,56,146,146,214,254,254,254,124,124,0,124,56,56,
    0,0,8,8,8,8,62,62,8,8,8,8,0,0,0,0,
    8,8,73,73,28,28,255,255,28,28,73,73,8,8,0,0
};

static const char * const titles[]={"LINES","GATES","BEATS","CROSS","MAZE"};
// SRAM bank 2 ends with six independent 64-byte records, immediately
// after the last sample undo page (1E40..1E7F). The editor and the
// leaderboards never run together. Store no names in songs or templates.
#define RANK_SAVE (EX+0x1e80u+(uint16_t)worm_level*64u)
#define rank_view wave_plot[472]
#define new_row wave_plot[473]
#define name_pos wave_plot[474]
#define rank_focus wave_plot[475]
#define moves (*(uint16_t *)(wave_plot+476))
#define rank_data (wave_plot+512)
#define slot_at(i) (rank_data+4+12*(i))
#define nick (wave_plot+576)
#define typed (wave_plot+588)
#define named wave_plot[600]
static const char alphabet[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
static const char guest[]="PLAYER      ";
static const char legacy[]="LEGACY      ";
static uint16_t rank_sum(void){
    uint8_t i;
    uint16_t s=0x5752u+worm_level;
    for(i=4;i<64;i++)s=((s<<1)|(s>>15))^rank_data[i];
    // Separate the 10/20/30/40/50 rules from old 11-fruit records.
    return rank_data[1]==32+worm_level?s^0x524du:s;
}
// Four six-bit characters per triplet. Keep unused glyphs blank.
static void pack_name(uint8_t *dst,const char *src){
    uint8_t i,k,a[4];
    for(i=0;i<3;i++){
        for(k=0;k<4;k++)a[k]=*src++-32;
        *dst++=a[0]|(a[1]<<6);
        *dst++=(a[1]>>2)|(a[2]<<4);
        *dst++=(a[2]>>4)|(a[3]<<2);
    }
}
static void unpack_name(uint8_t *p,uint8_t *out){
    uint8_t i;
    for(i=0;i<3;i++,p+=3){
        *out++=p[0]&63;*out++=(p[0]>>6)|((p[1]&15)<<2);
        *out++=(p[1]>>4)|((p[2]&3)<<4);*out++=p[2]>>2;
    }
}
static void load_ranks(void){
    uint16_t s;
    PRO_BANK(2);memcpy(rank_data,RANK_SAVE,64);PRO_BANK(3);
    s=rank_sum();
    if(rank_data[0]=='W'&&(rank_data[1]==16+worm_level||(worm_level&&rank_data[1]==32+worm_level))&&
       rank_data[2]==(uint8_t)s&&rank_data[3]==s>>8)return;
    memset(rank_data,0,64);
    if(!worm_level&&best){
        rank_data[4]=best;rank_data[5]=rank_data[6]=255;
        pack_name(rank_data+7,legacy);
    }
}
// The best validated run is also the unlock record. No extra save flag.
static void read_progress(void){
    for(worm_level=1;worm_level<5;worm_level++){
        load_ranks();
        if(rank_data[4]<TARGET&&!(rank_data[1]==16+worm_level&&rank_data[4]>=11))break;
    }
    unlocked=worm_level;worm_level=0;
}
static void save_ranks(void){
    uint16_t s;
    uint8_t *d=RANK_SAVE;
    // Keep an earned legacy unlock through renames and shorter new runs.
    // Reaching eleven on a previously locked board no longer unlocks it.
    rank_data[1]=(!worm_level||(worm_level<unlocked&&rank_data[1]==16+worm_level&&rank_data[4]>=11)?16:32)+worm_level;
    s=rank_sum();rank_data[2]=s;rank_data[3]=s>>8;
    PRO_BANK(2);*d=0;memcpy(d+1,rank_data+1,63);*d='W';PRO_BANK(3);
}
static uint16_t move_count(const uint8_t *p){
    return p[1]|((uint16_t)p[2]<<8);
}
static void record_run(void){
    uint8_t i,j,points=wormlen-4,*p;
    if(auto_worm||!points||new_row<5)return;
    for(i=0;i<5;i++){
        p=slot_at(i);
        if(points>*p||(points==*p&&moves<move_count(p))){
            for(j=4;j>i;j--)memcpy(slot_at(j),slot_at(j-1),12);
            *p=points;p[1]=moves;p[2]=moves>>8;
            pack_name(p+3,named?(const char *)nick:guest);
            new_row=rank_focus=i;
            save_ranks();rank_view=3;run(33,11);return;
        }
    }
}
// Every eighth fruit is worth two points. Keep the saved counts raw:
// legacy records, map goals and unlocks all count actual fruit.
static uint8_t points_for(uint8_t fruits){
    return fruits+(fruits>>3);
}
static uint8_t golden(void){
    return !auto_worm&&(wormlen&7)==3;
}
static void rank_input(uint8_t e){
    uint8_t i,k;
    if(!e)return;
    dirty=1;
    if(e&J_B){--rank_view;b_used=1;return;}
    if(rank_view==1){
        if(e&J_UP)rank_focus=rank_focus?rank_focus-1:4;
        if(e&J_DOWN)rank_focus=rank_focus==4?0:rank_focus+1;
        if(e&J_A){
            if(new_row<5)rank_focus=new_row;
            rank_view=2;name_pos=0;
            if(named)memcpy(typed,nick,12);else memset(typed,' ',12);
        }
        return;
    }
    if(e&J_LEFT)name_pos=name_pos?name_pos-1:11;
    if(e&J_RIGHT)name_pos=name_pos==11?0:name_pos+1;
    if(e&(J_UP|J_DOWN)){
        for(k=0;k<sizeof(alphabet)-1&&(uint8_t)alphabet[k]!=typed[name_pos];k++);
        if(e&J_UP)k=k>=sizeof(alphabet)-2?0:k+1;
        else k=k?k-1:sizeof(alphabet)-2;
        typed[name_pos]=alphabet[k];
    }
    if(e&J_A){
        for(i=0;i<12&&typed[i]==' ';i++);
        if(i==12)return;
        memcpy(nick,typed,12);named=1;
        if(new_row<5){pack_name(slot_at(new_row)+3,(const char*)nick);save_ranks();}
        rank_view=1;
    }
}
static void show_time(uint8_t x,uint8_t y,uint16_t ticks){
    uint16_t secs=ticks>>4;
    if(!ticks){text(x,y,"--:--");return;}
    number(x,y,secs/60);tile(x+2,y,26);number(x+3,y,secs%60);
}
static void rank_draw(uint8_t op){
    uint8_t i,y,*p;
    uint16_t m;
    HIDE_SPRITES;
    if(op!=1){
        memset(attributes,0,360);memset(attributes,9,20);
        memset(attributes+40,3,20);memset(attributes+320,8,40);
        if(rank_view==2){
            memset(attributes+83,3,12);memset(attributes+163,8,14);
            attributes[164+name_pos]=9;attributes[184+name_pos]=1;
        }else{
            for(i=0;i<5;i++){
                y=4+i*2;
                attributes[20*y+1]=i==0?1:3;
                memset(attributes+20*y+16,2,3);
                if(i==rank_focus)memset(attributes+20*y,9,20);
            }
            memset(attributes+263,1,14);memset(attributes+280,3,20);
            memset(attributes+300,2,20);
        }
        return;
    }
    memset(screen,0,360);text(1,0,"POCKET WORM");text(14,0,"TOP 5");
    if(rank_view==2){
        text(3,4,"PLAYER NAME");
        if(new_row<5){text(4,6,"RANK");number(9,6,new_row+1);}
        else text(4,6,"NEXT SCORES");
        for(i=0;i<12;i++)tile(4+i,8,typed[i]-32);
        tile(4+name_pos,9,13);
        text(4,11,"LETTER");number(11,11,name_pos+1);text(13,11,"/12");
        text(0,16,PAD_UD ":LETTER " PAD_LR ":MOVE");
        text(0,17,"A:SAVE      B:CANCEL");
        return;
    }
    if(worm_level){
        text(0,1,"RUN");show_time(4,1,lap);text(10,1,"BEST");show_time(15,1,personal_best);
    }
    text(1,2,"#");text(3,2,worm_level?titles[worm_level-1]:"CLASSIC");text(16,2,"FOOD");
    for(i=0;i<5;i++){
        y=4+i*2;p=slot_at(i);tile(1,y,17+i);
        if(i==rank_focus)tile(0,y,30);
        if(*p){
            unpack_name(p+3,screen+20u*y+3);
            tile(16,y,16+*p/100);number(17,y,*p%100);
        }else{text(3,y,"---");text(16,y,"---");}
    }
    p=slot_at(rank_focus);m=move_count(p);
    tile(3,13,150);text(5,13,"GOLD  2 PTS");
    i=points_for(*p);
    text(0,14,"PTS");tile(4,14,16+i/100);number(5,14,i%100);
    text(8,14,"MOVES");
    if(!*p||m==65535u)text(14,14,"-----");
    else for(i=18;i>=14;--i){tile(i,14,16+m%10);m/=10;}
    text(0,16,PAD_UD ":RANK");text(10,16,"A:MY NAME");
    text(0,17,playing?"START:STOP    B:BACK":"START:PLAY    B:BACK");
}
// The manual boards have a free outer ring and two clear center rows.
// Generate within separated strips. Every strip has a way back to that
// ring even when doors and edge wrapping are disabled.
#define map_state (*(uint16_t *)(wave_plot+482))
static uint8_t random_tile(void){
    uint16_t s=map_state;
    s^=s<<7;s^=s>>9;s^=s<<8;
    map_state=s;
    return (uint8_t)s;
}
static void wall_run(uint8_t x,uint8_t y,uint8_t n,uint8_t stride){
    uint8_t i=x+18*y;
    while(n--){USED[i]=WALL;i+=stride;}
}
static void walls(void){
    uint8_t half,i,x,y,v,n,gap;
    for(half=0;half<2;half++){
        y=half?7:1;
        switch(worm_level){
        case 1: // Lines: two offset horizontal bars.
            v=random_tile();
            wall_run(2+(v&7),y+1+((v>>3)&1),5+((v>>4)&3),1);
            break;
        case 2: // Gates: the center gap changes independently on each side.
            for(i=0;i<2;i++){
                v=random_tile();x=3+i*8+(v&3);
                n=3+((v>>2)&1);wall_run(x,y+(half?4-n:0),n,18);
            }
            break;
        case 3: // Beats: a pair of irregular four-bar level meters.
            for(i=0;i<4;i++){
                v=random_tile();x=2+i*4+(v&1);
                n=1+((v>>1)&3);
                wall_run(x,y+((v&8)?4-n:0),n,18);
            }
            break;
        case 4: // Cross: leave at least one free column between the arms.
            for(i=0;i<2;i++){
                v=random_tile();x=4+i*8+(v&1);n=1+((v>>1)&1);
                wall_run(x-n,y+1+((v>>2)&1),2*n+1,1);
                wall_run(x,y,4,18);
            }
            break;
        default: // Maze: alternate the opening in each of four baffles.
            for(i=0;i<2;i++){
                v=random_tile();gap=2+((v>>2)&1);
                x=4+(v&3)+((i^half)?5:0);
                n=y+2*i+1-half;
                wall_run(2,n,x-2,1);
                wall_run(x+gap,n,16-x-gap,1);
            }
            break;
        }
    }
}
static void scatter(void){
    uint8_t i,first;
    fruitseed=fruitseed*73+19;
    first=i=fruitseed%BOARD;
    while(USED[i]){if(++i==BOARD)i=0;if(i==first){over=2;return;}}
    food=i;
}
static void worm_palette(uint8_t on){
    static const uint16_t normal[]={RGB(2,3,5),RGB(4,6,9),RGB(8,12,16),RGB(20,25,29)};
    static const uint16_t cream[]={RGB(2,3,5),RGB(11,8,5),RGB(26,22,16),RGB(31,29,23)};
    static const uint16_t gold[]={RGB(2,3,5),RGB(15,7,1),RGB(31,16,1),RGB(31,28,4)};
    if(_cpu==CGB_TYPE){
        set_bkg_palette(6,1,on?cream:normal);
        if(on)set_bkg_palette(1,1,gold);
    }
}
// Two overlapping 8px sprites let the eyes extend beyond one board cell.
static const uint8_t eyes[]={60,0,66,60,129,126,141,126,141,126,129,126,66,60,60,0,60,0,66,60,129,126,129,126,153,126,153,126,66,60,60,0,60,0,66,60,129,126,177,126,177,126,129,126,66,60,60,0,60,0,66,60,153,126,153,126,129,126,129,126,66,60,60,0};
static void look(void){
    uint8_t x=16+(BODY[0]%18)*8,y=36+(BODY[0]/18)*8;
    set_sprite_tile(0,160+dir);set_sprite_tile(1,160+dir);
    move_sprite(0,x-3,y);move_sprite(1,x+3,y);
}
// Five independent 4-byte records in the bank 2 gap after SML1.
// Active play only, in 1/16 s. A torn write fails the map-specific check.
static void map_time(uint8_t save){
    uint8_t *p=EX+0x1aa4u+4u*(worm_level-1);
    uint16_t check=0xc75au+worm_level;
    if(!worm_level)return;
    PRO_BANK(2);
    if(save){
        personal_best=lap;
        check^=lap;
        p[0]=0;p[1]=0;p[2]=check;p[3]=check>>8;p[1]=lap>>8;p[0]=lap;
    }else{
        personal_best=p[0]|((uint16_t)p[1]<<8);
        if((personal_best^check)!=(p[2]|((uint16_t)p[3]<<8)))personal_best=0;
    }
    PRO_BANK(3);
}
static void restart(void){
    worm_palette(1);queued=255;set_bkg_data(128,sizeof(worm_art)/16,worm_art);if(_cpu!=CGB_TYPE){worm_tiles(134,1,worm_art+96);worm_tiles(136,13,worm_art+128);}
    uint8_t i;
    memset(USED,0,BOARD);wormlen=4;dir=turn=over=paused=0;
    if(worm_level)walls();
    for(i=0;i<4;i++){BODY[i]=114-i;USED[BODY[i]]=134;}
    {
        static const uint16_t eye_palette[]={0,RGB(9,6,4),RGB(31,30,25),RGB(1,1,1)};
        if(_cpu==CGB_TYPE)set_sprite_palette(0,1,eye_palette);
        else OBP0_REG=0xCC;
        set_sprite_data(160,4,eyes);set_sprite_prop(0,0);set_sprite_prop(1,0);
        look();SHOW_SPRITES;
    }
    USED[BODY[3]]=141;food=117;fruitseed=clock_read();dirty=1;moved=clock_read();
    PRO_BANK(15);best=EX[512]==83&&EX[513]<=212?EX[513]:0;PRO_BANK(3);
    wave_plot[493]=0;moves=0;rank_view=rank_focus=level_up=locked_hint=0;new_row=5;load_ranks();
    lap=0;map_time(0);lap_tick=moved;
}
static uint8_t celltile(uint8_t i){
    if(i==BODY[0])return 136;
    if(USED[i])return USED[i];
    if(i==food)return golden()?150:135;
    return 0;
}
static uint8_t cellcolor(uint8_t i){
    static const uint8_t channel_color[]={2,3,5,4};
    if(i==BODY[0])return 6;
    if(USED[i])return USED[i]==WALL?0:6;
    return i==food?(golden()?1:channel_color[wormlen&3]):0;
}
static void dot(uint8_t i){
    uint8_t x=1+i%18,y=3+i/18;
    set_bkg_tile_xy(x,y,celltile(i));
    if(_cpu==CGB_TYPE){VBK_REG=1;set_bkg_tile_xy(x,y,cellcolor(i));VBK_REG=0;}
}
static void score(uint8_t x,uint8_t v){
    tile(x,1,16+v/100);number(x+1,1,v%100);
}
// The same predicate drives the edge art and both directions of travel.
static uint8_t portal(uint8_t y){
    if(worm_level==4)return y==5||y==6;
    return worm_level==5&&(y<2||y>=10);
}
static void fruit_draw(uint8_t op){
    uint8_t i,y,hint=BODY[0]<108?13:4;
    uint8_t open=no_walls&&!auto_worm,gates=!open&&worm_level>=4;
    if(rank_view>=3){run(33,11+op);return;}
    if(rank_view){rank_draw(op);return;}
    if(op==1){
        SHOW_SPRITES;
        memset(screen,0,360);text(4,0,"POCKET WORM");
        if(worm_level){
            memset(screen,0,20);
            text(1,0,locked_hint?"LOCKED":paused?"PAUSED":over==CLEARED?"LEVEL CLEAR":over==WON?"ALL CLEAR":"POCKET WORM");
            text(13,0,"LV");tile(16,0,16+worm_level);text(17,0,"/5");
            text(1,1,titles[worm_level-1]);text(7,1,"PT");number(10,1,points_for(wormlen-4));number(14,1,wormlen-4);tile(16,1,15);number(17,1,TARGET);
        }else{
            text(0,1,"SCORE");score(6,auto_worm?wormlen-4:points_for(wormlen-4));text(11,1,"BEST");score(16,points_for(best));
        }
        // A missing piece of wall is the entrance. Leave every border
        // cell empty in No Walls, including the four corner tiles.
        if(!open){
            memset(screen+40,128,20);memset(screen+300,128,20);
            tile(0,2,130);tile(19,2,131);tile(0,15,132);tile(19,15,133);
            for(y=3;y<15;y++)if(!portal(y-3)){tile(0,y,129);tile(19,y,129);}
        }
        for(y=3,i=0;y<15;y++){
            uint8_t *dst=screen+20u*y+1,x;
            for(x=0;x<18;x++)*dst++=celltile(i++);
            if(playing&&!(y&3))run(1,0);
        }
        if((paused&&!worm_level)||over==1||over==2){text(4,BODY[0]>=90&&BODY[0]<126?10:8,paused?"   PAUSED   ":over==2?"  PERFECT!  ":"  GAME OVER ");}
        if(locked_hint||over>=CLEARED){
            uint8_t *line=screen+20u*hint+2;
            memset(line,0,16);
            if(over==WON){
                for(i=0;i<3;i++)memset(line-21+20*i,0,18);
                text(3,hint,"ALL MAPS CLEAR");
            }
            else if(over==CLEARED){
                text(3,hint,titles[worm_level]);text(9,hint,level_up?"UNLOCKED":"UP NEXT");
            }else{
                number(2,hint,TARGET);text(5,hint,"FRUIT");tile(11,hint,30);
                text(13,hint,titles[worm_level]);
            }
        }
        if(!auto_worm&&(paused||over)){
            memset(screen+300,0,20);
            if(over>=CLEARED){
                text(1,15,"RUN");show_time(5,15,lap);text(11,15,"PB");show_time(14,15,personal_best);
            }else text(6,15,PAD_UP ":TOP 5");
        }
        text(0,17,auto_worm?"SEL:PLAY":over==WON?"A:AGAIN":over==CLEARED?"A:NEXT":over?"A:RETRY":paused?"A:GO":"A:PAUSE");
        text(14,17,"B:MENU");text(4,16,playing?"START:STOP":"START:PLAY");
        if(over>=CLEARED)text(15,16,PAD_UP "TOP5");
    }else{
        memset(attributes,0,360);memset(attributes,9,20);memset(attributes+20,0,20);
        for(y=3,i=0;y<15;y++){
            uint8_t *dst=attributes+20u*y+1,x;
            for(x=0;x<18;x++)*dst++=cellcolor(i++);
            if(playing&&!(y&3))run(1,0);
        }
        if((paused&&!worm_level)||over==1||over==2)memset(attributes+(BODY[0]>=90&&BODY[0]<126?204:164),9,12);
        if(!auto_worm&&(paused||over)){
            memset(attributes+44,3,12);
            memset(attributes+301,3,18);
        }
        if(over==WON){
            for(i=0;i<3;i++)memset(attributes+20u*(hint-1+i)+1,1,18);
            memset(attributes+20u*hint+3,10,14);
        }else if(locked_hint||over>=CLEARED)memset(attributes+20u*hint+2,locked_hint?9:10,16);
        memset(attributes+320,8,40);
    }
}
// Direction from one segment to its neighbor, including a wrapped seam.
static uint8_t towards(uint8_t a,uint8_t b){
    uint8_t delta=b-a;
    if(delta==1||delta==239)return 0;
    if(delta==18||delta==58)return 1;
    if(delta==255||delta==17)return 2;
    return 3;
}
static void menu_anim(uint8_t op);
static void fruit_update(void){
    uint8_t e=proedges,h=BODY[0],tail=BODY[wormlen-1],dest=h,d=turn,i,ate;
    uint16_t now=clock_read();
    if(worm_level){
        if(!paused&&!over&&!rank_view){
            uint16_t diff=now-lap_tick;
            lap_tick=now-(diff&15);
            diff>>=4;
            lap=lap+diff<lap?65535u:lap+diff;
        }else lap_tick=now;
    }
    if(e&J_START){
        transport();dirty=1;
        if(rank_view||paused||over||auto_worm)return;
        // A transport toggle must not swallow a simultaneous turn.
        e&=15;
    }
    if(rank_view==5){
        if(!e){menu_anim(0);return;}
        dirty=1;
        if((e&J_B)||((e&J_A)&&wave_plot[492]==3)){
            HIDE_SPRITES;
            if(_cpu!=CGB_TYPE){DISABLE_OAM_DMA;}
            worm_palette(0);nav=wave_plot[511];b_used=1;return;
        }
        if(e&(J_UP|J_DOWN))wave_plot[492]=(wave_plot[492]+(e&J_UP?3:1))&3;
        if(e&J_A){
            if(wave_plot[492]==1){load_ranks();rank_view=1;wave_plot[493]=1;rank_focus=0;}
            else if(wave_plot[492]==2){rank_view=4;wave_plot[492]=0;}
            else {restart();beat=play_step;}
        }
        return;
    }
    if(rank_view>=3){
        moved=now;
        if(rank_view==3&&(e&J_A)){rank_view=1;rank_input(J_A);}
        else run(33,14);
        return;
    }
    if(rank_view){
        if(rank_view==1&&wave_plot[493]&&(e&J_B)){rank_view=5;wave_plot[493]=0;dirty=b_used=1;return;}
        rank_input(e);
        moved=now;return;
    }
    if(e&J_B){
        auto_worm=0;rank_view=5;wave_plot[492]=0;dirty=b_used=1;run(33,11);return;
    }
    if(!auto_worm&&(paused||over)&&(e&J_UP)){rank_view=dirty=1;return;}
    if(e&J_SELECT){
        auto_worm^=1;worm_level=0;restart();beat=play_step;return;
    }

    if(over==CLEARED&&((e&J_A)||(uint16_t)(now-moved)>=NEXT_DELAY)){
        ++worm_level;restart();return;
    }
    if(e&J_A){
        locked_hint=0;
        if(over==WON){worm_level=1;restart();paused=1;return;}
        if(over)restart();else{
            paused^=1;dirty=1;moved=now;beat=play_step;
            turn=dir;queued=255;
        }
        return;
    }
    if(over==WON&&sparkle!=(uint8_t)(now>>5)){
        // Only the sparkles change. Never request a full redraw for the celebration.
        uint8_t row=h<108?13:4;
        sparkle=now>>5;
        for(i=0;i<6;i++){
            static const uint8_t twinkle[]={0,151,152,151};
            uint8_t star=twinkle[(sparkle+i)&3];
            set_bkg_tile_xy(2+i*3,row-1,star);
            set_bkg_tile_xy(17-i*3,row+1,star);
        }
    }
    if(over||paused)return;
    if(auto_worm){
        uint8_t x=h%18,y=h/18;
        if(!playing||beat==play_step)return;
        beat=play_step;moved=now;
        // A closed path covers every cell, reserving column zero for the return.
        if(x==0)d=y?3:0;
        else if(y&1)d=x>1||y==11?2:1;
        else d=x==17?1:0;
        dir=turn=d;
    }else{
        uint8_t period;
        uint16_t elapsed=now-moved;
        if(worm_level){
            // Longer boards need room for precise turns. Taper from one
            // tick per fruit to one per two, then one per four.
            i=wormlen-4;
            if(i>8)i=8+((i-8)>>1);
            if(i>16)i=16+((i-16)>>1);
            period=60-worm_level*2-i;
        }else period=wormlen<24?68-wormlen*2:20;
        if(!pace)period+=period>>2;
        else if(pace==2)period-=period>>2;
        // Preserve the first two turns in order. A diagonal press only
        // contributes its perpendicular edge. When both slots are full,
        // defer a new edge until this move has freed one.
        if(queued>=4){
            e&=(turn&1)?(J_LEFT|J_RIGHT):(J_UP|J_DOWN);
            if(e){
                d=(e&J_UP)?3:(e&J_LEFT)?2:(e&J_DOWN)?1:0;
                if(dir==turn)turn=d;else queued=d;
            }
            e=0;
        }
        if(elapsed<period)return;
        // Carry the fraction of a frame past the nominal deadline. After
        // a stall, rebase to now instead of rushing through missed cells.
        elapsed-=period;
        moved=elapsed>(period>>1)?now:now-elapsed;
        dir=turn;
        if(queued<4){
            turn=queued;queued=255;
            e&=(turn&1)?(J_LEFT|J_RIGHT):(J_UP|J_DOWN);
            if(e)queued=(e&J_UP)?3:(e&J_LEFT)?2:(e&J_DOWN)?1:0;
        }
    }
    if(dir==0||dir==2){
        if(h%18==(dir?0:17)){
            if(no_walls||portal(h/18))dest=dir?h+17:h-17;
            else over=1;
        }else dest=dir?h-1:h+1;
    }else if(dir==1){
        if(h<198)dest+=18;else if(no_walls)dest-=198;else over=1;
    }else{
        if(h>=18)dest-=18;else if(no_walls)dest+=198;else over=1;
    }
    if(over||(USED[dest]&&dest!=tail)){over=dirty=1;record_run();return;}
    if(moves<65534u)++moves;
    ate=dest==food;
    if(ate)wormlen++;else USED[tail]=0;
    // Overlapping ranges need a backwards copy. Keep the existing
    // head-first layout without relying on a banked memmove helper.
    {
        uint8_t *segment;
        i=wormlen-1;segment=BODY+i;
        do{*segment=segment[-1];--segment;}while(--i);
    }
    BODY[0]=dest;USED[dest]=1;
    // The old head becomes a bend or a straight segment.
    i=towards(h,BODY[2]);
    if((dir&1)==(i&1))USED[h]=(dir&1)?140:134;
    else USED[h]=145+((dir==0||i==0)?0:2)+((dir==1||i==1)?0:1);
    i=BODY[wormlen-1];
    USED[i]=141+towards(i,BODY[wormlen-2]);
    dot(i);
    if(ate){
        if(worm_level&&wormlen-4>=TARGET){
            if(worm_level==unlocked&&unlocked<5){++unlocked;level_up=1;}
            if(lap&&lap<65535u&&(!personal_best||lap<personal_best))map_time(1);
            moved=now;food=255;over=worm_level==5?WON:CLEARED;dirty=1;look();record_run();return;
        }
        if(!auto_worm&&!worm_level&&wormlen-4>best){best=wormlen-4;PRO_BANK(15);EX[512]=83;EX[513]=best;PRO_BANK(3);}
        scatter();if(over){if(auto_worm)restart();else record_run();dirty=1;return;}
        if(worm_level){
            number(10,1,points_for(wormlen-4));number(14,1,wormlen-4);
            set_bkg_tiles(10,1,6,1,screen+30);
        }
        else{
            score(6,auto_worm?wormlen-4:points_for(wormlen-4));score(16,points_for(best));set_bkg_tiles(6,1,3,1,screen+26);set_bkg_tiles(16,1,3,1,screen+36);
        }
        dot(food);
    }else dot(tail);
    dot(h);dot(dest);look();
}

#include "pulse_roles.h"
// About mascot, 8 x 4 tiles. Loaded in place of the game tiles.

static const uint8_t closed_eyes[]={
0,0,14,0,63,14,127,63,255,127,255,127,255,255,255,206,
0,0,1,0,135,1,207,135,255,207,255,207,255,223,255,89,
0,0,192,0,240,192,248,240,252,248,252,248,254,252,254,204,
255,241,255,127,255,127,127,63,63,14,31,1,31,15,31,15,
255,222,255,207,255,207,255,183,255,121,255,254,255,255,255,255,
254,60,252,248,252,248,248,240,240,192,192,0,64,128,64,128
};
static uint16_t eye_frame;
static uint8_t shut;
static uint16_t about_tick;
static uint8_t credit_row;
static const char * const credits[]={
    "CREATED BY","PAPIELGUAPO","","CODE / DESIGN","PAPIELGUAPO","OPENAI CODEX","",
    "BUILT WITH","GBDK / SDCC","","SPECIAL THANKS","TO THE CHIPTUNE","COMMUNITY","",
    "THANKS FOR PLAYING","", "", ""
};
#define CREDIT_COUNT (sizeof(credits)/sizeof(credits[0]))
static void about(uint8_t op){
    uint8_t i,j;
    if(op==30){
        about_tick=clock_read();credit_row=0;

        run(33,10);if(_cpu==CGB_TYPE)worm_tiles(160,6,closed_eyes);else run(35,62);
        shut=0;eye_frame=sys_time;return;
    }
    if(op==34){EX[0x1f70]=0;return;}
    if(op==32){
        // Keep the green transport palette intact. Only the worm uses slot 5.
        static const uint16_t cream[]={RGB(2,3,5),RGB(11,8,5),RGB(26,22,16),RGB(31,29,23)};
        if(_cpu==CGB_TYPE)set_bkg_palette(5,1,cream);
        memset(attributes+20,0,340);for(i=0;i<4;i++)memset(attributes+66+20*i,5,8);
        memset(attributes+320,8,40);return;
    }
    if(op==33){
        if((uint16_t)(sys_time-eye_frame)>=(shut?8:178)){
            shut^=1;eye_frame=sys_time;
            for(i=0;i<2;i++){
                for(j=0;j<3;j++)tile(11+j,3+i,(shut?160+3*i:133+8*i)+j);
                set_bkg_tiles(11,3+i,3,1,screen+71+20*i);
            }
        }
        if((uint16_t)(clock_read()-about_tick)<256u)return;
        about_tick=clock_read();if(++credit_row==CREDIT_COUNT)credit_row=0;
    }else{
        memset(screen+20,0,340);text(5,1,"POCKET DAW");text(8,2,"V1.0");
        for(i=0;i<32;i++)tile(6+(i&7),3+(i>>3),128+i);
        if(shut)for(i=0;i<6;i++)tile(11+i%3,3+i/3,160+i);
        text(2,16,"START:PLAY/STOP");text(5,17,"A/B:BACK");
    }
    memset(screen+160,0,160);
    for(i=0;i<7;i++){
        j=credit_row+i;if(j>=CREDIT_COUNT)j-=CREDIT_COUNT;
        text((20-strlen(credits[j]))/2,8+i,credits[j]);
    }
    if(op==33)set_bkg_tiles(0,8,20,8,screen+160);
}
extern uint8_t secret;
uint8_t worm_show;
static uint8_t show_back;
static void float_fruit(uint8_t op){
    uint8_t base=worm_show?11:3,id=worm_show?166:234;
    static const uint8_t pos[]={2,5,15,18};
    static const uint8_t bob[]={0,0,1,2,2,2,1,0};
    static uint8_t last;
    uint8_t i,x,y,f=((uint8_t)sys_time>>4)&7;
    if(!op&&f==last)return;
    for(i=0;i<4;i++){
        x=pos[i];y=base+bob[(f+i*2)&7];
        if(op==2){
            uint8_t off=base*20+x;attributes[off]=attributes[off+20]=attributes[off+40]=i+2;
        }else if(op==1)tile(x,y,id);
        else{
            uint8_t old=base+bob[(last+i*2)&7];
            if(old!=y){set_bkg_tile_xy(x,old,0);set_bkg_tile_xy(x,y,id);}
        }
    }
    if(op!=2)last=f;
}
static void menu_anim(uint8_t op){
    static const uint8_t apple[]={20,20,24,24,126,126,222,254,254,254,126,126,126,126,36,36};
    uint8_t i,j;
    if(op==1){
        worm_tiles(228,6,closed_eyes);set_bkg_data(234,1,apple);
        shut=0;eye_frame=sys_time;
    }else if(!op&&(uint16_t)(sys_time-eye_frame)>=(shut?8:178)){
        shut^=1;eye_frame=sys_time;
        for(i=0;i<2;i++){
            for(j=0;j<3;j++)tile(11+j,3+i,(shut?228+3*i:197+8*i)+j);
            set_bkg_tiles(11,3+i,3,1,screen+71+20*i);
        }
    }
    float_fruit(op);
}
void worm_bank(uint8_t op){
    if(op==5){
        worm_show=secret==10;secret=0;
        if(worm_show){
            show_back=nav;nav=15;dirty=1;about(30);worm_palette(1);run(30,53);return;
        }
    }
    if(worm_show&&nav==15&&op<=2){
        if(!op&&(proedges&(J_A|J_B))){
            worm_show=0;worm_palette(0);nav=show_back;b_used=dirty=1;return;
        }
        if(!op&&(proedges&J_START))transport();
        run(30,50+op);float_fruit(op);return;
    }
    if(op>=30){about(op);return;}
    if(op>=10){pulse_ui(op);return;}
    if(op==5){
        pace=1;sparkle=0;wave_plot[511]=nav;no_walls=named=worm_level=auto_worm=0;dj_next=0;nav=15;dj_hold=0;
        if(_cpu!=CGB_TYPE){ENABLE_OAM_DMA;}
        if(!song_mode){song_mode=1;song_pos=0;}
        if(!playing&&linkmode!=3&&linkmode!=5)transport();
        map_state=(clock_read()^((uint16_t)DIV_REG<<8))|1u;
        read_progress();restart();rank_view=5;wave_plot[492]=0;run(33,11);return;
    }
    if(nav==15){if(op){fruit_draw(op);if(rank_view==5)menu_anim(op);}else fruit_update();return;}
}
