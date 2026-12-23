// Three personal patches per melodic voice. Bank 15 has two free gaps
// between the legacy preset slots, Pocket Worm's high score and templates.
// The instrument data never enters the song serializer or needs extra WRAM.
typedef struct {
    uint8_t tag,sum,name[8],inst[4],env[5],mod[4],sync,role,sample,fx[3],pad[3],wave[16];
} Personal;
typedef struct {
    uint8_t slot,at,pat,scope,vol,roll,seq,letter,valid,status,slide,pitch;
    Personal current;
} PatchMenu;
// Bank 4. DESK is local to this modal, mutually exclusive with audition().
// Compare snapshots outlive the modal and sit AFTER the audition buffer.
// capture/recall use only bytes 10..24 for pulses and 10..47 for bass.
// This packs them into 0x1f86..94, 0x1f96..a4, 0x1fa6..cb.
// Lab byte 37 is zeroed on every song load and new project.
static __at (0xbf00) PatchMenu designer_menu;
#define DESK (&designer_menu)
#define COMPARE ((Personal *)(EX+0x1f7cu+16u*staff))
#define AB_TAG EX[0x1da0u+40u*staff+37u]
static const uint8_t alphabet[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
static uint8_t patch_sum(void){
    uint8_t i,x=29;
    for(i=2;i<(staff==2?48:32);++i)x=(x*33)^MIX_STRIPS[i];
    return x;
}
static void patch_slot(uint8_t save){
    uint8_t i=DESK->slot,*s=EX+224u+32u*(staff*3+i),*w=EX+640u+16u*i;
    Personal *p=&DESK->current;
    if(save){
        memcpy(MIX_STRIPS,p,48);MIX_STRIPS[1]=patch_sum();
        PRO_BANK(15);*s=0;memcpy(s+1,MIX_STRIPS+1,31);
        if(staff==2)memcpy(w,MIX_STRIPS+32,16);
        *s=193;PRO_BANK(4);DESK->valid=1;
    }else{
        PRO_BANK(15);memcpy(MIX_STRIPS,s,32);
        if(staff==2)memcpy(MIX_STRIPS+32,w,16);
        PRO_BANK(4);
        DESK->valid=MIX_STRIPS[0]==193&&MIX_STRIPS[1]==patch_sum();
        if(DESK->valid)memcpy(p,MIX_STRIPS,48);
        else{
            memset(p,0,48);memcpy(p->name,"PATCH 01",8);p->name[7]+=i;
        }
    }
}
static void capture(Personal *p){
    memcpy(p->inst,&project.inst[staff],4);
    memcpy(p->env,MIX->adsr[staff],5);memcpy(p->mod,MIX->mod[staff],4);
    p->sync=(MIX->motionClock>>(staff*2))&3;p->role=MIX->level[staff]&240;
    if(staff==2){
        p->sample=project.song[8];memcpy(p->fx,&MIX->drive,3);
        memcpy(p->wave,project.user_wave,16);
    }
}
static void recall(Personal *p){
    uint8_t n=staff*2;
    memcpy(&project.inst[staff],p->inst,4);
    memcpy(MIX->adsr[staff],p->env,5);memcpy(MIX->mod[staff],p->mod,4);
    MIX->motionClock=(MIX->motionClock&~(3u<<n))|(p->sync<<n);
    MIX->level[staff]=(MIX->level[staff]&15)|p->role;
    if(staff==2){
        project.song[8]=p->sample;memcpy(&MIX->drive,p->fx,3);
        memcpy(project.user_wave,p->wave,16);
    }
}
static void patch_open(void){
    uint8_t x=cursor&15;
    mod_page=9;focus=0;PRO_BANK(4);memset(DESK,0,sizeof(PatchMenu));
    DESK->pat=pattern;
    while(x&&!project.notes[pattern][staff][x])--x;
    if(x+project.lengths[pattern][staff][x]<=(cursor&15))x=cursor&15;
    DESK->at=x;DESK->vol=project.inst[staff].volume;DESK->pitch=12;
    patch_slot(0);PRO_BANK(3);
}
static void patch_history(void){
    PRO_BANK(3);remember_change();mark_changed();PRO_BANK(4);
}
// Write only note starts. Pattern patch IDs share the high bits of the
// automation lane. Rolls share their low six bits with chance and velocity.
static void patch_stamp(void){
    uint8_t p,x,n=DESK->scope,at=DESK->at,pat=DESK->pat,*d;
    int8_t v;
    uint16_t *slides,mask;
    if(!n&&!project.notes[pat][staff][at]){DESK->status=4;return;}
    patch_history();
    for(p=0;p<8;++p)if(n==2||pat==p){
        for(x=0;x<16;++x)if((n||x==at)&&project.notes[p][staff][x]){
            if(focus==5){
                d=&MIX->pat[p].automation[staff][x];
                *d=(*d&224)|(DESK->vol+1);
            }else if(focus==6){
                d=&MIX->pat[p].velocity[staff][x];
                *d=(*d&63)|(DESK->roll<<6);
            }else if(focus==7){
                slides=staff==2?project.fx[p]+1:MIX->pulseSlides[p]+staff;
                mask=1u<<x;
                if(DESK->slide)*slides|=mask;else *slides&=~mask;
            }else{
                d=&project.notes[p][staff][x];v=*d+DESK->pitch-12;
                if(v>=(staff<2||PU_LOCK?13:1)&&v<=96)*d=v;
            }
        }
    }
    DESK->status=3;
}
static void patch_motion(void){
    // Four amplitude/pan masks. ADSR and clock settings remain intact.
    static const uint8_t stamps[4][4]={
        {0,64,128,192},{192,128,64,0},{16,80,96,32},{0,144,0,160}
    };
    uint8_t *a=MIX->adsr[staff],i;
    if(staff==2&&(uint8_t)(project.inst[2].wave-3)<=5){DESK->status=5;return;}
    patch_history();
    for(i=0;i<4;i++)a[i+1]=(a[i+1]&15)|stamps[DESK->seq][i];
    *a|=2;DESK->status=3;
}
static void patch_edit(int8_t dx){
    uint8_t e=proedges,i,n,hear=0;
    Personal *p=&DESK->current,*ab=COMPARE;
    PRO_BANK(4);n=DESK->status;DESK->status=0;
    if(DESK->letter){
        i=DESK->letter-1;
        if(dx)DESK->letter=1+((i+dx)&7);
        if(e&(J_UP|J_DOWN)){
            for(n=0;n<37&&p->name[i]!=alphabet[n];n++);
            p->name[i]=alphabet[(n+(e&J_UP?1:37))%38];
        }
        if(e&J_A){
            capture(p);patch_slot(1);if(staff==2)run(30,8+DESK->slot);DESK->letter=0;DESK->status=1;
        }
    }else if(e&J_SELECT){
        if(AB_TAG!=1&&AB_TAG!=2){capture(ab);AB_TAG=1;DESK->status=6;}
        else{
            patch_history();AB_TAG=3-AB_TAG;
            memcpy(MIX_STRIPS,ab,48);capture(ab);
            recall((Personal*)MIX_STRIPS);hear=1;
        }
    }else if(e&(J_UP|J_DOWN))focus=(focus+(e&J_UP?9:1))%10;
    else if(dx){
        if(focus<=2){DESK->slot=(DESK->slot+3+dx)%3;patch_slot(0);}
        if(focus==4)DESK->scope=(DESK->scope+3+dx)%3;
        if(focus==5)DESK->vol=(DESK->vol+dx)&15;
        if(focus==6)DESK->roll=(DESK->roll+dx)&3;
        if(focus==7)DESK->slide^=1;
        if(focus==8)DESK->pitch=(DESK->pitch+dx+25)%25;
        if(focus==9)DESK->seq=(DESK->seq+dx)&3;
    }else if(e&J_A){
        if(!focus)DESK->letter=1;
        else if(focus<3){
            if(!DESK->valid)DESK->status=2;
            else if(focus==2&&n!=7)DESK->status=7;
            else{
                patch_history();capture(ab);AB_TAG=1;recall(p);if(staff==2)run(30,12+DESK->slot);
                if(focus==2){PRO_BANK(3);proarg=staff;run(31,45);PRO_BANK(4);}
                DESK->status=3;hear=1;
            }
        }else if(focus==3){capture(ab);AB_TAG=1;DESK->status=6;}
        else if(focus==4)DESK->scope=(DESK->scope+1)%3;
        else if(focus==9){patch_motion();hear=1;}
        else patch_stamp();
    }
    PRO_BANK(3);
    if(hear&&!playing){
        silence();preview_time=clock_read();
        trigger(staff,staff<2?37:project.inst[2].wave==3?1:25);
    }
}
static void patch_view(void){
    static const char * const rows[]={"SAVE AS","LOAD","LOAD ALL","SET A","SCOPE","VOLUME","ROLL X","SLIDE","PITCH","SEQ"};
    static const char * const scopes[]={"NOTE","PATTERN","CHANNEL"};
    static const char * const seqs[]={"FALL","RISE","ORBIT","BOUNCE"};
    static const char * const msg[]={"","SAVED","EMPTY SLOT","APPLIED","NO NOTE","WAV / PULSE ONLY","CAPTURED A","A:CLEAR ALL LOCKS?"};
    uint8_t i,a=AB_TAG,y=4+focus;
    run(13,4);memset(screen+20,0,340);memset(attributes+20,0,340);
    text(1,1,"MY SOUNDS");text(15,1,staff==2?"BASS":staff?"PU2":"PU1");
    memset(attributes+20,9,20);
    text(1,2,"SLOT");number(6,2,DESK->slot+1);
    for(i=0;i<8;i++)tile(i+10,2,DESK->current.name[i]-32);
    if(!DESK->valid&&!DESK->letter)text(10,2,"EMPTY   ");
    memset(attributes+40,staff==2?5:staff+2,20);
    for(i=0;i<10;++i)text(2,4+i,rows[i]);
    text(11,4,"NAME");text(11,5,"DEFAULT");text(11,6,"NO LOCKS");
    text(11,7,a==1?"B":a==2?"A":"--");
    text(11,8,scopes[DESK->scope]);number(11,9,DESK->vol);
    number(11,10,DESK->roll+1);text(11,11,DESK->slide?"ON":"OFF");
    text(11,12,DESK->pitch<12?"-":"+");
    number(12,12,DESK->pitch<12?12-DESK->pitch:DESK->pitch-12);
    text(11,13,seqs[DESK->seq]);
    tile(0,y,30);memset(attributes+20*y,9,20);
    text(2,14,"PAT");number(6,14,DESK->pat+1);
    text(10,14,"STEP");number(15,14,DESK->at+1);
    memset(attributes+280,3,20);memset(attributes+300,8,60);
    if(DESK->letter){
        attributes[49+DESK->letter]=9;
        text(0,15,DESK->valid?"OVERWRITE SLOT?":"NAME YOUR SOUND");
        text(0,16,PAD_UD ":LETTER " PAD_LR ":MOVE");
        text(0,17,"A:SAVE B:CANCEL");
    }else{
        text(0,15,DESK->status?msg[DESK->status]:focus<3?PAD_LR ":SLOT A:USE":focus==3?"A:CAPTURE CURRENT":focus==9?"CHANNEL MOTION":PAD_LR ":SET A:STAMP");
        text(0,16,PAD_UD ":ROW SEL:A/B");
        text(0,17,"B:OSC START:PLAY");
    }
}
