// Menu positions are presentation only. Dispatch and saved return points
// always use the existing action IDs, including optional drum and synth rows.
#include "ui_parts.h"
#include "bass.h"
static const char * const scope_name[]={"CHANNEL","NOTE","PATTERN","LIVE","SONG","HISTORY","DRUM KIT","FILE","SETTINGS","DANGER"};
static const uint8_t scope_color[]={3,4,5,2,5,0,4,3,0,1};
static uint8_t index_of(const uint8_t *order,uint8_t count,uint8_t id){
    uint8_t i;for(i=0;i<count;i++)if(order[i]==id)return i;
    return 0;
}
#ifndef LIST_RENDERER
static uint8_t adjacent(const uint8_t *order,uint8_t n,uint8_t id,uint8_t op){
    uint8_t pos=index_of(order,n,id);
    if(op==2)return order[pos<6?6:pos<12&&n>12?12:0];
    return order[op?(pos+1<n?pos+1:0):(pos?pos-1:n-1)];
}
static const uint8_t *instrument_order(uint8_t n){
    static const uint8_t fixed[]={0,1,2,4,5,6,9,10,7,3,11,8};
    static const uint8_t fixed_hit[]={0,1,2,3,4,5,6,9,10,7,11,8};
    static const uint8_t drum[]={0,1,2,3,4,5,6,9,10,7,12,8,11};
    static const uint8_t melodic[]={0,1,2,3,4,5,6,7,10,11,8,13,12,9};
    static const uint8_t named[]={0,1,2,3,4,10,5,6,7,11,12,8,14,13,9};
    return n==15?named:n==14?melodic:n==13?drum:(page==7||drum_piano)&&(track==3||(drum_piano?drum_kind:rack_row))?fixed_hit:fixed;
}
static uint8_t instrument_scope(uint8_t id,uint8_t n){
    if(n==13&&id==11)return 9;
    if(id==(n>=14?9:8))return 3;
    if(id==5||(n>=14&&id==6))return 1;
    if(id==0)return 0;
    if(id==3&&n<14&&!(page==7||drum_piano))return 2;
    if(id==3&&n<14&&track!=3&&!(drum_piano?drum_kind:rack_row))return 2;
    if(id<=4||(id==10&&n==15))return 0;
    if(id==(n>=14?8:7))return 4;
    return 2;
}
#endif
static const uint8_t song_order[]={0,1,2,10,9,5,3,4,6,8,11,7};
static const uint8_t edit_order[]={0,1,2,3,4,5,6,7,8,10,11,12,9};
#ifdef LIST_RENDERER
static const uint8_t edit_group[]={5,5,1,1,1,1,2,2,2,2,6,6,4};
static uint8_t edit_top(uint8_t pos){return pos<6?0:pos<7?6:7;}
static void edit_list(uint8_t color){
    static const char *const labels[]={"UNDO","REDO","SELECT + COPY","COPY ROW","PASTE HERE","MOVE RANGE","COPY PATTERN","PASTE PATTERN","DUPLICATE PAT","RENAME SONG","PATTERN FX","COPY DRUMS","PASTE DRUMS"};
    uint8_t pos=index_of(edit_order,13,tool_choice),top=edit_top(pos),i,y;
    if(!color){
        memset(screen+40,0,280);text(1,2,edit_group[pos]==1?"SELECTION":scope_name[edit_group[pos]]);
        number(14,1,pos+1);text(16,1,"/13");
    }
    for(i=0;i<6;i++){
        y=4+i*2;
        if(color)memset(attributes+20*y,pos==top+i?9:scope_color[edit_group[top+i]],20);
        else{if(pos==top+i)tile(1,y,30);text(3,y,labels[edit_order[top+i]]);}
    }
}
static void song_list(uint8_t color){
    static const char *const labels[]={"SAVE SLOT","SAVE SONG","OPEN SONG","RENAME SONG","SONG SETUP","TEMPLATES","EDIT TOOLS","SETTINGS","LIVE FX","NEW SONG","SAVE AS","DJ / LINK"};
    uint8_t i,pos=index_of(song_order,12,nav==9?choice:row==3?2:1);
    for(i=0;i<12;i++){
        uint8_t g=i<6?7:i<9?4:i<11?3:8;
        if(color)memset(attributes+80+i*20,i==pos?9:scope_color[g],20);
        else{if(i==pos){text(1,3,scope_name[g]);tile(0,4+i,30);}text(2,4+i,labels[song_order[i]]);}
    }
    if(!color)number(16,4,save_slot+1);
}
#else
static const char * const actions[]={"PIANO ROLL","CHANGE SOUND","OSC / ADSR","EFFECTS","MIXER","VELOCITY","AUTOMATION","GROOVE / SCALE","LIVE FX","EDIT TOOLS","PATTERN BARS","DELETE CHANNEL"};
static void instrument_list(uint8_t color){
    uint8_t melodic=proarg==1,drum=page==7||drum_piano;
    uint8_t alias=melodic&&run(25,240);
    uint8_t total=melodic?14+alias:proarg?13:12,i,y,j;
    const uint8_t *order=instrument_order(total);
    uint8_t pos=index_of(order,total,choice),first=pos>2?pos-2:0,thumb=4+(pos*9+5)/(total-1);
    if(first>total-6)first=total-6;
    uint8_t ink=drum||track==3?4:track==2?5:track+2;
    if(color){
        memset(attributes+60,0,300);memset(attributes+60,8,20);
        memset(attributes+73,11,5);memset(attributes+320,8,40);
        memset(attributes+40,drum||track==3?4:track==2?5:track+2,20);
        for(y=4;y<15;y++)attributes[20*y+19]=1;
        for(i=0;i<6;i++){
            y=4+2*i;
            if(first+i==pos)memset(attributes+20*y+1,9,17);
            else{j=instrument_scope(order[first+i],total);memset(attributes+20*y+3,j?scope_color[j]:ink,14);}
        }
        return;
    }
    memset(screen+40,0,320);
    uint8_t noise=drum&&(track==3||is_noise(drum_piano?drum_kind:rack_row));
    text(1,2,drum?noise?"DRUM / NOISE":"DRUM / WAV":track==3?"DRUMS":track==2?"BASS":track==1?"MELODY":"HARMONY");
    if(melodic)text(14,2,!track?"PU1":track==1?"PU2":PU_LOCK?"PU1":alias?"WAV":run(25,216)==36?"SPEECH":"PCM");
    if(drum){text(14,2,"S");number(15,2,cursor+1);}
    text(1,3,scope_name[instrument_scope(choice,total)]);number(13,3,pos+1);
    tile(15,3,15);number(16,3,total);tile(19,3,5);
    for(y=4;y<=14;y++)tile(19,y,UI_RAIL_CELL(y,4,14));
    UI_GRIP(thumb);
    for(i=0;i<6;i++){
        const char *s;
        j=order[first+i];y=4+2*i;s=melodic&&j==total-1?"ONE SOUND":j==(melodic?total-2:total-1)?"PRODUCE FX":alias&&j==10?"RENAME":melodic&&j==6?"SLIDE":actions[j-(melodic&&j>6)-(alias&&j>10)];
        if(track==3&&!j&&page!=7&&!drum_piano)s="DRUM RACK";
        if(track==2&&page!=7&&!drum_piano&&j==1)s="BASS SOUND";
        if(j==1&&track==3&&!drum)s="+ ADD DRUM";
        if(j==3)s=drum&&!instrument_scope(j,total)?"DRUM FX":"PATTERN FX";
        if(j==3&&melodic)s=track==2?"BASS FX":"SOUND FX";
        if(j==2)s=page==7||drum_piano?"ENGINE/EDIT":track==3?"DRUM ENGINE":track==2?"WAVE / ADSR":s;
        if(j==choice)tile(1,y,30);
        text(3,y,s);tile(17,y,30);
    }
    text(0,15,choice==(melodic?7:6)?"SEL+A:STEP EDITOR":PAD_UD ":ROW  " PAD_LEFT ":PAGE");
    text(0,16,"B:BACK    START:PLAY");
    text(0,17,!choice?(track==3&&!drum?"A:RACK  " PAD_RIGHT ":ADD DRUM":"A:PIANO " PAD_RIGHT ":SOUNDS"):
              melodic&&choice==1?"A:SOUND " PAD_RIGHT ":ONE SOUND":choice==2?"A:EDIT  " PAD_RIGHT ":LFO":choice==(melodic?7:6)?"A:MENU  " PAD_RIGHT ":CURVE":
              choice==3?"A:OPEN  " PAD_RIGHT ":PRODUCE FX":proarg==2&&choice==11?"A:CONFIRM DELETE":"A:OPEN  " PAD_RIGHT ":OPEN");
}
#endif
