#pragma bank 23
#include "studio.h"
#include "bass.h"
#include "detail.h"
extern Project undo_project,redo_project;
extern uint8_t undo_was_dirty,redo_was_dirty;
// Two stacks share the unused upper halves of save banks 5..14.
// Never use the header itself, even as a temporary marker.
static uint8_t vacant(uint8_t bank){
    PRO_BANK(bank);
    // Uninitialized cartridge RAM contains arbitrary bytes. Protect even
    // partial PDA signatures, using the same rule as the save browser.
    return EX[0x1300]!='P'&&(EX[0x1301]!='D'||EX[0x1302]!='A');
}
static void history(uint8_t op){
    uint8_t redo=op==2||op==5,pop=op==3||op==5,b,i;
    uint8_t *list=wave_plot+1500,*s=list+(redo?11:0),*extra=redo?EXREDO:EXUNDO;
    uint8_t *mix=(uint8_t*)(MIX+(redo?2:1)),*d=redo?&redo_was_dirty:&undo_was_dirty;
    Project *p=redo?&redo_project:&undo_project;
    uint16_t off,n;
    PRO_BANK(4);memcpy(list,EX+0x1fe0,22);
    if(list[0]>10||list[11]>10)memset(list,0,22);
    if(op==1)list[11]=0;
    if(!pop&&!(redo?redo_valid:undo_valid)){s[0]=0;goto done;}
    if(pop){
        if(!s[0])goto done;
        b=s[s[0]--];
        if(b<5||b>14||!vacant(b)){s[0]=0;goto done;}
        memcpy(p,EX+0x1308,sizeof(Project));*d=EX[0x1e10];
        if(redo)redo_valid=1;else undo_valid=1;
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
        memcpy(EX+0x1308,p,sizeof(Project));EX[0x1e10]=*d;
    }
    for(off=0;off<sizeof(Mix);off+=1024){
        n=sizeof(Mix)-off;if(n>1024)n=1024;
        PRO_BANK(pop?b:4);memcpy(wave_plot,(pop?EX+0x980:mix)+off,n);
        PRO_BANK(pop?4:b);memcpy((pop?mix:EX+0x980)+off,wave_plot,n);
    }
    PRO_BANK(pop?b:3);memcpy(wave_plot,pop?EX+0x1900:extra,EXTRA);
    PRO_BANK(pop?3:b);memcpy(pop?extra:EX+0x1900,wave_plot,EXTRA);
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
void workflow(uint8_t op){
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
