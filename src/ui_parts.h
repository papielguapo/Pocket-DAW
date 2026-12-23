// Shared tile vocabulary. Expands in each ROM bank without a dispatcher.
// The short rail uses tiles 245..249. Full faders require 236..253.
// Only call with local values, never expressions with side effects.
#ifndef POCKET_UI_PARTS
#define POCKET_UI_PARTS
#define UI_FADER_TILE(t,x,v) do { \
    (t)=!(x)?250:(x)==15?251:((x)%4==0?238:236)+((x)<(v)); \
    if((x)==(v))(t)=!(x)?252:(x)==15?253:240; \
} while(0)
#define UI_RAIL_CELL(y,top,bottom) ((y)==(top)?248:(y)==(bottom)?249:245)
#define UI_GRIP(y) do { tile(19,(y),246);tile(19,(y)+1,247); } while(0)
#ifdef UI_SCROLL_LIST
static void scroll_rail(uint8_t rows,uint8_t sel,uint8_t count){
    uint8_t i,at=9+((rows-2)*sel+(count>>1))/(count-1);
    tile(19,9,248);tile(19,rows+8,249);
    for(i=10;i<rows+8;i++)tile(19,i,245);
    UI_GRIP(at);
}
#endif
#endif
