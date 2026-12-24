#pragma bank 35
#include "studio.h"
#include "detail.h"
#include "bass.h"
uint8_t is_noise(uint8_t kind);
#define PULSE_ACCESS
#define PULSE_WRITE
#include "smp_save.h"
extern volatile uint8_t footer_line;
extern uint8_t loop_in,loop_out,sel_start,sel_end,sel_track,sel_pattern;
static uint8_t action,lo,hi,voice,notice,first,last,enabled;
static int8_t amount;
uint8_t condition_delay;
static uint8_t pending_delay;
static const char *const names[]={"LEGATO","CHOP","FLIP PITCH","STRETCH","TRANSPOSE","SCALE LEVELS","CONDITION","CLIP TRANSPOSE","LOOP BRACE"};
static const int8_t steps[]={-12,-7,-5,0,2,5,7,12};
static uint8_t drums(void){return page==7||drum_piano;}
static uint8_t active_at(uint8_t x){
    if(voice>=3)return !!(project.hits[pattern][voice-3]&(1u<<x));
    return project.notes[pattern][voice][x];
}
// Arrangement metadata shares only the reserved song bits, never the kick level.
static uint8_t transpose_code(uint8_t write,uint8_t v){
    uint8_t *a,*b,shift=6+(track&1),r;
    PRO_BANK(4);
    a=MIX->pat[3+track].velocity[3]+cursor;
    b=MIX->pat[track==2?7:6].velocity[3]+cursor;
    if(write){
        *a=(*a&63)|(v<<6);
        *b=(*b&~(1u<<shift))|((v>>2)<<shift);
    }
    r=(*a>>6)|(((*b>>shift)&1)<<2);
    PRO_BANK(3);return r;
}
static void defaults(void){
    uint8_t v;
    notice=0;amount=0;
    if(action==1||action==3)amount=2;
    if(action==5)amount=100;
    if(action==6){
        pending_delay=condition_delay;
        if(lo==0&&hi==15&&!selection_valid)lo=hi=cursor&15;
        PRO_BANK(4);v=MIX->pat[pattern].velocity[voice][lo]&63;PRO_BANK(3);
        amount=v==32?1:v==48?2:0;
    }
    if(action==7)amount=(transpose_code(0,0)+3)&7;
    if(action==8){
        enabled=loop_out&&loop_out<=project.length;
        first=enabled?loop_in:cursor<project.length?cursor:0;
        last=enabled?loop_out-1:first;
    }
}
static void enter(void){
    lo=0;hi=15;
    voice=drums()?3+(drum_piano?drum_kind:rack_row+(track==2?0:6)):track;
    if(page==2){action=track<3&&cursor<project.length?7:8;}
    else{
        if((page!=1&&page!=0&&page!=7)||voice>=13||(!drums()&&voice>=3)){
            tools_open=2;action=9;dirty=1;return;
        }
        action=drums()?6:0;
        if(page==1&&selection_valid&&sel_track==voice&&sel_pattern==pattern){
            lo=sel_start<sel_end?sel_start:sel_end;
            hi=sel_start+sel_end-lo;
        }else if(drums())lo=hi=cursor&15;
    }
    tools_open=2;defaults();dirty=1;
}
static uint8_t clamp(int16_t v,uint8_t a,uint8_t b){return v<a?a:v>b?b:v;}
static uint8_t sound_at(uint8_t x){
    uint8_t v;
    if(voice<2)return pulse_get(pattern,voice,x);
    PRO_BANK(2);v=SML_ACTIVE[pattern*8+(x>>1)];PRO_BANK(3);
    return x&1?v>>4:v&15;
}
static void put_sound(uint8_t x,uint8_t v){
    uint8_t *a;
    if(voice<2){pulse_put(pattern,voice,x,v);return;}
    PRO_BANK(2);a=SML_ACTIVE+pattern*8+(x>>1);
    *a=x&1?(*a&15)|(v<<4):(*a&240)|v;PRO_BANK(3);
}
// Stage the entire phrase before committing. A collision never consumes undo.
static uint8_t transform_notes(uint8_t apply){
    uint8_t n[16],len[16],vel[16],patch[16],x,y,end,k,v,low=96,high=0,count=0;
    uint8_t *pitch=project.notes[pattern][voice],*gate=project.lengths[pattern][voice];
    uint16_t slides,mask=0,out=0;
    GET_SLIDES(slides,pattern,voice);
    memset(n,0,16);
    for(x=lo;x<=hi;x++){
        mask|=1u<<x;
        if((v=pitch[x])){count++;if(v>high)high=v;if(v<low)low=v;}
    }
    if(!count)return 1;
    for(x=lo;x<=hi;x++)if(pitch[x]){
        for(end=x+1;end<=hi&&!pitch[end];end++);
        k=gate[x]?gate[x]:1;
        if(action==0)k=end-x;
        if(action==1&&k>end-x)k=end-x;
        y=x;
        if(action==3){
            y=lo+(amount==2?(x-lo)*2:(x-lo)/2);
            k=amount==2?k*2:(k+1)/2;
            if(y>hi||n[y]||y+k>hi+1)return 2;
        }
        do{
            n[y]=action==2?low+high-pitch[x]:action==4?clamp((int16_t)pitch[x]+amount,1,96):pitch[x];
            len[y]=action==1&&k>(uint8_t)amount?amount:k;
            patch[y]=sound_at(x);
            PRO_BANK(4);vel[y]=MIX->pat[pattern].velocity[voice][x];PRO_BANK(3);
            if(slides&(1u<<x))out|=1u<<y;
            if(action!=1||k<=(uint8_t)amount)break;
            k-=amount;y+=amount;
        }while(y<=hi);
    }
    if(voice==2&&!PU_LOCK){
        uint16_t occupied=0;
        for(x=0;x<10;x++)if(!is_noise(x))occupied|=project.hits[pattern][x];
        for(x=lo;x<=hi;x++)if(n[x]){
            for(y=x;y<16&&y<x+len[x];y++)if(occupied&(1u<<y))return 3;
        }
    }
    if(!apply)return 0;
    remember_change();
    for(x=lo;x<=hi;x++){
        pitch[x]=n[x];gate[x]=n[x]?len[x]:1;
        if(action==1||action==3){
            put_sound(x,n[x]?patch[x]:0);
            PRO_BANK(4);MIX->pat[pattern].velocity[voice][x]=n[x]?vel[x]:0;PRO_BANK(3);
        }
    }
    slides=(slides&~mask)|out;
    SET_SLIDES(pattern,voice,slides);
    mark_changed();return 0;
}
static void apply_change(void){
    uint8_t x,v,*a,found=0;
    if(action==8){
        loop_in=first;loop_out=enabled?last+1:0;
    }else if(action==7){
        if(clip_get(track,cursor)>=8){notice=1;return;}
        if(transpose_code(0,0)!=((amount+5)&7)){
            remember_change();transpose_code(1,(amount+5)&7);mark_changed();
        }
    }else if(action>=5){
        for(x=lo;x<=hi;x++)if(active_at(x))found++;
        if(!found){notice=1;return;}
        if(action==6)condition_delay=pending_delay;
        remember_change();
        for(x=lo;x<=hi;x++)if(active_at(x)){
            PRO_BANK(4);a=MIX->pat[pattern].velocity[voice]+x;v=*a;
            if(action==6)*a=(v&192)|(amount==1?32:amount==2?48:16);
            else if((v&63)!=32&&(v&63)!=48)*a=PACK(v,clamp((uint16_t)VEL(v)*amount/100,0,15));
            PRO_BANK(3);
        }
        mark_changed();
    }else if((notice=transform_notes(1)))return;
    tools_open=0;b_used=1;
}

static void input(void){
    uint8_t e=proedges,min=page==2?(track<3&&cursor<project.length?7:8):drums()?5:0,max=page==2?8:6;
    int8_t d=e&J_LEFT?-1:1;
    dirty=1;
    if(e&J_B){tools_open=1;b_used=1;return;}
    if(action==9)return;
    if(e&(J_UP|J_DOWN)){
        if(action==6&&!drums()&&!selection_valid){lo=0;hi=15;}
        action=e&J_DOWN?(action==max?min:action+1):(action==min?max:action-1);
        defaults();return;
    }
    if(e&J_A){apply_change();return;}
    notice=0;
    if(action==8){
        if(e&J_SELECT)enabled=!enabled;
        if(e&(J_LEFT|J_RIGHT)){
            enabled=1;
            if(prokeys&J_B)first=clamp(first+d,0,last);
            else last=clamp(last+d,first,project.length-1);
        }
        if(e&J_START){first=cursor<project.length?cursor:0;if(last<first)last=first;enabled=1;}
        return;
    }
    if(action==6&&(e&J_SELECT))lo=hi=cursor&15;
    if(action==6&&(e&J_START))pending_delay=(pending_delay+1)&3;
    if(!(e&(J_LEFT|J_RIGHT)))return;
    if(action==1)amount=clamp(amount+d,1,8);
    if(action==3)amount=3-amount;
    if(action==4&&amount+d>=-24&&amount+d<=24)amount+=d;
    if(action==5)amount=clamp(amount+5*d,5,125);
    if(action==6)amount=(amount+3+d)%3;
    if(action==7)amount=(amount+8+d)&7;
}
static void signed_value(int8_t n){
    text(8,9,n<0?"-":"+");number(9,9,n<0?-n:n);
}
static void panel(uint8_t color){
    uint8_t x,on,first_help=action==9?17:(action==6||action==8)?15:16;
    if(color){
        memset(attributes+20,0,340);memset(attributes+20,9,20);
        memset(attributes+100,9,20);memset(attributes+180,3,20);
        for(x=0;x<16;x++)attributes[142+x]=screen[142+x]==97?4:6;
        if(action==6){
            for(x=0;x<8;x++)attributes[242+2*x]=screen[242+2*x]==97?2:6;
            memset(attributes+260,3,20);
        }
        memset(attributes+20u*first_help,8,20u*(18-first_help));return;
    }
    footer_line=8*first_help-1;
    memset(screen+20,0,340);
    text(1,1,"TRANSFORM");
    if(action==9){text(1,5,"OPEN ROLL OR CLIP");text(0,17,"B:BACK");return;}
    text(1,3,page==2?"BAR":drums()?"DRUM":"STEPS");
    number(7,3,page==2?cursor+1:lo+1);
    if(page!=2){text(9,3,"-");number(10,3,hi+1);}
    text(0,5,">");text(2,5,names[action]);
    for(x=0;x<16;x++){
        on=page==2?(action==8?enabled&&x>=first&&x<=last:x==cursor):active_at(x)&&x>=lo&&x<=hi;
        tile(2+x,7,on?97:13);
    }
    switch(action){
    case 0:text(2,9,"JOIN TO NEXT");break;
    case 1:text(3,9,"STEP SIZE");number(14,9,amount);break;
    case 2:text(2,9,"INVERT INTERVALS");break;
    case 3:text(6,9,amount==2?"X2 TIME":"1/2 TIME");break;
    case 4:signed_value(amount);break;
    case 5:number(8,9,amount%100);if(amount>=100)text(7,9,"1");text(10,9,"%");break;
    case 6:text(3,9,amount==1?"EVERY 2 BARS":amount?"EVERY 4 BARS":"EVERY BAR");
        text(2,10,"SETS VELOCITY 15");
        text(2,11,"1 2 3 4 5 6 7 8");
        for(x=0;x<8;x++)tile(2+2*x,12,((x+1-pending_delay)&((1u<<amount)-1))?13:97);
        text(1,13,"GLOBAL DELAY +");number(15,13,pending_delay);
        text(0,15,"START:DLY SEL:STEP");break;
    case 7:signed_value(steps[amount]);text(2,11,"ONLY THIS SLOT");break;
    case 8:if(enabled){number(6,9,first+1);text(9,9,"-");number(11,9,last+1);}else text(8,9,"OFF");
        text(0,15,"START:IN  SEL:ON/OFF");break;
    }
    if(notice)text(1,14,notice==1?"EMPTY":notice==3?"WAV BUSY":"NO ROOM");
    text(0,16,action==8?PAD_UD ":TOOL " PAD_LR ":END":PAD_UD ":TOOL " PAD_LR ":SET");
    text(0,17,"A:APPLY B:BACK");
}
// Four connected cells, clipped at both edges. Update only the moving span.
// Pocket Worm tiles 136,134,134,143 with the two left-facing eye sprites
// composited into the background. 228..235 are reloaded on home entry.
static const uint8_t crawl_art[]={
    6,2,7,3,3,1,1,0,0,0,0,0,0,0,0,0,
    121,113,255,247,255,231,255,24,255,255,126,255,60,126,0,60,
    224,192,252,222,255,191,255,127,255,255,126,255,0,126,0,0,
    0,0,60,126,255,255,255,255,255,255,126,255,0,126,0,0,
    0,0,224,224,248,248,254,254,254,254,0,248,0,224,0,0,
    0,0,0,0,0,0,0,0,1,0,3,1,7,3,6,2,
    0,0,0,0,0,0,0,0,231,0,255,231,255,247,121,113,
    0,0,0,0,0,0,0,0,128,0,192,128,224,192,224,192
};
static uint8_t crawl_pos,crawl_tick;
// Use a separate OBJ palette so all eight editor background palettes stay intact.
static void cream_worm(uint8_t redraw){
    static const uint16_t cream[]={RGB(2,3,5),RGB(11,8,5),RGB(26,22,16),RGB(31,29,23)};
    uint8_t i,x=160-crawl_pos*8;
    if(redraw)set_sprite_palette(7,1,cream);
    for(i=0;i<8;i++){
        volatile OAM_item_t *obj=&shadow_OAM[2+i];
        if(i==5)x=160-crawl_pos*8;
        if(redraw){obj->tile=228+i;obj->prop=7;}
        obj->x=x;
        obj->y=(x&&x<168)?(i<5?152:144):0;
        x+=8;
    }
    SHOW_SPRITES;
}
static void crawl(uint8_t redraw){
    uint8_t x,i,now=(uint8_t)sys_time;
    if(nav!=1&&(nav||studio||tools_open||sound_dialog||confirm_action||selecting||phrase_place||
        (page>2&&page!=7)))return;
    if(redraw){
        if(!playing){crawl_pos=0;return;}
        set_bkg_data(228,8,crawl_art);
    }else{
        if((uint8_t)(now-crawl_tick)<6)return;
        crawl_tick=now;
        if(++crawl_pos==25)crawl_pos=0;
    }
    if(_cpu==CGB_TYPE){cream_worm(redraw);return;}
    x=19-crawl_pos;
    for(i=0;i<6;i++,x++)if(x<20){
        screen[340+x]=i<5?228+i:0;
        if(!redraw)set_bkg_tile_xy(x,17,screen[340+x]);
        if(i<4){
            screen[320+x]=i<3?233+i:0;
            if(!redraw)set_bkg_tile_xy(x,16,screen[320+x]);
        }
    }
}
static void engineer(uint8_t color){
    uint16_t at=20u*((footer_line+1)>>3);
    if(nav==1||(!nav&&!studio&&!tools_open&&!sound_dialog&&!confirm_action&&
        !selecting&&!phrase_place&&(page<=2||page==7)))if(at>320)at=320;
    if(at<360){
        if(color)memset(attributes+at,0,360-at);
        else memset(screen+at,0,360-at);
    }
    if(!color&&_cpu!=CGB_TYPE)footer_line=143;
    if(!color){
        if(_cpu==CGB_TYPE){
            uint8_t i;
            for(i=2;i<10;i++)shadow_OAM[i].y=0;
            if(nav!=15)HIDE_SPRITES;
        }
        if(at<=320)crawl(1);
    }
}
extern uint8_t name_choice;
extern char name_buffer[12];
static const char name_keys[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -<+";
void accept_name(void){
    if(!name_buffer[0])strcpy(name_buffer,"UNTITLED");
    if(strcmp(project.name,name_buffer)){remember_change();memcpy(project.name,name_buffer,12);mark_changed();}
    page=4;row=1;dirty=1;
}
static uint8_t rename_song(void){
    uint8_t pressed=proedges,len;
    if(page==6){
        if(pressed&J_B){page=4;row=1;b_used=1;dirty=1;return 1;}
        if(pressed&J_START){accept_name();return 1;}
        if(pressed&J_LEFT)name_choice=(name_choice+39)%40;
        if(pressed&J_RIGHT)name_choice=(name_choice+1)%40;
        if(pressed&J_UP)name_choice=(name_choice+32)%40;
        if(pressed&J_DOWN)name_choice=(name_choice+8)%40;
        if(pressed&J_A){len=strlen(name_buffer);if(name_choice==39)accept_name();else if(name_choice==38){if(len)name_buffer[len-1]=0;}else if(len<11){name_buffer[len]=name_keys[name_choice];name_buffer[len+1]=0;}}
        if(pressed)dirty=1;return 1;
    }
    return 0;
}
void transform(uint8_t op){
    if(op==5){crawl(0);return;}
    if(op==4){rename_song();return;}
    if(op>=22)engineer(op==23);
    else if(!op)enter();
    else if(op==1)input();
    else panel(op==3);
}
