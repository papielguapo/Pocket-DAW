#pragma bank 32
#include "studio.h"
#include "production.h"
#include "detail.h"
#include "designer.h"
extern uint8_t wave_cursor;
static void legacy(void){
    uint8_t x,y,packed=project.user_wave[(wave_cursor&31)>>1];
    if(page==9){
        text(1,5,"BARS");number(7,5,bars());text(11,5,"BAR");number(15,5,bar_cursor+1);
        for(x=0;x<16;x++)tile(2+x,7,x<bars()?(x==bar_cursor?97:(x&4)?105:96):0);
        for(x=0;x<bars();x++){tile(2+x,9,17+part(x));if(playing&&bar==x)tile(2+x,10,97);}
        tile(2+bar_cursor,8,30);
        text(1,14,"A:1/2/4/8/16");text(1,15,PAD_UD ":PATTERN");
    }
    if(page==5){
        run(9,10);
        for(y=0;y<8;++y)for(x=0;x<16;++x)tile(x+2,y+4,128+y*16+x);
        text(2,3,"YOUR WAVE - 32PT");
        text(2,13,"PT");number(5,13,wave_cursor+1);text(9,13,"LEVEL");number(15,13,(wave_cursor&1)?packed&15:packed>>4);
        text(1,14,PAD_LR ":POINT");text(1,15,PAD_UD ":DRAW");
    }
}

// CREATE owns this state only until B returns to the tools list.
#define PANEL (EX+0x1ea0)
#define section PANEL[3]
#define pageId PANEL[16]
#define item PANEL[17]
#define group PANEL[18]
#define sel PANEL[19]
#define col PANEL[20]
#define isScene PANEL[21]
#define rowId PANEL[22]
#define noteId PANEL[23]
static const char * const titles[]={"PERFORMANCE PADS","GROOVE DESIGNER","ADV TABLES","SAMPLE SLICER"};
static uint8_t move(uint8_t n,int8_t d,uint8_t count){
    if(d<0)return n?n-1:count-1;
    return d?(n+1>=count?0:n+1):n;
}
static void pads(uint8_t e,int8_t dx,int8_t dy){
    uint8_t limit=isScene?project.length:8;
    if(dx)sel=move(sel,dx,limit);
    if(dy){sel=move(sel,dy,limit);sel=move(sel,dy,limit);}
    if(e&J_SELECT){isScene^=1;sel=isScene?song_pos:pattern;if(sel>=(isScene?project.length:8))sel=0;}
    if(e&J_A){
        uint8_t cue=sel+(isScene?9:1);
        if(playing)dj_next=dj_next==cue?0:cue;
        else{
            dj_next=0;
            if(isScene){song_mode=1;transport();}
            else{song_mode=0;pattern=barbase=sel;baridx=bar=0;transport();}
        }
    }
}
static void draw_pads(void){
    uint8_t i,x,y,base=sel&8,n=isScene?project.length:8;
    text(1,2,isScene?"SONG SCENES":"PATTERNS");
    text(14,2,playing?"PLAY":"STOP");
    for(i=base;i<base+8&&i<n;i++){
        x=1+(i&1)*10;y=4+((i&7)>>1)*2;
        tile(x+1,y,i==sel?99:playing&&song_mode==isScene&&i==(isScene?song_pos:pattern)?97:96);
        text(x+2,y,isScene?"S":"P");number(x+3,y,i+1);
        if(i==sel)tile(x,y,30);
        if(dj_next==i+(isScene?9:1))text(x+6,y,"Q");
        else if(playing&&song_mode==isScene&&i==(isScene?song_pos:pattern))text(x+6,y,"ON");
    }
    text(1,13,playing?"A:CUE / CANCEL":"A:PLAY SELECTION");
    text(1,15,"SEL:PAT / SCENE");
    text(1,16,PAD_UD PAD_LR ":PAD  A:LAUNCH");
}


// Bit 7 is runtime-only. Skip the bank switch when groove is neutral.
static void refresh_flags(void){
    uint8_t i,f=LONG_SEQ&7;
    for(i=0;i<13;i++)if(GROOVE(i)){f|=128;break;}
    ACTIVE_TABLES=f;
}
static uint8_t records(uint8_t op){
    uint8_t *p=PROD_SLOT(save_slot),i,hash=83,any=0;
    PRO_BANK(1);
    if(op==10||op==12)memset(PROD,0,PROD_BYTES);
    if(op==10||save_slot>=20)goto end;
    if(op==12&&(p[0]!=0xb6||p[2]!=wave_plot[4]||p[3]!=wave_plot[5]))goto end;
    for(i=0;i<PROD_BYTES;i++){
        uint8_t v=op==11?PROD[i]:p[i+4];
        hash=(hash<<1|hash>>7)^v;any|=v;
    }
    if(op==11){
        p[0]=0;
        if(any){
            memcpy(p+4,PROD,PROD_BYTES);p[1]=hash;p[2]=wave_plot[4];p[3]=wave_plot[5];p[0]=0xb6;
            if(memcmp(p+4,PROD,PROD_BYTES)||p[1]!=hash||p[2]!=wave_plot[4]||p[3]!=wave_plot[5]||p[0]!=0xb6){PRO_BANK(3);return 0;}
        }
    }else if(hash==p[1]&&p[30]<6&&p[31]<3)memcpy(PROD,p+4,PROD_BYTES);
end:
    refresh_flags();HIT_LAG=0;
    PRO_BANK(3);return 1;
}

static const char * const lanes[]={"PU1","PU2","BASS","KIT","W SNARE","W HAT","W CLAP","KICK","W CRASH","N HAT","N SNARE","N CLAP","N CRASH"};
static void groove(uint8_t e,int8_t dx,int8_t dy){
    uint8_t k,v;
    if(dy){rowId=move(rowId,dy,13);if(rowId==3)rowId=move(rowId,dy,13);}
    if(e&J_SELECT)col^=1;
    if(dx||(e&J_A)){
        uint8_t field=col; k=rowId;
        PRO_BANK(1);
        v=GROOVE(k);
        if(e&J_A)v=0;
        else if(field)v=(v&15)|(move(v>>4,dx,16)<<4);
        else v=(v&240)|move(v&15,dx,16);
        GROOVE(k)=v;refresh_flags();PRO_BANK(3);mark_changed();
    }
}
static void groove_view(void){
    uint8_t k=rowId,i,v;
    PRO_BANK(1);v=GROOVE(k);PRO_BANK(3);
    text(1,2,lanes[k]);text(10,2,"1/32 STEP");
    text(2,5,"DELAY");number(16,5,v&15);
    text(2,8,"SWING");number(16,8,v>>4);
    for(i=0;i<15;i++){tile(2+i,6,i<(v&15)?97:i==(v&15)?98:96);tile(2+i,9,i<(v>>4)?97:i==(v>>4)?98:96);}
    tile(0,5+3*col,30);
    tile(17,6,(v&15)==15?98:96);tile(17,9,(v>>4)==15?98:96);
    text(2,11,"1   2   3   4");
    for(i=0;i<16;i++)tile(i+2,12,(i&1)&&(v>>4)?97:(i&3)?96:98);
    text(2,13,"OFFBEAT SWING");
    text(1,15,PAD_UD ":LANE " PAD_LR ":TIME");
    text(1,16,"SEL:FIELD A:RESET");
}

static void table_input(uint8_t e,int8_t dx,int8_t dy){
    uint8_t c=rowId,mask=1<<c,shift,v,field,index=noteId;
    if(e&J_SELECT){rowId=move(rowId,1,3);return;}
    field=col=move(col,dy,6);
    if(col==1){noteId=move(noteId,dx,4);return;}
    if(!dx&&!(e&J_A))return;
    if(c==2&&project.inst[2].wave>=3&&project.inst[2].wave<=8)return;
    PRO_BANK(1);
    if(!field)LONG_SEQ^=mask;
    else{
        shift=(field-2)*2;v=TSTEP(c,index);
        TSTEP(c,index)=(v&~(3u<<shift))|(move((v>>shift)&3,dx?dx:1,4)<<shift);
        LONG_SEQ|=mask;
    }
    refresh_flags();PRO_BANK(3);mark_changed();
}
static void table_view(void){
    static const char *const labels[]={"ENABLE","STEP","SHAPE","PAN","LEVEL","PITCH"};
    static const char *const panText[]={"BASE","LEFT","RIGHT","CENTER"};
    static const char *const volumes[]={"FULL","HALF","1/4","CUT"};
    static const char *const pitches[]={"+00","+03","+07","+12"};
    uint8_t i,x,v,c=rowId,mask=1<<rowId,seq[4];
    PRO_BANK(1);memcpy(seq,PROD+14+4*c,4);PRO_BANK(3);
    text(1,2,lanes[rowId]);text(8,2,"STEPS 05-08");
    if(rowId==2&&project.inst[2].wave>=3&&project.inst[2].wave<=8){
        text(1,6,"USE NATIVE BASS");text(1,15,"SEL:VOICE");return;
    }
    for(i=0;i<4;i++){
        x=2+4*i;number(x,3,5+i);if(i==noteId)tile(x-1,3,30);
        v=(seq[i]>>4)&3;
        tile(x,4,v<3?97:96);tile(x+1,4,v<2?97:96);tile(x+2,4,!v?97:96);
        text(x,5,!(seq[i]&12)?"-":(seq[i]&12)==4?"L":(seq[i]&12)==8?"R":"C");
    }
    for(i=0;i<6;i++)text(2,7+i,labels[i]);
    tile(0,7+col,30);v=seq[noteId];
    text(12,7,ACTIVE_TABLES&mask?"ON":"OFF");number(12,8,noteId+5);number(12,9,v&3);
    text(12,10,panText[(v>>2)&3]);text(12,11,volumes[(v>>4)&3]);text(12,12,pitches[v>>6]);
    text(1,14,"01-04 IN MOD TABLE");
    text(1,15,"SEL:VOICE A:SET");text(1,16,PAD_UD ":ROW " PAD_LR ":EDIT");
}

uint8_t is_noise(uint8_t kind);
static void slice_input(uint8_t e,int8_t dx,int8_t dy){
    uint8_t k=rowId,div=group,id=noteId,old;
    if(dy){
        do{k=move(k,dy,6);}while(k==4&&is_noise(4));
        rowId=k;noteId=0;
    }
    if(dx){group=move(div,dx,3);noteId=0;}
    if(e&J_SELECT)noteId=move(id,1,4<<div);
    if(e&J_A){
        if(k&&is_noise(k))return;
        PRO_BANK(1);SLICE_ROW=k;SLICE_DIV=div;PRO_BANK(3);
        mark_changed();
    }
    if((e&(J_A|J_SELECT))&&rowId&&!playing&&!is_noise(rowId)){
        silence();old=playing_mod;playing_mod=25+noteId;preview_time=clock_read();
        {
            uint8_t priorRow,priorDiv;
            PRO_BANK(1);priorRow=SLICE_ROW;priorDiv=SLICE_DIV;
            SLICE_ROW=k;SLICE_DIV=div;PRO_BANK(3);
            rack_fire(k);
            PRO_BANK(1);SLICE_ROW=priorRow;SLICE_DIV=priorDiv;PRO_BANK(3);
        }
        playing_mod=old;
    }
}
void scope_bytes(uint8_t kind);
uint8_t rack_voice(uint8_t kind);
// Cache only the source tiles. Selection and division use map attributes.
static void slice_trace(uint8_t k){
    uint8_t x,y,t,mask,lo,hi,h,v,old=mixpage;
    if(PANEL[24]!=k){
        mixpage=2;scope_bytes(k);mixpage=old;
        for(t=0;t<16;t++){
            uint8_t *base=wave_plot+16u*t;
            if(playing)run(1,0);
            for(y=0;y<4;y++)memset(base+256u*y,0,16);
            for(x=0;x<8;x++){
                v=SCOPE_RAW[t*9+x];lo=v&15;hi=v>>4;
                lo=lo<8?8-lo:lo-8;hi=hi<8?8-hi:hi-8;
                h=(lo>hi?lo:hi)*2;
                if(!h)h=1;
                mask=128>>x;
                for(y=16-h;y<16+h;y++){
                    uint8_t *q=base+256u*(y>>3)+2*(y&7);
                    q[0]|=mask;
                    if(y==16-h||y==15+h||y==15)q[1]|=mask;
                }
            }
        }
        for(y=0;y<64;y+=4){
            if(playing)run(1,0);
            set_bkg_data(128+y,4,wave_plot+16u*y);
        }
        PANEL[24]=k;
    }
    for(y=0;y<4;y++)for(x=0;x<16;x++)tile(2+x,5+y,128+16*y+x);
}
static void slice_view(void){
    uint8_t k=rowId,n=4<<group,i,x,stored,div;
    PRO_BANK(1);stored=SLICE_ROW;div=SLICE_DIV;PRO_BANK(3);
    text(1,2,k?lanes[rack_voice(k)+3]:"SLICER OFF");
    text(15,2,k==stored&&(!k||div==group)?"SET":"EDIT");
    if(k){
        text(2,4,"CUT");number(6,4,noteId+1);text(8,4,"/");number(9,4,n);
        text(12,4,"KEY");number(16,4,25+noteId);
        slice_trace(k);
        for(i=0;i<16;i++){
            x=i>>(2-group);
            tile(i+2,9,x==noteId?99:x&1?105:96);
        }
        text(2,11,"KEYS");number(7,11,25);text(9,11,"-");number(10,11,24+n);
        text(14,11,"X");number(15,11,n);
    }else{
        text(2,6,"CHOOSE WAV LANE");text(2,8,"A:TURN OFF");
    }
    text(1,14,"A:SET / AUDITION");text(1,15,"SEL:NEXT SLICE");
    text(1,16,PAD_UD ":WAV " PAD_LR ":DIVIDE");
}
static void tools(uint8_t op){
    uint8_t e=proedges,i;
    int8_t dx=(e&J_RIGHT)?1:(e&J_LEFT)?-1:0,dy=(e&J_DOWN)?1:(e&J_UP)?-1:0;
    if(op==3){memset(PANEL+16,0,9);section=2;return;}
    if(!op){
        if(!e)return;dirty=1;
        if(e&J_B){if(pageId)pageId=0;else section=0;b_used=1;return;}
        if(e&J_START){dj_next=0;transport();return;}
        if(!pageId){
            if(e&J_SELECT){section=0;choice=0;return;}
            item=move(item,dy,4);
            if(e&J_A){pageId=item+1;group=col=noteId=0;rowId=track<3?track:0;sel=pattern;isScene=0;
                if(pageId==4){uint8_t k,d;PANEL[24]=0;PRO_BANK(1);k=SLICE_ROW;d=SLICE_DIV;PRO_BANK(3);rowId=k;group=d;}
            }
        }else if(pageId==1)pads(e,dx,dy);
        else if(pageId==2)groove(e,dx,dy);
        else if(pageId==3)table_input(e,dx,dy);
        else if(pageId==4)slice_input(e,dx,dy);
        return;
    }
    if(op==2){
        memset(attributes,0,360);memset(attributes,9,20);memset(attributes+40,3,20);
        memset(attributes+300,8,60);
        if(!pageId){
            memset(attributes,8,20);
            memset(attributes+80+40*item,9,20);
        }else if(pageId==1){
            for(i=0;i<8;i++){
                uint8_t x=81+(i&1)*10+40*(i>>1);
                memset(attributes+x,(sel&7)==i?9:8,8);
                attributes[x+1]=2+(i>>1);
            }
        }else if(pageId==2){
            memset(attributes+100+60*col,9,20);
            memset(attributes+122,2,16);memset(attributes+182,3,16);memset(attributes+242,5,16);
        }else if(pageId==3){
            for(i=0;i<4;i++){
                memset(attributes+61+i*4,i==noteId?9:8,4);
                memset(attributes+82+i*4,i==noteId?1:3,3);
                attributes[102+i*4]=2;
            }
            memset(attributes+140+20*col,9,20);
        }else if(pageId==4&&rowId){
            // The lane identity and its waveform always share one ink.
            // Orange is reserved for the selected range on both strips.
            static const uint8_t sample_ink[]={3,2,5,0};
            uint8_t ink=sample_ink[(rack_voice(rowId)-1+project.song[8+rowId])&3];
            memset(attributes+41,ink,10);
            for(i=0;i<16;i++){
                uint8_t x=i>>(2-group);
                uint8_t y;
                for(y=5;y<=9;y++)attributes[20*y+2+i]=x==noteId?1:ink;
            }
            memset(attributes+96,2,2);memset(attributes+86,1,2);memset(attributes+227,3,5);
        }
        return;
    }
    text(1,0,pageId?titles[pageId-1]:"PRODUCTION");
    if(!pageId){
        text(1,2,"CREATE / MORE");
        for(i=0;i<4;i++){tile(1,4+2*i,i==item?99:96);text(3,4+2*i,titles[i]);tile(19,4+2*i,30);tile(0,4+2*i,i==item?30:0);}
        text(1,15,"SEL:TOP   B:CREATE");text(1,16,PAD_UD ":PICK A:OPEN");
    }else if(pageId==1)draw_pads();
    else if(pageId==2)groove_view();
    else if(pageId==3)table_view();
    else if(pageId==4)slice_view();
    text(1,17,"B:BACK START:PLAY");
}
#include "menu_order.h"
uint8_t production(uint8_t op){
    if(op==14){designer_tabs();return 0;}
    if(op==15){design_panel();return 0;}
    if(op==16){design_edit();return 0;}
    if(op>=10&&op<=12)return records(op);
    if(op<4){tools(op);return 0;}
    if(op==5||op==9){legacy();return 0;}
    if(op>=40&&op<=51){uint8_t n=12+(op-40)/3;return adjacent(instrument_order(n),n,choice,(op-40)%3);}
    if(op==52||op==53)return adjacent(song_order,12,choice,op-52);
    if(op==54||op==55)return adjacent(edit_order,14,tool_choice,op-54);

    if(op==60||op==61){instrument_list(op==61);return 1;}
    if(op>=62&&op<=70){
        uint8_t y;
        if(op==70){
            for(y=3;y<=15;y++)attributes[20*y+19]=1;
        }else{
            static const uint8_t grip[]={3,5,6,8,9,11,12,14};
            run(11,18);
            for(y=3;y<=15;y++)tile(19,y,UI_RAIL_CELL(y,3,15));
            y=grip[op-62];UI_GRIP(y);
        }
        return 1;
    }
    return 0;
}
