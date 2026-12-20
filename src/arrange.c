#pragma bank 15
#include "studio.h"
uint8_t pattern_used(uint8_t target);
static uint8_t held,clipmode,fromx,fromy,clipid,block,letter;
static uint16_t stamp;
static const char * const notes[]={"LENGTH","VELOCITY","PITCH","DELETE","TOOLS","OSC / ADSR","BRUSH"};
static const char * const clips[]={"PAINT TRACK","PAINT ALL","SPLIT BY CHANNEL","COPY","MOVE","PASTE","DELETE","OPEN CLIP","LENGTH","NAME","COLOR","MAKE UNIQUE"};
static const char * const hits[]={"CHANGE SOUND","SWITCH BANK","PIANO ROLL","PITCH","VELOCITY","ROLL X","EDIT TOOLS","DELETE"};
static const uint8_t hit_y[]={5,6,7,9,10,11,13,14};
static void done(void){nav=0;dirty=1;held=0;}
static uint8_t conflict;
static uint8_t freepat(uint8_t p);
static void unique_clip(uint8_t src){
    uint8_t dest;
    for(dest=0;dest<8;dest++)if(dest!=src&&freepat(dest))break;
    if(dest==8){block=1;return;}
    remember_change();
    memcpy(project.notes[dest],project.notes[src],64);
    memcpy(project.lengths[dest],project.lengths[src],64);
    memcpy(project.hits[dest],project.hits[src],20);
    memcpy(project.fx[dest],project.fx[src],6);
    memcpy(LANE(dest,0),LANE(src,0),160);
    project.mode[dest]=project.mode[src]&127;
    memset(project.chain[dest],0,8);
    PRO_BANK(4);
    memcpy(&MIX->pat[dest],&MIX->pat[src],sizeof(Changes));
    memcpy(MIX->names[dest],MIX->names[src],7);
    MIX->colors[dest]=MIX->colors[src];
    PRO_BANK(3);
    clip_set(track,cursor,dest);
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
static uint8_t collision(uint8_t action){
    uint8_t i,src=16,occupied=0;
    uint16_t bit=(uint16_t)1<<cursor;
    if(track!=2||page!=7||project.hits[pattern][rack_row]&bit)return 0;
    for(i=0;i<6;i++)if(!rack_hidden(i)&&(project.hits[pattern][i]&bit))occupied=1;
    for(i=0;i<=cursor;i++)if(project.notes[pattern][2][i]&&i+project.lengths[pattern][2][i]>cursor)src=i;
    if(!action)return occupied||src<16;
    if(action==1&&(occupied||src==16||src+project.lengths[pattern][2][src]<=cursor+1))return 0;
    if(action==2&&(occupied||src>=cursor))return 0;
    remember_change();
    if(src<16&&action!=1){
        if(action==2)project.lengths[pattern][2][src]=cursor-src;
        else project.notes[pattern][2][src]=0;
    }
    for(i=0;i<6;i++)if(!rack_hidden(i)&&(project.hits[pattern][i]&bit)){
        project.hits[pattern][i]&=~bit;LANE(pattern,i)[cursor]=0;
    }
    project.hits[pattern][rack_row]|=bit;LANE(pattern,rack_row)[cursor]=0;
    mark_changed();return 1;
}
static void prop(uint8_t e){
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    uint8_t n=nav==8?7:nav==10?12:8,s=track,v,l,*p,x,kind=rack_row+(track==2?0:6);
    uint16_t bit=(uint16_t)1<<cursor;
    if(!e)return;dirty=1;
    if(e&J_B){b_used=1;conflict=0;done();return;}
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
    if(!d&&!(e&J_A))return;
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
        if(choice<3&&d){pattern=(pattern+8+d)&7;return;}
        if(choice==8&&d){if((d>0&&project.length<16)||(d<0&&project.length>1)){remember_change();project.length+=d;mark_changed();}return;}
        if(!(e&J_A))return;
        v=clip_get(track,cursor);
        if(choice==11){if(v<8)unique_clip(v);else block=2;return;}
        if(choice==3||choice==4){if(v<8){clipmode=choice==4?2:1;fromx=cursor;fromy=track;clipid=v;}done();return;}
        if(choice==7){if(v<8){pattern=v;cmd=track==3?2:1;}done();return;}
        if(choice==8||(choice==5&&!clipmode))return;
        remember_change();mark_changed();
        if(choice==1||choice==2){
            uint8_t b,base=choice==2&&v<8?v:pattern,length=project.mode[base]&128?1+(project.chain[base][0]&15):1;
            for(b=0;b<length&&cursor+b<16;b++)for(x=0;x<4;x++){
                uint8_t i,any=0,id=base;
                if(b){i=project.chain[base][b>>1];id=(base+((b&1)?i>>4:i))&7;}
                if(cursor+b>=project.length)project.length=cursor+b+1;
                for(i=0;i<16;i++)if(project.notes[id][x][i])any=1;
                if(x==3)for(i=0;i<10;i++)if(project.hits[id][i])any=1;
                if(choice==1||any)clip_set(x,cursor+b,id);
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
        if(choice==6&&(e&J_A)){done();tools_open=1;tool_choice=2;return;}
        if(choice==3&&d&&(project.hits[pattern][kind]&bit)){
            p=LANE(pattern,kind)+cursor;v=(*p&63)?*p&63:25;
            if((d<0&&v>1)||(d>0&&v<63)){
                remember_change();*p=(*p&192)|(v+d);mark_changed();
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
        if(choice==1&&(e&J_A)){cmd=track==2?3:2;done();return;}
        if(choice==7&&(e&J_A)){remember_change();project.hits[pattern][kind]&=~bit;LANE(pattern,kind)[cursor]=0;mark_changed();done();return;}
        if(choice==5&&d){remember_change();p=LANE(pattern,kind)+cursor;repeat_mode=((*p>>6)+4+d)&3;*p=(*p&63)|(repeat_mode<<6);mark_changed();return;}
    }else{
        if(choice==4&&(e&J_A)){done();tools_open=1;tool_choice=0;return;}
        if(choice==5&&(e&J_A)){done();studio=1;tab=12;staff=track;focus=0;selected=4;return;}
        if(choice==6&&d){brush=d>0?(brush==16?1:brush*2):(brush==1?16:brush/2);return;}
        if(choice==3&&(e&J_A)){remember_change();project.notes[pattern][track][cursor]=0;mark_changed();done();return;}
        if(choice==2&&d){
            p=&project.notes[pattern][track][cursor];if(*p&&((d>0&&*p<96)||(d<0&&*p>(track<2?13:1)))){remember_change();*p+=d;mark_changed();}
            return;
        }
        if(!choice&&d){
            p=&project.lengths[pattern][track][cursor];l=*p;
            if(track==2&&d>0&&cursor+l<16)for(x=0;x<6;x++)if(project.hits[pattern][x]&(1u<<(cursor+l)))return;
            if((d<0&&l>1)||(d>0&&cursor+l<16&&!project.notes[pattern][track][cursor+l])){remember_change();*p+=d;mark_changed();}return;
        }
    }
    if(choice==(nav==8?1:4)&&d){
        remember_change();PRO_BANK(4);p=MIX->pat[pattern].velocity[s]+cursor;v=*p?*p:16;
        if((v<16&&d>0)||(v>1&&d<0))*p=v+d;PRO_BANK(3);mark_changed();
    }
}
static void panel(uint8_t color){
    uint8_t i,n=nav==8?7:nav==10?12:8,k=rack_row+(track==2?0:6),v;
    if(nav==11&&conflict){
        if(color){memset(attributes+60,0,300);memset(attributes+80,9,20);memset(attributes+161+40*choice,9,18);return;}
        memset(screen+60,0,300);
        text(2,4,"WAVE CONFLICT");text(2,6,"STEP");number(8,6,cursor+1);
        text(3,8,"CANCEL");text(3,10,project.inst[2].wave==3?"XFADE + RESUME":"CUT + RESUME");text(3,12,"CUT BASS");text(3,14,"REPLACE");
        tile(1,8+choice*2,30);
        text(1,16,block==3?"NO ROOM - REPLACE":"A:APPLY B:BACK");return;
    }
    if(color){
        memset(attributes+60,0,300);memset(attributes+60,8,20);if(nav==11){
            for(i=0;i<8;i++)memset(attributes+20*hit_y[i]+1,i==7?5:i<3?3:0,18);
            memset(attributes+20*hit_y[choice]+1,9,18);memset(attributes+340,8,20);
        }else memset(attributes+101+20*choice,9,18);
        return;
    }
    memset(screen+60,0,300);text(2,3,nav==8?"NOTE":nav==10?"CLIP":"DRUM STEP");number(15,3,cursor+1);
    for(i=0;i<n;i++){
        uint8_t y=nav==11?hit_y[i]:i+5;
        tile(1,y,i==choice?30:nav==11?0:6);
        text(2,y,nav==8?notes[i]:nav==10?clips[i]:hits[i]);
        if(nav==11&&(i<3||i==6))tile(17,y,30);
    }
    if(nav==10){number(16,5,pattern+1);number(16,13,project.length);
        PRO_BANK(4);text(10,14,(char*)MIX->names[pattern]);number(16,15,MIX->colors[pattern]);PRO_BANK(3);
        if(choice==9)number(16,14,letter+1);}
    else{
        PRO_BANK(4);v=MIX->pat[pattern].velocity[nav==8?track:k+3][cursor];PRO_BANK(3);
        number(15,nav==8?6:10,v?v-1:15);
        if(nav==8){number(15,5,project.lengths[pattern][track][cursor]);number(15,7,project.notes[pattern][track][cursor]);number(15,11,brush);}
        else{
            v=1+(LANE(pattern,k)[cursor]>>6);number(15,11,v);
            if(v==3)text(10,11,"TRI");
            v=LANE(pattern,k)[cursor]&63;number(15,9,v?v:25);
        }
    }
    if(nav==11){
        text(1,17,choice==7?"A:DELETE    B:BACK":choice>=3&&choice<=5?"LR:ADJUST   B:BACK":"A:OPEN      B:BACK");
        return;
    }
    if(nav!=10)text(0,16,"LR:ADJUST A:APPLY");
    text(0,17,nav==10?(block==1?"PATTERN POOL FULL":block==2?"EMPTY CLIP":"LR:EDIT A:OK B:BACK"):"B:BACK");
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
// Stop at a note head when going back, not on the last tick of a sustained note.
static void horizontal(uint8_t right){
    uint8_t next=cursor+1,i;
    dirty=1;cmd=255;
    if(right){
        if(!drum_piano&&note_here()&&project.lengths[pattern][track][cursor]>1)
            next=cursor+project.lengths[pattern][track][cursor];
        if(next<16)cursor=next;
        else if(!cross(1))return;
    }else{
        if(cursor)--cursor;
        else if(!cross(0))return;
        if(!drum_piano&&!note_here()){
            i=cursor;
            while(i){
                --i;
                if(project.notes[pattern][track][i]){
                    if(i+project.lengths[pattern][track][i]>cursor)cursor=i;
                    break;
                }
            }
        }
    }
    // Consume the horizontal edge exactly once. Reuse normal pitch, scale,
    // voice-occupancy and undo checks at the destination, including step 1.
    proedges&=J_UP|J_DOWN;
    if((prokeys&J_A)&&!note_here())proedges|=J_A;
    if(proedges)cmd=0;
}
static void extend(void){
    uint8_t *p,d;
    if(!baridx||baridx<bars())return;
    remember_gesture();p=project.chain[barbase]+(baridx>>1);d=(pattern+8-barbase)&7;
    if(baridx&1)*p=(*p&15)|(d<<4);else *p=(*p&240)|d;
    project.mode[barbase]|=128;
    project.chain[barbase][0]=(project.chain[barbase][0]&240)|baridx;
}
extern uint8_t paint_on;
static uint8_t clashes_at_start(uint8_t kind){
    uint8_t i;
    uint16_t bit=1u<<cursor;
    if(track==2||!paint_on)return 0;
    for(i=6;i<10;i++)if(i!=kind&&!rack_hidden(i)&&(project.hits[pattern][i]&bit))return 1;
    return project.notes[pattern][3][cursor]||(project.fx[pattern][0]&bit);
}
static void handle(void){
    uint8_t e=proedges,k=prokeys,kind=rack_row+(track==2?0:6);
    if(nav){prop(e);return;}
    if(page==7&&!held&&!(k&(J_A|J_B))&&(e&(J_UP|J_DOWN))){
        uint8_t j=drum_index(kind);
        dirty=1;cmd=255;
        if((k&J_SELECT)||(j==0&&(e&J_UP))){choice=j;nav=17;return;}
        do{
            j=(j+(e&J_UP?8:1))%9;
            if(!j&&(e&J_DOWN)){nav=17;choice=0;return;}
            kind=order_drum[j];
        }while(rack_hidden(kind));
        track=kind<6?2:3;rack_row=kind<6?kind:kind-6;
        return;
    }
    if(page==1){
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
            if(paint_on)project.hits[pattern][kind]|=1u<<cursor;
            else{project.hits[pattern][kind]&=~(1u<<cursor);LANE(pattern,kind)[cursor]=0;}
        }
        cmd=0;return;
    }
    if(held){
        cmd=255;
        if(k&J_B){held=0;b_used=1;return;}
        if((k&J_A)&&(uint16_t)(clock_read()-stamp)>=90){
            held=0;choice=block=0;conflict=collision(0);nav=page==2?10:page==7||drum_piano?11:8;dirty=1;return;
        }
        if(!(k&J_A)||(e&15)){
            held=0;
            if(page==1&&!drum_piano){remember_gesture();project.notes[pattern][track][cursor]=0;dirty=1;}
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
    if(page==1&&(e&J_A)&&!note_here())return;
    if(e==J_A){
        held=1;stamp=clock_read();cmd=255;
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
static void drum_grid(uint8_t color){
    static const char * const role[]={"808","SNARE","HI-HATS","CLAP","KICK","CRASH","+ HATS","PERC","+ CLAP","+ CRASH"};
    uint8_t list[9],n=0,sel=0,idx;
    uint8_t k=rack_row+(track==2?0:6),i,x,j,y=4,v,a;
    uint16_t bit,wav=0,noi=project.fx[pattern][0],pos;
    if(rack_hidden(k)){track=2;rack_row=k=4;}
    for(j=0;j<9;j++){
        i=order_drum[j];if(rack_hidden(i))continue;
        if(k==i)sel=n;list[n++]=i;
    }
    if(!color){
        memset(screen+80,0,240);
        text(3,3,"1   2   3   4");
        for(i=0;i<6;i++)if(!rack_hidden(i))wav|=project.hits[pattern][i];
        for(i=6;i<10;i++)if(!rack_hidden(i))noi|=project.hits[pattern][i];
        for(x=0;x<16;x++){
            if(project.notes[pattern][3][x])noi|=1u<<x;
            if(project.notes[pattern][2][x])for(j=x;j<16&&j<x+project.lengths[pattern][2][x];j++)wav|=1u<<j;
        }
    }
    for(idx=sel<6?0:sel-5;y<16&&idx<n;idx++,y+=2){
        i=list[idx];
        pos=20u*y;a=i<6?4:5;
        if(color){
            memset(attributes+pos+1,k==i?9:a,17);
            attributes[pos]=1;
            for(x=0;x<16;x++){
                v=screen[pos+23+x];
                attributes[pos+23+x]=k==i&&x==cursor?1:v==97?a:v==105?7:6;
            }
        }else{
            tile(0,y,k==i?30:0);text(1,y,i<6?"W":"N");
            text(3,y,role[i]);number(16,y,i<6?project.song[8+i]+1:alt_noise(i-6)?2:1);
            for(x=0,bit=1;x<16;x++,bit<<=1){
                v=project.hits[pattern][i]&bit?97:(i<6?wav:noi)&bit?0:x&4?105:96;
                if(k==i&&x==cursor)v=v==97?104:v?98:13;
                tile(3+x,y+1,v);
            }
        }
    }
}
void arrangement(uint8_t op){
    if(op==4){drum_grid(0);return;}
    if(op==5){conflict=collision(0);choice=conflict?0:5;held=block=0;return;}
    if(!op){handle();return;}
    if(op==3){extend();return;}
    if(nav){panel(op==2);return;}
    if(op==2){
        if(page==7)drum_grid(1);
        if(page==2){
            uint8_t x,y,id,c;
            PRO_BANK(4);
            for(x=0;x<4;x++)for(y=0;y<4;y++){
                id=clip_get(y,(cursor&12)+x);
                if(id<8){c=MIX->colors[id];if(c&&(!(cursor%4==x&&track==y)))memset(attributes+104+40*y+4*x,9+c,4);}
            }PRO_BANK(3);
        }return;
    }
    memset(screen+320,0,40);
    if(selecting||phrase_place){
        if(phrase_place)paste_preview();
        text(0,16,selecting?"LR:RANGE A:COPY":"LR:MOVE A:PASTE");
        text(0,17,selecting?"B:CANCEL":paste_error==1?"PITCH OUT OF RANGE":paste_error==2?"OUT OF SCALE":paste_error==3?"STEP IN USE":"UD:PITCH     B:BACK");
        if(phrase_place&&!paste_error){
            text(9,17,phrase_transpose<0?"-":"+");number(10,17,phrase_transpose<0?-phrase_transpose:phrase_transpose);
        }
    }else if(page==1&&drum_piano){
        text(0,16,"A:PITCH SEL+LR:ROLL");text(0,17,"HOLD:FX B:DRUMS");
    }else if(page==7){
        text(0,16,"A:HIT HOLD:OPTIONS");text(0,17,"B+A:PIANO SEL+DOWN:+");
    }else if(page==1&&!drum_piano){
        if(baridx&&baridx>=bars()){memset(screen+50,0,10);text(10,2,"NEW BAR");}
        text(0,16,"A:NOTE HOLD:EDIT");
        text(0,17,"B:BACK B+SEL:TOOLS");
    }else if(page==2){PRO_BANK(4);text(11,2,(char*)MIX->names[pattern]);PRO_BANK(3);text(0,16,"A:PAINT HOLD:CLIP");text(0,17,"B:BACK SEL:MENU");}
    else{text(0,16,"A:HIT HOLD:OPTIONS");text(0,17,"B:BACK SEL:MENU");}
}

