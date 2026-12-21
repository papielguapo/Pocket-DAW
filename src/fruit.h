/* Hidden performance screen. The waveform editor scratch space is free here. */
#define BODY wave_plot
#define USED (wave_plot+256)
#define BOARD 216
// Keep the game state with its board, outside the playback stack.
static uint16_t moved;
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
    126,126,254,254,254,254,254,254,254,254,252,252,0,248,0,0
};
static void scatter(void){
    uint8_t i;
    if(wormlen>=BOARD){over=2;return;}
    fruitseed=fruitseed*73+19;
    i=fruitseed%BOARD;
    while(USED[i]){if(++i==BOARD)i=0;}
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
}
static uint8_t celltile(uint8_t i){
    if(i==BODY[0])return 136;
    if(USED[i])return USED[i];
    if(i==food)return 135;
    return 0;
}
static uint8_t cellcolor(uint8_t i){
    if(i==BODY[0])return 2;
    if(USED[i])return 2;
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
static void fruit_draw(uint8_t op){
    uint8_t i,y;
    if(op==1){
        SHOW_SPRITES;
        memset(screen,0,360);text(4,0,"POCKET WORM");
        text(0,1,"SCORE");score(6,wormlen-4);text(11,1,"BEST");score(16,best);
        memset(screen+40,128,20);memset(screen+300,128,20);
        tile(0,2,130);tile(19,2,131);tile(0,15,132);tile(19,15,133);
        for(y=3;y<15;y++){tile(0,y,129);tile(19,y,129);}
        for(i=0;i<BOARD;i++)tile(1+i%18,3+i/18,celltile(i));
        if(paused||over){text(4,BODY[0]>=90&&BODY[0]<126?10:8,paused?"   PAUSED   ":over==2?"  PERFECT!  ":"  GAME OVER ");}
        text(0,17,auto_worm?"SEL:PLAY":over?"A:RETRY":paused?"A:RESUME":"A:PAUSE");
        text(12,17,"B:EXIT");text(4,16,playing?"START:STOP":"START:PLAY");
    }else{
        memset(attributes,0,360);memset(attributes,9,20);memset(attributes+20,0,20);
        for(i=0;i<BOARD;i++)attributes[61+20*(i/18)+i%18]=cellcolor(i);
        if(paused||over)memset(attributes+(BODY[0]>=90&&BODY[0]<126?204:164),9,12);
        memset(attributes+320,8,40);
    }
}
static void fruit_update(void){
    uint8_t e=proedges,h=BODY[0],tail=BODY[wormlen-1],dest=h,d=turn,i,ate;
    uint16_t now=clock_read();
    if(e&J_B){HIDE_SPRITES;worm_palette(0);nav=wave_plot[511];b_used=dirty=1;return;}
    if(e&J_START){transport();dirty=1;return;}
    if(e&J_SELECT){
        auto_worm^=1;restart();beat=play_step;return;
    }
    if(e&J_A){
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
    if((uint16_t)(now-moved)<(wormlen<24?68-wormlen*2:20))return;
    }
    moved=now;dir=turn;if(queued<4){turn=queued;queued=255;}
    if(dir==0){if(h%18==17)over=1;else dest++;}
    if(dir==1){if(h>=198)over=1;else dest+=18;}
    if(dir==2){if(!(h%18))over=1;else dest--;}
    if(dir==3){if(h<18)over=1;else dest-=18;}
    if(over||(USED[dest]&&dest!=tail)){over=dirty=1;return;}
    ate=dest==food;
    if(ate)wormlen++;else USED[tail]=0;
    for(i=wormlen-1;i;i--)BODY[i]=BODY[i-1];
    BODY[0]=dest;USED[dest]=1;
    // The old head becomes a bend or a straight segment.
    i=BODY[2];
    if((dir&1)==(i==h+1||i+1==h?0:1))USED[h]=(dir&1)?140:134;
    else USED[h]=145+((dest==h+1||i==h+1)?0:2)+((dest==h+18||i==h+18)?0:1);
    i=BODY[wormlen-1];
    d=BODY[wormlen-2];
    USED[i]=d==i+1?141:d==i+18?142:d+1==i?143:144;
    dot(i);
    if(ate){
        if(!auto_worm&&wormlen-4>best){best=wormlen-4;PRO_BANK(15);EX[512]=83;EX[513]=best;PRO_BANK(3);}
        scatter();if(over){if(auto_worm)restart();dirty=1;return;}
        score(6,wormlen-4);score(16,best);set_bkg_tiles(6,1,3,1,screen+26);set_bkg_tiles(16,1,3,1,screen+36);
        dot(food);
    }else dot(tail);
    dot(h);dot(dest);look();
}


