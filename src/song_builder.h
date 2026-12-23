// Song Form scratch in SRAM bank 3. Bytes 7..15 are before the Live Set take.
// A plan is only five track masks. No clips are changed until confirmation.
static uint8_t *plan_data(void){return EX+0x1e60u;}
#define PLAN (plan_data())
#define SOURCE PLAN[8]
#define SIZE_ID PLAN[9]
#define APPEND PLAN[10]
#define MASKS (PLAN+11)
#define REVIEW PLAN[7]
static const uint8_t spans[3][5]={{1,3,2,1,1},{2,4,3,1,2},{2,6,4,2,2}};
static const uint8_t labels[5]={1,2,3,4,5};
static const char *const parts37[]={"INTRO","VERSE","HOOK","BREAK","OUTRO"};
static const char *const alerts37[]={"LINKED CLIPS","KEEP PATTERN LINKS","NOT ENOUGH BARS","HIDDEN BARS - EXTEND","NO NOTES IN SOURCE","EMPTY ARRANGEMENT","STOP TO BUILD"};
static uint8_t plan_clip(uint8_t ch){
    return SOURCE==8?clip_get(ch,PLAN[1]):SOURCE;
}
static uint8_t plan_tracks(void){
    uint8_t i,j,p,m=0;
    for(i=0;i<4;i++){
        p=plan_clip(i);if(p>=8)continue;
        for(j=0;j<16;j++)if(project.notes[p][i][j])break;
        if(j<16)m|=1u<<i;
        if(i==3){
            for(j=0;j<10;j++)if(project.hits[p][j])m|=8;
            if(project.fx[p][0])m|=8;
        }
    }
    return m;
}
static void suggest_parts(void){
    uint8_t m=plan_tracks(),first=m&(-m);
    MASKS[0]=first;
    MASKS[1]=(m&13)?m&13:m;
    MASKS[2]=m;
    MASKS[3]=(m&6)?m&6:first;
    MASKS[4]=(m&3)?m&3:first;
}
// Shortening a song does not erase its tail. Check both clips and markers.
static uint8_t protected_bars(uint8_t end){
    uint8_t i,ch,from=project.length;
    if(end>16)return 2;
    for(i=from;i<end;i++)for(ch=0;ch<4;ch++)if(clip_get(ch,i)<8)return 3;
    PRO_BANK(4);
    for(i=from;i<end;i++)for(ch=0;ch<3;ch++)if(MIX->pat[ch].velocity[3][i]&192){
        PRO_BANK(3);return 3;
    }
    PRO_BANK(3);return 0;
}
static void section_write(uint8_t bank,uint8_t pos,uint8_t value){
    uint8_t *v=MIX->pat[bank].velocity[3]+pos;
    *v=(*v&63)|(value<<6);
}
static void write_part(uint8_t pos,uint8_t tag){
    PRO_BANK(4);
    section_write(0,pos,0);section_write(1,pos,tag);section_write(2,pos,tag>>2);
    PRO_BANK(3);
}
static void build_song(void){
    uint8_t i,j,k,src[4],start=APPEND?project.length:0,pos=start;
    uint8_t state=protected_bars(start+8+4*SIZE_ID);
    if(playing){REVIEW=6;return;}
    if(state){REVIEW=state;return;}
    if(!plan_tracks()){REVIEW=4;return;}
    if(!(MASKS[0]|MASKS[1]|MASKS[2]|MASKS[3]|MASKS[4])){REVIEW=5;return;}
    if(REVIEW!=1){REVIEW=1;return;}
    // Snapshot bar sources before changing the first destination.
    for(i=0;i<4;i++)src[i]=plan_clip(i);
    remember_change();
    for(i=0;i<5;i++)for(j=0;j<spans[SIZE_ID][i];j++,pos++){
        for(k=0;k<4;k++)clip_set(k,pos,(MASKS[i]&(1u<<k))?src[k]:15);
        write_part(pos,j?0:labels[i]);
    }
    for(i=pos;i<project.length;i++){
        for(k=0;k<4;k++)clip_set(k,i,15);
        write_part(i,0);
    }
    project.length=pos;cursor=start;song_pos=PLAN[0]=0;PLAN[1]=start;PLAN[5]=1;
    EX[0x1f71]=0;baridx=0;song_mode=1;nav=choice=0;page=2;track=0;mark_changed();
}
static void plan_input(void){
    uint8_t e=proedges,m;
    if(!e)return;
    dirty=1;
    if(e&J_B){
        b_used=1;
        if(REVIEW){REVIEW=0;return;}
        choice=0;return;
    }
    if(REVIEW==1){if((e&J_A)&&!(old_keys&J_A))build_song();return;}
    REVIEW=0;
    if(e&J_UP){choice=choice==10?18:choice-1;return;}
    if(e&J_DOWN){choice=choice==18?10:choice+1;return;}
    if(!(e&(J_LEFT|J_RIGHT|J_A)))return;
    if(choice==10){
        SOURCE=(SOURCE+((e&J_LEFT)?8:1))%9;suggest_parts();
    }else if(choice==11)SIZE_ID=(SIZE_ID+((e&J_LEFT)?2:1))%3;
    else if(choice==12)APPEND=APPEND^1;
    else if(choice<18){
        m=plan_tracks();
        if(e&J_A){MASKS[choice-13]=MASKS[choice-13]^(m&(1u<<field));return;}
        field=(field+((e&J_LEFT)?3:1))&3;
    }else if(e&J_A)build_song();
}
static void plan_view(uint8_t color){
    static const uint8_t ink[4]={2,3,5,4};
    uint8_t i,j,x,y,r=choice<13?choice-8:choice==18?12:choice-6;
    uint8_t m=plan_tracks(),pos=APPEND?project.length+1:1;
    uint8_t count=8+4*SIZE_ID;
    uint16_t secs;
    if(color){
        memset(attributes,0,360);memset(attributes,9,20);
        memset(attributes+20,3,20);memset(attributes+20*r,9,20);
        for(i=0;i<4;i++){
            x=11+i*2;attributes[120+x]=ink[i];
            for(j=0;j<5;j++)attributes[140+20*j+x]=(choice==13+j&&field==i)?9:ink[i];
        }
        memset(attributes+260,REVIEW?1:3,20);memset(attributes+280,8,80);return;
    }
    memset(screen,0,360);
    text(1,0,"BUILD SONG");text(13,0,"PREVIEW");
    if(pos+count>17)text(1,1,"NOT ENOUGH BARS");
    else{
        text(1,1,"BARS 00-00");number(6,1,pos);number(9,1,pos+count-1);
        if(project.bpm){
            secs=((uint16_t)count*240u+project.bpm/2u)/project.bpm;
            number(14,1,secs/60u);tile(16,1,26);number(17,1,secs%60u);
        }
    }
    text(2,2,"SOURCE");text(11,2,SOURCE==8?"BAR":"PAT");number(15,2,SOURCE==8?PLAN[1]+1:SOURCE+1+8*bank38);
    text(2,3,"LENGTH");number(11,3,8+4*SIZE_ID);text(14,3,"BARS");
    text(2,4,"MODE");text(11,4,APPEND?"APPEND":"REPLACE");
    text(2,6,"PART");text(8,6,"AT");text(11,6,"1 2 B D");
    for(i=0;i<5;i++){
        y=7+i;text(2,y,parts37[i]);number(8,y,pos);pos+=spans[SIZE_ID][i];
        for(j=0;j<4;j++){
            x=11+2*j;
            tile(x,y,!(m&(1u<<j))?13:MASKS[i]&(1u<<j)?97:96);
            if(choice==13+i&&field==j)tile(x-1,y,30);
        }
    }
    tile(0,r,30);text(2,12,REVIEW==1?(APPEND?"APPEND BARS?":"REPLACE PLAYLIST?"):"APPLY TO SONG");
    if(REVIEW==1)text(1,13,APPEND?"KEEP EARLIER BARS":"OLD CLIPS REMOVED");
    else text(0,13,alerts37[REVIEW?REVIEW:m?0:4]);
    text(1,14,"1/2:PULSE B:BASS");
    text(1,15,"D:DRUMS  -:EMPTY");
    if(REVIEW==1)text(1,16,"PATTERNS UNCHANGED");
    else text(1,16,PAD_UD ":ROW  " PAD_LR ":CHANGE");
    text(1,17,REVIEW==1?"A:YES  B:CANCEL":choice==18?"A:REVIEW B:BACK":choice>=13?"A:TOGGLE B:BACK":"A:NEXT   B:BACK");
}
static uint8_t section_read(uint8_t bank,uint8_t pos){
    return MIX->pat[bank].velocity[3][pos]>>6;
}
static void song_builder(uint8_t op){
    if(op==25){
        uint8_t i=cursor,back=proedges&J_UP;
        if(old_keys&(J_UP|J_DOWN))return;
        if(i>=project.length)i=project.length;
        PRO_BANK(4);
        for(;;){
            if(back){if(!i)break;--i;}else{if(i+1>=project.length)break;++i;}
            if(!i||section_read(1,i)||section_read(2,i)){cursor=i;break;}
        }
        PRO_BANK(3);cmd=255;dirty=1;return;
    }
    if(op==24){PLAN[7]=protected_bars(project.length+PLAN[5]);return;}
    if(op==20){
        SOURCE=8;if(!plan_tracks())SOURCE=pattern;
        SIZE_ID=0;APPEND=project.length>1;REVIEW=field=0;choice=10;suggest_parts();
    }else if(op==21)plan_input();else plan_view(op==23);
}
#undef PLAN
#undef SOURCE
#undef SIZE_ID
#undef APPEND
#undef MASKS
#undef REVIEW
