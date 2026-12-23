// Keep the full 144x48 scope resident on START and STOP. Coalesce only
// the expensive trace during a knob gesture, never the value or fader.
uint8_t osc_pending;
// Refresh the changed knob in place. A full panel is still required on
// entry, after scrolling, or for an engine change that relabels controls.
extern uint8_t fader_row,fader_fill;
static void live_knob(void){
    static const char * const ratio[]={"1/8","1/4","1/2","3/4"};
    static const uint8_t width[]={2,4,8,12};
    uint8_t line=staff==2?9+focus:9+2*focus;
    Instrument *in=project.inst+staff;
    if(focus>1||(staff==2&&!focus)||screen[20]!=30||screen[61]!=128||
       screen[20*line+1]!=30)return;
    if(screen[19]!=10){screen[19]=10;set_bkg_tile_xy(19,0,10);}
    osc_pending=14;
    if(focus){number(15,line,in->volume);fader_fill=in->volume;}
    else{text(13,line,ratio[in->duty]);fader_fill=width[in->duty];}
    fader_row=line;
    if(staff==2){
        set_bkg_tiles(15,line,2,1,screen+20*line+15);fader_row=15;
    }
    run(11,27);run(11,28);dirty=0;
}
