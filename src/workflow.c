#pragma bank 23
#include "studio.h"
#define PULSE_ACCESS
#define PULSE_WRITE
#include "smp_save.h"
#include "bass.h"
#include "detail.h"
#include "redo_store.h"
extern Project undo_project;
extern uint8_t undo_was_dirty,redo_was_dirty;
// Two stacks share the unused upper halves of save banks 5..14.
// Never use the header itself, even as a temporary marker.
static uint8_t vacant(uint8_t bank){
    extern uint8_t media38;
    if(media38==1)return 0;
#ifdef STREAM38_TEST
    // v10 owns both working pages (5/6) and all pool sectors (7..14).
    // Only the dedicated undo and redo snapshots remain available here.
    (void)bank;
    return 0;
#else
    PRO_BANK(bank);
    // Uninitialized cartridge RAM contains arbitrary bytes. Protect even
    // partial PDA signatures, using the same rule as the save browser.
    return EX[0x1300]!='P'&&(EX[0x1301]!='D'||EX[0x1302]!='A');
#endif
}
static uint8_t staged_bank;
static volatile uint16_t staged_bytes;
#define STAGE_SIDE (sizeof(Mix)+EXTRA)
#define STAGE_SIZE (STAGE_SIDE+sizeof(Project))
static void history(uint8_t op){
    uint8_t redo=op==2||op==5,pop=op==3||op==5,b,i;
    uint8_t *list=wave_plot+1500,*s=list+(redo?11:0),*extra=redo?EXREDO:EXUNDO;
    uint8_t *mix=(uint8_t*)(MIX+(redo?2:1)),*d=redo?&redo_was_dirty:&undo_was_dirty;
    Project *p=redo?(Project *)wave_plot:&undo_project;
    uint16_t off,n;
    uint8_t ready=op==1?staged_bank:0;
    // History works on *inactive* copies. No checkpoint is allowed while
    // the caller is restoring the active project, lanes or mixer.
    uint8_t timed=playing&&dirty&&(op!=1||(!nav&&studio&&tab==12)||nav==7||(nav==5&&(choice&128)));
    uint16_t copied=staged_bytes;
    staged_bank=0;staged_bytes=0;
    PRO_BANK(4);memcpy(list,EX+0x1fe0,22);
    if(list[0]>10||list[11]>10)memset(list,0,22);
    if(op==1)list[11]=0;
    if(!pop&&!(redo?redo_valid:undo_valid)){s[0]=0;goto done;}
    if(pop){
        if(!s[0])goto done;
        b=s[s[0]--];
        if(b<5||b>14||!vacant(b)){s[0]=0;goto done;}
        memcpy(p,EX+0x1308,sizeof(Project));*d=EX[0x1e10];
        if(redo){PRO_BANK(3);memcpy(REDO_IMAGE,p,sizeof(Project));redo_valid=1;}else undo_valid=1;
    }else{
        for(b=14;b>=5;--b){
            if(!vacant(b))continue;
            for(i=1;i<=list[0]&&list[i]!=b;++i);
            if(i<=list[0])continue;
            for(i=1;i<=list[11]&&list[i+11]!=b;++i);
            if(i>list[11])break;
        }
        if(b<5||s[0]>=10){
            if(!s[0])goto done;
            b=s[1];
            if(b<5||b>14||!vacant(b)){s[0]=0;goto done;}
            for(i=1;i<s[0];++i)s[i]=s[i+1];
            --s[0];
        }
        s[++s[0]]=b;
        if(redo){PRO_BANK(3);memcpy(p,REDO_IMAGE,sizeof(Project));PRO_BANK(b);}
        if(b!=ready||copied<STAGE_SIZE){
            if(timed&&studio){
                PRO_BANK(3);run(1,0);PRO_BANK(b);
                memcpy(EX+0x1308,p,sizeof(Project)/2);
                PRO_BANK(3);run(1,0);PRO_BANK(b);
                memcpy(EX+0x1308+sizeof(Project)/2,(uint8_t*)p+sizeof(Project)/2,sizeof(Project)-sizeof(Project)/2);
            }else memcpy(EX+0x1308,p,sizeof(Project));
        }
        EX[0x1e10]=*d;
    }
    // Reuse only the verified prefix of this exact vacant slot. Pop,
    // redo, full history and newly occupied banks always copy from zero.
    if(timed){PRO_BANK(3);run(1,0);}
    if(b!=ready)copied=0;
    if(copied>=STAGE_SIDE)goto side_data;
    for(off=copied;off<sizeof(Mix);off+=n){
        n=sizeof(Mix)-off;if(n>1024)n=1024;
        if(timed&&studio&&n>352)n=352;
        PRO_BANK(pop?b:4);memcpy(wave_plot,(pop?EX+0x980:mix)+off,n);
        PRO_BANK(pop?4:b);memcpy((pop?mix:EX+0x980)+off,wave_plot,n);
        if(timed){PRO_BANK(3);run(1,0);}
    }
    off=copied>sizeof(Mix)?copied-sizeof(Mix):0;
    for(;off<EXTRA;off+=n){
        n=EXTRA-off;
        if(timed&&studio&&n>352)n=352;
        PRO_BANK(pop?b:3);memcpy(wave_plot,(pop?EX+0x1900:extra)+off,n);
        PRO_BANK(pop?3:b);memcpy((pop?extra:EX+0x1900)+off,wave_plot,n);
        if(timed&&studio){PRO_BANK(3);run(1,0);}
    }
side_data:
    PRO_BANK(2);
    if(pop)memcpy(redo?SML_REDO:SML_UNDO,SML_HISTORY(b),SML_BYTES);
    else memcpy(SML_HISTORY(b),redo?SML_REDO:SML_UNDO,SML_BYTES);
    PRO_BANK(1);
    if(pop)memcpy(redo?PU_REDO:PU_UNDO,PU_HISTORY(b),PU_BYTES);
    else memcpy(PU_HISTORY(b),redo?PU_REDO:PU_UNDO,PU_BYTES);
done:
    PRO_BANK(4);memcpy(EX+0x1fe0,list,22);PRO_BANK(3);
}
// Only the selected lane, automation and motion settings can change.
static void audition(uint8_t restore){
    uint8_t *b=EX+0x1e20,p=pattern,t=track,k=drum_piano?drum_kind:page==7?rack_row+(track==2?0:6):0;
    uint8_t was,mode;
    if(restore){
        if(playing)transport();
        PRO_BANK(4);p=b[350];t=b[351];k=b[352];was=b[353];mode=b[354];
        memcpy(&MIX->pat[p],b,sizeof(Changes));
        if(t<3)MIX->adsr[t][0]=b[355];
        MIX->motionClock=b[356];project.chain[p][2]=b[357];
        if(k){memcpy(wave_plot,b+280,16);memcpy(&project.hits[p][k],b+300,2);}
        else{memcpy(project.notes[p][t],b+280,16);memcpy(project.lengths[p][t],b+300,16);}
        PRO_BANK(3);if(k)memcpy(LANE(p,k),wave_plot,16);
        pattern=p;song_mode=mode;if(was)transport();
    }else{
        if(k)memcpy(wave_plot,LANE(p,k),16);
        PRO_BANK(4);b[350]=p;b[351]=t;b[352]=k;b[353]=playing;b[354]=song_mode;
        memcpy(b,&MIX->pat[p],sizeof(Changes));
        if(t<3)b[355]=MIX->adsr[t][0];
        b[356]=MIX->motionClock;b[357]=project.chain[p][2];
        if(k){memcpy(b+280,wave_plot,16);memcpy(b+300,&project.hits[p][k],2);}
        else{memcpy(b+280,project.notes[p][t],16);memcpy(b+300,project.lengths[p][t],16);}
        PRO_BANK(3);
    }
}

#include "piano_polish.h"
#include "playlist_polish.h"
// The SELECT timer bytes become the cursor and sheet while help owns the LCD.
// Only expose actions that can run at this step. Opening the sheet never paints.
enum { Q_LEN,Q_VEL,Q_SLIDE,Q_ROLL,Q_PITCH,Q_PAN,Q_DRUMROLL,Q_DRUMVEL,Q_DRUMPITCH,
       Q_PIANO,Q_LAB,Q_ROW,Q_ZOOM,Q_TOOLS,Q_BRUSH,Q_LANES,Q_FILL,Q_SOUND,Q_PAINT,Q_USED,Q_RENAME,Q_NONE };
static void quick_edit(uint8_t open){
    static const char * const names[]={
        "LENGTH / DUP","VELOCITY","SLIDE/SPEED","ROLL","PITCH","PAN","ROLL","VELOCITY","PITCH",
        "PIANO ROLL","DRUM LAB","ROW OPTIONS","ZOOM","EDIT TOOLS","ROLL BRUSH","VEL / PAN LANES","FILL EVERY 2","NOTE SOUND","PAINT SOUND","USED SOUNDS","RENAME"
    };
    static const char * const hints[]={
        0,"LEVEL OF ONE NOTE","GLIDE TO NEXT NOTE","REPEAT THIS NOTE","TUNE THIS NOTE","PAN THIS HIT L/C/R",
        "REPEAT THIS HIT","LEVEL OF ONE NOTE","TUNE THIS NOTE","TUNE DRUM HITS","EDIT DRUM SOUND",
        "EDIT DRUM CHANNEL",0,"SELECT COPY MOVE","ROLL FOR NEW NOTES","EDIT STEPS IN A ROW","PREVIEW THEN APPLY",
        "CHANGE THIS NOTE","BRUSH FOR NEW NOTES","REUSE PATTERN SOUND","NAME THIS NOI ROW"
    };
    static const uint8_t note[]={Q_LEN,Q_VEL,Q_SLIDE,Q_ROLL,Q_PITCH,Q_ZOOM,Q_TOOLS,Q_NONE};
    static const uint8_t pulse[]={Q_LEN,Q_VEL,Q_SLIDE,Q_ROLL,Q_PITCH,Q_SOUND,Q_PAINT,Q_USED,Q_ZOOM,Q_TOOLS,Q_NONE};
    static const uint8_t blank[]={Q_ZOOM,Q_BRUSH,Q_TOOLS,Q_NONE};
    static const uint8_t hit[]={Q_RENAME,Q_DRUMROLL,Q_DRUMVEL,Q_PAN,Q_DRUMPITCH,Q_PIANO,Q_LAB,Q_ROW,Q_TOOLS,Q_NONE};
    static const uint8_t pad[]={Q_RENAME,Q_PIANO,Q_LAB,Q_ROW,Q_FILL,Q_TOOLS,Q_NONE};
    static const uint8_t pitched[]={Q_DRUMPITCH,Q_DRUMROLL,Q_DRUMVEL,Q_PAN,Q_LANES,Q_ZOOM,Q_TOOLS,Q_NONE};
    static const uint8_t rest[]={Q_ZOOM,Q_LANES,Q_TOOLS,Q_NONE};
    uint8_t *h=EX+0x1f02,i,n=0,e=open?0:proedges,x=cursor;
    uint8_t drum=page==7||drum_piano,kind=drum_piano?drum_kind:rack_row+(track==2?0:6),has;
    const uint8_t *items;
    uint8_t vel=0,pitch=0,r=0,p;
    uint16_t bits=0;
    // Freeze the displayed PAT for this sheet only. Cancel never changes the editor.
    if(open){
        p=playing&&!EX[0x1f87]?source_pat(drum?3:track):pattern;
        h[4]=p<8?p:pattern;
    }
    p=h[4];
    if(drum){
        has=(project.hits[p][kind]&(1u<<cursor))!=0;
        items=page==7?(has?hit:pad):(has?pitched:rest);
        if(page==7&&!run(25,240))++items;
    }else{
        while(x&&!project.notes[p][track][x])--x;
        has=project.notes[p][track][x]&&x+project.lengths[p][track][x]>cursor;
        items=has?(track<2?pulse:note):blank;
    }
    while(items[n]!=Q_NONE)n++;
    if(h[2]>=n)h[2]=0;
    if(e&J_UP)h[2]=h[2]?h[2]-1:n-1;
    if(e&J_DOWN)h[2]=(h[2]+1)%n;
    if(e&J_A){
        i=items[h[2]];
        h[0]=0;dirty=1;b_used=1;
        if(i==Q_RENAME){run(25,253);return;}
        if(playing){pattern=p;EX[0x1f87]=1;}
        if(i==Q_ZOOM){EX[0x1f49]=EX[0x1f49]!=1;return;}
        if(i==Q_TOOLS){tools_open=1;tool_choice=0;return;}
        if(i==Q_LAB){nav=24;choice=0;return;}
        if(i==Q_ROW){nav=17;choice=11;return;}
        if(i==Q_LANES){run(16,18);return;}
        if(i==Q_FILL){run(16,16);return;}
        if(i==Q_BRUSH){run(18,16);return;}
        if(i==Q_PIANO){
            uint8_t v=LANE(pattern,kind)[cursor];
            repeat_mode=v>>6;v&=63;if(!v)v=25;
            drum_kind=kind;drum_piano=1;page=1;
            floor_note=v<7?1:v>58?52:v-6;row=floor_note+11-v;return;
        }
        if(i>=Q_SOUND){proarg=11-(i-Q_SOUND);run(15,7);return;}
        proarg=i<=Q_PITCH?i:i==Q_PAN?6:i==Q_DRUMROLL?5:i==Q_DRUMVEL?4:3;
        run(15,7);return;
    }
    memset(screen,0,360);memset(attributes,0,360);
    memset(attributes,8,20);memset(attributes+40,drum?4:track==2?5:track+2,20);
    text(1,0,"QUICK EDIT");
    text(14,0,drum?"DRUMS":track==2?"BASS":track==1?"PU2":"PU1");
    if(has){
        PRO_BANK(4);vel=MIX->pat[p].velocity[drum?3+kind:track][x];PRO_BANK(3);
        if(drum){
            pitch=LANE(p,kind)[x];r=pitch>>6;pitch&=63;if(!pitch)pitch=25;
        }else{
            GET_SLIDES(bits,p,track);pitch=project.notes[p][track][x];r=vel>>6;
        }
    }
    text(1,2,page==7?"DRUM RACK":drum?"DRUM PIANO":has?"NOTE EDIT":"PIANO ROLL");
    text(12,2,"P");number(13,2,p+1);text(16,2,"S");number(17,2,cursor+1);
    for(i=0;i<n;i++){
        uint8_t y=n==10?4+i:n<=5?4+2*i:i+4+(i>=4),a=items[i];
        if(i==h[2]){tile(1,y,30);memset(attributes+20*y,9,20);}
        text(3,y,names[a]);
        if(i!=h[2]&&a!=Q_LANES)memset(attributes+20*y+15,3,4);
        if(a==Q_ZOOM){
            text(8,y,EX[0x1f49]==1?"TO 16":"TO 08");
            if(playing)text(14,y,"PAUSE");
        }
        if(a>=Q_SOUND)tile(18,y,30);
        if(a==Q_LEN)number(17,y,project.lengths[p][track][x]);
        if(a==Q_VEL||a==Q_DRUMVEL)number(17,y,VEL(vel));
        if(a==Q_PITCH||a==Q_DRUMPITCH)number(17,y,pitch);
        if(a==Q_SLIDE)text(16,y,bits&(1u<<x)?" ON":"OFF");
        if(a==Q_PAN)text(15,y,(vel>>6)==1?"   L":(vel>>6)==2?"   R":(vel>>6)==3?"   C":"AUTO");
        if(a==Q_DRUMROLL||a==Q_ROLL){text(17,y,"X");tile(18,y,17+r);}
        if(a==Q_BRUSH){text(17,y,"X");tile(18,y,17+EX[0x1f84+track]);}
    }
    if(n==10){
        if(x!=cursor){text(1,1,"NOTE STARTS AT");number(16,1,x+1);}
    }else if(page==1&&playing)text(1,13,"ZOOM WHEN STOPPED");
    else if(!drum&&has&&x!=cursor){text(1,13,"NOTE STARTS AT");number(16,13,x+1);}
    memset(attributes+280,8,80);
    text(0,14,PAD_UD ":PICK A:OPEN B:BACK");
    text(0,15,"SEL:ALL SHORTCUTS");
    i=items[h[2]];
    if(hints[i])text(0,16,hints[i]);
    else if(i==Q_ZOOM&&playing)text(0,16,"APPLIES AFTER STOP");
    else if(!drum&&!playing)text(0,16,"START:REC");
    else text(0,16,playing?"PLAYING":has?"CURRENT HIT":"EMPTY STEP");
    if(undo_valid||redo_valid)text(0,17,undo_valid&&redo_valid?PAD_LEFT ":UNDO   " PAD_RIGHT ":REDO":undo_valid?PAD_LEFT ":UNDO":PAD_RIGHT ":REDO");
    else if(has)text(0,17,"HOLD A:EDIT IN GRID");
    else text(0,17,page==7?"A:PAINT IN RACK":"A:PAINT IN ROLL");
    run(21,33);
    set_bkg_tiles(0,0,20,18,screen);
    if(_cpu==CGB_TYPE){VBK_REG=1;set_bkg_tiles(0,0,20,18,attributes);VBK_REG=0;}
}
// Copy only immutable undo data into a free history slot between input frames.
// The slot stays unlisted until the next edit. A partial copy is never popped.
#define STAGE_CHUNK 480u
static void stage_undo(void){
    uint8_t b=staged_bank,i,*list=wave_plot+1500;
    uint16_t n,off=staged_bytes;
    uint8_t *source,*dest;
    // Do not keep scanning cartridge banks on every idle tick when full.
    if(off==STAGE_SIZE||b==255)return;
    if(!b){
        PRO_BANK(4);memcpy(list,EX+0x1fe0,22);
        if(list[0]>=10||list[11])goto full;
        for(b=14;b>=5;--b){
            if(!vacant(b))continue;
            for(i=1;i<=list[0]&&list[i]!=b;++i);
            if(i>list[0])break;
        }
        if(b<5)goto full;
        staged_bank=b;
    }else if(!vacant(b))goto full;
    // The previous undo project is immutable until history() consumes it.
    // Copy directly from WRAM while the vacant slot is mapped.
    if(off>=STAGE_SIDE){
        // A single WRAM copy is cheaper than two 960-byte SRAM passes.
        // A partial Project could never be reused by history().
        memcpy(EX+0x1308,&undo_project,sizeof(Project));
        staged_bytes=STAGE_SIZE;
        PRO_BANK(3);return;
    }
    PRO_BANK(3);
    if(off<sizeof(Mix)){
        n=sizeof(Mix)-off;if(n>STAGE_CHUNK)n=STAGE_CHUNK;
        PRO_BANK(4);source=(uint8_t*)(MIX+1);dest=EX+0x980;
    }else{
        off-=sizeof(Mix);n=EXTRA-off;if(n>STAGE_CHUNK)n=STAGE_CHUNK;
        source=EXUNDO;dest=EX+0x1900;
    }
    memcpy(wave_plot,source+off,n);
    PRO_BANK(b);memcpy(dest+off,wave_plot,n);
    staged_bytes=staged_bytes+n;
    PRO_BANK(3);return;
full:
    staged_bank=255;PRO_BANK(3);
}
void workflow(uint8_t op){
    if(op==9){stage_undo();return;}
    if(op==8){staged_bank=0;staged_bytes=0;}
    if(op==60||op==61){quick_edit(op==60);return;}
    if(op>=40&&op<50){piano_polish(op);return;}
    if(op>=50&&op<=52){playlist_polish(op);return;}
    if(op<6){history(op);return;}
    if(op<=7){audition(op==7);return;}
    if(op==8){
        // A successful save moves the clean point. Old clean snapshots
        // now represent unsaved changes in either history direction.
        uint8_t i,b,*s=wave_plot+1500;
        PRO_BANK(4);memcpy(s,EX+0x1fe0,22);PRO_BANK(3);
        if(undo_valid||redo_valid)for(i=1;i<=10;i++){
            if(undo_valid&&i<=s[0]){b=s[i];if(b>=5&&b<=14&&vacant(b))EX[0x1e10]=1;}
            if(redo_valid&&i<=s[11]){b=s[i+11];if(b>=5&&b<=14&&vacant(b))EX[0x1e10]=1;}
        }
        PRO_BANK(3);return;
    }
}
