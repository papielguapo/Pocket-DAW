#pragma bank 25
#include "studio.h"
#include "detail.h"
#include "bass.h"
#define PULSE_ACCESS
#define PULSE_WRITE
#include "smp_save.h"
#include "live_scope.h"
extern uint8_t guide_off,plot_step;
uint8_t is_noise(uint8_t kind);
uint8_t rack_hidden(uint8_t kind);
const char *kit_name(uint8_t kind);

// All accessors return to the editing bank before calling the sound engine.
static uint8_t melodic(void){
    uint8_t v;
    if(project.inst[2].wave!=3)return 0;
    PRO_BANK(4);v=EX[2178]&112;PRO_BANK(3);
    return v==64;
}
static uint8_t get_lock(uint8_t p,uint8_t x){
    uint8_t v;
    PRO_BANK(2);v=SML_ACTIVE[8*p+(x>>1)];PRO_BANK(3);
    return x&1?v>>4:v&15;
}
static void put_lock(uint8_t p,uint8_t x,uint8_t v){
    uint8_t *a=SML_ACTIVE+8*p+(x>>1);
    PRO_BANK(2);
    *a=(x&1)?(*a&15)|(v<<4):(*a&240)|v;
    PRO_BANK(3);
}
// The phrase and drum clipboards sit after the pattern buffer in SRAM bank 3.
// Neither touches saved song data or the cached tables at B800.
extern uint8_t phrase_notes[16],phrase_lengths[16],phrase_count;
extern uint8_t sel_start,sel_end,sel_track,sel_pattern,paste_error,drums_clipboard;
extern uint8_t phrase_move,phrase_source_start,phrase_source_track,phrase_source_pattern;
extern int8_t phrase_transpose;
#define CLIPVEL (EXCLIP+160)
#define CLIPROLL (EXCLIP+176)
#define DRUMBUF (EXCLIP+192)
static void drum_buffer(uint8_t paste){
    uint8_t *b=DRUMBUF;
    if(paste){
        remember_change();
        memcpy(project.hits[pattern]+1,b,18);
        memcpy(LANE(pattern,1),b+18,144);
        memcpy(project.fx[pattern],b+162,2);
        memcpy(project.notes[pattern][3],b+164,16);
        memcpy(project.lengths[pattern][3],b+180,16);
        memcpy(wave_plot,b+196,144);
        PRO_BANK(4);memcpy(MIX->pat[pattern].velocity[4],wave_plot,144);PRO_BANK(3);
        mark_changed();
    }else{
        memcpy(b,project.hits[pattern]+1,18);
        memcpy(b+18,LANE(pattern,1),144);
        memcpy(b+162,project.fx[pattern],2);
        memcpy(b+164,project.notes[pattern][3],16);
        memcpy(b+180,project.lengths[pattern][3],16);
        PRO_BANK(4);memcpy(wave_plot,MIX->pat[pattern].velocity[4],144);PRO_BANK(3);
        memcpy(b+196,wave_plot,144);drums_clipboard=1;
    }
}
static void copy_row(uint8_t t){
    uint8_t a=0,b=15,i,x,m;
    if(selection_valid&&sel_track==t&&sel_pattern==pattern){
        a=sel_start<sel_end?sel_start:sel_end;b=sel_start>sel_end?sel_start:sel_end;
    }
    phrase_count=b-a+1;phrase_source_start=a;phrase_source_track=t;phrase_source_pattern=pattern;
    for(i=0;i<phrase_count;++i){
        x=a+i;CLIPROLL[i]=0;
        if(t<2){
            uint8_t lock=pulse_get(pattern,t,x);
            PRO_BANK(1);PU_PHRASE[i]=lock;PRO_BANK(3);
        }
        if(t==2){
            uint8_t id=get_lock(pattern,x);
            PRO_BANK(2);SML_PHRASE[i]=id;PRO_BANK(3);
        }
        if(t>3){
            m=LANE(pattern,t-3)[x];CLIPROLL[i]=m&192;
            phrase_notes[i]=project.hits[pattern][t-3]&(1u<<x)?((m&63)?m&63:25):0;
            phrase_lengths[i]=1;
        }else{
            phrase_notes[i]=project.notes[pattern][t][x];
            m=project.lengths[pattern][t][x];phrase_lengths[i]=m>b-x+1?b-x+1:m;
        }
    }
    PRO_BANK(4);memcpy(wave_plot,MIX->pat[pattern].velocity[t]+a,phrase_count);PRO_BANK(3);
    memcpy(CLIPVEL,wave_plot,phrase_count);
    if(t<3){
        uint16_t bits;GET_SLIDES(bits,pattern,t);
        for(i=0;i<phrase_count;i++)CLIPROLL[i]=(wave_plot[i]&192)|((bits>>(a+i))&1);
    }
}
static uint8_t clashes(uint8_t t,uint8_t x){
    uint8_t i;
    uint16_t bit=1u<<x;
    if(t<2||(t==2&&PU_LOCK))return 0;
    if(t>3&&is_noise(t-3)){
        if(project.fx[pattern][0]&bit||project.notes[pattern][3][x])return 1;
    }else if(t>3&&!PU_LOCK){
        for(i=0;i<=x;i++)if(project.notes[pattern][2][i]&&i+project.lengths[pattern][2][i]>x)return 1;
    }
    for(i=0;i<10;i++)if(is_noise(i)==(t>3&&is_noise(t-3))&&i+3!=t&&(project.hits[pattern][i]&bit))return 1;
    return 0;
}
static void erase_range(uint8_t p,uint8_t t,uint8_t start){
    uint8_t i,x;
    for(i=0;i<phrase_count;i++){
        x=start+i;
        if(t==2)put_lock(p,x,0);else if(t<2)pulse_put(p,t,x,0);
        if(t>3){project.hits[p][t-3]&=~(1u<<x);LANE(p,t-3)[x]=0;}
        else{project.notes[p][t][x]=0;project.lengths[p][t][x]=1;}
    }
    if(t<3){
        uint16_t bits;GET_SLIDES(bits,p,t);
        for(i=0;i<phrase_count;i++)bits&=~(1u<<(start+i));
        SET_SLIDES(p,t,bits);
    }
    PRO_BANK(4);memset(MIX->pat[p].velocity[t]+start,0,phrase_count);PRO_BANK(3);
}
static void clipboard(uint8_t op){
    static const uint16_t masks[]={4095,0x5ad,0xab5,0x4a9,0x9ad,0x5ab,0x5b3};
    uint8_t t=drum_piano?3+drum_kind:page==7?3+rack_row+(track==2?0:6):track;
    uint8_t i,j,x;
    int16_t n;
    if(op>=4){drum_buffer(op==5);return;}
    if(op==2){copy_row(t);return;}
    if(!phrase_count||cursor+phrase_count>16)return;
    // Chained paste must also protect notes under rests in the source.
    if(page==1&&!phrase_move&&(prokeys&J_SELECT)){
        for(i=cursor;i<cursor+phrase_count;i++){
            if(t<3?project.notes[pattern][t][i]:(project.hits[pattern][t-3]&(1u<<i))){
                paste_error=3;return;
            }
        }
    }
    for(i=0;i<phrase_count;i++)if(phrase_notes[i]){
        n=(int16_t)phrase_notes[i]+phrase_transpose;
        if(n<(t<2?13:1)||n>(t>3?63:96)){paste_error=1;return;}
        if(t<3&&!guide_off&&scale&&scale<7&&!(masks[scale]&(1u<<((n+11-root)%12)))){paste_error=2;return;}
        x=cursor+i;
        for(j=0;j<(t>3?1:phrase_lengths[i]);j++)if(clashes(t,x+j)){paste_error=3;return;}
        if(t<3)for(j=0;j<cursor;j++)if(project.notes[pattern][t][j]&&j+project.lengths[pattern][t][j]>x&&
            !(phrase_move&&j>=phrase_source_start&&j<phrase_source_start+phrase_count)){paste_error=3;return;}
    }
    remember_change();
    if(phrase_move)erase_range(phrase_source_pattern,phrase_source_track,phrase_source_start);
    erase_range(pattern,t,cursor);
    for(i=0;i<phrase_count;i++)if(phrase_notes[i]){
        x=cursor+i;n=phrase_notes[i]+phrase_transpose;
        if(t<2&&phrase_source_track<2){
            uint8_t lock;PRO_BANK(1);lock=PU_PHRASE[i];PRO_BANK(3);
            pulse_put(pattern,t,x,lock);
        }
        if(t==2&&phrase_source_track==2){
            uint8_t id;
            PRO_BANK(2);id=SML_PHRASE[i];PRO_BANK(3);put_lock(pattern,x,id);
        }
        if(t>3){project.hits[pattern][t-3]|=1u<<x;LANE(pattern,t-3)[x]=n|(CLIPROLL[i]&192);}
        else{project.notes[pattern][t][x]=n;project.lengths[pattern][t][x]=phrase_lengths[i];}
    }
    memcpy(wave_plot,CLIPVEL,phrase_count);
    if(t<3){
        uint16_t bits;GET_SLIDES(bits,pattern,t);
        for(i=0;i<phrase_count;i++){
            wave_plot[i]=(wave_plot[i]&63)|(CLIPROLL[i]&192);
            if(phrase_notes[i]&&(CLIPROLL[i]&1))bits|=1u<<(cursor+i);
        }
        SET_SLIDES(pattern,t,bits);
    }
    else if(phrase_source_track<3)for(i=0;i<phrase_count;i++)wave_plot[i]&=63;
    PRO_BANK(4);memcpy(MIX->pat[pattern].velocity[t]+cursor,wave_plot,phrase_count);PRO_BANK(3);
    phrase_place=selection_valid=paste_error=0;mark_changed();
    if(page==1&&!phrase_move&&(prokeys&J_SELECT)&&cursor+2*phrase_count<=16){
        cursor+=phrase_count;phrase_place=1;
    }
}

// MIDI-style per-onset overrides. The active paint slot is temporary. A zero
// nibble inherits PAT SOUND, then the global sample, without flattening either.
static uint8_t paint_slot(void){
    uint8_t v;
    PRO_BANK(2);v=SML_BRUSH;PRO_BANK(3);
    return v<=13?v:0;
}
static uint8_t fallback(void){
    uint8_t v,*a=MIX->pat[pattern].automation[0]+4;
    PRO_BANK(4);v=(a[0]>>5)|((a[1]>>5)<<3);PRO_BANK(3);
    return v<=38?v:0;
}
static uint8_t selected_slot(uint8_t x){
    uint8_t v=get_lock(pattern,x);
    if(!v)v=fallback();
    return v&&v<=13?v-1:project.song[8];
}
static uint8_t onset(void){
    uint8_t h=cursor;
    while(h&&!project.notes[pattern][2][h])--h;
    return project.notes[pattern][2][h]&&cursor<h+project.lengths[pattern][2][h]?h:16;
}
static void hear(uint8_t note,uint8_t use_brush){
    uint8_t sample=project.song[8],w=project.inst[2].wave,v,h;
    if(playing||!note)return;
    if(!melodic()&&!PU_LOCK&&fallback()){proarg=note;run(24,72);return;}
    h=onset();
    if(melodic()){
        v=use_brush||h==16?paint_slot():get_lock(pattern,h);
        if(!v)v=fallback();
        if(v&&v<=13)project.song[8]=v-1;
        if(v>13)project.inst[2].wave=v==14?31:v==15?1:v==16?0:v==17?2:v==38?9:v-8;
    }
    silence();trigger(2,note);preview_time=clock_read();
    project.song[8]=sample;project.inst[2].wave=w;
}
static void lock_edit(void){
    uint8_t paint=choice==10,id=paint?paint_slot():get_lock(pattern,cursor);
    if(!project.notes[pattern][2][cursor])return;
    if(proedges&(J_RIGHT|J_LEFT))id=(id+((proedges&J_RIGHT)?1:13))%14;
    if(paint){
        if(proedges&J_A)id=id?0:selected_slot(cursor)+1;
        PRO_BANK(2);SML_BRUSH=id;PRO_BANK(3);
    }else if(proedges&(J_RIGHT|J_LEFT)){
        remember_change();
        put_lock(pattern,cursor,id);mark_changed();
    }
    plot_step=dirty=1;
    hear(project.notes[pattern][2][cursor],paint&&id);
}
static void sample_row(uint8_t which){
    uint8_t y=9+2*(which&3),paint=which>=4;
    uint8_t v=paint?paint_slot():get_lock(pattern,cursor);
    text(2,y,paint?"PAINT LOCK":"SAMPLE");
    if(v)number(15,y,v);
    else text(13,y,paint?" OFF":"AUTO");
}
// Four bright non-cursor palettes. The slot number stays visible on DMG.
static uint8_t slot_color(uint8_t slot){
    static const uint8_t tone[]={2,5,3,0};
    return tone[slot&3];
}
static uint8_t resolved(uint8_t v){
    if(!v)v=fallback();
    return v?v:project.song[8]+1;
}
static uint8_t panel_id(void){
    uint8_t v=choice==10?paint_slot():0;
    return resolved(v?v:get_lock(pattern,cursor));
}
static uint8_t cuts(void){
    uint8_t v;
    if(project.inst[2].wave!=3)return 0;
    PRO_BANK(4);v=EX[2178]&112;PRO_BANK(3);v=v==80?36:(v&48)>>2;
    return v;
}
static void cut_header(uint8_t count){
    uint8_t h=onset(),n=h<16?project.notes[pattern][2][h]:floor_note+11-row;
    if(count==36){proarg=n;run(22,145);return;}
    text(0,2,"C");number(1,2,1+((n-1)%12)%count);tile(3,2,0);
}
static void show_header(void){
    uint8_t h=onset(),v=h<16?get_lock(pattern,h):paint_slot(),id=resolved(v);
    if(id>13){text(0,2,"PAT ");return;}
    text(0,2,v?(h<16?"S":"P"):"A");number(1,2,id);tile(3,2,0);
}
static void panel_name(void){
    uint8_t id=panel_id(),old=project.song[8];
    memset(screen+21,0,12);
    if(id>13){text(1,1,"PAT SOUND");text(4,2,"NATIVE");return;}
    project.song[8]=id-1;text(1,1,kit_name(0));project.song[8]=old;
    number(8,2,id);
}
static void draw_sample(void){
    static const uint8_t reese[16]={0x02,0x35,0x76,0x65,0x54,0x55,0x68,0x9b,0xcd,0xef,0xdc,0xba,0x99,0xab,0xcd,0xef};
    uint8_t old=project.song[8],id=panel_id(),w=project.inst[2].wave;
    proarg=2;propmode=id>13?10:0;
    if(id<=13)project.song[8]=id-1;
    else if(id==14){
        // Native rendering only uses the first 1728 bytes of wave_plot.
        memcpy(wave_plot+1728,project.user_wave,16);memcpy(project.user_wave,reese,16);
        project.inst[2].wave=9;
    }else project.inst[2].wave=id==15?1:id==16?0:id==17?2:id==38?9:id-8;
    run(11,14);
    if(id==14)memcpy(project.user_wave,wave_plot+1728,16);
    project.song[8]=old;project.inst[2].wave=w;
}
// Read all eight packed bytes with one bank switch, including the onset
// before a zoom window. Leave cursor and ghost-note attributes untouched.
static void color_notes(uint8_t liveview){
    uint8_t x,n=0,end=0,base,id,tone=5,zoom,start,j,t,locks[8];
    uint16_t pos;
    if(pattern>=8||!melodic())return;
    base=resolved(0);zoom=!liveview&&!playing&&EX[0x1f49]==1;
    start=zoom?(cursor&8):0;
    PRO_BANK(2);memcpy(locks,SML_ACTIVE+8*pattern,8);PRO_BANK(3);
    if(!liveview){
        x=onset();
        id=x<16?(x&1?locks[x>>1]>>4:locks[x>>1]&15):paint_slot();
        if(!id)id=base;
        memset(attributes+40,id<=13?slot_color(id-1):5,3);
    }
    for(x=0;x<(zoom?start+8:16);x++){
        if(project.notes[pattern][2][x]){
            n=project.notes[pattern][2][x];end=x+project.lengths[pattern][2][x];
            id=x&1?locks[x>>1]>>4:locks[x>>1]&15;
            if(!id)id=base;
            tone=id<=13?slot_color(id-1):5;
        }
        if(x<start||x>=end||n<floor_note||n>=floor_note+12)continue;
        pos=(15+floor_note-n)*20u+4+(zoom?2*(x-start):x);
        for(j=0;j<=zoom;j++,pos++){
            t=screen[pos];
            if(attributes[pos]!=1&&(t==103||t==107||(t>=130&&t<=132)||
               (t>=160&&t<=164)||(t>=171&&t<=174)))attributes[pos]=tone;
        }
    }
}
static void draw_guide(void){
    uint8_t h=onset(),v=paint_slot();
    if(h<16)text(0,17,"HOLD A:SAMPLE B:BACK");
    else if(v){text(0,16,"A:PAINT SAMPLE      ");number(15,16,v);}
}
static void rearrange(uint8_t p,uint8_t reverse){
    uint8_t i,x,len,*n=project.notes[p][2],v;
    uint8_t *src=SML_ACTIVE+8*p;
    PRO_BANK(2);
    memcpy(wave_plot+64,src,8);memset(src,0,8);
    for(i=0;i<16;i++)if(n[i]){
        len=project.lengths[p][2][i];
        if(!len||len>16-i)len=1;
        x=reverse?16-i-len:i^4;
        v=wave_plot[64+(i>>1)];v=i&1?v>>4:v&15;
        if(x&1)src[x>>1]=(src[x>>1]&15)|(v<<4);
        else src[x>>1]=(src[x>>1]&240)|v;
    }
    PRO_BANK(4);
}
// PUL1 is optional. Reject stale records independently of the song and SML1.
static uint16_t pulse_sum(uint8_t *p){
    uint16_t h=0x1234;uint8_t i;
    for(i=0;i<PU_BYTES;i++)h=((h<<1)|(h>>15))^p[i];
    return h;
}
static uint8_t pulse_file(uint8_t op){
    uint8_t *r=wave_plot,*dest=PU_RECORD(save_slot),i,used=0;
    uint16_t h;
    if(op==218){
        PRO_BANK(1);memcpy(r+8,PU_DATA,PU_BYTES);
        for(i=0;i<PU_BYTES;i++)used|=r[8+i];
        if(used){
            memcpy(r,"PUL1",4);h=pulse_sum(r+8);r[6]=h;r[7]=h>>8;
        }else memset(r,0,168);
        PRO_BANK(PU_BANK(save_slot));memcpy(dest,r,168);
        used=!memcmp(dest,r,168);PRO_BANK(3);return used;
    }
    if(op==219){
        h=r[4]|((uint16_t)r[5]<<8);
        PRO_BANK(PU_BANK(save_slot));memcpy(r,dest,168);
        used=!memcmp(r,"PUL1",4)&&h==(r[4]|((uint16_t)r[5]<<8))&&pulse_sum(r+8)==(r[6]|((uint16_t)r[7]<<8));
    }
    PRO_BANK(1);
    if(used)memcpy(PU_DATA,r+8,PU_BYTES);else memset(PU_DATA,0,PU_BYTES);
    PRO_BANK(3);return 1;
}
// Read both legacy drum labels and RC11 packed aliases. Three drum rows
// hold a single melodic name in their remaining two bytes apiece.
uint8_t aliases(uint8_t op){
    uint8_t i,k=op-240,buf[6],*p,*q;
    if(op==254){
        PRO_BANK(4);
        for(i=0;i<3;i++)if(aliases(250+i)){
            memset(screen+90+i*60,0,9);text(10,4+i*3,(char*)wave_plot);
        }
        PRO_BANK(3);return 0;
    }
    if(!k||k>12)return 0;
    if(EX[2326]!=254){
        if(k<10)memcpy(wave_plot,DRUM_LABEL(k),9);
        else memset(wave_plot,0,9);
        return wave_plot[0];
    }
    if(k<10)p=(uint8_t*)DRUM_LABEL(k);
    else{
        p=buf;q=(uint8_t*)MIX->labels[(k-10)*3]+6;
        for(i=0;i<6;i+=2,q+=9){p[i]=q[0];p[i+1]=q[1];}
    }
    for(i=0;i<8;i+=4,p+=3){
        wave_plot[i]=p[0]&63;wave_plot[i+1]=((p[0]>>6)|(p[1]<<2))&63;
        wave_plot[i+2]=((p[1]>>4)|(p[2]<<4))&63;wave_plot[i+3]=p[2]>>2;
    }
    for(i=0;i<8;i++)if(wave_plot[i])wave_plot[i]+=31;
    wave_plot[8]=0;return wave_plot[0];
}
// Only an active Noise pad can open this from Drum Rack. The Instrument
// menu calls the same predicate for a synth, including the PU1 bass route.
extern uint8_t rack_plus;
static uint8_t alias_target(void){
    uint8_t k,w,id;
    if(drum_piano)return 0;
    if(page==7){
        if(nav==5||rack_plus||track<2)return 0;
        k=rack_row+(track==3?6:0);
        return k&&k<=9&&is_noise(k)&&!rack_hidden(k)?k:0;
    }
    if(track>=3||(!track&&PU_LOCK))return 0;
    w=project.inst[track].wave;
    if(track==2&&!PU_LOCK&&pattern<8){
        if(w==3&&cuts()==36)return 0;
        id=fallback();
        if(id)return id>13?12:0;
    }
    if(w>=3&&w<=8)return 0;
    return 10+track;
}
void pack_label(uint8_t *p,const uint8_t *s){
    uint8_t i;
    for(i=0;i<8;i+=4,s+=4,p+=3){
        uint8_t a=s[0]?s[0]-31:0,b=s[1]?s[1]-31:0,c=s[2]?s[2]-31:0,d=s[3]?s[3]-31:0;
        p[0]=a|(b<<6);p[1]=(b>>2)|(c<<4);p[2]=(c>>4)|(d<<2);
    }
}
// SRAM 4, precisely eight bytes between cached piano views and undo history.
// The old editor overlapped brush state. Leave bank 3 and NOI scratch alone.
#define ALIAS_DRAFT (EX+0x1fd8u)
static void save_alias(uint8_t k){
    uint8_t i,*p,*s=ALIAS_DRAFT;
    PRO_BANK(4);
    for(i=8;i&&s[i-1]==' ';--i)s[i-1]=0;
    aliases(240+k);
    if(!memcmp(wave_plot,s,8)){PRO_BANK(3);return;}
    PRO_BANK(3);remember_change();PRO_BANK(4);
    if(EX[2326]!=254&&k<10){
        memcpy(DRUM_LABEL(k),s,8);DRUM_LABEL(k)[8]=0;
    }else{
        if(EX[2326]!=254)for(i=0;i<9;i++){
            p=(uint8_t*)MIX->labels[i];pack_label(p,p);p[6]=p[7]=0;p[8]=254;
        }
        if(k<10)pack_label((uint8_t*)DRUM_LABEL(k),s);
        else{
            pack_label(wave_plot,s);
            p=(uint8_t*)MIX->labels[(k-10)*3]+6;
            for(i=0;i<6;i+=2,p+=9){p[0]=wave_plot[i];p[1]=wave_plot[i+1];}
        }
    }
    PRO_BANK(3);mark_changed();
}
static void edit_alias(uint8_t op){
    static const char * const presets[]={
        "HI-HAT","SNARE","CLAP","PERC","CRASH","OPEN HAT","RIM","SHAKER","KICK","FX","",
        "KEYS","PLUCK","LEAD","BELL","PAD","ARP","BASS","SUB","808","REESE",""
    };
    static const uint8_t chars[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
    uint8_t k=alias_target(),i,x=choice&7,n=(choice-16)>>3,e=proedges,*s=ALIAS_DRAFT;
    if(!k){nav=choice=0;dirty=1;return;}
    if(op==253){
        PRO_BANK(4);aliases(240+k);
        for(i=0;i<8;i++)s[i]=wave_plot[i]?wave_plot[i]:' ';
        PRO_BANK(3);nav=17;choice=16;dirty=1;return;
    }
    if(op==221){
        if(!e)return;
        dirty=1;
        if(e&J_START){transport();return;}
        if(e&(J_A|J_B)){
            if(e&J_B)b_used=1;else save_alias(k);
            nav=choice=0;return;
        }
        PRO_BANK(4);
        if(e&J_SELECT){
            const char *preset;
            n=n%11+1;x=0;preset=presets[n-1+(k>=10?11:0)];
            memset(s,' ',8);
            for(i=0;preset[i]&&i<8;i++)s[i]=preset[i];
        }else if(e&(J_LEFT|J_RIGHT))x=(x+(e&J_LEFT?7:1))&7;
        else if(e&(J_UP|J_DOWN)){
            for(i=0;i<37&&s[x]!=chars[i];i++);
            s[x]=chars[(i+(e&J_UP?1:37))%38];
        }
        PRO_BANK(3);choice=16+8*n+x;return;
    }
    if(op==223){
        memset(attributes+40,0,320);memset(attributes+40,9,20);
        memset(attributes+80,k<10?4:k==12?5:k-8,20);
        memset(attributes+140,8,20);attributes[146+x]=9;attributes[166+x]=1;
        memset(attributes+280,8,80);return;
    }
    memset(screen+40,0,320);text(1,2,"RENAME SOUND");
    text(15,2,k<10?"NOI":k==12?"BASS":k==10?"PU1":"PU2");
    text(2,4,k<10?"DRUM ROW":"WHOLE CHANNEL");
    PRO_BANK(4);for(i=0;i<8;i++)tile(6+i,7,s[i]-32);PRO_BANK(3);
    tile(6+x,8,62);text(2,11,"BLANK: AUTO NAME");
    text(0,14,PAD_UD ":LETTER " PAD_LR ":MOVE");
    text(0,15,"SELECT:PRESET");
    text(0,16,"A:SAVE B:CANCEL");
    text(0,17,"START:PLAY / STOP");
}
uint8_t drum_kit(uint8_t *slot,Mix *mix);
// 32 packed samples, four pixels per sample. Close the cycle at the right edge.
static void synth_trace(void){
    uint8_t x,y,i,k,last=0,a,b,t,bit,*p,*s=wave_plot+1280;
    memset(wave_plot,0,1280);
    for(i=0;i<80;i++){
        p=wave_plot+16u*i;
        p[8]=0x80;
        if(i>=32&&i<48)p[8]=0xaa;
        if(!(i&3))p[0]=0x80;
    }
    for(x=0;x<128;x++){
        if(playing&&!(x&15))run(1,0);
        i=x>>2;k=(i+1)&31;
        a=s[i>>1];b=s[k>>1];
        a=i&1?a&15:a>>4;b=k&1?b&15:b>>4;
        t=x&3;y=35-((a*(4-t)+b*t)>>1);
        if(!x)last=y;
        bit=128>>(x&7);
        for(;;){
            p=wave_plot+((uint16_t)(last>>3)<<8)+((x&248)<<1)+((last&7)<<1);
            p[0]|=bit;p[1]|=bit;
            if(last==y)break;
            if(last<y)last++;else last--;
        }
    }
    for(i=0;i<80;i+=16){
        if(playing)run(1,0);
        set_bkg_data(128+i,16,wave_plot+16u*i);
        for(k=0;k<16;k++)tile(k+2,2+(i>>4),128+i+k);
    }
}
static void instrument_grid(void){
    static const char *const groups[]={"KEYS","LEADS","PLUCKS","BELLS","BASS","PADS","KICKS","SNARES","SUB BASS","BASS WAV","808 PCM","SAMPLES","NOISE","FAVORITE","MY SOUNDS","VOICE"};
    static const char *const chs[]={"HARMONY","MELODY","BASS"};
    static const uint8_t icons[][8]={
      {0,127,107,107,107,85,127,0},{0,60,36,36,36,103,0,0},
      {0,64,96,80,72,68,66,0},{8,28,34,34,34,127,8,0},
      {0,30,18,18,114,0,0,0},{0,0,28,34,65,0,0,0},
      {0,28,34,73,65,34,28,0},{0,127,34,85,42,34,127,0},
      {0,0,127,0,62,0,28,0},{0,8,20,34,65,0,0,0},
      {0,20,52,84,82,17,0,0},{0,8,42,107,42,8,0,0},
      {0,73,18,85,34,73,20,0},{8,8,127,62,28,54,34,0},
      {0,48,72,127,65,65,127,0},{0,4,126,4,16,63,16,0}};

    uint8_t i,v=EX[0x1ea5],ch=EX[0x1ea7],f=v&8;
    for(i=0;i<64;i++)wave_plot[i*2]=wave_plot[i*2+1]=icons[f+(i>>3)][i&7];
    set_bkg_data(128,8,wave_plot);
    run(11,18);
    screen[59]=248;screen[299]=249;
    for(i=3;i<14;i++)screen[19+20*i]=245;
    {static const uint8_t rail[]={3,4,5,6,8,9,10,12};i=rail[v>>1];}
    {uint8_t *pos=screen+19+20*i;pos[0]=246;pos[20]=247;}
            text(1,1,chs[ch]);
            text(14,1,f?"02/02":"01/02");
            for(i=0;i<8;i++){
                uint8_t x=1+(i&1)*10,y=3+(i>>1)*3;
                tile(x+4,y,128+i);text(x+((9-strlen(groups[f+i]))>>1),y+1,groups[f+i]);
            }

}
uint8_t sampler_bank(uint8_t op){
    if(op==213){synth_trace();return 0;}
    if(op==214){instrument_grid();return 0;}
    if(op==255)return drum_kit(EX+0x1f70,MIX);
    if(op==240)return alias_target();
    if(op==253||(op>=221&&op<=223)){edit_alias(op);return 0;}
    if(op>=241)return aliases(op);

    if((op==7||op==10)&&track<2){pulse_put(pattern,track,cursor,op==10&&PU_PAINT(track)<=19?PU_PAINT(track):0);return 0;}
    if(op>=218&&op<=220){if(op!=218)memset(EX+0x1f5c,0,3);return pulse_file(op);}
    if(op==216)return cuts();
    if(op==1){
        uint8_t count=cuts();if(!count){if(!melodic())return 0;draw_guide();return 1;}
        if(count==36){text(0,16,"A:NOTE HOLD A:EDIT  ");text(0,17,"SPEECH 00/36 B:BACK ");number(7,17,1+(floor_note+10-row)%36);return 1;}
        text(0,17,"CUT 00/00    B:BACK ");
        number(4,17,1+((floor_note+10-row)%12)%count);
        number(7,17,count);return 1;
    }
    if(!op)return melodic();
    if(op<=5){clipboard(op);return 0;}
    if(op==6)lock_edit();
    else if(op==7)put_lock(pattern,cursor,0);
    else if(op==8)draw_sample();
    else if(op==9)text(0,17,choice==9?PAD_LR ":SLOT A:TRY B:BACK":PAD_LR ":SLOT A:ON/OFF B:X");
    else if(op==10)put_lock(pattern,cursor,melodic()?paint_slot():0);
    else if(op==11)put_lock(pattern,proarg,get_lock(pattern,cursor));
    else if(op==12){uint8_t count=cuts();if(count)cut_header(count);else if(melodic())show_header();
        else if(!PU_LOCK){
            uint8_t id=fallback();
            if(id>13)text(0,2,"PAT ");
            else if(id){text(0,2,"A");number(1,2,id);tile(3,2,0);}
        }
    }
    else if(op==13||op==14)rearrange(proarg,op==13);
    else if(op==15||op==209)color_notes(op==15);
    else if(op==210){uint8_t id=panel_id();return id<=13?slot_color(id-1):5;}
    else if(op==211)panel_name();
    else if(op==215)live_knob();
    else if(op==212)return slot_color(project.song[8]);
    else if(op>=16&&op<80){
        op-=16;
        PRO_BANK(1);memcpy(PU_DATA+20*(op&7),PU_DATA+20*(op>>3),20);
        PRO_BANK(2);memcpy(SML_ACTIVE+8*(op&7),SML_ACTIVE+(op&56),8);PRO_BANK(3);
    }
    else if(op>=80&&op<88)sample_row(op-80);
    else if(op>=88&&op<104)put_lock(proarg,op-88,melodic()?paint_slot():0);
    else if(op>=104&&op<112){
        PRO_BANK(2);memset(SML_ACTIVE+8*(op-104),0,8);PRO_BANK(3);
    }
    else if(op>=112&&op<=208)hear(op-112,0);
    else if(op>=224&&op<240){
        // Resolve the same effective voice as patch_trigger for Slide.
        // 255 means a native oscillator, which sustains for the whole note.
        uint8_t v=melodic()?get_lock(pattern,op-224):0;
        if(!v&&!PU_LOCK&&cuts()!=36)v=fallback();
        if(v)return v>13?255:v-1;
        return project.inst[2].wave==3?project.song[8]:255;
    }
    else if(op==217){
        uint8_t pat=proarg>>4,i=proarg&15;put_lock(pat,i+1,get_lock(pat,i-1));PRO_BANK(4);
    }
    return 0;
}
