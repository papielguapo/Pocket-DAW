#pragma bank 35
#include "studio.h"
#include "worm_tiles.h"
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
        worm_tiles(228,8,crawl_art);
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
extern uint16_t full;
uint8_t rack_hidden(uint8_t k);
void route(uint8_t ch,uint8_t pos);
uint8_t mod_note(uint8_t m);
static uint16_t occupied(uint8_t ch){
    uint8_t x,n;uint16_t mask=0;
    for(x=0;x<16;x++)if(project.notes[pattern][ch][x]){
        n=project.lengths[pattern][ch][x];if(!n)n=1;
        if(n>16-x)n=16-x;
        mask|=(uint16_t)((1u<<(n-1))*2u-1)<<x;
    }
    return mask;
}
static void mask_for(uint8_t lane){
    uint8_t drums=lane>3,k=lane-3,i,pu=drums?drum_pu(k):lane<2?lane+1:lane==2&&PU_LOCK?BPU+1:0;
    uint8_t noise=drums&&!pu&&is_noise(k);
    full=0;
    if(pu){
        if(drums)full=TAKEN(pu-1)?65535:occupied(pu-1);
        for(i=1;i<=4;i+=3)if((!drums||i!=k)&&drum_pu(i)==pu&&!rack_hidden(i))full|=project.hits[pattern][i];
        return;
    }
    for(i=0;i<10;i++)if((!drums||i!=k)&&!drum_pu(i)&&is_noise(i)==noise&&!rack_hidden(i))full|=project.hits[pattern][i];
    if(drums){
        if(noise)full|=occupied(3)|project.fx[pattern][0];
        else if(!PU_LOCK)full|=occupied(2);
    }
}
static void pulse_drum(uint8_t k,uint8_t vol){
    uint8_t u=drum_pu(k)-1,v,n,d;
    uint16_t f;
    if(u>1||TAKEN(u))return;
    PRO_BANK(4);v=(MIX->mute[k==4?0:1]>>4)&3;PRO_BANK(3);
    n=mod_note(playing_mod)+(k==1?23:0)+v*3;
    if(n<13)n=13;if(n>96)n=96;
    f=frequencies[n-1];d=(v==0?2:v==1?1:v==2?0:3)<<6;
    route(u,pan[k+3]);env_active&=~(1<<u);remaining[u]=0;
    vol=(vol<<4)|(k==4&&v!=2?2:1);
    if(u){NR21_REG=d;NR22_REG=vol;NR23_REG=f;NR24_REG=128|(f>>8);}
    else{NR10_REG=k==4?0x1b:0x2a;NR11_REG=d;NR12_REG=vol;NR13_REG=f;NR14_REG=128|(f>>8);}
}
extern uint8_t bank38;
static void transport_bar(uint8_t color){
    if(!color){
        memset(screen,0,20);tile(0,0,playing?(_cpu==CGB_TYPE?97:95):27);number(3,0,project.bpm%100);tile(2,0,16+project.bpm/100);
        text(5,0,"BPM");text(9,0,song_mode?"SONG":"LOOP");text(14,0,"PAT");number(17,0,pattern+1+8*bank38);
        if(project_dirty)tile(19,0,10);
    }else{
        memset(attributes,10,20);attributes[0]=playing?10:12;
        memset(attributes+2,nav==2&&!field?9:10,6);memset(attributes+9,nav==2&&field==1?9:nav>=3?15:8,4);memset(attributes+14,nav==2&&field==2?9:11,5);
    }
}

static uint8_t next_route(uint8_t k,int8_t d){
    static const uint8_t order[]={1,2,3,0,2,0,3,1,3,0,1,2,1,3,0,2};
    uint8_t base=k==4?4:0,mode=drum_pu(k);
    if(d<0)base+=8;
    if(mode)mode++;else mode=is_noise(k);
    mode=order[base+mode];
    if(mode>=2&&project.inst[2].wave==28+mode)return order[base+mode];
    return mode;
}
static void store_route(uint8_t slot,uint8_t mode){
    static const uint8_t bits[]={0,0,64,128};
    PRO_BANK(4);
    MIX->mute[slot]=(MIX->mute[slot]&63)|bits[mode];
    if(!slot){MIX->mute[slot+7]&=127;if(mode==1)MIX->mute[slot+7]|=128;}
    PRO_BANK(3);
}
static void edit_drum_pulse(uint8_t kind,int8_t d){
    uint8_t m=next_route(kind,d),slot=kind==4?0:1,v;
    if(choice){
        remember_change();PRO_BANK(4);
        v=MIX->mute[slot];MIX->mute[slot]=(v&207)|((v+(d>0?16:48))&48);
        PRO_BANK(3);
    }else if(slot&&m==1){
        if(!run(11,26)){EX[0x1f3e]=1;return;}
        store_route(1,0);
    }else{
        remember_change();store_route(slot,m);
    }
    mark_changed();
}
static void draw_drum_pulse(uint8_t kind){
    static const char * const labels[]={"DEEP","PUNCH","CLICK","HARD","TAP","POP","RIM","SNAP"};
    static const uint8_t duty[]={2,1,0,3};
    uint8_t i,x,pu=drum_pu(kind),slot=kind==4?0:1;
    text(1,0,kind==4?"KICK ENGINE":"SNARE ENGINE");
    text(2,8,"ENGINE");text(14,8,pu==1?"PU1":"PU2");
    text(2,9,"PRESET");tile(0,choice+8,30);
    PRO_BANK(4);x=(MIX->mute[slot]>>4)&3;PRO_BANK(3);
    text(11,9,labels[slot*4+x]);
    // Share the preview grid and plotting code with noise and WAV.
    text(1,1,"PULSE / PREVIEW");text(16,0,pu==1?"PU1":"PU2");
    proarg=pu-1;propmode=240+duty[x];run(11,14);
    for(i=0;i<108;i++)tile(1+i%18,2+i/18,128+i);
    proarg=kind;propmode=kind;
    text(1,12,project.inst[2].wave==pu+29?"LOCKED BY BASS":"USES PULSE STEPS");
}
// Boot artwork uses unique tiles for the eyes and star. No animation work after START.
static void title_motion(void){
    static uint8_t frame;
    static const uint8_t eyes_open[]={0,0,0,0,0,0,0,0,0,0,240,240,248,248,253,253,0,0,0,0,0,0,0,0,62,62,127,127,240,240,224,224,0,0,0,0,0,0,0,0,0,0,0,0,128,128,192,64,198,198,146,146,130,130,130,130,198,198,253,252,252,253,240,243,226,226,224,224,224,224,240,240,127,127,255,127,63,190,0,192,192,64,192,64,192,64,192,192,128,128,128,128,0,0,0,0};
static const uint8_t eyes_closed[]={0,0,0,0,0,0,0,0,0,0,240,240,248,248,253,253,0,0,0,0,0,0,0,0,62,62,127,127,255,255,255,255,0,0,0,0,0,0,0,0,0,0,0,0,128,128,192,192,254,254,254,254,130,130,254,254,254,254,253,252,252,253,240,243,255,255,224,224,255,255,255,255,127,127,255,127,63,190,0,192,192,192,192,192,192,192,192,192,128,128,128,128,0,0,0,0};
static const uint8_t star[]={0,0,0,0,0,0,3,3,0,0,0,0,0,0,0,0,16,16,56,56,252,252,255,255,252,252,56,56,48,56,16,16};

    static const uint8_t spark[32]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,32,32,112,112,32,32};
    const uint8_t *p;
    static const uint8_t chevrons[6][16]={
        {0,128,0,224,0,248,0,224,0,128},{0,1,0,7,0,31,0,7,0,1},
        {0,64,0,112,0,124,0,112,0,64},{0,2,0,14,0,62,0,14,0,2},
        {0,32,0,56,0,62,0,56,0,32},{0,4,0,28,0,124,0,28,0,4}};
    ++frame;
    if(!(frame&7)){
        uint8_t idx=(frame>>3)&3;if(idx==3)idx=1;
        set_bkg_data(185,1,chevrons[2*idx]);set_bkg_data(196,1,chevrons[2*idx+1]);
    }
    if(frame==42||frame==50)set_bkg_data(33,2,frame==42?spark:star);
    if(frame==86||frame==92){
        p=frame==86?eyes_closed:eyes_open;
        set_bkg_data(2,3,p);set_bkg_data(7,3,p+48);
    }
    if(frame>=160)frame=0;
}
extern uint8_t rack_plus;
uint8_t rack_voice(uint8_t k);
static void pulse_picker(uint8_t op){
    static uint8_t row;
    uint8_t e=proedges,k,pu;
    if(op==59){row=0;return;}
    if(op==58){
        memset(attributes+40,0,320);memset(attributes+40,8,20);
        memset(attributes+100+row*40,9,20);memset(attributes+300,8,60);return;
    }
    if(op==57){
        memset(screen+40,0,320);text(1,2,"PULSE ENGINE");
        text(3,5,"KICK");text(3,7,"SNARE");tile(1,5+row*2,30);
        text(1,10,"FACTORY ROWS ONLY");text(1,12,"ALL PATTERNS");
        if(row&&rack_voice(1)!=1)text(1,12,"SLOT IN USE ");
        text(0,15,PAD_UD ":DRUM  A:EDIT");text(0,16,"B:BACK START:PLAY");text(0,17,"ENGINE " PAD_LR ":PU1/PU2");return;
    }
    if(!e)return;dirty=1;
    if(e&J_B){choice=10;b_used=1;return;}
    if(e&J_START){transport();return;}
    if(e&(J_UP|J_DOWN))row^=1;
    if(!(e&J_A)||(row&&rack_voice(1)!=1))return;
    k=row?1:4;pu=drum_pu(k);
    if(!pu||project.inst[2].wave==29+pu)pu=project.inst[2].wave==30?2:1;
    remember_change();store_route(row,pu+1);
    PRO_BANK(4);MIX->mute[k+3]&=253;PRO_BANK(3);
    track=2;rack_plus=0;rack_row=k;nav=28;choice=0;mark_changed();
}
static const uint8_t dmg_card[]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,14,14,63,49,127,64,255,128,255,135,255,11,255,15,0,0,1,1,135,134,207,72,255,48,255,48,255,161,255,161,0,0,192,192,240,48,248,8,252,4,252,228,254,114,254,242,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,3,63,60,127,64,0,0,0,0,0,0,0,0,0,0,248,248,254,6,191,65,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,255,15,255,135,255,128,127,64,63,49,31,30,31,16,31,16,255,161,255,48,255,48,255,72,255,134,255,1,255,0,255,0,254,242,252,228,252,4,248,8,240,48,192,192,64,192,64,192,0,0,0,0,0,0,0,0,16,16,63,47,79,112,39,56,0,0,1,1,3,2,7,4,31,24,126,113,254,129,253,2,255,128,255,0,255,0,255,0,255,0,255,0,248,7,240,15,191,64,127,128,255,0,255,0,255,0,255,0,31,224,15,240,192,192,224,32,252,28,255,7,255,0,247,8,247,8,239,16,31,16,63,32,127,96,255,128,251,4,251,4,247,8,255,0,255,0,254,1,254,1,253,3,249,7,250,6,246,14,228,28,128,128,128,128,128,128,0,0,0,0,0,0,0,0,0,0,19,28,9,14,12,15,6,7,3,3,0,0,0,0,0,0,255,0,255,0,0,255,0,255,255,255,0,0,0,0,0,0,199,63,140,124,48,240,96,224,128,128,0,0,0,0,0,0,231,248,51,60,8,15,4,7,3,3,0,0,0,0,0,0,255,0,255,0,127,128,31,224,131,252,224,255,28,31,3,3,255,0,255,0,254,1,240,15,129,127,14,254,112,240,128,128,200,56,144,112,32,224,64,192,128,128,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static const uint8_t dmg_shut[]={0,0,14,14,63,49,127,64,255,128,255,128,255,0,255,15,0,0,1,1,135,134,207,72,255,48,255,48,255,32,255,161,0,0,192,192,240,48,248,8,252,4,252,4,254,2,254,242,255,0,255,128,255,128,127,64,63,49,31,30,31,16,31,16,255,32,255,48,255,48,255,72,255,134,255,1,255,0,255,0,254,2,252,4,252,4,248,8,240,48,192,192,64,192,64,192};
static void menu_colors(uint8_t old_row){
    uint8_t y=4+icon;
    memset(attributes+20,8,20);run(18,9);
    memset(attributes+20*old_row,0,20);
    memset(attributes+20*y,9,20);
    VBK_REG=1;
    set_bkg_tiles(0,1,20,1,attributes+20);
    set_bkg_tiles(0,old_row,20,1,attributes+20*old_row);
    set_bkg_tiles(0,y,20,1,attributes+20*y);
    VBK_REG=0;
}
// Copy only displaced pulse edges, preserving the 20-tile source stride.
static void pulse_edges(void){
        static const uint8_t width[]={1,2,4,6};
        uint8_t a=width[proarg],b=width[propmode],x,n;

        if(a>b){x=a;a=b;b=x;}
        for(x=a+1;x<19;x+=8){
            n=b-a+1;if(n>19-x)n=19-x;
            run(1,0);for(uint8_t y=4;y<8;y++)set_bkg_tiles(x,y,n,1,screen+20*y+x);
        }
}
// Same-view edits only. The first gesture pins the playing pattern in
// flow.c and sets dirty, so it always uses the normal redraw path.
static void rack_delta(void){
    static const uint8_t colors[]={2,3,5,4};
    uint8_t e=proedges,old=track,y,x,c,*a,*p;
    dirty=1;
    if(PU_LOCK||message||screen[40]!=35)return;
    if(!zone&&(e==J_UP||e==J_DOWN)){
        track=(old+(e==J_UP?3:1))&3;
        y=4+3*old;screen[20*y]=0;set_bkg_tile_xy(0,y,0);
        y=4+3*track;screen[20*y]=30;set_bkg_tile_xy(0,y,30);
        text(14,2,track==0?"PU1":track==1?"PU2":track==2?"WAV":"KIT");
        set_bkg_tiles(14,2,3,1,screen+54);
        if(_cpu==CGB_TYPE){
            a=attributes+80+60*old;
            a[0]=8+colors[old];memset(a+10,8,10);
            VBK_REG=1;set_bkg_tiles(0,4+3*old,20,1,a);VBK_REG=0;
            c=colors[track];if(track<2){run(24,73);c=proarg;}
            a=attributes+80+60*track;
            a[0]=9;memset(a+10,8+c,10);
            memset(attributes+40,colors[track],20);
            VBK_REG=1;set_bkg_tiles(0,y,20,1,a);set_bkg_tiles(0,2,20,1,attributes+40);VBK_REG=0;
        }
        if((old==3||track==3)&&(options&144)!=144){
            memset(screen+320,0,20);
            text(0,16,track==3?"A:INST   SEL+A:DRUMS":"A:INST   SEL+A:PIANO");
            if(_cpu==CGB_TYPE)run(21,31);
            set_bkg_tiles(0,16,20,1,screen+320);
        }
    }else if(zone&&((e==J_RIGHT&&cursor<15)||(e==J_LEFT&&cursor))){
        x=cursor+(e==J_RIGHT?1:-1);y=5+3*track;p=screen+103+60*track;
        if((p[cursor]!=104&&p[cursor]!=98)||(p[x]!=97&&p[x]!=96&&p[x]!=105))return;
        p[cursor]=p[cursor]==104?97:cursor&4?105:96;
        p[x]=p[x]==97?104:98;
        set_bkg_tile_xy(3+cursor,y,p[cursor]);set_bkg_tile_xy(3+x,y,p[x]);
        if(_cpu==CGB_TYPE){
            a=attributes+103+60*track;
            c=cursor&4?7:6;
            if(p[cursor]==97){
                c=colors[track];if(track<2){run(24,73);c=proarg;}
            }
            a[cursor]=c;a[x]=0;
            attributes[63+(cursor&12)]=0;attributes[63+(x&12)]=9;
            VBK_REG=1;
            set_bkg_tile_xy(3+cursor,y,c);set_bkg_tile_xy(3+x,y,0);
            set_bkg_tile_xy(3+(cursor&12),3,attributes[63+(cursor&12)]);
            set_bkg_tile_xy(3+(x&12),3,9);VBK_REG=0;
        }
        cursor=x;number(18,2,cursor+1);set_bkg_tiles(18,2,2,1,screen+58);
    }else return;
    dirty=0;
}
static void transport_delta(void){
    uint8_t y=5+3*field,n=field==0?6:field==1?4:5;
    if(!field){
        // Only the three digits and the modified indicator can change.
        uint8_t v=project.bpm,h=16,old100=screen[112],old10=screen[113];
        while(v>=100){v-=100;h++;}
        screen[2]=screen[112]=h;
        h=16;while(v>=10){v-=10;h++;}
        screen[3]=screen[113]=h;screen[4]=screen[114]=16+v;
        if(old100==screen[112]&&old10==screen[113]){
            set_bkg_tile_xy(14,5,screen[114]);set_bkg_tile_xy(4,0,screen[4]);
        }else{
            set_bkg_tiles(12,5,3,1,screen+112);set_bkg_tiles(2,0,3,1,screen+2);
        }
        if(project_dirty&&screen[19]!=10){screen[19]=10;set_bkg_tile_xy(19,0,10);}
        run(16,90);dirty=0;return;
    }
    transport_bar(0);
    memcpy(screen+20*y+12,screen+(field==0?2:field==1?9:14),n);
    set_bkg_tiles(12,y,n,1,screen+20*y+12);
    set_bkg_tiles(0,0,20,1,screen);

    dirty=0;
}
void transform(uint8_t op){
    if(op==25){rack_delta();return;}
    if(op==26){transport_delta();return;}
    if(op==24){pulse_edges();return;}
    if(op==63){menu_colors(proarg);return;}
    if(op==62){set_bkg_data(160,6,dmg_shut);return;}
    if(op==60||op==61){set_bkg_data(op==60?128:192,32,dmg_card);return;}
    if(op>=56&&op<=59){pulse_picker(op);return;}
    if(op==55){
        store_route(1,0);return;
    }
    if(op==41){title_motion();return;}
    if(op==34||op==35){transport_bar(op-34);return;}
    if(op==36){if(PU_LOCK){uint8_t y=4+3*BPU;memset(screen+20*y,0,40);text(2,y,BPU?"MELODY LOCKED":"HARMONY LOCKED");text(2,y+1,BPU?"PU2 USED BY BASS":"PU1 USED BY BASS");}return;}
    if(op==37){if(!nav&&PU_LOCK){uint8_t *base=attributes+60*BPU;
                memset(base+80,8,20);
                memset(base+90,9,6);
                memset(base+100,0,20);
                memset(base+114,5,4);
            }return;}
    if(op==38||op==39){edit_drum_pulse(proarg,op==39?1:-1);return;}
    if(op==40){draw_drum_pulse(proarg);return;}

    if(op>=64){pulse_drum((op-64)>>4,op&15);return;}
    if(op>=42&&op<=54){mask_for(op-42);return;}
    if(op==30||op==31){mask_for(op==31?rack_row+(track==3?9:3):track);return;}
    if(op==32){
        uint8_t i=proarg,y=propmode,v,j;
        uint16_t pos=0;
        if(drum_pu(i)){
                uint8_t u=drum_pu(i);text(13,y,u==1?"PU1":"PU2");
                PRO_BANK(4);v=(MIX->mute[i==4?0:1]>>4)&3;PRO_BANK(3);number(17,y,v+1);
                pos=TAKEN(u-1)?65535:occupied(u-1);
                j=i==4?1:4;if(drum_pu(j)==u&&!rack_hidden(j))pos|=project.hits[pattern][j];
            }
        full=pos;return;
    }
    if(op==5){crawl(0);return;}
    if(op==4){rename_song();return;}
    if(op>=22)engineer(op==23);
    else if(!op)enter();
    else if(op==1)input();
    else panel(op==3);
}
