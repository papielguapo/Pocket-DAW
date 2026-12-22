// A connected 24-level trace uses 34 reusable tiles. While playing we only
// change the map, so a knob turn never uploads another 1728-byte bitmap.
void scope_bytes(uint8_t kind);
#define SEG(a,b,c,d,e,f,g,h) a|128,a,b,b,c,c,d,d,e,e,f,f,g,g,h,h
static const uint8_t live_tiles[]={
    SEG(0,0,0,0,0,0,0,0),SEG(24,24,24,24,24,24,24,24),
    // Straight segments and slopes within a character cell.
    SEG(255,255,0,0,0,0,0,0),SEG(224,248,31,7,0,0,0,0),
    SEG(192,224,56,28,7,3,0,0),SEG(128,192,96,48,24,12,6,3),
    SEG(7,31,248,224,0,0,0,0),SEG(0,0,255,255,0,0,0,0),
    SEG(0,0,224,248,31,7,0,0),SEG(0,0,192,224,56,28,7,3),
    SEG(3,7,28,56,224,192,0,0),SEG(0,0,7,31,248,224,0,0),
    SEG(0,0,0,0,255,255,0,0),SEG(0,0,0,0,224,248,31,7),
    SEG(3,6,12,24,48,96,192,128),SEG(0,0,3,7,28,56,224,192),
    SEG(0,0,0,0,7,31,248,224),SEG(0,0,0,0,0,0,255,255),
    // Four ways into a vertical run and four ways out, in both directions.
    SEG(248,248,24,24,24,24,24,24),SEG(0,0,248,248,24,24,24,24),
    SEG(0,0,0,0,248,248,24,24),SEG(0,0,0,0,0,0,248,248),
    SEG(31,31,0,0,0,0,0,0),SEG(24,24,31,31,0,0,0,0),
    SEG(24,24,24,24,31,31,0,0),SEG(24,24,24,24,24,24,31,31),
    SEG(248,248,0,0,0,0,0,0),SEG(24,24,248,248,0,0,0,0),
    SEG(24,24,24,24,248,248,0,0),SEG(24,24,24,24,24,24,248,248),
    SEG(31,31,24,24,24,24,24,24),SEG(0,0,31,31,24,24,24,24),
    SEG(0,0,0,0,31,31,24,24),SEG(0,0,0,0,0,0,31,31)
};
#undef SEG
static void live_scope_init(void){
    set_bkg_data(129,17,live_tiles);
    MIX_AUDIO_YIELD();
    set_bkg_data(146,17,live_tiles+272);
    MIX_AUDIO_YIELD();
    run(11,29);
}
static void live_scope_draw(void){
    Instrument *in=project.inst+staff;
    uint8_t w=in->wave,pcm=staff==2&&(uint8_t)(w-3)<=5,drive=0;
    uint8_t x,y,k,v,z,prev=0,from,to,*p;
    if(pcm){
        drive=w==3?MIX->drive:(MIX->level[w]&112)>>4;
        PRO_BANK(3);scope_bytes(w-3);PRO_BANK(4);
    }
    for(y=0;y<6;y++)memset(screen+61+20*y,129,18);
    for(x=0;x<18;x++){
        if(x==6||x==12)MIX_AUDIO_YIELD();
        k=(x&7)*4;
        if(pcm){
            int16_t raw;
            v=SCOPE_RAW[x*8];
            raw=(int16_t)(v>>4)+(v&15)-16;
            if(drive)raw=raw*(drive+2)/2;
            z=raw<-15?0:raw>15?30:raw+15;
        }else if(staff<2||w==PU_BASS){
            v=in->duty;z=k<(v==3?24:4<<v)?28:2;
        }else{
            if(w>=9){v=w==9?project.user_wave[k>>1]:bass_cycles[w-FIRST_BASS][k>>1];v>>=4;}
            else v=!w?(k<16?k:31-k):w==2?(k<16?15:0):(k>>1);
            z=v+v;
        }
        // Map -15..15 and the live level to 24 possible heights.
        y=(uint8_t)(11-(((int16_t)z-15)*in->volume)/20);
        if(!x)prev=y;
        from=prev>>2;to=y>>2;p=screen+61+x;
        if(from==to)p[20*to]=131+4*(prev&3)+(y&3);
        else{
            v=from<to?147:155;
            p[20*from]=v+(prev&3);p[20*to]=v+4+(y&3);
            for(k=(from<to?from:to)+1;k<(from<to?to:from);k++)p[20*k]=130;
        }
        prev=y;
    }
}

// Refresh the changed knob in place. A full panel is still required on
// entry, after scrolling, or for an engine change that relabels controls.
extern uint8_t fader_row,fader_fill;
static void live_knob(void){
    static const char * const ratio[]={"1/8","1/4","1/2","3/4"};
    static const uint8_t width[]={2,4,8,12};
    uint8_t line=staff==2?9+focus:9+2*focus;
    Instrument *in=project.inst+staff;
    if(focus>1||(staff==2&&!focus)||screen[20]!=30||screen[61]<129||screen[61]>162||
       screen[20*line+1]!=30)return;
    if(screen[19]!=10){screen[19]=10;set_bkg_tile_xy(19,0,10);}
    PRO_BANK(4);live_scope_draw();PRO_BANK(3);
    set_bkg_tiles(0,3,20,6,screen+60);
    if(focus){number(15,line,in->volume);fader_fill=in->volume;}
    else{text(13,line,ratio[in->duty]);fader_fill=width[in->duty];}
    fader_row=line;
    if(staff==2){
        set_bkg_tiles(15,line,2,1,screen+20*line+15);fader_row=15;
    }
    run(11,27);run(11,28);dirty=0;
}
