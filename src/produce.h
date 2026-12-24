extern uint8_t bank38;
#include "detail.h"
uint8_t is_noise(uint8_t k);
void scope_bytes(uint8_t kind);
// Rasterize eight samples together. Mark one peak per column, then accumulate
// the mask towards the centre and copy both halves. Work is independent of
// the amplitude, even for heavily overdriven or clipped kicks.
static void clip_view(void){
    static const uint16_t peak_row[]={
        590,588,586,584,582,580,578,576,302,300,298,296,
        294,292,290,288,14,12,10,8,6,4
    };
    uint8_t x,y,j,k=propmode,id=k?k+3:2;
    uint8_t t,begin,end,rev,amount,*col=wave_plot;
    PRO_BANK(4);t=MIX->pan[id]>>2;rev=MIX->level[id]&128;
    amount=k?(MIX->level[id]>>4)&7:MIX->drive;PRO_BANK(3);
    begin=(t%3)*9;end=144>>((t/3)%3);
    if(playing)run(1,0);
    scope_bytes(k);
    if(playing)run(1,0);
    memset(wave_plot,0,SCOPE_BYTES);
    for(x=0;x<144;col+=16){
        uint8_t mask=128,inside=0,edge=0,bits=0,*up=col,*down=col+1454;
        if(playing)run(1,0);
        do{
            uint8_t v=SCOPE_RAW[rev?143-x:x],h=(v>>4)+(v&15);
            h=h<16?16-h:h-16;
            h=((uint16_t)h*(amount+2)*3)>>2;
            col[peak_row[h>21?21:h]]|=mask;
            if(x>=begin&&x<end)inside|=mask;
            if(x==begin||x+1==end)edge|=mask;
            ++x;mask>>=1;
        }while(mask);
        for(j=0;j<3;j++){
            for(y=0;y<8;y++){
                bits|=*up;
                *down=*up=(bits&~inside)|edge;
                down[1]=up[1]=(bits&inside)|edge;
                up+=2;down-=2;
            }
            up+=272;down-=272;
        }
        col[0]|=inside;col[1]|=inside;
    }
    col=wave_plot;
    for(x=128;x<236;x+=6){
        if(playing)run(1,0);
        set_bkg_data(x,6,col);col+=96;
    }
    if(playing)run(1,0);
    run(11,29);
}

enum { DROP,ECHO,RATCH,PICKUP,CRUSH,TREM,PANFX,STOPFX,GATEFX,OCT,STUTTER,RAMP,DUTYFX,ACID,PUMP,BUILD };
static const char * const fx_names[]={
 "PITCH DROP","NOTE ECHO","RATCHET RAMP","REV PICKUP","BITCRUSH","TREMOLO","AUTO PAN","TAPE BRAKE",
 "TRANCE GATE","OCTAVE JUMP","STUTTER","PITCH RAMP","DUTY SWEEP","ACID ACCENT","PUMP","SNARE BUILD"};
static const char * const hints[]={
 "3 STEP FALL","2 STEP REPEATS","FASTER ROLLS","BEFORE CURSOR","PCM RESOLUTION","PATTERN VOLUME",
 "HIT L/R","FALL AND FADE","PULSE VOLUME","ALT OCTAVES","NOTE REPEAT","ROLL FALL",
 "PULSE MOTION","ACCENT STEPS","KICK RECOVERY","4 STEP RISE"};
static uint8_t supported(uint8_t id,uint8_t k){
    if(!k&&track==3)return id==PUMP||id==GATEFX||id==TREM;
    if(id==DUTYFX)return !k&&track<2;
    if(id==OCT)return !k;
    if(id==CRUSH)return k&&!is_noise(k);
    if(id==PICKUP)return k?!is_noise(k):track==2&&project.inst[2].wave==3;
    if(id==PANFX||id==RAMP||id==BUILD)return k!=0;
    return 1;
}
static uint8_t note_at(uint8_t k,uint8_t x){
    if(k){
        uint8_t v=LANE(pattern,k)[x]&63;
        return project.hits[pattern][k]&(1u<<x)?v?v:25:0;
    }
    return project.notes[pattern][track][x];
}
static void put_fx(uint8_t k,uint8_t x,uint8_t n,uint8_t vol,uint8_t roll){
    uint8_t *a;
    if(k){
        project.hits[pattern][k]|=1u<<x;
        LANE(pattern,k)[x]=(n>63?63:n)|(roll<<6);
    }else{
        project.notes[pattern][track][x]=n;
        project.lengths[pattern][track][x]=1;
    }
    PRO_BANK(4);a=MIX->pat[pattern].velocity[k?3+k:track]+x;
    *a=(k?*a&192:roll<<6)|(vol+1);PRO_BANK(3);
}
static uint8_t occupied(uint8_t k,uint8_t x){
    uint8_t i;
    if(!k){
        for(i=0;i<x;i++)if(note_at(0,i)&&project.lengths[pattern][track][i]>x-i)return 1;
    }else{
        for(i=1;i<=9;i++)if(i!=k&&note_at(i,x)&&!!is_noise(i)==!!is_noise(k))return 1;
        if(!is_noise(k)&&!PU_LOCK&&project.notes[pattern][2][x])return 1;
    }
    return note_at(k,x)!=0;
}
static void apply_stamp(uint8_t id,uint8_t k,uint8_t preview){
    uint8_t x,i=0,v,n=note_at(k,cursor),t=k?3:track,l=k?3+k:track,*a,*b;
    uint8_t floor=k||track==2?1:13;
    if(!n)n=k?25:track==2?13:37;
    if(!preview)remember_change();
    if(id==DUTYFX){
        PRO_BANK(4);a=MIX->adsr[t];a[0]=(a[0]&1)|230;
        MIX->motionClock=(MIX->motionClock&~(3<<(2*t)))|(field<<(2*t));PRO_BANK(3);
    }else if(id==PICKUP){
        // The target stays on the grid. Place a reverse hit before it.
        if(cursor>=field&&!occupied(k,cursor-field)){
            x=cursor-field;put_fx(k,x,n,15,0);
            if(!k)project.lengths[pattern][2][x]=field;
            PRO_BANK(4);a=&MIX->pat[pattern].automation[t][x];
            *a=(*a&127)|((MIX->level[k?3+k:2]^128)&128);PRO_BANK(3);
        }else{field|=64;return;}
    }else if(id==ECHO||id==BUILD||id==DROP||id==STOPFX){
        for(i=0;i<(id==DROP?3:4);i++){
            x=cursor+i*(id==ECHO?2:1);if(x>15)break;
            if(i&&occupied(k,x))continue;
            if(!i&&!note_at(k,x)&&occupied(k,x))continue;
            if((id==ECHO||id==STOPFX)&&!i&&note_at(k,x))continue;
            v=n;
            if(id==DROP)v=n+(2-i)*field*2;
            if(id==STOPFX)v=n>floor+field*i?n-field*i:floor;
            put_fx(k,x,v>96?96:v,id==BUILD?3+4*i:id==DROP?15:15-i*(field+1),id==BUILD?(i<field?i:field):0);
        }
    }else if(id==RAMP){
        project.chain[pattern][2]|=8;
        if(note_at(k,cursor))LANE(pattern,k)[cursor]=(LANE(pattern,k)[cursor]&63)|(field<<6);
        else if(!occupied(k,cursor))put_fx(k,cursor,n,15,field);
    }else for(x=0;x<16;x++){
        n=note_at(k,x);
        if(id==OCT&&n&&((x/field)&1))project.notes[pattern][track][x]=n<=84?n+12:n-12;
        if(k&&n&&(id==RATCH||id==STUTTER))
            LANE(pattern,k)[x]=(LANE(pattern,k)[x]&63)|((id==STUTTER?field:x*(field+1)/16)<<6);
        PRO_BANK(4);a=MIX->pat[pattern].automation[t]+x;b=MIX->pat[pattern].velocity[l]+x;
        if(!k&&n&&(id==RATCH||id==STUTTER))*b=(*b&63)|((id==STUTTER?field:x*(field+1)/16)<<6);
        if(id==CRUSH&&n){
            a=MIX->pat[pattern].automation[1]+x;
            *a=(*a&159)|(((*a>>5)&3)==field?0:field<<5);
        }
        if(id==PANFX&&n){*b=(*b&63)|((i++/field)&1?128:64);}
        if(id==TREM||id==PUMP||id==GATEFX){
            v=x&3;
            if(id==PUMP)v=15-(3-v)*field*5/3;
            else if(id==GATEFX)v=(x/field)&1?0:15;
            else v=15-(v==2?2:v&1)*field*2;
            *a=(*a&224)|(v+1);
        }
        if(id==ACID&&n){
            *b=PACK(*b,(x&3)?15-field*3:15);
            if(t==2&&project.inst[2].wave==3&&!(x&3))*a=(*a&159)|(field<<5);
        }
        PRO_BANK(3);
    }
    if(!preview){field|=128;mark_changed();}
}
static void produce(uint8_t op){
    uint8_t e=proedges,k=drum_piano?drum_kind:page==7?rack_row+(track==2?0:6):0;
    // Keep effect IDs stable for preview, undo and help. Filter only the displayed rows.
    static const uint8_t order[]={DROP,ECHO,PICKUP,STOPFX,BUILD,RAMP,RATCH,STUTTER,OCT,ACID,TREM,GATEFX,PUMP,PANFX,CRUSH,DUTYFX};
    uint8_t x,y,f=field&3,start,pos=0,n=0,id,visible[16];
    for(x=0;x<16;x++){
        id=order[x];
        if(!supported(id,k))continue;
        if(id==choice)pos=n;
        visible[n++]=id;
    }
    choice=visible[pos];
    start=pos>2?pos-2:0;
    if(!op){
        if(!e)return;dirty=1;
        if(e&J_START){transport();return;}
        if(field&48)run(33,7);
        if(e&J_SELECT){
            uint8_t wet=!(field&32);
            field=f;run(33,6);
            if(wet)apply_stamp(choice,k,1);
            field|=wet?32:16;
            if(playing)transport();
            song_mode=0;transport();return;
        }
        if(e&J_B){nav=5;choice=3;field=0;b_used=1;return;}
        field=f;
        if(e&(J_UP|J_DOWN))choice=visible[e&J_DOWN?(pos+1<n?pos+1:0):(pos?pos-1:n-1)];
        if(e&J_LEFT)field=f==1?3:f-1;
        if(e&J_RIGHT)field=f==3?1:f+1;
        if(e&J_A)apply_stamp(choice,k,0);
        return;
    }
    if(start+6>n)start=n>6?n-6:0;
    if(op==2){
        memset(attributes+20,0,340);memset(attributes+20,8,20);
        for(x=0;x<6&&x+start<n;x++){
            id=visible[x+start];
            memset(attributes+60+40*x,id==choice?9:id==DUTYFX?track+2:id==DROP||id==ECHO||id==PICKUP||id==STOPFX||id==BUILD||id==RAMP?4:5,20);
        }
        memset(attributes+280,3,20);memset(attributes+300,8,60);return;
    }
    memset(screen+20,0,340);
    text(1,1,choice==DUTYFX?"CHANNEL FX":choice==RAMP?"ROLL FX":choice==DROP||choice==ECHO||choice==PICKUP||choice==STOPFX||choice==BUILD?"RANGE FX":"PATTERN FX");
    text(13,1,"PAT");number(16,1,pattern+1+8*bank38);
    for(x=0;x<6&&x+start<n;x++){
        y=3+2*x;id=visible[x+start];
        if(id==choice){tile(1,y,30);number(16,y,f);}
        text(3,y,fx_names[id]);
    }
    text(1,14,field&64?"NEED EMPTY STEPS":field&128?"APPLIED":field&32?"B / WITH FX":field&16?"A / ORIGINAL":hints[choice]);
    text(0,15,PAD_UD ":FX " PAD_LR ":AMOUNT");text(0,16,"SEL:A/B  A:APPLY");text(0,17,"START:PLAY B:BACK");
}
