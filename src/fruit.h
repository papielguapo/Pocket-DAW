/* Hidden performance screen. The waveform editor scratch space is free here. */
#define BODY wave_plot
#define USED (wave_plot+256)
#define BOARD 216
static uint8_t wormlen,dir,turn,food,over,paused,best,fruitseed;
static uint16_t moved;
static uint8_t auto_worm,beat;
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
    static const uint16_t cream[]={RGB(2,3,5),RGB(11,8,5),RGB(23,19,13),RGB(31,29,24)};
    if(_cpu==CGB_TYPE)set_bkg_palette(2,1,on?cream:normal);
}
static void restart(void){
    worm_palette(1);
    uint8_t i;
    memset(USED,0,BOARD);wormlen=4;dir=turn=over=paused=0;
    for(i=0;i<4;i++){BODY[i]=114-i;USED[BODY[i]]=1;}
    food=117;fruitseed=clock_read();dirty=1;moved=clock_read();
    PRO_BANK(15);best=EX[512]==83&&EX[513]<=212?EX[513]:0;PRO_BANK(3);
}
static uint8_t celltile(uint8_t i){
    if(i==BODY[0])return _cpu==CGB_TYPE?91:104;
    if(USED[i])return 97;
    if(i==food)return _cpu==CGB_TYPE?93:7;
    return 0;
}
static uint8_t cellcolor(uint8_t i){
    if(i==BODY[0])return 10;
    if(USED[i])return 2;
    return i==food?9:0;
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
    uint8_t i,x,y;
    if(op==1){
        memset(screen,0,360);text(1,0,"POCKET WORM");text(15,0,"P");number(16,0,play_pattern<8?play_pattern+1:pattern+1);
        text(0,1,"FRUIT");score(6,wormlen-4);text(11,1,"BEST");score(16,best);
        memset(screen+40,1,20);memset(screen+300,1,20);
        for(y=3;y<15;y++){tile(0,y,2);tile(19,y,4);}
        for(i=0;i<BOARD;i++)tile(1+i%18,3+i/18,celltile(i));
        if(paused||over){text(4,8,paused?"   PAUSED   ":over==2?"  PERFECT!  ":"  GAME OVER ");}
        text(0,16,over?"A:RETRY":paused?"A:RESUME":"A:PAUSE");
        text(11,16,"B:DJ LIVE");text(0,17,auto_worm?"SEL:PLAY":"SEL:AUTO");
        for(x=0;x<8;x++)tile(11+x,17,x==play_step/2?7:8);
    }else{
        memset(attributes,0,360);memset(attributes,9,20);memset(attributes+20,0,20);
        for(i=0;i<BOARD;i++)attributes[61+20*(i/18)+i%18]=cellcolor(i);
        if(paused||over)memset(attributes+164,9,12);
        memset(attributes+340,3,20);
    }
}
static void fruit_update(void){
    uint8_t e=proedges,h=BODY[0],tail=BODY[wormlen-1],dest=h,d=turn,i,ate;
    uint16_t now=clock_read();
    if(e&J_B){worm_palette(0);nav=14;b_used=dirty=1;return;}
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
        set_bkg_tile_xy(11+(beat/2),17,7);
        set_bkg_tile_xy(11+((beat/2+7)&7),17,8);
    }else{
    if(e&J_RIGHT)d=0;if(e&J_DOWN)d=1;if(e&J_LEFT)d=2;if(e&J_UP)d=3;
    if((dir^2)!=d)turn=d;
    if((uint16_t)(now-moved)<(wormlen<24?68-wormlen*2:20))return;
    }
    moved=now;dir=turn;
    if(dir==0){if(h%18==17)over=1;else dest++;}
    if(dir==1){if(h>=198)over=1;else dest+=18;}
    if(dir==2){if(!(h%18))over=1;else dest--;}
    if(dir==3){if(h<18)over=1;else dest-=18;}
    if(over||(USED[dest]&&dest!=tail)){over=dirty=1;return;}
    ate=dest==food;
    if(ate)wormlen++;else USED[tail]=0;
    for(i=wormlen-1;i;i--)BODY[i]=BODY[i-1];
    BODY[0]=dest;USED[dest]=1;
    if(ate){
        if(!auto_worm&&wormlen-4>best){best=wormlen-4;PRO_BANK(15);EX[512]=83;EX[513]=best;PRO_BANK(3);}
        scatter();if(over){if(auto_worm)restart();dirty=1;return;}
        score(6,wormlen-4);score(16,best);set_bkg_tiles(6,1,3,1,screen+26);set_bkg_tiles(16,1,3,1,screen+36);
        dot(food);
    }else dot(tail);
    dot(h);dot(dest);
}


