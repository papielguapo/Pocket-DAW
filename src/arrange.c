#pragma bank 15
#include "studio.h"
extern uint8_t bank38;
#include "bass.h"
#include "detail.h"
#include "lanes.h"
uint8_t pattern_used(uint8_t target);
static uint8_t held,clipmode,fromx,fromy,clipid,block,letter;
static uint16_t stamp;
static const char * const clips[]={"PAINT TRACK","PAINT ALL","SPLIT BY CHANNEL","COPY","MOVE","PASTE","DELETE","OPEN CLIP","LENGTH","NAME","COLOR","MAKE UNIQUE"};
uint8_t plot_step;
static void done(void){nav=0;dirty=1;held=0;}
uint8_t conflict;
static uint8_t freepat(uint8_t p);
static void unique_clip(uint8_t src){
    uint8_t dest,i;
    for(dest=0;dest<8;dest++)if(dest!=src&&freepat(dest))break;
    if(dest==8){block=1;return;}
    remember_change();
    memcpy(project.notes[dest],project.notes[src],64);
    memcpy(project.lengths[dest],project.lengths[src],64);
    memcpy(project.hits[dest],project.hits[src],20);
    memcpy(project.fx[dest],project.fx[src],6);
    memcpy(LANE(dest,0),LANE(src,0),160);
    project.mode[dest]=project.mode[src]&127;
    memset(project.chain[dest],0,8);for(i=1;i<=4;i++)project.chain[dest][i]=project.chain[src][i]&136;
    PRO_BANK(4);
    memcpy(wave_plot,MIX->pat[dest].velocity[3],16);
    memcpy(MIX->pulseSlides[dest],MIX->pulseSlides[src],4);
    memcpy(&MIX->pat[dest],&MIX->pat[src],sizeof(Changes));
    for(i=0;i<16;i++)MIX->pat[dest].velocity[3][i]=(MIX->pat[dest].velocity[3][i]&63)|(wave_plot[i]&192);
    memcpy(MIX->names[dest],MIX->names[src],7);
    MIX->colors[dest]=MIX->colors[src];
    PRO_BANK(3);
    run(25,16+(src<<3)+dest);
    clip_set(track,cursor,dest);if(cursor>=project.length)project.length=cursor+1;
    pattern=barbase=dest;baridx=0;
    mark_changed();done();
}
uint8_t rack_hidden(uint8_t kind);
static const uint8_t order_drum[]={4,1,3,7,5,2,6,8,9};
static uint8_t drum_index(uint8_t kind){
    uint8_t i;
    for(i=0;i<9;i++)if(order_drum[i]==kind)return i;
    return 0;
}
uint8_t is_noise(uint8_t k);
static uint8_t collision(uint8_t action){
    proarg=action;run(20,10);return proarg;
}
static void prop(uint8_t e){
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    uint8_t n=nav==10?12:9,s=track,v,*p,x,kind=rack_row+(track==2?0:6),base=nav==8?7:n;
    if((nav==8&&track==2&&project.inst[2].wave==3)||(nav==11&&kind&&!is_noise(kind)))n+=2;
    uint16_t bit=(uint16_t)1<<cursor;
    if(nav==8&&track<2)n=12;
    if(nav==8&&track==2&&run(25,0))n+=2;
    if(!e)return;dirty=1;
    if(e&J_B){
        if(nav==8&&block)cursor=block-1;
        b_used=1;conflict=block=0;done();return;
    }
    if(e&J_START){transport();return;}
    if(nav==11&&conflict){
        if(e&(J_UP|J_DOWN)){choice=(choice+((e&J_DOWN)?1:3))%4;block=0;}
        if(e&J_A){
            if(!choice||collision(choice)){conflict=0;done();}
            else block=3;
        }
        return;
    }
    choice=(choice+n+(e&J_DOWN?1:e&J_UP?-1:0))%n;
    if(n==13&&choice>=9&&choice<=11)plot_step=1;
    if(!d&&!(e&J_A))return;
    if(nav==8&&track<2&&choice>=9){if(choice==11)run(24,60);else run(26,17);return;}
    if(nav==8&&track<2){run(23,40);return;}
    if(nav==8&&n==13&&(choice==9||choice==10)){run(25,6);return;}
    if(nav==8&&(choice<base||choice>=n-2)){run(23,40);return;}
    if(choice>=base){
        if(d){
            remember_change();PRO_BANK(4);
            p=&MIX->pat[pattern].automation[nav==8?2:3][cursor];
            if(choice==base)*p^=128;else *p=(*p&159)|(((*p>>5)+d+4)&3)<<5;
            PRO_BANK(3);mark_changed();
        }
        if(!playing){
            silence();
            if(nav==8){
                v=project.notes[pattern][2][cursor];
                PRO_BANK(4);drive=MIX->drive;PRO_BANK(3);run(25,112+(v?v:13));
            }else{playing_mod=LANE(pattern,kind)[cursor];rack_fire(kind);playing_mod=0;}
            preview_time=clock_read();
        }
        return;
    }
    if(nav==10){
        if(choice==9||choice==10){
            if(e&J_A){letter=(letter+1)%6;return;}
            if(!d)return;
            remember_change();mark_changed();PRO_BANK(4);
            if(choice==10)MIX->colors[pattern]=(MIX->colors[pattern]+5+d)%5;
            else{
                char *t=(char*)MIX->names[pattern];
                if(!t[0])memcpy(t,"      ",7);
                v=t[letter];if(v<65||v>90)v=64;
                v=64+(v-64+27+d)%27;t[letter]=v==64?32:v;
            }
            PRO_BANK(3);return;
        }
        if(choice==5&&d&&(clipmode==1||clipmode==3)){clipmode=4-clipmode;block=0;return;}
        if(choice<3&&d){pattern=(pattern+8+d)&7;return;}
        if(choice==8&&d){if((d>0&&project.length<16)||(d<0&&project.length>1)){remember_change();project.length+=d;mark_changed();}return;}
        if(!(e&J_A))return;
        v=clip_get(track,cursor);
        if(choice==5&&clipmode==3){unique_clip(clipid);return;}
        if(choice==11){if(v<8)unique_clip(v);else block=2;return;}
        if(choice==3||choice==4){if(v<8){clipmode=choice==4?2:1;fromx=cursor;fromy=track;clipid=v;}done();return;}
        if(choice==7){if(v<8){pattern=v;cmd=track==3?2:1;}done();return;}
        if(choice==8||(choice==5&&!clipmode))return;
        remember_change();mark_changed();
        if(choice<=2){
            uint8_t b,base=choice==2&&v<8?v:pattern,length=project.mode[base]&128?1+(project.chain[base][0]&15):1;
            for(b=0;b<length&&cursor+b<16;b++)for(x=0;x<4;x++){
                uint8_t i,any=0,id=base;if(!choice&&x!=track)continue;
                if(b){i=project.chain[base][b>>1];id=(base+((b&1)?i>>4:i))&7;}
                if(cursor+b>=project.length)project.length=cursor+b+1;
                for(i=0;i<16;i++)if(project.notes[id][x][i])any=1;
                if(x==3)for(i=0;i<10;i++)if(project.hits[id][i])any=1;
                if(choice<2||any)clip_set(x,cursor+b,id);
            }
        }else{
            if(choice==5&&clipmode==2){clip_set(fromy,fromx,15);clipmode=1;}
            clip_set(track,cursor,choice==6?15:choice==5?clipid:pattern);
        }
        if(choice!=6&&cursor>=project.length)project.length=cursor+1;
        done();return;
    }
    if(nav==11){
        s=3+kind;
        if((e&J_A)&&(choice==3||choice==4||choice==6)){run(16,28);return;}
        if(choice==6){
            remember_change();PRO_BANK(4);p=MIX->pat[pattern].velocity[s]+cursor;
            *p=(*p&63)|((((*p>>6)+(d<0?3:1))&3)<<6);
            PRO_BANK(3);mark_changed();
            if(!playing&&drum_piano){silence();playing_mod=LANE(pattern,kind)[cursor];rack_fire(kind);playing_mod=0;preview_time=clock_read();}
            return;
        }
        if(choice==7&&(e&J_A)){done();tools_open=1;tool_choice=2;return;}
        if(choice==3&&d&&(project.hits[pattern][kind]&bit)){
            p=LANE(pattern,kind)+cursor;v=(*p&63)?*p&63:25;
            if((d<0&&v>1)||(d>0&&v<63)){
                remember_change();*p=PACK(*p,v+d-1);mark_changed();
                if(!playing){silence();playing_mod=*p;rack_fire(kind);playing_mod=0;preview_time=clock_read();}
            }
            return;
        }
        if(choice==2&&(e&J_A)){
            drum_kind=kind;drum_piano=1;page=1;v=LANE(pattern,kind)[cursor]&63;if(!v)v=25;
            floor_note=v<7?1:v>58?52:v-6;row=floor_note+11-v;
            repeat_mode=LANE(pattern,kind)[cursor]>>6;done();return;
        }
        if(choice==0&&(e&J_A)){nav=7;run(14,3);return;}
        if(choice==1&&(e&J_A)){choice=0;nav=28;return;}
        if(choice==8&&(e&J_A)){remember_change();PRO_BANK(4);MIX->pat[pattern].velocity[s][cursor]=0;PRO_BANK(3);project.hits[pattern][kind]&=~bit;LANE(pattern,kind)[cursor]=0;mark_changed();done();return;}
        if(choice==5&&(d||(e&J_A))){if(!d)d=1;remember_change();p=LANE(pattern,kind)+cursor;repeat_mode=((*p>>6)+4+d)&3;*p=(*p&63)|(repeat_mode<<6);mark_changed();return;}
    }
    if(choice==4&&d){
        remember_change();PRO_BANK(4);p=MIX->pat[pattern].velocity[s]+cursor;v=VEL(*p)+1;
        if((v<16&&d>0)||(v>1&&d<0))*p=PACK(*p,v+d-1);PRO_BANK(3);mark_changed();
    }
}
static void panel(uint8_t color){
    uint8_t i,n=12;
    if(nav==11&&conflict){
        if(color){memset(attributes+60,0,300);memset(attributes+80,9,20);memset(attributes+161+40*choice,9,18);return;}
        memset(screen+60,0,300);
        text(2,4,"WAVE CONFLICT");text(2,6,"STEP");number(8,6,cursor+1);
        text(3,8,"CANCEL");text(3,10,project.inst[2].wave==3?"XFADE + RESUME":"CUT + RESUME");text(3,12,"CUT BASS");text(3,14,"REPLACE");
        tile(1,8+choice*2,30);
        text(1,16,block==3?"NO ROOM - REPLACE":"A:APPLY B:BACK");return;
    }
    if(nav==10){
        if(color){
            memset(attributes+60,0,300);memset(attributes+60,8,20);
            memset(attributes+101+20*choice,9,18);memset(attributes+340,8,20);return;
        }
        memset(screen+60,0,300);text(2,3,"CLIP");number(15,3,cursor+1);
        for(i=0;i<n;i++){tile(1,i+5,i==choice?30:0);text(2,i+5,clips[i]);}
        text(8,10,clipmode==3?"NEW COPY":clipmode==2?"MOVE":clipmode?"LINKED":"-");
        number(16,5,pattern+1+8*bank38);number(16,13,project.length);
        PRO_BANK(4);text(10,14,(char*)MIX->names[pattern]);number(16,15,MIX->colors[pattern]);PRO_BANK(3);
        if(choice==9)number(16,14,letter+1);
        text(0,17,block==4?"NO EMPTY BAR":block==1?"PATTERN POOL FULL":block==2?"EMPTY CLIP":choice==5&&clipmode!=2&&clipmode?PAD_LR ":LINK/NEW A:PASTE":PAD_LR ":EDIT A:OK B:BACK");return;
    }
    run(9,color?9:8);
}
static uint8_t freepat(uint8_t p){
    uint8_t ch,x;
    if(p==barbase||pattern_used(p))return 0;
    for(ch=0;ch<8;ch++)if(project.mode[ch]&128){
        if(ch==p)return 0;
        for(x=1;x<=(project.chain[ch][0]&15);x++){
            uint8_t pair=project.chain[ch][x>>1];
            if(((ch+((x&1)?pair>>4:pair))&7)==p)return 0;
        }
    }
    for(ch=0;ch<4;ch++)for(x=0;x<project.length;x++)if(clip_get(ch,x)==p)return 0;
    return 1;
}
// Follow existing chains first. Opening a neighbouring populated PAT never
// links it to the song automatically. New links commit with the first note.
static uint8_t cross(uint8_t forward){
    uint8_t dest;
    if(!baridx)barbase=pattern;
    if(!forward){
        if(baridx){
            --baridx;
            pattern=baridx?part(baridx):barbase;
        }else{
            if(!pattern)return 0;
            pattern--;barbase=pattern;
        }
        cursor=15;
    }else{
        if(baridx+1<bars()){
            dest=part(baridx+1);
            ++baridx;
        }else{
            if(pattern>=PATTERNS-1)return 0;
            dest=pattern+1;
            if(baridx<15&&baridx<bars()&&freepat(dest))++baridx;
            else{baridx=0;barbase=dest;}
        }
        pattern=dest;cursor=0;
    }
    return 1;
}
static uint8_t note_here(void){
    if(drum_piano)return (project.hits[pattern][drum_kind]&((uint16_t)1<<cursor))!=0;
    return project.notes[pattern][track][cursor]!=0;
}
// Navigation visits every step. Painting skips a sustained note as a unit.
static void horizontal(uint8_t right){
    uint8_t next=cursor+1;
    dirty=1;cmd=255;
    if(right){
        if((prokeys&J_A)&&!drum_piano&&note_here()&&project.lengths[pattern][track][cursor]>1)
            next=cursor+project.lengths[pattern][track][cursor];
        if(next<16)cursor=next;
        else if(!cross(1))return;
    }else if(cursor)--cursor;
    else if(!cross(0))return;
    // Consume the horizontal edge exactly once. Reuse normal pitch, scale,
    // voice-occupancy and undo checks at the destination, including step 1.
    proedges&=J_UP|J_DOWN;
    if((prokeys&J_A)&&!note_here()){
        uint8_t stairs=(EX[0x1f60+(drum_piano?3:track)]>>3)&3;
        if(!proedges&&stairs)proedges=stairs==1?J_UP:J_DOWN;
        proedges|=J_A;
    }
    if(proedges)cmd=0;
}
static void extend(void){
    uint8_t *p,d;
    if(!baridx||baridx<bars())return;
    remember_gesture();p=project.chain[barbase]+(baridx>>1);d=(pattern+8-barbase)&7;
    if(baridx&1)*p=(*p&143)|(d<<4);else *p=(*p&248)|d;
    project.mode[barbase]|=128;
    project.chain[barbase][0]=(project.chain[barbase][0]&240)|baridx;
}
extern uint8_t paint_on;
static uint8_t clashes_at_start(uint8_t kind){
    uint8_t i;
    uint16_t bit=1u<<cursor;
    if(!is_noise(kind)||!paint_on)return 0;
    for(i=4;i<10;i++)if(is_noise(i)&&i!=kind&&!rack_hidden(i)&&(project.hits[pattern][i]&bit))return 1;
    return project.notes[pattern][3][cursor]||(project.fx[pattern][0]&bit);
}
static uint8_t rack_space(void){uint8_t rows[9];return rack_list(rows)<9;}
static uint8_t note_head(void){
    uint8_t x=cursor;
    while(x&&!project.notes[pattern][track][x])--x;
    return project.notes[pattern][track][x]&&x+project.lengths[pattern][track][x]>cursor?x:16;
}
extern uint8_t drum_brush;
static void handle(void){
    uint8_t e=proedges,k=prokeys,kind=rack_row+(track==2?0:6);
    if(nav){prop(e);return;}
    if(page==2&&(k&J_SELECT)&&(e&J_A)){
        uint8_t src=clip_get(track,cursor),old=cursor;
        cmd=255;dirty=1;block=0;
        if(src<8){
            while(cursor<15&&clip_get(track,cursor)<8)cursor++;
            if(clip_get(track,cursor)>=8){unique_clip(src);if(!block)return;}
            else block=4;
        }else block=2;
        cursor=old;nav=10;choice=11;return;
    }
    if(page==7&&!rack_plus&&!held&&(old_keys&J_SELECT)&&(k&J_SELECT)&&(e&J_B)){cmd=255;nav=24;choice=0;b_used=dirty=1;return;}
    if(page==7&&!rack_plus&&!held&&(k&J_SELECT)&&(e&(J_RIGHT|J_LEFT))){
        cmd=255;run(16,e&J_RIGHT?16:17);return;
    }
    if(page==7&&!held){
        if(rack_plus){
            cmd=255;
            if(!e)return;dirty=1;
            if(e&J_START){transport();return;}
            if(e&(J_LEFT|J_RIGHT)){
                proarg=e&J_LEFT?7:6;propmode=0;run(9,7);
                if(!proarg){nav=7;run(14,3);}
                return;
            }
            if(e&J_A){nav=17;choice=9;return;}
            if(e&J_B){rack_plus=0;b_used=1;}
            if(e&J_UP)rack_plus=0;
            if(e&J_DOWN){rack_plus=0;nav=17;choice=0;}
            return;
        }
        if(!(k&J_A)&&(e&(J_UP|J_DOWN))){
            uint8_t list[9],n=rack_list(list),j=0,z;
            while(j<n&&list[j]!=kind)j++;
            if(j==n)j=0;
            dirty=1;cmd=255;
            if(k&J_B){
                b_used=1;
                if(!j&&n<9&&(e&J_DOWN)){rack_plus=1;return;}
                if(!j||(j==1&&(e&J_UP))||(j+1==n&&(e&J_DOWN)))return;
                z=e&J_UP?j-1:j+1;remember_gesture();
                list[j]=list[z];list[z]=kind;rack_rank(list,n);mark_changed();return;
            }
            if((k&J_SELECT)&&(e&J_DOWN)){nav=17;choice=11;return;}
            if((k&J_SELECT)||(!j&&(e&J_UP))){choice=drum_index(kind);nav=17;return;}
            if((e&J_DOWN)&&j+1==n){
                if(n<9)rack_plus=1;else{nav=17;choice=0;}
                return;
            }
            kind=list[e&J_UP?j-1:j+1];
            track=kind<6?2:3;rack_row=kind<6?kind:kind-6;
            return;
        }
    }
    if(page==1){
        if(drum_piano&&(k&J_SELECT)&&(e&J_B)){
            cmd=255;b_used=1;run(16,18);return;
        }
        if(!drum_piano&&track<3&&(old_keys&J_SELECT)&&(k&J_SELECT)&&(e&J_B)){run(18,16);return;}
        if(track<3&&!drum_piano&&(k&J_SELECT)&&(e&J_A)){
            uint8_t h=note_head();uint16_t bits;
            cmd=255;dirty=1;
            if(h==16){block=255;return;}
            remember_gesture();GET_SLIDES(bits,pattern,track);bits^=1u<<h;
            SET_SLIDES(pattern,track,bits);return;
        }
        if((k&J_B)&&(e&(J_LEFT|J_RIGHT))&&!drum_piano)baridx=0;
        if(!(k&(J_B|J_SELECT))&&(e&(J_LEFT|J_RIGHT))){
            held=0;block=0;
            horizontal((e&J_RIGHT)!=0);
            return;
        }
    }
    if(held&&page==7&&(e&(J_LEFT|J_RIGHT))&&(k&J_A)){
        held=0;
        if(collision(0)){cmd=255;return;}
        paint_on=(project.hits[pattern][kind]&(1u<<cursor))==0;
        if(!clashes_at_start(kind)){
            remember_gesture();
            if(paint_on){project.hits[pattern][kind]|=1u<<cursor;LANE(pattern,kind)[cursor]=drum_brush<<6;}
            else{project.hits[pattern][kind]&=~(1u<<cursor);LANE(pattern,kind)[cursor]=0;}
        }
        cmd=0;return;
    }
    if(held){
        cmd=255;
        if(k&J_B){held=0;b_used=1;return;}
        if((k&J_A)&&(uint16_t)(clock_read()-stamp)>=90){
            block=0;
            if(page==1&&!drum_piano){
                uint8_t h=note_head();
                if(h==16){held=0;return;}
                // Edit the onset. The clip/conflict status byte is free in
                // PIANO NOTE and remembers the exact sustain cell for Back.
                if(h!=cursor)block=cursor+1;
                cursor=h;
            }
            held=0;choice=0;plot_step=1;conflict=collision(0);
            if(page==7&&!conflict)choice=5;else if(page==1&&drum_piano)choice=3;
            if(page==7&&!conflict&&!(project.hits[pattern][kind]&(1u<<cursor))){
                paint_on=1;
                if(clashes_at_start(kind))return;
                remember_gesture();project.hits[pattern][kind]|=1u<<cursor;LANE(pattern,kind)[cursor]=drum_brush<<6;mark_changed();
                // A-down already auditioned this pad.
            }
            nav=page==2?10:page==7||drum_piano?11:8;
            if(nav==8&&track==2&&run(25,0))choice=9;
            dirty=1;return;
        }
        if(!(k&J_A)||(e&15)){
            held=0;
            if(page==1&&!drum_piano){
                if(note_here()){remember_gesture();if(track<3)run(25,7);project.notes[pattern][track][cursor]=0;dirty=1;}
            }
            else if(drum_piano){
                uint8_t m=LANE(pattern,drum_kind)[cursor],pitch=(m&63)?m&63:25;
                repeat_mode=m>>6;
                prokeys=pitch==floor_note+11-row?J_B|J_A:J_A;proedges=J_A;cmd=0;
            }
            else {prokeys=J_A;proedges=J_A;cmd=0;}
        }
        return;
    }
    if(k&(J_B|J_SELECT))return;
    if(page==1&&(e&J_A)&&(drum_piano?!note_here():note_head()==16))return;
    if(e==J_A){
        held=1;stamp=clock_read();cmd=255;
        if(page==7&&!playing&&!rack_plus&&!(project.hits[pattern][kind]&(1u<<cursor))&&!clashes_at_start(kind)){
            silence();rack_fire(kind);preview_time=stamp;
        }
    }
}
const char *kit_name(uint8_t kind);
uint8_t alt_noise(uint8_t lane);
extern uint8_t paste_error;
extern int8_t phrase_transpose;
extern uint8_t phrase_count,phrase_notes[16];
static void paste_preview(void){
    uint8_t i,x,y;
    int16_t n;
    for(i=0;i<phrase_count;i++)if(phrase_notes[i]){
        n=(int16_t)phrase_notes[i]+phrase_transpose;
        x=4+cursor+i;
        if(n>=floor_note&&n<floor_note+12){
            y=15-(n-floor_note);tile(x,y,104);
        }else tile(x,3,n<floor_note?54:62);
    }
}
// Rack-only tiles: recessed lock and focused lock. Keep the centre X
// visible on monochrome screens as well as on the colour palettes.
static const uint8_t rack_lock[]={
    0,0,124,0,68,40,68,16,68,40,124,0,0,0,0,0,
    254,254,130,130,130,170,130,146,130,170,130,130,254,254,0,0,
    254,254,198,198,186,186,246,246,238,238,222,222,130,130,254,254,254,254,134,134,250,250,198,198,250,250,250,250,134,134,254,254,254,254,246,246,230,230,214,214,182,182,130,130,246,246,254,254
};
static void drum_grid(uint8_t color){
    static const char * const role[]={"808","SNARE","HI-HATS","CLAP","KICK","CRASH","+ HATS","PERC","+ CLAP","+ CRASH"};
    uint8_t list[9],n=0,sel=0,idx,rows=options&16?6:5;
    uint8_t k=rack_row+(track==2?0:6),i,x,j,y=4,v,a;
    uint16_t bit,wav=0,noi=project.fx[pattern][0],pos;
    if(rack_hidden(k)){track=2;rack_row=k=4;}
    n=rack_list(list);
    for(j=0;j<n;j++)if(k==list[j])sel=j;
    if(rack_plus){sel=n;k=255;}
    if(!color){
        if(playing)run(1,0);
        set_bkg_data(128,5,rack_lock);
        memset(screen+80,0,240);
        text(3,3,"1   2   3   4");
        // Columns 3 through 18 belong to the moving playhead.
        if(!rack_plus)number(0,3,cursor+1);
        for(i=0;i<10;i++)if(!rack_hidden(i)){if(is_noise(i))noi|=project.hits[pattern][i];else wav|=project.hits[pattern][i];}
        for(x=0;x<16;x++){
            if(project.notes[pattern][3][x])noi|=1u<<x;
            if(!PU_LOCK&&project.notes[pattern][2][x])for(j=x;j<16&&j<x+project.lengths[pattern][2][x];j++)wav|=1u<<j;
        }
    }
    for(idx=sel<rows?0:sel+1-rows;y<4+rows*2&&idx<n;idx++,y+=2){
        if(playing&&!color)run(1,0);
        i=list[idx];
        pos=20u*y;a=4;
        if(color){
            memset(attributes+pos+1,k==i?12:a,18);
            memset(attributes+pos+13,k==i?8:0,3);
            attributes[pos]=1;
            for(x=0;x<16;x++){
                v=screen[pos+23+x];
                attributes[pos+23+x]=v>=130?4:v==128||v==129?(x&4?7:6):k==i&&x==cursor?1:v<=20||v==97?a:v==105?7:6;
            }
        }else{
            tile(0,y,k==i?30:0);a=is_noise(i);tile(1,y,project.hits[pattern][i]?7:6);
            PRO_BANK(4);v=MIX->mute[3+i]&28;j=run(25,240+i);PRO_BANK(3);
            if(j)text(3,y,(char*)wave_plot);
            else if(i==4&&a)text(3,y,"KICK");else if(i>=6&&v){
                v=rack_voice(i);
                text(3,y,v==6?"CLOSED HAT":v==7?"SNARE":v==8?"CLAP":"CRASH");
            }else text(3,y,v?kit_name(i):role[i]);
            text(13,y,a?"NOI":"WAV");number(17,y,i<6?(a?1:project.song[8+i]+1):alt_noise(i-6)?2:1);
            for(x=0,bit=1;x<16;x++,bit<<=1){
                v=project.hits[pattern][i]&bit?97:(a?noi:wav)&bit?128:x&4?105:96;
                if(v==97&&(LANE(pattern,i)[x]&192))v=(k==i&&x==cursor?129:17)+(LANE(pattern,i)[x]>>6);
                else if(k==i&&x==cursor)v=v==97?104:v==128?129:98;
                tile(3+x,y+1,v);
            }
        }
    }
    if(y<4+rows*2&&n<9){
        if(color)memset(attributes+20*y, rack_plus?9:2,18);
        else{tile(0,y,rack_plus?30:0);text(2,y,"+ ADD");}
    }
}
// The roll's compact digit sits within the same baseline as other keys.
// Keep rack art separate so tight piano rows still have a 1px separator.
static const uint8_t piano_digits[]={
    254,254,198,198,246,246,198,198,222,222,198,198,0,254,0,0,
    254,254,198,198,246,246,198,198,246,246,198,198,0,254,0,0,
    254,254,214,214,214,214,198,198,246,246,246,246,0,254,0,0
};
void arrangement(uint8_t op){
    if(op==7){
        held=block=conflict=0;plot_step=1;choice=proarg;
        if(page==7||drum_piano)nav=11;
        else{
            uint8_t h=note_head();
            if(h==16)return;
            if(h!=cursor)block=cursor+1;
            cursor=h;nav=8;
        }
        return;
    }
    if(op==6){
        uint8_t list[9],n=rack_list(list),r=options&16?6:5,k=rack_row+(track==2?0:6);
        uint8_t i,x,y,sel=0,p=source_pat(3);
        for(i=0;i<n;i++)if(k==list[i])sel=i;
        if(rack_plus)sel=n;
        for(i=sel<r?0:sel+1-r,y=5;i<n&&y<4+2*r;i++,y+=2){
            uint8_t *line=screen+20u*y+3,*attr=attributes+20u*y+3,*lane=LANE(pattern,list[i]);
            uint16_t hits=p<8?project.hits[p][list[i]]:0;
            for(x=0;x<16;x++,hits>>=1){
                uint8_t roll=lane[x]>>6;
                line[x]=hits&1?(roll?129+roll:97):x&4?105:96;
                attr[x]=hits&1?4:x&4?7:6;
            }
            set_bkg_tiles(3,y,16,1,line);
            if(_cpu==CGB_TYPE){VBK_REG=1;set_bkg_tiles(3,y,16,1,attr);VBK_REG=0;}
        }
        return;
    }
    if(op==4){drum_grid(0);return;}
    if(op==5){plot_step=1;conflict=collision(0);choice=conflict?0:5;held=block=0;return;}
    if(!op){handle();return;}
    if(op==3){extend();return;}
    if(nav){panel(op==2);return;}
    if(page==1&&selecting){
        extern uint8_t sel_start,sel_end;
        uint8_t lo=sel_start<sel_end?sel_start:sel_end,hi=sel_start+sel_end-lo;
        if(op==2){
            memset(attributes+64+lo,9,hi-lo+1);
        }else{
            text(0,2,"SELECT 00-00 LEN 00 ");
            number(7,2,lo+1);number(10,2,hi+1);number(17,2,hi-lo+1);
        }
    }
    if(op==2){
        if(page==7){
            drum_grid(1);
            if(!rack_plus){
                attributes[63+(cursor&12)]=9;
                attributes[60]=attributes[61]=4;
            }
            if(!(options&16))memset(attributes+280,8,80);}
        if(page==2)run(17,11);
        return;
    }
    memset(screen+320,0,40);
    if(page==1&&!(EX[0x1f82]&1))set_bkg_data(130,3,piano_digits);
    if(page==1&&drum_piano){
        uint8_t x,n,r,*lane=LANE(pattern,drum_kind);
        uint16_t hits=project.hits[pattern][drum_kind];
        for(x=0;hits;x++,hits>>=1){
            if(!(hits&1)||!(r=lane[x]>>6))continue;
            n=lane[x]&63;if(!n)n=25;
            if(n>=floor_note&&n<floor_note+12){
                uint8_t y=15+floor_note-n;
                tile(4+x,y,(x==cursor&&y==4+row?17:129)+r);
            }
        }
    }
    if(selecting||phrase_place){
        if(phrase_place)paste_preview();
        extern uint8_t phrase_move;
        text(0,16,selecting?PAD_LR ":RANGE A:COPY":phrase_move?PAD_LR ":MOVE A:PASTE":"A:PASTE SEL+A:REPEAT");
        text(0,17,selecting?PAD_UP ":DUP " PAD_DOWN ":MOVE B:BACK":paste_error==1?"PITCH OUT OF RANGE":paste_error==2?"OUT OF SCALE":paste_error==3?"STEP IN USE":PAD_UD ":PITCH       B:BACK");
        if(phrase_place&&!paste_error){
            text(9,17,phrase_transpose<0?"-":"+");number(10,17,phrase_transpose<0?-phrase_transpose:phrase_transpose);
        }
    }else if(page==1&&drum_piano){
        text(0,16,note_here()?"A:HIT  HOLD A:EDIT":"A:PITCH SEL+" PAD_LR ":ROLL");text(0,17,"HOLD SEL:QUICK EDIT");
    }else if(page==7){
        if(!rack_plus){text(7,2,"SEL+B:LAB X");tile(18,2,17+drum_brush);}
        if(options&16){
            text(0,16,rack_plus?"A:WAV / NOISE":"A:HIT  HOLD A:FX");
            text(0,17,rack_plus?PAD_DOWN ":MANAGE B:BACK":"HOLD SEL:EDIT B:BACK");
            return;
        }
        memset(screen+280,0,80);
        if(rack_plus){
            text(0,14,"A:CHOOSE WAV / NOISE");
            text(0,15,PAD_LEFT ":SNARE " PAD_RIGHT ":HAT");
            text(0,16,PAD_DOWN ":MANAGE ROWS");
            text(0,17,PAD_UP ":LAST ROW B:BACK");
        }else{
            text(0,14,"A:HIT  HOLD A:FX");
            text(0,15,"SEL+A:INST B+A:PIANO");
            text(0,16,"HOLD SEL:EDIT B:BACK");
            text(0,17,track==2&&rack_row==4?(rack_space()?"B+" PAD_DOWN ":ADD " PAD_UP ":MANAGE":"B+" PAD_LR ":PAT " PAD_UP ":MANAGE"):"B+" PAD_UD ":MOV SEL+" PAD_UP ":DEL");
        }
    }else if(page==1&&!drum_piano){
        if(baridx&&baridx>=bars()){memset(screen+50,0,10);text(10,2,"NEW BAR");}
        if(track<3&&note_head()<16){
            uint16_t bits;GET_SLIDES(bits,pattern,track);
            text(0,16,bits&(1u<<note_head())?"SEL+A:SLIDE ON":"SEL+A:SLIDE OFF");
        }else text(0,16,block==255?"SLIDE: PICK A NOTE":"A:ADD HOLD SEL:QUICK");
        if(block==255)block=0;
        text(0,17,"B:BACK B+SEL:TOOLS");
        if(track<3){if(playing&&_cpu!=CGB_TYPE)run(1,0);run(18,17);}
        if(track==2)run(25,1);
    }else if(page==2){memset(screen+48,0,12);PRO_BANK(4);text(11,2,(char*)MIX->names[pattern]);PRO_BANK(3);{extern uint8_t media38;if(media38==1&&!playing&&!linkmode)text(9,2,"SEL+ST:ALL ");}text(0,16,"A:PUT    HOLD A:CLIP");number(6,16,pattern+1+8*bank38);text(0,17,"SEL+A:DUP SEL+B:FORM");}
    else{text(0,16,"A:HIT HOLD:OPTIONS");text(0,17,"B:BACK SEL:MENU");}
}

