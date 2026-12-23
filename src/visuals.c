#pragma bank 21
#include "studio.h"
#include "bass.h"
extern uint8_t arpnote[3];
uint8_t is_noise(uint8_t k);
#include "monitor.h"
#include "detail.h"

// Palette indexes are also used by the raised lettering in CGB VRAM bank 1.
#define ROW(bg,well,edge,ink) bg,well,edge,ink
#define ST(c) ROW(RGB(2,3,5),RGB(7,9,12),RGB(13,16,19),c)
#define CL(c) ROW(RGB(3,5,6),RGB(8,11,12),RGB(16,19,19),c)
#define DM(c) ROW(RGB(3,5,3),RGB(8,11,6),RGB(17,21,10),c)
static const uint16_t palettes[][32]={
 {ST(RGB(29,30,31)),ST(RGB(31,18,4)),ST(RGB(17,31,9)),ST(RGB(10,26,31)),
  ST(RGB(31,19,4)),ST(RGB(26,16,31)),RGB(2,3,5),RGB(4,6,9),RGB(8,12,16),RGB(20,25,29),
  RGB(2,3,5),RGB(7,9,12),RGB(15,10,7),RGB(31,19,4)},
 {CL(RGB(29,31,30)),CL(RGB(31,21,9)),CL(RGB(18,30,17)),CL(RGB(14,26,29)),
  CL(RGB(31,19,10)),CL(RGB(27,20,30)),RGB(3,5,6),RGB(5,7,9),RGB(10,14,16),RGB(21,26,26),
  RGB(3,5,6),RGB(8,11,12),RGB(17,11,9),RGB(31,19,10)},
 {DM(RGB(27,31,17)),DM(RGB(31,31,22)),DM(RGB(23,30,12)),DM(RGB(26,31,17)),
  DM(RGB(30,31,17)),DM(RGB(20,28,12)),RGB(3,5,3),RGB(5,8,4),RGB(11,15,8),RGB(18,24,10),
  DM(RGB(26,31,14))}
};
static const uint8_t colors[]={2,3,5,4};
static void palette(void){
    uint8_t theme=(options>>5)&3,group=1+theme+(nav>=3?4:0);
    // Pocket Worm owns palette 2. Reload the selected theme after exit.
    if(nav==15){EX[0x1f70]=0;return;}
    if(_cpu!=CGB_TYPE||EX[0x1f70]==group)return;
    EX[0x1f70]=group;
    set_bkg_palette(0,8,palettes[theme]);
    if(nav>=3)set_bkg_palette(7,1,palettes[theme]);
}
// Home is its own screen. Keep the transport visible and reserve the last
// two rows for controls. The five symbols follow the action order in desktop.
static const uint8_t home_art[]={
    0,0,64,64,112,112,124,124,112,112,64,64,0,0,0,0,
    0,0,24,24,24,24,126,126,126,126,24,24,24,24,0,0,
    0,0,112,112,136,136,254,254,130,130,130,130,254,254,0,0,
    0,0,238,238,238,238,238,238,0,0,238,238,238,238,0,0,
    0,0,24,24,90,90,126,126,231,231,126,126,90,90,24,24,
    0,0,8,8,10,10,42,42,170,170,170,170,170,170,0,0,
    0,0,32,32,160,160,168,168,170,170,170,170,170,170,0,0,
    0,0,0,0,0,0,255,255,0,0,0,0,0,0,0,0,
};
static void home_view(uint8_t color){
    static const uint8_t tint[]={2,3,4,5,0};
    uint8_t i,y;
    if(!color){
        set_bkg_data(228,8,home_art);
        memset(screen+20,0,80);
        tile(2,2,233);tile(3,2,234);text(5,2,"POCKET DAW");
        tile(16,2,233);tile(17,2,234);
        for(i=1;i<19;i++)tile(i,3,235);
        for(i=0;i<5;i++){
            y=5+2*i;
            {uint8_t j;for(j=13;j>3;j--)screen[y*20+j+1]=screen[y*20+j-1];}
            tile(2,y,228+i);tile(3,y,0);tile(4,y,0);
            tile(1,y,choice==i?30:0);tile(17,y,0);
        }
        text(1,16,PAD_UD ":CHOOSE  A:OPEN ");
        text(0,17,"B:BACK  " PAD_RIGHT ":FIRST BEAT");
    }else{
        memset(attributes+20,0,300);memset(attributes+40,1,20);
        attributes[42]=2;attributes[43]=3;attributes[56]=5;attributes[57]=4;
        memset(attributes+60,6,20);
        for(i=0;i<5;i++){
            y=5+2*i;
            if(choice==i)memset(attributes+y*20,9,20);
            attributes[y*20+2]=tint[i];
        }
        memset(attributes+320,8,40);
    }
}
// Filled slide key with a dark rising triangle, recessed base and optional roll digit.
static const uint8_t slide_art[]={
    0,0,254,254,250,250,242,242,226,226,254,254,0,254,0,0,
    // Fit a 3x5 digit and an upper-right triangle on a one-step slide.
    // The dim pixel on row four separates the two shapes on both displays.
    255,255,143,143,237,237,137,137,177,185,143,143,0,255,0,0,
    255,255,143,143,237,237,137,137,225,233,143,143,0,255,0,0,
    255,255,175,175,173,173,137,137,225,233,239,239,0,255,0,0,
    0,0,126,126,122,122,114,114,98,98,126,126,0,126,0,0
};
// Keep locked pitch slots muted, with a thin guide to the active key and step.
static const uint8_t roll_guides[]={
    0,0,126,0,126,0,126,0,126,126,126,0,126,0,126,0,
    0,0,127,0,127,0,127,0,127,127,127,0,127,0,127,0,
    0,0,0,0,0,0,0,0,60,0,0,0,0,0,0,0,
    // Column guide, single hit, onset, sustain, end, selected sustain, ghost.
    24,0,126,24,126,24,126,24,126,24,126,24,126,24,24,0,
    0,0,126,126,126,66,126,126,126,126,126,126,0,126,0,0,
    0,0,127,127,127,64,127,127,127,127,127,127,0,127,0,0,
    0,0,255,255,255,0,255,255,255,255,255,255,0,255,0,0,
    0,0,254,254,254,2,254,254,254,254,254,254,0,254,0,0,
    24,24,255,255,195,0,195,0,195,0,195,0,255,255,24,24,
    0,0,0,0,126,0,0,126,0,126,126,0,0,0,0,0
};
static void slide_keys(void){
    uint8_t x,y,n=0,i,c;
    uint16_t bits;if(track>=3||drum_piano)return;
    GET_SLIDES(bits,pattern,track);if(!bits)return;
    // Invalidate with the other piano art. Avoid uploading on every cursor move.
    if(!(EX[0x1f82]&2)){set_bkg_data(160,5,slide_art);EX[0x1f82]|=2;}
    // Match the pitched target and half-time boundary in engine.c.
    c=(pattern<8&&(track==2?(project.chain[pattern][1]&8):(project.mode[pattern]&64)))?8:16;
    for(i=0;i<c;i++){
        uint8_t t;
        if(!project.notes[pattern][track][i]||!(bits&(1u<<i)))continue;
        for(x=i+1;x<c;x++){
            n=project.notes[pattern][track][x];
            if(n&&n<=96)break;
        }
        // The footer refers to the source under the cursor, including its tail.
        if(cursor>=i&&cursor<i+project.lengths[pattern][track][i]&&
           screen[320]=='S'-32&&screen[333]=='N'-32){
            if(x<c){tile(14,16,30);number(15,16,x+1);}
            else text(14,16,">--");
        }
        if(x==c){tile(4+i,3,62);continue;}
        if(n<floor_note||n>=floor_note+12){tile(4+x,3,n<floor_note?54:62);continue;}
        y=15+floor_note-n;
        // Keep roll digits on the head and mark the last visible cell.
        t=x;
        while(x<15&&x+1<t+project.lengths[pattern][track][t]&&!project.notes[pattern][track][x+1])x++;
        if(x!=t){tile(4+x,y,160);continue;}
        t=screen[20u*y+4+x];
        tile(4+x,y,t>=130&&t<=132?t+31:t>=18&&t<=20?t+143:164);
    }
}
static void roll(uint8_t color){
    uint8_t i,x,c=drum_piano?4:colors[track];
    uint8_t *cell=screen+84;
    if(!color){
        // Carry ghost notes through their actual lengths, under the active take.
        if(!(options&8))for(i=0;i<3;i++)if((drum_piano||i!=track)&&(i||!PU_LOCK)){
            uint8_t end=0,pitch=0,*notes=project.notes[pattern][i],*lengths=project.lengths[pattern][i];
            for(x=0;x<16;x++){
                uint16_t pos;
                if(notes[x]){
                    pitch=notes[x];end=x+lengths[x];
                }
                if(x>=end||pitch<floor_note||pitch>=floor_note+12)continue;
                pos=20u*(15+floor_note-pitch)+4+x;
                // The 130..132 tiles are actual notes with repeats, never blanks.
                if(playing&&drum_piano){
                    if((uint8_t)(screen[pos]-108)<4||(uint8_t)(screen[pos]-167)<4)screen[pos]=176;
                }else if((screen[pos]>=108&&screen[pos]<=111)||screen[pos]==100||screen[pos]==106)screen[pos]=110;
            }
        }
        text(0,3,"S");number(1,3,cursor+1);
        if(!drum_piano&&track<3)text(0,2,track==0?"PU1  ":track==1?"PU2  ":PU_LOCK?"PU1  ":project.inst[2].wave==3?"808  ":"BASS ");
        if(!(EX[0x1f82]&1)){set_bkg_data(167,10,roll_guides);EX[0x1f82]|=1;}
        if(playing&&drum_piano)return; // drum_grid has drawn the guides
        if(!drum_piano&&track<3){
            if(playing)run(1,0);
            run(23,42);
        }
        // Walk only the 16 grid cells per row. The next four tiles are keys.
        for(i=0;i<12;i++,cell+=4){
            if(playing&&!(i&3))run(1,0);
            for(x=0;x<16;x++,cell++){
                uint8_t v=*cell;
                if((v&252)==108){
                    if(v==110)*cell=176;
                    else if(i==row)*cell=(x&3)?167:168;
                    else if(x==cursor)*cell=170;
                }else if(v==100||v==106)*cell=169;
                else if(v==103)*cell=x<15&&cell[1]==107?172:171;
                else if(v==107)*cell=x==cursor&&i==row?175:x<15&&cell[1]==107?173:174;
            }
        }
    }
    if(color){
        uint8_t *ink=attributes+84;
        uint8_t focus=!playing&&EX[0x1f49]==1?2*(cursor&7):cursor;
        if(!drum_piano&&screen[49]==44&&screen[53]==54){
            memset(attributes+45,c,3);memset(attributes+49,0,3);
            memset(attributes+53,3,3);memset(attributes+57,1,2);
        }
        memset(attributes+60,8,20);
        memset(attributes+60,8+c,3);
        attributes[64+cursor]=9;
        if(playing&&drum_piano){
            // The common keyboard pass clears the left edge after drum_ink.
            memset(attributes+80+20u*row,8+c,4);
            return;
        }
        for(i=0;i<12;i++,cell+=4,ink+=4){
            if(playing&&!(i&3))run(1,0);
            if(i==row)memset(ink-4,8+c,4);
            for(x=0;x<16;x++,cell++,ink++){
                uint8_t t=*cell;
                // Plain background cells already have the correct palette.
                if((t&252)==108){if(t==110)*ink=6;continue;}
                if((uint8_t)(t-167)<3||t==176)*ink=6;
                else if((uint8_t)(t-170)<5||t==103||t==107||(uint8_t)(t-130)<3)*ink=c;
                else if(t==98||t==104||t==175||(uint8_t)(t-18)<3)*ink=1;
                else if((uint8_t)(t-160)<5)*ink=x==focus&&i==row?1:c;
            }
        }
        return;
    }
    slide_keys();
}
extern volatile uint8_t footer_line;
// Keep normal bevels in headers and selected rows. Only the help panel is flat.
static void help_panel(uint8_t op){
    uint8_t first=op==30?(footer_line+1)>>3:op==31?16:14;
    uint8_t *p=screen+20u*first,*end=screen+(op==32?320:360);
    // Quick Edit, Help and Rec Live bypass chrome(). Match their flat
    // CGB panel with a single DMG palette split at the same row.
    if(_cpu!=CGB_TYPE){footer_line=8*first-1;return;}
    while(p<end){
        if(*p>=65&&*p<=68)*p+=99; // arrow copies on flat tiles 164..167
        else if(*p<64)*p+=160;
        p++;
    }
}
// Bank 3 transient view state. Never write the playback position into a song.
static void follow_view(uint8_t op){
    uint8_t *v=EX+0x1f87,p;
    if(op==28){
        if(v[1]){cursor=v[2];pattern=v[3];v[1]=0;}
        if(playing&&!studio&&!nav&&!tools_open&&!sound_dialog&&!confirm_action&&!selecting&&!phrase_place&&
           (page==0||page==1||page==7))set_bkg_tile_xy((page==1?4:3)+play_step,3,97);
        return;
    }
    v[1]=0;
    if(!playing||studio||nav||tools_open||sound_dialog||confirm_action||selecting||phrase_place||v[0]||
       (page!=0&&page!=1&&page!=2&&page!=7))return;
    v[1]=1;v[2]=cursor;v[3]=pattern;
    if(page==2){if(song_mode)cursor=song_pos;return;}
    p=source_pat(page==7||drum_piano?3:track);
    if(p<8)pattern=p;
}
static void live_rows(void){
    uint8_t y,x,k,p,*out=screen+103;
    for(y=0;y<4;y++,out+=60){
        uint16_t active=0;
        uint8_t *notes;
        if(!y&&PU_LOCK)continue;
        if(y==2)run(1,0);
        p=source_pat(y);
        if(y==3&&p<8)for(k=0;k<10;k++)active|=project.hits[p][k];
        notes=project.notes[p&7][y];
        for(x=0;x<16;x++){
            out[x]=p<8&&(notes[x]||(active&1))?97:(x&4)?105:96;
            active>>=1;
        }
        if(zone&&track==y)out[cursor]=out[cursor]==97?104:98;
    }
}
// Uncommitted notes have a hollow, dashed outline even on monochrome LCDs.
// The gap on the last tile keeps repeated notes at the same pitch distinct.
static const uint8_t paste_art[]={
    0,0,206,206,130,130,130,130,130,130,130,130,206,206,0,0,
    0,0,204,204,128,128,128,128,128,128,128,128,204,204,0,0,
    0,0,204,204,0,0,0,0,0,0,0,0,204,204,0,0,
    0,0,206,206,2,2,2,2,2,2,2,2,206,206,0,0
};
extern uint8_t phrase_notes[16],phrase_lengths[16],phrase_count,paste_error;
extern int8_t phrase_transpose;
static void paste_ghost(uint8_t color){
    uint8_t i,x,len,j,c=paste_error?1:drum_piano?4:colors[track];
    if(color){
        memset(attributes+40,0,20);
        memset(attributes+40,c,5);
        memset(attributes+64+cursor,c,phrase_count);
    }else{
        if(!(EX[0x1f82]&4)){
            set_bkg_data(177,4,paste_art);
            EX[0x1f82]|=4;
        }
        text(0,2,"GHOST S00-00 SEL+" PAD_LR "  ");
        number(7,2,cursor+1);number(10,2,cursor+phrase_count);number(18,2,phrase_count);
    }
    // Keep arrange.c's arrows on the ruler for off-screen pitches.
    for(i=0;i<phrase_count;i++)if(phrase_notes[i]){
        int16_t n=(int16_t)phrase_notes[i]+phrase_transpose;
        uint16_t pos;
        if(n<floor_note||n>=floor_note+12)continue;
        x=4+cursor+i;
        pos=20u*(uint8_t)(15+floor_note-n)+x;
        len=drum_piano?1:phrase_lengths[i];
        if(!len)len=1;
        if(len>20-x)len=20-x;
        if(color)memset(attributes+pos,c,len);
        else{
            screen[pos]=len==1?177:178;
            for(j=1;j<len;j++)screen[pos+j]=j==len-1?180:179;
        }
    }
}
void visuals(uint8_t op){
    uint8_t i,y,x,c,color=op==2;
    if(op==25){slide_keys();return;}
    if(op==26){
        uint8_t p=source_pat(page==7||drum_piano?3:track),save=pattern;
        if(!page){
            if(song_mode)number(17,0,song_pos+1);
            else if(p<8)number(17,0,p+1);
            live_rows();
            for(i=0;i<4;i++)set_bkg_tiles(3,5+3*i,16,1,screen+103+60*i);
            if(_cpu==CGB_TYPE){
                run(24,69);VBK_REG=1;
                for(i=0;i<2;i++)set_bkg_tiles(3,5+3*i,16,1,attributes+103+60*i);
                VBK_REG=0;
            }
        }else{
            if(p<8){pattern=p;text(14,0,"PAT");number(17,0,p+1);}
            else text(14,0,"REST ");
            if(page==7)run(15,6);else run(18,23);
            pattern=save;
        }
        set_bkg_tiles(14,0,5,1,screen+14);return;
    }
    if(op==27||op==28){follow_view(op);return;}
    if(op>=30){help_panel(op);return;}
    if(op>=6){monitor_view(op);return;}
    if(op>=3){
        options=(options&31)|((((options>>5)+(op==3?1:2))%3)<<5);
        PRO_BANK(15);EX[2]=options;PRO_BANK(3);dirty=1;palette();return;
    }
    if(color)palette();
    if(studio||nav||page!=1||tools_open||sound_dialog||confirm_action)EX[0x1f82]=0;
    else if(phrase_place){paste_ghost(color);return;}
    if(studio||nav||page!=2||tools_open||sound_dialog||confirm_action)EX[0x1f71]=0;
    if(nav==3&&!studio){home_view(color);return;}
    if(nav==15||nav==29||tools_open||sound_dialog||confirm_action||selecting||phrase_place)return;
    if(nav==6&&!mixpage&&color){
        for(i=0;i<5;i++){
            x=i*4;c=i?colors[i-1]:0;
            memset(attributes+60+x,c+8,4);
            for(y=4;y<12;y++){
                attributes[20*y+x+1]=attributes[20*y+x+2]=strip==i?0:c;
                attributes[20*y+x]=y==4?4:y<7?1:2;
            }
            memset(attributes+240+x,strip==i?8:c,4);
        }
        memset(attributes+300,8,60);
    }
    if(color&&nav==8&&track<2)run(24,66);
    if(color&&studio&&tab==12&&!mod_page&&staff<2)run(24,67);
    if(studio||nav)return;
    if(!color&&EX[0x1f88]){
        if(!page)live_rows();
        if(song_mode&&(page==0||page==2)){text(14,0,"BAR");number(17,0,song_pos+1);}
        if((page==1||page==7)&&source_pat(page==7||drum_piano?3:track)>=8)text(14,0,"REST ");
    }
    if(page==1){
        uint8_t zoom=!playing&&EX[0x1f49]==1;
        roll(color);
        if(color&&!drum_piano&&track<2)run(24,64);
        if(color&&!drum_piano&&track==2)run(25,209);
        if(zoom&&!color){
            for(y=3;y<16;y++){
                uint8_t *line=screen+20u*y+4;
                // Copy in the direction that never overwrites unread steps.
                for(i=0;i<8;i++){
                    uint8_t a,b;
                    x=cursor<8?7-i:i;
                    a=b=line[(cursor&8)+x];
                    if(y==3)b=0;
                    else if(a==171){a=172;b=174;}
                    else if(a==172||a==175)b=173;
                    else if(a==174)a=173;
                    else if(a>=160&&a<=164){if(a>=161&&a<=163)a-=31;else a=172;b=160;}
                    else if((a>=130&&a<=132)||(a>=18&&a<=20)||a==104)b=174;
                    else if(a==98)b=167;
                    line[x+x]=a;line[x+x+1]=b;
                }
            }
        }
        if(zoom&&color){
            memset(attributes+64,8,16);
            attributes[64+2*(cursor&7)]=9;
            attributes[65+2*(cursor&7)]=9;
        }
    }
    if(page==2&&!color){
        if(EX[0x1f88]&&song_mode){EX[0x1f71]=0;EX[0x1f8c]=(song_pos&12)+1;EX[0x1f8b]=0;}
        run(23,51);
    }
    if(!page&&!color&&!zone){
        text(14,2,track==0?"PU1":track==1?"PU2":track==2?PU_LOCK?"PU1":"WAV":"KIT");
    }
    if(!page&&color){
        for(i=0;i<4;i++){
            uint16_t pos=80+60*i;
            c=colors[i];
            if(!i&&PU_LOCK)continue;
            memset(attributes+pos,8+c,20);
            memset(attributes+pos+10,8,10);
            attributes[pos+9]=8+c;
            if(i==track){attributes[pos]=9;memset(attributes+pos+10,c+8,10);}
            if(zone&&i==track)attributes[pos+23+cursor]=0;
        }
    }
    if(!page&&color){run(24,65);run(26,11);}
    if(page==2)run(26,12+color);
    if(page==7&&color)for(y=5;y<16;y+=2)if(screen[20*y+3+cursor]==104||screen[20*y+3+cursor]==98)attributes[20*y+3+cursor]=0;
}
