#pragma bank 26
#include "studio.h"
/* Hidden performance screen. The waveform editor scratch space is free here. */
#define BODY wave_plot
#define USED (wave_plot+256)
#define BOARD 216
// Keep the game state with its board, outside the playback stack.
#define moved (*(uint16_t *)(wave_plot+496))
#define worm_level (wave_plot[499]) // 0 = classic, 1..5 = challenge
#define WALL 149
#define TARGET 11u
#define no_walls wave_plot[481]
#define NEXT_DELAY 640u // 2.5 seconds at the shared 256 Hz clock
#define unlocked wave_plot[478]
#define locked_hint wave_plot[479]
#define level_up wave_plot[480]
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
    14,14,24,24,102,102,255,255,255,255,126,255,60,126,0,60,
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
    0,126,126,255,66,253,94,225,94,225,126,129,255,129,126,0
};

// Each pair describes one run of solid tiles. Space at (3..9,6) is
// reserved for the starting worm and fruit on every board. The complete
// outer ring is free, even when No Walls is toggled during a run.
#define HOR(x,y,n) (uint8_t)((y)*18u+(x)),(n)
#define VER(x,y,n) (uint8_t)((y)*18u+(x)),(uint8_t)(128u+(n))
static const uint8_t lines[]={HOR(6,3,6),HOR(6,8,6),255u};
static const uint8_t gates[]={VER(4,1,4),VER(13,1,4),VER(4,7,4),VER(13,7,4),255u};
static const uint8_t beats[]={VER(3,1,3),VER(7,1,4),VER(10,1,3),VER(14,1,2),
    VER(3,8,3),VER(7,9,2),VER(10,8,3),VER(14,7,4),255u};
static const uint8_t cross_map[]={HOR(2,3,5),VER(4,2,3),HOR(11,3,5),VER(13,2,3),
    HOR(2,8,5),VER(4,7,3),HOR(11,8,5),VER(13,7,3),VER(8,5,1),VER(9,7,1),VER(11,5,2),255u};
static const uint8_t maze[]={HOR(2,2,6),HOR(10,2,6),VER(2,3,2),VER(15,3,2),
    HOR(5,4,8),HOR(2,9,6),HOR(10,9,6),VER(2,7,2),VER(15,7,2),HOR(6,7,6),VER(9,1,2),VER(8,9,2),255u};
static const uint8_t * const maps[]={lines,gates,beats,cross_map,maze};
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
    return s;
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
    if(rank_data[0]=='W'&&rank_data[1]==16+worm_level&&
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
        if(rank_data[4]<TARGET)break;
    }
    unlocked=worm_level;worm_level=0;
}
static void save_ranks(void){
    uint16_t s=rank_sum();
    uint8_t *d=RANK_SAVE;
    rank_data[1]=16+worm_level;rank_data[2]=s;rank_data[3]=s>>8;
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
            save_ranks();return;
        }
    }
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
            memset(attributes+280,3,20);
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
    text(1,2,"#");text(3,2,worm_level?titles[worm_level-1]:"CLASSIC");text(16,2,"PTS");
    for(i=0;i<5;i++){
        y=4+i*2;p=slot_at(i);tile(1,y,17+i);
        if(i==rank_focus)tile(0,y,30);
        if(*p){
            unpack_name(p+3,screen+20u*y+3);
            tile(16,y,16+*p/100);number(17,y,*p%100);
        }else{text(3,y,"---");text(16,y,"---");}
    }
    p=slot_at(rank_focus);m=move_count(p);
    text(3,14,"MOVES");
    if(!*p||m==65535u)text(11,14,"-----");
    else for(i=15;i>=11;--i){tile(i,14,16+m%10);m/=10;}
    text(0,16,PAD_UD ":RANK");text(10,16,"A:MY NAME");
    text(0,17,playing?"START:STOP    B:BACK":"START:PLAY    B:BACK");
}
static void walls(void){
    const uint8_t *r=maps[worm_level-1];
    while(*r!=255){
        uint8_t i=*r++,n=*r++,stride=n&128?18:1;
        n&=127;
        while(n--){USED[i]=WALL;i+=stride;}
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
    static const uint16_t normal[]={RGB(2,3,5),RGB(7,9,11),RGB(12,15,17),RGB(17,31,10)};
    static const uint16_t cream[]={RGB(2,3,5),RGB(11,8,5),RGB(26,22,16),RGB(31,29,23)};
    if(_cpu==CGB_TYPE)set_bkg_palette(2,1,on?cream:normal);
}
// Two overlapping 8px sprites let the eyes extend beyond one board cell.
static const uint8_t eyes[]={60,0,66,60,129,126,141,126,141,126,129,126,66,60,60,0,60,0,66,60,129,126,129,126,153,126,153,126,66,60,60,0,60,0,66,60,129,126,177,126,177,126,129,126,66,60,60,0,60,0,66,60,153,126,153,126,129,126,129,126,66,60,60,0};
static void look(void){
    uint8_t x=16+(BODY[0]%18)*8,y=36+(BODY[0]/18)*8;
    set_sprite_tile(0,160+dir);set_sprite_tile(1,160+dir);
    move_sprite(0,x-3,y);move_sprite(1,x+3,y);
}
static void restart(void){
    worm_palette(1);queued=255;set_bkg_data(128,sizeof(worm_art)/16,worm_art);
    uint8_t i;
    memset(USED,0,BOARD);wormlen=4;dir=turn=over=paused=0;
    if(worm_level)walls();
    for(i=0;i<4;i++){BODY[i]=114-i;USED[BODY[i]]=134;}
    {
        static const uint16_t eye_palette[]={0,RGB(9,6,4),RGB(31,30,25),RGB(1,1,1)};
        if(_cpu==CGB_TYPE)set_sprite_palette(0,1,eye_palette);
        else OBP0_REG=0xC8;
        set_sprite_data(160,4,eyes);set_sprite_prop(0,0);set_sprite_prop(1,0);
        look();SHOW_SPRITES;
    }
    USED[BODY[3]]=141;food=117;fruitseed=clock_read();dirty=1;moved=clock_read();
    PRO_BANK(15);best=EX[512]==83&&EX[513]<=212?EX[513]:0;PRO_BANK(3);
    moves=0;rank_view=rank_focus=level_up=locked_hint=0;new_row=5;load_ranks();
}
static uint8_t celltile(uint8_t i){
    if(i==BODY[0])return 136;
    if(USED[i])return USED[i];
    if(i==food)return 135;
    return 0;
}
static uint8_t cellcolor(uint8_t i){
    if(i==BODY[0])return 2;
    if(USED[i])return USED[i]==WALL?3:2;
    return i==food?1:0;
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
    if(rank_view){rank_draw(op);return;}
    if(op==1){
        SHOW_SPRITES;
        memset(screen,0,360);text(4,0,"POCKET WORM");
        if(worm_level){
            memset(screen,0,20);
            text(1,0,locked_hint?"LOCKED":paused?"PAUSED":over==CLEARED?"LEVEL CLEAR":over==WON?"ALL CLEAR":"POCKET WORM");
            text(13,0,"LV");tile(16,0,16+worm_level);text(17,0,"/5");
            text(1,1,titles[worm_level-1]);text(8,1,"FRUIT");number(14,1,wormlen-4);tile(16,1,15);number(17,1,TARGET);
        }else{
            text(0,1,"SCORE");score(6,wormlen-4);text(11,1,"BEST");score(16,best);
        }
        // A missing piece of wall is the entrance. Leave every border
        // cell empty in No Walls, including the four corner tiles.
        if(!open){
            memset(screen+40,128,20);memset(screen+300,128,20);
            tile(0,2,130);tile(19,2,131);tile(0,15,132);tile(19,15,133);
            for(y=3;y<15;y++)if(!portal(y-3)){tile(0,y,129);tile(19,y,129);}
        }
        if(!auto_worm&&(paused||over))text(4,2,open?PAD_DOWN " NO WALLS  ":gates?PAD_DOWN " SIDE DOORS":PAD_DOWN " WALLS     ");
        for(i=0;i<BOARD;i++)tile(1+i%18,3+i/18,celltile(i));
        if((paused&&!worm_level)||over==1||over==2){text(4,BODY[0]>=90&&BODY[0]<126?10:8,paused?"   PAUSED   ":over==2?"  PERFECT!  ":"  GAME OVER ");}
        if(locked_hint||over>=CLEARED){
            uint8_t *line=screen+20u*hint+2;
            memset(line,0,16);
            if(over==WON)text(3,hint,"ALL MAPS CLEAR");
            else if(over==CLEARED){
                text(3,hint,titles[worm_level]);text(9,hint,level_up?"UNLOCKED":"UP NEXT");
            }else{
                number(2,hint,TARGET);text(5,hint,"FRUIT");tile(11,hint,30);
                text(13,hint,titles[worm_level]);
            }
        }
        text(0,17,auto_worm?"SEL:PLAY":over==WON?"A:AGAIN":over==CLEARED?"A:NEXT":over?"A:RETRY":paused?"A:GO":"A:PAUSE/MAPS");
        if(!auto_worm&&(paused||over))text(8,17,PAD_LR ":MAP");
        text(14,17,"B:EXIT");text(4,16,playing?"START:STOP":"START:PLAY");
        if(!auto_worm&&(paused||over))text(15,16,PAD_UP "TOP5");
    }else{
        memset(attributes,0,360);memset(attributes,9,20);memset(attributes+20,0,20);
        for(i=0;i<BOARD;i++)attributes[61+20*(i/18)+i%18]=cellcolor(i);
        if((paused&&!worm_level)||over==1||over==2)memset(attributes+(BODY[0]>=90&&BODY[0]<126?204:164),9,12);
        if(!auto_worm&&(paused||over))memset(attributes+44,3,12);
        if(locked_hint||over>=CLEARED)memset(attributes+20u*hint+2,locked_hint?9:10,16);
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
static void fruit_update(void){
    uint8_t e=proedges,h=BODY[0],tail=BODY[wormlen-1],dest=h,d=turn,i,ate;
    uint16_t now=clock_read();
    if(e&J_START){transport();dirty=1;return;}
    if(rank_view){rank_input(e);moved=now;return;}
    if(e&J_B){
        HIDE_SPRITES;
        if(_cpu!=CGB_TYPE){DISABLE_OAM_DMA;}
        worm_palette(0);nav=wave_plot[511];b_used=dirty=1;return;
    }
    if(!auto_worm&&(paused||over)&&(e&J_DOWN)){no_walls^=1;dirty=1;return;}
    if(!auto_worm&&(paused||over)&&(e&J_UP)){rank_view=dirty=1;return;}
    if(e&J_SELECT){
        auto_worm^=1;worm_level=0;restart();beat=play_step;return;
    }
    if(!auto_worm&&(paused||over)&&(e&(J_LEFT|J_RIGHT))){
        if(e&J_RIGHT){
            if(worm_level==unlocked&&unlocked<5){locked_hint=dirty=1;return;}
            worm_level=worm_level==5?0:worm_level+1;
        }else worm_level=worm_level?worm_level-1:unlocked;
        restart();paused=1;return;
    }
    if(over==CLEARED&&((e&J_A)||(uint16_t)(now-moved)>=NEXT_DELAY)){
        ++worm_level;restart();return;
    }
    if(e&J_A){
        locked_hint=0;
        if(over==WON){worm_level=1;restart();paused=1;return;}
        if(over)restart();else{paused^=1;dirty=1;moved=now;}
        return;
    }
    if(over||paused)return;
    if(auto_worm){
        uint8_t x=h%18,y=h/18;
        if(!playing||beat==play_step)return;
        beat=play_step;
        // A closed path covers every cell, reserving column zero for the return.
        if(x==0)d=y?3:0;
        else if(y&1)d=x>1||y==11?2:1;
        else d=x==17?1:0;
        turn=d;

    }else{
        if(e&J_RIGHT)d=0;if(e&J_DOWN)d=1;if(e&J_LEFT)d=2;if(e&J_UP)d=3;
        if(e&15){
            if(dir==turn){if((dir^2)!=d)turn=d;}
            else if(d!=turn&&(turn^2)!=d)queued=d;
        }
        if((uint16_t)(now-moved)<(wormlen<24?68-wormlen*2-worm_level*2:20))return;
    }
    moved=now;dir=turn;if(queued<4){turn=queued;queued=255;}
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
    for(i=wormlen-1;i;i--)BODY[i]=BODY[i-1];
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
            food=255;over=worm_level==5?WON:CLEARED;dirty=1;look();record_run();return;
        }
        if(!auto_worm&&!worm_level&&wormlen-4>best){best=wormlen-4;PRO_BANK(15);EX[512]=83;EX[513]=best;PRO_BANK(3);}
        scatter();if(over){if(auto_worm)restart();else record_run();dirty=1;return;}
        if(worm_level){number(14,1,wormlen-4);set_bkg_tiles(14,1,2,1,screen+34);}
        else{
            score(6,wormlen-4);score(16,best);set_bkg_tiles(6,1,3,1,screen+26);set_bkg_tiles(16,1,3,1,screen+36);
        }
        dot(food);
    }else dot(tail);
    dot(h);dot(dest);look();
}

#include "pulse_roles.h"
static const uint8_t about_eye[]={60,60,126,126,255,255,227,227,227,227,255,255,126,126,60,60};
static uint16_t about_tick;
static uint8_t credit_row;
static const char * const credits[]={
    "CREATED BY","PAPIELGUAPO","","CODE & DESIGN","PAPIELGUAPO","OPENAI CODEX","",
    "BUILT WITH","GBDK / SDCC","","SPECIAL THANKS","TO THE CHIPTUNE","COMMUNITY","",
    "THANKS FOR PLAYING","", "", ""
};
#define CREDIT_COUNT (sizeof(credits)/sizeof(credits[0]))
static void about(uint8_t op){
    uint8_t i,j;
    if(op==30){
        about_tick=clock_read();credit_row=0;
        set_bkg_data(128,sizeof(worm_art)/16,worm_art);set_bkg_data(200,1,about_eye);return;
    }
    if(op==34){EX[0x1f70]=0;return;}
    if(op==32){
        // Keep the green transport palette intact. Only the worm uses slot 5.
        static const uint16_t cream[]={RGB(2,3,5),RGB(11,8,5),RGB(26,22,16),RGB(31,29,23)};
        if(_cpu==CGB_TYPE)set_bkg_palette(5,1,cream);
        memset(attributes+20,0,340);memset(attributes+91,5,2);memset(attributes+106,5,7);
        memset(attributes+320,8,40);return;
    }
    if(op==33){
        if((uint16_t)(clock_read()-about_tick)<256u)return;
        about_tick=clock_read();if(++credit_row==CREDIT_COUNT)credit_row=0;
    }else{
        memset(screen+20,0,340);text(5,1,"POCKET DAW");text(5,2,"ALPHA 45.0");
        tile(6,5,141);for(i=7;i<12;i++)tile(i,5,134);
        tile(12,5,136);tile(11,4,200);tile(12,4,200);
        text(2,16,"START:PLAY/STOP");text(5,17,"A/B:BACK");
    }
    memset(screen+160,0,160);
    for(i=0;i<7;i++){
        j=credit_row+i;if(j>=CREDIT_COUNT)j-=CREDIT_COUNT;
        text((20-strlen(credits[j]))/2,8+i,credits[j]);
    }
    if(op==33)set_bkg_tiles(0,8,20,8,screen+160);
}
void worm_bank(uint8_t op){
    if(op>=30){about(op);return;}
    if(op>=10){pulse_ui(op);return;}
    if(op==5){
        wave_plot[511]=nav;no_walls=named=worm_level=auto_worm=0;dj_next=0;nav=15;dj_hold=0;
        if(_cpu!=CGB_TYPE){ENABLE_OAM_DMA;}
        if(!song_mode){song_mode=1;song_pos=0;}
        if(!playing&&linkmode!=3&&linkmode!=5)transport();
        read_progress();restart();return;
    }
    if(nav==15){if(op)fruit_draw(op);else fruit_update();return;}
}
