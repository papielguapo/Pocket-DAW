#pragma bank 17
#include "studio.h"
extern uint8_t bank38;
#include "bass.h"
#include "lanes.h"
static const char * const voices[]={"SOFT KEYS","LEAD","PLUCK","SQUARE","BELL","BASS","SHORT","ORGAN","SAW","TRIANGLE","SQUARE","DRAW WAVE"};
static const char * const cats[]={"PULSE 1","PULSE 2","BASS WAV","808 BASS","SNARE","HI-HAT","CLAP","PERC","CRASH","NOISE"};
static const char * const noise[]={"CLOSED HAT","SNARE","CLAP","CRASH"};
static uint8_t cat,index,waiting,bookmark,browser_status;
static uint16_t since;
static const char * const folders[]={"808S","KICKS","SNARES","HATS","CLAPS","PERCS","CRASH","FX","VOCALS","STARTUP"};
static const uint8_t firstId[]={0,0,0,0,0,6,0,4,10,0};
static const uint8_t sizes[]={13,6,13,13,13,7,4,6,3,1};
static const uint8_t source[]={3,7,4,5,6,7,8,8,8,0};
static uint8_t folder(void){
    if(cat==7)return index<6?1:5;
    if(cat==8)return index<4?6:index<10?7:8;
    if(cat==3)return 0;
    return cat>=4&&cat<=6?cat-2:0;
}
// Preserve old per-bank favorites, split the shared Perc, FX and Vocal groups.
static uint8_t favorite_id(void){
    if(cat==7&&index>=6)return 20;
    if(cat==8&&index>=4)return index<10?21:22;
    return 10+cat;
}
static void choose_group(uint8_t g){
    cat=source[g];index=firstId[g];
    if(project.song[5+cat]>=index&&project.song[5+cat]<index+sizes[g])index=project.song[5+cat];
}
static void apply(uint8_t test);
static void library_grid(uint8_t op){
    uint8_t i,x,y,e=proedges;
    if(!op){
        if(!e)return;dirty=1;
        if(e&J_B){waiting=0;b_used=1;if(rack_plus&&choice==9)nav=17;return;}
        if(e&J_UP)field=(field+8)%10;
        if(e&J_DOWN)field=(field+2)%10;
        if(e&(J_LEFT|J_RIGHT))field^=1;
        if(e&J_A){
            if(field==9){if(!playing)event_sound();return;}
            if(!field){track=2;page=drum_piano=rack_plus=0;}
            else if(page!=7&&!drum_piano){track=3;page=0;}
            else if(track==3&&!rack_plus){rack_plus=1;page=7;drum_piano=0;}
            choose_group(field);nav=7;waiting=browser_status=0;if(options&1)apply(1);
        }
        return;
    }
    if(op==1){
        memset(screen+20,0,340);text(2,1,"SAMPLE LIBRARY");
        for(i=0;i<10;i++){
            y=4+(i>>1)*2;x=1+(i&1)*10;
            tile(x-1,y,i==field?30:6);text(x+1,y,folders[i]);
        }
        text(1,14,field==9?"EDIT IN STUDIO":field?"DRUMS / WAV":"BASS / WAV");
        text(1,16,field==9?"A:TEST STARTUP":"A:OPEN GROUP");text(1,17,"SEL:FAV    B:BACK");
    }else{
        memset(attributes+20,0,340);memset(attributes+20,9,20);
        for(i=0;i<10;i++)memset(attributes+80+(i>>1)*40+(i&1)*10,i==field?9:8,9);
        memset(attributes+280,3,20);
    }
}
static uint8_t bass_row(uint8_t w){
    return w==1?0:w==0?1:w==2?2:w==9?BASS_ROWS-1:w>=FIRST_BASS&&w<BASS_END?w-FIRST_BASS+3:0;
}
// Duty, volume, attack, decay, sustain and release for both pulse voices.
static const char * const pulse_extra[]={"SOFT PAD","GLASS","BRASS","STAB","KICK DEEP","KICK HARD","SNARE TAP","SNARE ZAP","BASS SUB","BASS BITE","BASS PLUCK"};
static const uint8_t pulse_env[][6]={{2,11,8,8,11,12},{0,10,0,9,2,7},{3,13,3,5,12,4},{1,15,0,3,0,1},
    {2,15,0,9,0,2},{1,15,0,5,0,1},{0,13,0,4,0,1},{3,14,0,6,0,2},
    {2,13,0,4,12,4},{0,15,0,6,8,2},{1,15,0,7,2,1}};
static uint8_t count(void){return cat<2?19:cat==2?BASS_ROWS:cat==9?4:13;}
static const char *label(uint8_t v){
    if(cat<2)return v<8?voices[v]:pulse_extra[v-8];
    if(cat==2)return v<3?voices[v+8]:v==BASS_ROWS-1?"DRAW WAVE":bass_names[v-3];
    if(cat==9)return noise[v];
    if(!v)return cat==7?"KICK":cats[cat];
    return (const char*)(0xBB00+144u*(cat-3)+12u*(v-1));
}
static uint8_t shape(void){
    if(cat==2)return index==0?1:index==1?0:index==2?2:index==BASS_ROWS-1?9:index+FIRST_BASS-3;
    if(cat<2)return index>=8?pulse_env[index-8][0]:index==0?0:index==1||index==2?1:index==6?3:2;
    return cat;
}
static void apply(uint8_t test){
    if(test&&playing)return;
    uint8_t ch=cat<2?cat:cat==9?3:2,kind=cat-3,w=shape(),prev=0;
    Instrument original=project.inst[ch],*in=project.inst+ch;
    uint8_t saved_env[5],saved_level=0;
    if((page==7||drum_piano)&&cat>=4){
        if(!test){
            proarg=cat==9?6+index:kind;propmode=index;run(9,7);
            browser_status=!proarg;dirty=1;return;
        }
        rack_preview=1;
    }
    if(!test){
        remember_change();
        if(waiting==6){proarg=cat;run(31,45);}
        mark_changed();
    }
    if(cat<2){
        // Upper level nibble is unused on the two native pulse strips.
        PRO_BANK(4);saved_level=MIX->level[ch];
        MIX->level[ch]=(saved_level&15)|(index>=12?(index-11)<<4:index==5?128:0);
        if(!test&&index>=12)memset(MIX->mod[ch],0,4);
        // Returning to a legacy melodic patch must release the drum envelope.
        if(index<8&&(saved_level>>4)){
            if(test)memcpy(saved_env,MIX->adsr[ch],5);
            MIX->adsr[ch][0]=0;
        }
        PRO_BANK(3);
        in->wave=0;in->duty=w;in->decay=index==2?2:index==4?1:index==6?1:index==0?5:0;in->volume=index==4?8:12;}
    else if(cat==2)in->wave=w;
    else if(cat==9){in->decay=index+1;in->duty=index?0:1;}
    else{
        prev=project.song[kind+8];project.song[kind+8]=index;
        if(page!=7&&track!=3&&!drum_piano)in->wave=cat;
    }
    if(cat<2&&index>=8){
        const uint8_t *patch=pulse_env[index-8];
        in->volume=patch[1];in->decay=0;
        PRO_BANK(4);
        if(test)memcpy(saved_env,MIX->adsr[ch],5);
        MIX->adsr[ch][0]=1;memcpy(MIX->adsr[ch]+1,patch+2,4);
        PRO_BANK(3);
    }
    if(!playing&&(test||!(options&1))){
        silence();preview_time=clock_read();
        if(cat==9)rack_fire(6+index);
        else if(cat==3)trigger(2,1);
        else if(cat>3)rack_fire(kind);
        else trigger(ch,ch==2||index>=16||index==5?25:37);
    }
    if(test&&cat<2){PRO_BANK(4);MIX->level[ch]=saved_level;if(index>=8||(saved_level>>4))memcpy(MIX->adsr[ch],saved_env,5);PRO_BANK(3);}
    if(test){rack_preview=0;*in=original;if(cat>=3&&cat<9)project.song[kind+8]=prev;}
    else{
        PRO_BANK(15);EX[40+cat]=index+1;PRO_BANK(3);
        if(cat==9||(cat>=3&&(track==3||page==7||drum_piano))){
            track=cat==9?3:2;rack_row=cat==9?index:kind;drum_piano=0;page=7;
        }else track=ch;
        nav=0;dirty=1;
    }
}
// Keep the original drawn-wave favorite (4) when extending the list.
static uint8_t favorite_number(void){
    if(cat!=2||index<3)return index+1;
    return index==BASS_ROWS-1?4:index+2;
}
static uint8_t shown_cat,shown_index;
static void pulse_move(uint8_t e);
static void browser_input(void){
    uint8_t e=proedges,k=prokeys;
    uint8_t shared=cat<=3&&!drum_piano&&page!=7&&(!PU_LOCK||cat==1-BPU);
    // 5 keeps locks, 6 delegates every pattern to the channel.
    if(waiting>=5){
        if(!e)return;
        dirty=1;
        if(e&J_B){waiting=0;b_used=1;return;}
        if(e&J_START){transport();return;}
        if(e&(J_UP|J_DOWN)){waiting=11-waiting;return;}
        if(!(e&J_A))return;
    }
    if(shared&&waiting<2&&(k&J_A)&&(e&J_DOWN)){
        waiting=6;dirty=1;return;
    }
    if(waiting==4){
        run(24,37);if(proarg){waiting=2;shown_cat=255;browser_status=0;}return;
    }
    // Load in place. As in KEEP LOCKS, never clear note or pattern overrides.
    // Suppress release so it cannot load twice or enter the designer.
    if(shared&&waiting<2&&(k&J_A)&&(e&J_LEFT)){
        waiting=2;apply(0);nav=7;browser_status=7;return;
    }
    if(shared&&waiting<2&&(k&J_A)&&(e&J_RIGHT)){
        waiting=4;proarg=cat;run(24,36);dirty=1;return;
    }
    // Recall a favorite directly in any bank, including split PCM groups.
    // Suppress the A release so previewing cannot apply or overwrite a sound.
    if((waiting==3&&(e&J_SELECT))||(waiting<2&&(k&J_A)&&(e&J_UP))||
       (!waiting&&cat<3&&(e&J_SELECT))){
        uint8_t old=index,g=folder();
        PRO_BANK(15);bookmark=EX[favorite_id()];PRO_BANK(3);
        if(bookmark&&bookmark<=count()){
            index=cat==2&&bookmark>=4?(bookmark==4?BASS_ROWS-1:bookmark-2):bookmark-1;
            if(folder()!=g){index=old;bookmark=0;}
        }else bookmark=0;
        waiting=k&J_A?2:0;dirty=1;browser_status=bookmark?4:5;
        if(bookmark)apply(1);
        return;
    }
    if(waiting==3){library_grid(0);return;}
    if(e&J_B){if(rack_plus&&choice==9){waiting=3;field=folder();}else nav=waiting=0;b_used=dirty=1;return;}
    if((e&J_START)&&(k&J_A)&&!playing){waiting=2;browser_status=6;apply(1);dirty=1;return;}
    if(!waiting&&(e&J_SELECT)&&cat>=3){field=folder();waiting=3;dirty=1;return;}
    if(waiting>=5||(waiting==1&&!(k&J_A))){
        if(shared&&waiting==1){
            proarg=cat;run(31,44);
            if(proarg){waiting=5;dirty=1;return;}
        }
        browser_status=0;apply(0);waiting=0;
        if(!browser_status&&cat>=4)EX[0x1f32]=1+rack_row+(track==2?0:6);
        if(cat==9&&!browser_status&&track==3){nav=28;choice=0;}
        else if(cat>3&&!browser_status){nav=7;browser_status=7;dirty=1;}
        else if(cat<=3){
            staff=track=cat<2?cat:2;tab=12;studio=1;focus=mod_page=gesture=0;selected=2;
        }
        return;
    }
    if(waiting==1&&(uint16_t)(clock_read()-since)>100){
        waiting=2;PRO_BANK(15);bookmark=EX[favorite_id()]==favorite_number()?0:favorite_number();
        EX[favorite_id()]=bookmark;PRO_BANK(3);browser_status=bookmark?2:3;dirty=1;return;
    }
    if(waiting==2){if(k&J_A)return;waiting=0;}
    // Press arms the click/hold decision. No pixels change until release or favorite.
    if(e==J_A&&!browser_status){waiting=1;since=clock_read();return;}
    if(!e)return;
    if(playing&&!dirty&&!waiting&&!browser_status&&cat<2&&shown_cat==cat&&shown_index==index&&
       (e==J_UP||e==J_DOWN)&&!(k&(J_A|J_B|J_SELECT|J_START))){
        pulse_move(e);return;
    }
    dirty=1;
    browser_status=0;

    if(e&J_START){transport();return;}
    if(cat>=4&&(e&15)){
        uint8_t g=folder(),j;
        static const uint8_t order[]={1,2,3,4,5,6,7,8,9};
        if(e&(J_LEFT|J_RIGHT)){
            j=cat==9?8:g-1;
            if((page==7||drum_piano)&&!rack_plus){
                if(track!=3&&rack_row==4)choose_group(1+(j+(e&J_LEFT?7:1))%8);
                else if(cat==9)choose_group(e&J_LEFT?8:1);
                else if((j==0&&(e&J_LEFT))||(j==7&&(e&J_RIGHT))){cat=9;index=0;}
                else choose_group(e&J_LEFT?j:j+2);
            }else{
                j=order[(j+(e&J_LEFT?8:1))%9];
                if(j==9){cat=9;index=0;}else choose_group(j);
            }
        }else if(cat==9)index=(index+(e&J_UP?3:1))%4;
        else index=firstId[g]+(index-firstId[g]+sizes[g]+(e&J_UP?-1:1))%sizes[g];
        if(options&1)apply(1);return;
    }
    if(e&(J_LEFT|J_RIGHT)){
        int8_t d=e&J_LEFT?-1:1;
        if(cat<2)cat^=1;
        else if((page==7||drum_piano)&&!rack_plus)cat=track==3?9:4+(cat-4+5+d)%5;
        else if(page==7||track==3||drum_piano)cat=4+(cat-4+6+d)%6;
        else cat=5-cat;
        PRO_BANK(15);index=EX[40+cat];PRO_BANK(3);index=index&&index<=count()?index-1:0;
        if(cat>=3&&cat<9)index=project.song[cat+5];
        if(cat==2)index=bass_row(project.inst[2].wave);
    }
    if(e&J_UP)index=(index+count()-1)%count();
    if(e&J_DOWN)index=(index+1)%count();
    if(e&J_A){waiting=1;since=clock_read();return;}
    if((options&1)||((e&J_SELECT)&&bookmark))apply(1);
}

// Pulse previews use a fixed level of 12. Reuse identical 8x8 cells
// across all four duty cycles instead of uploading 108 tiles on every key.
// Rows include the two margins. Widths are 1, 2, 4 and 6 tiles per cycle.
static const uint8_t pulse_art[]={
    128,0,0,0,128,0,0,0,128,0,0,0,128,0,0,0,
    128,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    255,255,255,255,170,0,0,0,170,0,0,0,170,0,0,0,
    128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,
    255,255,255,255,170,128,128,128,170,128,128,128,170,128,128,128,
    170,0,0,0,170,0,0,0,170,0,0,0,170,0,0,0,
    170,128,128,128,170,128,128,128,170,128,128,128,170,128,128,128,
    170,0,0,0,128,0,0,0,128,0,0,0,128,0,0,0,
    170,128,128,128,128,128,128,128,128,128,128,128,128,128,128,128,
    170,128,128,128,170,128,128,128,170,128,128,128,255,255,255,255,
    170,0,0,0,170,0,0,0,170,0,0,0,255,255,255,255,
    170,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};
static const uint8_t pulse_edge[20]={0,128,129,129,128,129,129,128,129,129,128,129,129,128,129,129,128,129,129,0};
static const uint8_t pulse_map[4][80]={
    {0,130,131,129,128,129,129,128,129,132,131,129,129,128,129,129,128,132,131,0,0,133,131,129,128,129,129,128,129,134,131,129,129,128,129,129,128,134,131,0,0,135,134,133,133,133,133,133,133,136,134,133,133,133,133,133,133,136,134,0,0,128,137,138,138,138,138,138,138,131,137,138,138,138,138,138,138,131,137,0},
    {0,130,130,131,128,129,129,128,129,132,130,131,129,128,129,129,128,132,130,0,0,133,133,131,128,129,129,128,129,134,133,131,129,128,129,129,128,134,133,0,0,135,139,134,133,133,133,133,133,136,135,134,133,133,133,133,133,136,139,0,0,128,129,137,138,138,138,138,138,131,128,137,138,138,138,138,138,131,129,0},
    {0,130,130,130,130,131,129,128,129,132,130,130,130,131,129,129,128,132,130,0,0,133,133,133,133,131,129,128,129,134,133,133,133,131,129,129,128,134,133,0,0,135,139,139,135,134,133,133,133,136,135,139,139,134,133,133,133,136,139,0,0,128,129,129,128,137,138,138,138,131,128,129,129,137,138,138,138,131,129,0},
    {0,130,130,130,130,130,130,131,129,132,130,130,130,130,130,131,128,132,130,0,0,133,133,133,133,133,133,131,129,134,133,133,133,133,133,131,128,134,133,0,0,135,139,139,135,139,139,134,133,136,135,139,139,135,139,134,133,136,139,0,0,128,129,129,128,129,129,137,138,131,128,129,129,128,129,137,138,131,129,0}
};
static void browser_scope(void){
    uint8_t w=shape();
    if(cat<2){
        if(shown_cat>=2){
            set_bkg_data(128,sizeof(pulse_art)/16,pulse_art);
            run(1,0);run(11,29);
        }
        shown_cat=cat;shown_index=index;
        memcpy(screen+60,pulse_edge,20);memcpy(screen+160,pulse_edge,20);
        memcpy(screen+80,pulse_map[w],80);
        return;
    }
    if(shown_cat==cat&&shown_index==index)return;
    shown_cat=cat;shown_index=index;
    proarg=cat<2?cat:cat<4?2:3;
    propmode=cat<3?10:cat==9?6+index:cat-3;
    // Pass the candidate to the renderer without changing the playing patch.
    rack_preview=1+(cat<3?w:index);run(11,14);rack_preview=0;
}
#define UI_SCROLL_LIST
#include "ui_parts.h"
// The pulse bank is already resident. Keep the transport and help rows
// intact while scrolling and service playback between VRAM bursts.
static uint8_t pulse_first(uint8_t n){return n>16?15:n?n-1:0;}
static void pulse_move(uint8_t e){
    uint8_t old=pulse_first(index),prev=index-old,i,y,first,next,w=shape();
    dirty=1;
    index=e==J_DOWN?(index==18?0:index+1):(index?index-1:18);
    first=pulse_first(index);
    number(15,2,index+1);set_bkg_tiles(15,2,2,1,screen+55);
    shown_index=index;
    // The edges move only between the two pulse widths, twice per chart.
    // Include the vertical stroke at the last column of each changed range.
    next=shape();
    if(w!=next){
        memcpy(screen+80,pulse_map[next],80);
        proarg=w;propmode=next;run(35,24);
    }
    scroll_rail(7,index,19);
    for(i=0;i<4;i++){
        uint8_t *row=screen+180+40*i;
        run(1,0);y=9+2*i;
        if(first!=old){
            memset(row+2,0,16);text(3,y,label(first+i));
            if(bookmark==first+i+1)row[17]=10;
        }
        row[1]=i==index-first?30:6;
        if(first!=old)set_bkg_tiles(1,y,19,1,row+1);
        else{set_bkg_tile_xy(1,y,row[1]);set_bkg_tile_xy(19,y,row[19]);}
        if(i<3)set_bkg_tile_xy(19,y+1,row[39]);
        if(_cpu==CGB_TYPE&&prev!=index-first&&(i==prev||i==index-first)){
            uint8_t *a=attributes+181+40*i;
            memset(a,i==prev?0:9,17);
            VBK_REG=1;set_bkg_tiles(1,y,17,1,a);VBK_REG=0;
        }
    }
    run(1,0);dirty=0;
}
static void browser_draw(uint8_t c){
    uint8_t i,x,v,y,n=count(),first=index>1?index-1:0,t=128;
    uint8_t g=folder(),grouped=cat>=3&&cat<9,base=grouped?firstId[g]:0;
    if(waiting>=5){
        proarg=cat;propmode=waiting;run(31,46+c);
        if(!c)text(2,4,label(index));
        return;
    }
    if(waiting==4){run(24,38+c);return;}
    if(waiting==3){library_grid(c?2:1);return;}
    if(grouped)n=sizes[g];
    if(n<=4)first=base;
    else if(first<base)first=base;
    else if(first>base+n-4)first=base+n-4;
    if(!c){
        memset(screen+40,0,320);text(1,2,"<");text(3,2,grouped?folders[g]:cats[cat]);text(12,2,">");number(15,2,index-base+1);tile(17,2,15);number(18,2,n);
        PRO_BANK(15);bookmark=EX[favorite_id()];PRO_BANK(3);
        if(cat==2&&bookmark>=4)bookmark=bookmark==4?BASS_ROWS:bookmark-1;
        browser_scope();
        if(cat>=2)for(y=3;y<=8;y++){uint8_t *out=screen+20*y+1;for(x=0;x<18;x++)*out++=t++;}
        if(n>4)scroll_rail(7,index-base,n);
        for(i=0;i<4&&i<n;i++){
            y=9+2*i;v=i+first;tile(1,y,index==v?30:6);text(3,y,label(v));if(bookmark==v+1)tile(17,y,10);
        }
        proarg=browser_status;propmode=cat;run(24,30);
    }else{
        memset(attributes+40,0,320);memset(attributes+40,8,20);
        memset(attributes+60,cat<2?cat+2:cat<4?5:4,120);
        for(y=9;y<=15;y++)attributes[20*y+19]=1;
        memset(attributes+181+40*(index-first),9,17);memset(attributes+320,8,40);
    }
}
static void samples(uint8_t op){
    if(op==3){
        shown_cat=255;waiting=browser_status=0;cat=page==7||drum_piano?track==3?9:3+rack_row:track==3?7:track==2?project.inst[2].wave==3?3:2:track;
        index=cat>=3&&cat<9?project.song[cat+5]:cat==9?rack_row:0;
        if(page==7||drum_piano){
            uint8_t f=rack_voice(rack_row+(track==2?0:6));
            cat=f<6?3+f:9;index=f<6?project.song[8+rack_row]:f-6;
            if(rack_plus){cat=4;index=0;}
        }
        if(cat<2){PRO_BANK(15);index=EX[40+cat];PRO_BANK(3);index=index&&index<=19?index-1:0;}
        if(cat==2){index=bass_row(project.inst[2].wave);}
        return;
    }
    if(!op)browser_input();else browser_draw(op==2);
}
// Playlist tile set. Three compact numerals, a selected corner, empty
// sockets, and four step thumbnails per clip. Source is a 2bpp pixel map.
// Keep P09 and two-digit clips filled all the way to the right edge.
static const uint8_t end_digits[]={
    0,0,254,254,230,230,218,218,194,194,250,250,198,198,254,254,
    0,0,254,254,230,230,218,218,218,218,218,218,230,230,254,254,
    0,0,255,255,247,247,231,231,247,247,247,247,227,227,255,255
};
static const uint8_t playlist_art[]={
    0,0,255,255,199,199,219,219,199,199,223,223,223,223,255,255,
    0,0,255,255,231,231,219,219,219,219,219,219,231,231,255,255,
    0,0,254,254,246,246,230,230,246,246,246,246,226,226,254,254,
    0,0,254,254,198,198,250,250,230,230,222,222,194,194,254,254,
    0,0,254,254,198,198,250,250,230,230,250,250,198,198,254,254,
    0,0,254,254,218,218,218,218,194,194,250,250,250,250,254,254,
    0,0,254,254,194,194,222,222,198,198,250,250,198,198,254,254,
    0,0,254,254,226,226,222,222,198,198,218,218,230,230,254,254,
    0,0,254,254,194,194,250,250,246,246,238,238,238,238,254,254,
    0,0,254,254,230,230,218,218,230,230,218,218,230,230,254,254,
    // Tile 138 is a chain link. Pattern numbers use only 130..137.
    0,0,113,113,238,238,210,210,165,165,151,151,187,187,199,199,
    0,0,127,127,255,255,255,255,255,255,255,255,255,255,255,255,
    0,0,95,95,207,207,199,199,195,195,199,199,207,207,223,223,
    0,0,255,0,128,0,128,0,128,0,128,0,128,0,128,0,
    0,0,255,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,254,0,2,0,2,0,2,0,2,0,2,0,2,0,
    128,0,128,0,128,0,128,0,128,0,128,0,255,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,255,0,0,0,
    2,0,2,0,2,0,2,0,2,0,2,0,254,0,0,0,
    254,0,254,0,254,0,254,0,254,0,254,0,254,0,0,0,
    254,0,254,128,254,128,254,128,254,128,254,128,254,0,0,0,
    254,0,254,32,254,32,254,32,254,32,254,32,254,0,0,0,
    254,0,254,160,254,160,254,160,254,160,254,160,254,0,0,0,
    254,0,254,8,254,8,254,8,254,8,254,8,254,0,0,0,
    254,0,254,136,254,136,254,136,254,136,254,136,254,0,0,0,
    254,0,254,40,254,40,254,40,254,40,254,40,254,0,0,0,
    254,0,254,168,254,168,254,168,254,168,254,168,254,0,0,0,
    254,0,254,2,254,2,254,2,254,2,254,2,254,0,0,0,
    254,0,254,130,254,130,254,130,254,130,254,130,254,0,0,0,
    254,0,254,34,254,34,254,34,254,34,254,34,254,0,0,0,
    254,0,254,162,254,162,254,162,254,162,254,162,254,0,0,0,
    254,0,254,10,254,10,254,10,254,10,254,10,254,0,0,0,
    254,0,254,138,254,138,254,138,254,138,254,138,254,0,0,0,
    254,0,254,42,254,42,254,42,254,42,254,42,254,0,0,0,
    254,0,254,170,254,170,254,170,254,170,254,170,254,0,0,0
};
static void playlist_grid(uint8_t color){
    uint8_t x,y,b,j,p,pos,xx,yy,mask,sel,c;
    uint16_t beats,off;
    uint8_t follow=EX[0x1f88]&&song_mode;
    if(color){
        memset(attributes+60,6,20);memset(attributes+80,8,20);
        for(x=0;x<16;x++)attributes[64+x]=!follow&&x==cursor?1:x<project.length?2:6;
        memset(attributes+84+4*(cursor&3),9,4);
        memset(attributes+260,0,20);memset(attributes+260,3,7);
    }else{
        // The editor uses pitch thumbnails. Only transport needs the
        // sixteen fixed rhythm masks at the end of the tile set.
        if(bank38)set_bkg_data(163,3,end_digits);
        set_bkg_data(128,follow?sizeof(playlist_art)/16:19,playlist_art);
        text(0,3,"MAP");text(0,4,"BAR");
        for(x=0;x<16;x++)tile(4+x,3,x==cursor?104:x<project.length?97:96);
        text(0,13,"BAR");number(4,13,cursor+1);
        text(8,13,"LEN");number(12,13,project.length);
        if(cursor>=project.length)text(16,13,"OUT");
        text(0,14,"B+A:CLEAR B+" PAD_LR ":PAT");

    }
    for(x=0;x<4;x++){
        if(playing)run(1,0);
        pos=(cursor&12)+x;xx=4+4*x;
        if(!color){
            number(xx+1,4,pos+1);
            if(pos==cursor)tile(xx,4,30);
            if(playing&&song_mode&&song_pos==pos)tile(xx+3,4,97);
        }
        for(y=0;y<4;y++){
            yy=5+y*2;p=clip_get(y,pos);sel=!follow&&pos==cursor&&y==track;off=20*yy+xx;
            if(sel&&!color){
                if(p<8){text(0,15,"B+START:OPEN P");number(14,15,p+1+8*bank38);}
                else text(0,15,"EMPTY   B+" PAD_UD ":LENGTH");
            }
            if(color){
                if(!x){
                    memset(attributes+off-4,(track==y?10:2)+(y<2?y:5-y),4);
                    memset(attributes+off+16,6,4);
                }
                c=2+(y<2?y:5-y);
                // Follow redraws data only. Give even empty slots their track
                // palette now, so a page turn never leaves a clip grey.
                memset(attributes+off,p<8||sel||follow?c:6,4);
                memset(attributes+off+20,p<8||follow?c:6,4);
                if(sel&&p<8){
                    PRO_BANK(4);c=MIX->colors[p];PRO_BANK(3);
                    if(c&&c<=4)attributes[263]=1+c;
                }
                continue;
            }
            if(!x){proarg=y;propmode=yy;run(24,43);}
            if(p>=8){
                if(follow)continue;
                for(b=0;b<4;b++){
                    tile(xx+b,yy,sel?(b==0?30:0):141+(b==0?0:b==3?2:1));
                    tile(xx+b,yy+1,144+(b==0?0:b==3?2:1));
                }
                continue;
            }
            if(sel){PRO_BANK(4);if(MIX->colors[p])tile(3,13,97);PRO_BANK(3);}
            tile(xx,yy,sel?140:139);tile(xx+1,yy,128);
            tile(xx+2,yy,bank38&&p?165:129);tile(xx+3,yy,!bank38?130+p:!p?163:p==1?164:128+p);
            if(!follow)continue;
            beats=0;
            if(y==3)for(j=0;j<10;j++)beats|=project.hits[p][j];
            for(b=0;b<4;b++){
                mask=beats&15;beats>>=4;
                for(j=0;j<4;j++)if(project.notes[p][y][4*b+j])mask|=1<<j;
                tile(xx+b,yy+1,147+mask);
            }
        }
    }
}
// Estimate playback in eighths of a sequencer step. One CGB step
// consumes stride * 120 / BPM packed bytes. DMG uses half that rate.

static void chain_view(uint8_t color){
    static const uint8_t sizes[]={1,2,3,4,8,16};
    uint8_t x,y,n=bars(),p=part(bar_cursor),i,active;
    uint16_t drums=0;
    if(color){
        memset(attributes+20,0,340);memset(attributes+20,9,20);
        for(i=0;i<6;i++)memset(attributes+62+3*i,n==sizes[i]?9:8,3);
        memset(attributes+100,8,20);
        for(x=0;x<16;x++){
            attributes[142+x]=1;
            attributes[122+x]=x==bar_cursor?9:x<n?2:6;
        }
        memset(attributes+160,3,20);memset(attributes+170,1,10);
        for(y=0;y<4;y++)for(x=0;x<20;x++){
            uint16_t j=200+20*y+x;
            attributes[j]=x<4||screen[j]==97?2+(y<2?y:5-y):(x&4)?6:7;
        }
        return;
    }
    memset(screen+20,0,340);text(1,1,"PATTERN BARS");text(15,1,"P");number(16,1,pattern+1+8*bank38);
    for(i=0;i<6;i++){
        x=2+3*i;if(n==sizes[i])tile(x,3,30);
        if(i==5)number(x+1,3,16);else tile(x+1,3,16+sizes[i]);
    }
    text(2,5,"1   5   9   13");
    for(x=0;x<16;x++){
        if(x==bar_cursor)tile(2+x,7,30);
        tile(2+x,6,x<n?17+part(x):13);
    }
    text(1,8,"BAR");number(5,8,bar_cursor+1);tile(8,8,30);
    text(10,8,"PAT");number(14,8,p+1+8*bank38);
    for(i=0;i<10;i++)drums|=project.hits[p][i];
    for(y=0;y<4;y++){
        proarg=y;propmode=y+10;run(24,43);
        for(x=0;x<16;x++){
            uint8_t slow=y<2?project.mode[p]&64:project.chain[p][1]&(y==2?8:128);
            uint8_t at=slow?x>>1:x;
            active=(!slow||!(x&1))&&(project.notes[p][y][at]||(y==3&&(drums&(1u<<at))));
            tile(x+4,y+10,active?97:(x&4)?105:96);
        }
    }
    text(0,9,"SEL:HALF");
    if(project.mode[p]&64)text(9,9,"K+P");
    if(project.chain[p][1]&8)text(13,9,"BAS");
    if(project.chain[p][1]&128)text(17,9,"DRM");
    if(!(project.mode[p]&64)&&!(project.chain[p][1]&136))text(9,9,"OFF");
    text(1,14,"A:CHANGE LENGTH");
    text(1,15,PAD_LR ":CHOOSE BAR");
    text(1,16,!bar_cursor&&(project.mode[pattern]&128)?"01:BASE PATTERN":PAD_UD ":CHANGE PATTERN");
    text(1,17,"B:ROLL START:PLAY");
}
#include "backstack.h"
// Playback uses fixed activity tiles so page turns never upload clip art.
static void follow_playlist(void){
    uint8_t x,y,b,p,col,base=song_pos&12;
    uint8_t *line;
    if(!play_step){
    number(17,0,song_pos+1);number(4,13,song_pos+1);
    run(23,52);
    set_bkg_tiles(17,0,2,1,screen+17);set_bkg_tiles(4,13,16,1,screen+264);
    for(x=0;x<16;x++)screen[64+x]=x==song_pos?104:x<project.length?97:96;
    for(x=0;x<4;x++){
        col=84+4*x;
        screen[col]=x==(song_pos&3)?30:0;number(5+4*x,4,base+x+1);
        screen[col+3]=x==(song_pos&3)?97:0;
        memset(attributes+col,x==(song_pos&3)?9:8,4);
    }
    set_bkg_tiles(4,3,16,1,screen+64);
    set_bkg_tiles(4,4,16,1,screen+84);
    if(_cpu==CGB_TYPE){
        VBK_REG=1;set_bkg_tiles(4,4,16,1,attributes+84);VBK_REG=0;
    }
    if(EX[0x1f8c]==base+1)return;
    EX[0x1f8c]=base+1;
    EX[0x1f8b]=1;
    }
    y=EX[0x1f8b]-1;
    if(y<4){
        EX[0x1f8b]=y==3?0:y+2;
        line=screen+104+40*y;
        for(x=0;x<4;x++){
            p=clip_get(y,base+x);col=4*x;
            if(p>=8){memset(line+col,0,4);memset(line+col+20,0,4);continue;}
            line[col]=139;line[col+1]=128;line[col+2]=bank38&&p?165:129;line[col+3]=!bank38?130+p:!p?163:p==1?164:128+p;
            if(y==3){
                uint16_t hits=0;
                for(b=0;b<10;b++)hits|=project.hits[p][b];
                for(b=0;b<4;b++,hits>>=4)line[col+20+b]=147+(hits&15);
                continue;
            }
            for(b=0;b<4;b++){
                uint8_t *n=project.notes[p][y]+4*b;
                line[col+20+b]=147+(n[0]?1:0)+(n[1]?2:0)+(n[2]?4:0)+(n[3]?8:0);
            }
        }
        set_bkg_tiles(4,5+2*y,16,1,line);
        set_bkg_tiles(4,6+2*y,16,1,line+20);
    }
}
void library_bank(uint8_t op){
    if(op==20){
        uint8_t group=proarg;
        static const uint8_t starts[]={0,1,2,4,5,8,12,14,16};
        samples(3);
        if(group==10){cat=3;index=project.song[8];}
        else if(group==9){cat=2;index=bass_row(project.inst[2].wave);}
        else if(group==11){cat=7;waiting=3;field=1;}
        else if(group==12){cat=9;index=0;}
        else if(group<9){cat=track;index=starts[group];}
        else{if(cat>=3)waiting=3;proedges=J_SELECT;prokeys=0;browser_input();}
        return;
    }
    if(op==21){waiting=3;browser_status=index=0;shown_cat=255;cat=7;field=1;return;}
    if(op==18||op==19){
        waiting=browser_status=0;shown_cat=255;cat=op==19?9:4;index=0;
        if(!rack_plus){
            uint8_t f=rack_voice(track==3?6+rack_row:rack_row);
            if(op==19&&track==3)index=f-6;
            if(op==18&&track==2){cat=3+f;index=project.song[8+rack_row];}
        }
        return;
    }
    if(op==17){follow_playlist();return;}
    if(op==15||op==16){backstack(op==16);return;}
    if(op==13||op==14){chain_view(op==14);return;}
    if(op==12){PRO_BANK(4);memcpy(wave_plot+38,MIX->mod,12);PRO_BANK(3);run(31,48);return;}
    if(op==10||op==11){playlist_grid(op==11);return;}
    if(op>=6){samples(op-6);return;}
    run(16,40+op);
}
