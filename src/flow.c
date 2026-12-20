#pragma bank 18
#include "studio.h"
void ask_confirm(uint8_t action,uint8_t target);
uint8_t load_project(void);

// Inspect only the header and title. Full checksums are verified on load.
static uint8_t slot_label(uint8_t n,uint8_t y){
    uint8_t i,c,ok;
    volatile uint8_t *p=(volatile uint8_t *)(n<7?0xa000+1152u*n:0xb300);
    PRO_BANK(n<7?0:n-2);
    ok=p[0]=='P'&&p[1]=='D'&&p[2]=='A';
    if(ok&&y){
        for(i=0;i<11;i++){
            c=p[1115+i];if(!c)break;
            screen[20*y+6+i]=c>=32&&c<=95?c-32:31;
        }
    }
    PRO_BANK(3);
    return ok;
}
static void browse(void){
    uint8_t e=proedges,prev=save_slot;
    if(!e)return;
    dirty=1;message=0;
    if(e&J_UP)field=(field+16)%17;
    if(e&J_DOWN)field=(field+1)%17;
    if(e&J_LEFT)field=field>8?field-9:0;
    if(e&J_RIGHT)field=field<8?field+9:16;
    if(!(e&J_A))return;
    if(!slot_label(field,0)){message=3;message_time=clock_read();return;}
    if(playing)transport();
    page=4;nav=drum_piano=0;row=3;choice=2;
    if(project_dirty){ask_confirm(2,field);return;}
    save_slot=field;
    if(load_project())event_sound();else{save_slot=prev;nav=22;}
}
extern uint8_t confirm_yes,confirm_target,name_choice;
static void modal(uint8_t c){
    uint8_t y,sel=confirm_action?(confirm_yes?12:10):4+2*(tool_choice%6);
    if(c){
        memset(attributes+20,0,340);memset(attributes+20,8,20);
        if(confirm_action||tools_open)memset(attributes+20*sel,9,20);
        else{memset(attributes+60,3,20);memset(attributes+102+(name_choice/8)*40+2*(name_choice%8),9,2);}
        memset(attributes+320,8,40);return;
    }
    memset(screen+20,0,40);
    text(1,1,confirm_action?"CONFIRM":tools_open?"EDIT TOOLS":"RENAME");
    if(!confirm_action&&!tools_open)return;
    for(y=3;y<=15;y++){
        memset(screen+20*y,0,2);memset(screen+20*y+18,0,2);
    }
    memset(screen+60,0,20);memset(screen+300,0,20);
    if(confirm_action){
        if(confirm_action<=2){
            text(2,8,"TO");
            slot_label(confirm_target,8);
        }
        text(0,16,"A:CONFIRM B:CANCEL");
    }else{
        number(14,1,tool_choice+1);text(16,1,"/13");
        text(0,16,"A:CHOOSE B:BACK  ");
    }
}
void flow_bank(uint8_t op){
    static const char * const items[]={"SAVE SLOT","SAVE SONG","LOAD SONG","RENAME","SONG SETUP","SONGS","TEMPLATES","EDIT TOOLS","SETTINGS","LIVE FX","NEW PROJECT","DJ / LINK"};
    uint8_t i,start=field>8?8:0,sel=nav==9?choice:row==3?2:1;
    if(op>=3){modal(op==4);return;}
    if(!op){browse();return;}
    if(op==2){
        memset(attributes+20,0,340);memset(attributes+20,8,20);
        memset(attributes+40,3,20);
        if(nav==22){
            for(i=0;i<9;i++)memset(attributes+100+i*20,screen[106+i*20]==13?6:0,20);
            memset(attributes+100+20*(field-start),9,20);
        }else memset(attributes+80+20*sel,9,20);
        memset(attributes+320,8,40);return;
    }
    memset(screen+20,0,340);
    if(nav==22){
        text(1,1,"LOAD SONG");number(14,1,field+1);text(16,1,"/17");
        text(1,2,"NOW");text(6,2,project.name);
        text(2,4,"#   SAVED SONG");
        for(i=0;i<9;i++){
            number(2,5+i,start+i+1);
            if(!slot_label(start+i,5+i))text(6,5+i,"- EMPTY -");
            if(start+i==field)tile(0,5+i,30);
        }
        text(1,15,message==3?"EMPTY OR INVALID":"UD:PICK  LR:PAGE");
        text(1,16,"A:LOAD    B:BACK");text(1,17,"SAVED SLOTS ONLY");
    }else{
        text(1,1,"PROJECT");text(11,1,song_mode?"SONG":"LOOP");
        text(1,2,project.name);
        if(message)text(13,2,message==1?"SAVED":message==2?"LOADED":"ERROR");
        for(i=0;i<12;i++)text(2,4+i,items[i]);
        number(16,4,save_slot+1);tile(0,4+sel,30);
        text(1,16,sel==0?"LR:SLOT A:LIST":sel==4?"LR:BPM  A:SETUP":"A:OPEN    B:BACK");
        text(1,17,sel==2?"YOUR SAVES":sel==5?"BUILT-IN SONGS":sel==0||sel==4?"UD:CHOOSE B:BACK":"UD:CHOOSE");
    }
}
