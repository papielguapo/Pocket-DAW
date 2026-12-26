#pragma bank 18
#include "studio.h"
extern uint8_t bank38;
#include "lanes.h"
const char *kit_name(uint8_t kind);
void ask_confirm(uint8_t action,uint8_t target);
uint8_t load_project(void);

// Inspect only the header and title. Full checksums are verified on load.
static uint8_t slot_label(uint8_t n,uint8_t y){
    uint8_t old=proarg,ok;proarg=y;ok=run(34,64+n);proarg=old;return ok;
}
static uint8_t song_rows(uint8_t *ids,uint8_t *pos){
    uint8_t n=0,i;
    *pos=0;
    for(i=0;i<20;i++)if(slot_label(i,0)){
        if(i==field)*pos=n;
        ids[n++]=i;
    }
    return n;
}
static void browse(void){
    uint8_t e=proedges,prev=save_slot,ids[20],pos,count;
    if(!e)return;
    dirty=1;message=0;
    count=song_rows(ids,&pos);
    if(!count){if(e&J_A)proarg=0;return;}
    if(e&J_SELECT){field=ids[pos];choice=2;return;}
    if(e&J_UP)pos=pos?pos-1:count-1;
    if(e&J_DOWN)pos=pos+1<count?pos+1:0;
    if(e&J_LEFT)pos=pos>8?pos-9:0;
    if(e&J_RIGHT)pos=pos+9<count?pos+9:count-1;
    field=ids[pos];
    if(!(e&J_A))return;
    if(!slot_label(field,0)){message=3;message_time=clock_read();return;}
    if(playing)transport();
    page=4;nav=drum_piano=0;row=3;choice=2;
    if(project_dirty){ask_confirm(2,field);return;}
    save_slot=field;
    if(load_project())event_sound();else{save_slot=prev;nav=22;choice=0;}
}
extern uint8_t confirm_yes,confirm_target,name_choice,sel_track;
static void modal(uint8_t c){
    uint8_t y,sel=confirm_action?(confirm_yes?12:10):4+2*(tool_choice%6);
    if(c){
        memset(attributes+20,0,340);memset(attributes+20,8,20);
        if(confirm_action)memset(attributes+20*sel,9,20);else if(tools_open)run(22,141);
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
        run(22,140);
        text(0,16,"A:CHOOSE B:BACK  ");
    }
}
static void delete_channel(uint8_t op){
    static const char * const noise[]={"CLOSED HAT","SNARE","CLAP","CRASH"};
    uint8_t e=proedges,k=field,i,n,list[9],at=0,v,s;
    if(page!=7||!k||k==4||k>9||rack_plus){nav=0;dirty=1;return;}
    if(op==7){
        memset(attributes+20,0,340);memset(attributes+20,9,20);
        memset(attributes+80,k<6?1:5,20);memset(attributes+(choice?240:200),9,20);
        memset(attributes+320,8,40);return;
    }
    n=rack_list(list);
    for(i=1;i<n;i++)if(list[i]==k)at=i;
    if(!at){nav=0;dirty=1;return;}
    if(op==6){
        memset(screen+20,0,340);text(1,1,"DELETE CHANNEL?");
        text(1,3,"ROW");number(5,3,at+1);
        v=rack_voice(k);text(1,4,k<6?"W":"N");text(3,4,k<6?kit_name(k):noise[v-6]);
        PRO_BANK(4);if(run(25,240+k)){memset(screen+83,0,16);text(3,4,(char*)wave_plot);}PRO_BANK(3);
        text(1,6,"ERASE ALL HITS IN");text(1,7,"ALL 8 PATTERNS");
        text(3,10,"CANCEL");text(3,12,"DELETE CHANNEL");tile(1,choice?12:10,30);
        text(1,16,PAD_UD ":CHOOSE");text(1,17,"A:OK     B:CANCEL");return;
    }
    if(!e)return;dirty=1;
    if(e&J_B){nav=choice=0;b_used=1;return;}
    if(e&J_UP)choice=0;
    if(e&J_DOWN)choice=1;
    if(!(e&J_A))return;
    nav=0;if(!choice)return;
    choice=0;remember_change();
    for(i=0;i<8;i++){project.hits[i][k]=0;memset(LANE(i,k),0,16);}
    if(k<6)project.song[8+k]=0;
    s=k+3;
    if(k==1)run(35,55);PRO_BANK(4);
    for(i=0;i<8;i++)memset(MIX->pat[i].velocity[s],0,16);
    i=9;if(EX[2326])i=6;memset(DRUM_LABEL(k),0,i);MIX->mute[s]=2;MIX->pan[s]=0;MIX->level[s]=15;
    PRO_BANK(3);
    if(selection_valid&&sel_track==s)selection_valid=0;
    for(i=at;i+1<n;i++)list[i]=list[i+1];
    rack_rank(list,n-1);
    k=list[at==n-1?at-1:at];track=k<6?2:3;rack_row=k<6?k:k-6;
    mark_changed();
}
// Eight 20-pixel buttons in the second CGB tile bank, centers at 10 + 20*n.
static uint8_t toolbar_ready;
static const uint8_t toolbar_art[]={
    3,255,255,2,255,3,255,0,255,3,255,2,255,3,0,0,
    252,255,255,4,255,252,255,0,255,252,255,4,255,252,0,0,
    0,255,239,0,239,0,239,0,239,0,239,0,239,0,0,0,
    28,255,255,34,255,63,255,32,255,32,255,32,255,63,0,0,
    0,255,254,0,254,192,254,64,254,64,254,64,254,192,0,0,
    3,255,255,2,255,2,255,2,255,2,255,2,255,3,0,0,
    252,255,255,172,255,172,255,172,255,4,255,84,255,252,0,0,
    0,255,239,0,239,0,239,0,239,0,239,0,239,0,0,0,
    60,255,255,60,255,0,255,15,255,15,255,0,255,28,0,0,
    0,255,254,0,254,0,254,192,254,192,254,0,254,192,0,0,
    1,255,255,1,255,3,255,1,255,1,255,1,255,1,0,0,
    36,255,255,44,255,164,255,36,255,100,255,36,255,36,0,0,
    0,255,239,0,239,0,239,0,239,0,239,0,239,0,0,0,
    63,255,255,37,255,39,255,32,255,47,255,41,255,63,0,0,
    128,255,254,64,254,64,254,64,254,64,254,64,254,192,0,0,
    3,255,255,2,255,2,255,2,255,3,255,2,255,3,0,0,
    252,255,255,4,255,68,255,172,255,20,255,4,255,252,0,0,
    0,255,239,0,239,0,239,0,239,0,239,0,239,0,0,0,
    6,255,255,22,255,31,255,57,255,31,255,22,255,6,0,0,
    0,255,254,128,254,128,254,192,254,128,254,128,254,0,0,0,
};
static void windows(uint8_t op){
    // Nine complete 20-cell rows, already in the font's tile encoding.
    static const char rows[]=
        "\x00\x00\x11\x00\x23\x28\x21\x2e\x2e\x25\x2c\x00\x32\x21\x23\x2b\x00\x00\x00\x00" // 1 CHANNEL RACK

        "\x00\x00\x12\x00\x33\x2f\x35\x2e\x24\x00\x22\x32\x2f\x37\x33\x25\x32\x00\x00\x00" // 2 SOUND BROWSER

        "\x00\x00\x13\x00\x30\x29\x21\x2e\x2f\x00\x32\x2f\x2c\x2c\x00\x00\x00\x00\x00\x00" // 3 PIANO ROLL

        "\x00\x00\x14\x00\x30\x2c\x21\x39\x2c\x29\x33\x34\x00\x00\x00\x00\x00\x00\x00\x00" // 4 PLAYLIST

        "\x00\x00\x15\x00\x2d\x29\x38\x25\x32\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00" // 5 MIXER

        "\x00\x00\x16\x00\x33\x2f\x2e\x27\x33\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00" // 6 SONGS

        "\x00\x00\x17\x00\x2d\x2f\x2e\x29\x34\x2f\x32\x00\x00\x00\x00\x00\x00\x00\x00\x00" // 7 MONITOR

        "\x00\x00\x18\x00\x33\x25\x34\x34\x29\x2e\x27\x33\x00\x00\x00\x00\x00\x00\x00\x00" // 8 SETTINGS

        "\x00\x00\x00\x00\x2d\x2f\x32\x25\x00\x0f\x00\x33\x28\x2f\x32\x34\x23\x35\x34\x33" // MORE / SHORTCUTS
;

    uint8_t x,active=nav?icon:page==1?2:page==2?3:0;
    if(op<10){
        if(op==9){
            if(active>=8)return;
            x=(active*5+1)>>1;
            memset(attributes+20+x,9,2);
        }else if(_cpu==CGB_TYPE){
            if(!toolbar_ready){
                VBK_REG=1;set_bkg_data(128,20,toolbar_art);VBK_REG=0;toolbar_ready=1;
            }
            static const uint8_t icons[]={128,129,130,131,132,133,134,135,136,137,138,139,140,141,142,143,144,145,146,147};
            memcpy(screen+20,icons,20);
        }else memset(screen+20,0,20);
    }else if(nav==2){
        // Own the entire panel, including the old Playlist clip and hint rows.
        if(op==10){
            memset(screen+60,0,260);
            text(2,5,"TEMPO");text(2,8,"MODE");text(2,11,"PATTERN");
            memcpy(screen+112,screen+2,6);
            memcpy(screen+172,screen+9,4);
            memcpy(screen+232,screen+14,5);
            tile(0,5+3*field,30);
            text(0,15,PAD_LR ":ADJUST");
        }else{
            memset(attributes+60,0,300);
            memset(attributes+100+60*field,9,20);
            memset(attributes+300,8,60);
        }
    }else if(op==10){
        memset(screen+60,0,20);
        memcpy(screen+80,rows,180);
        static const char help[]=
        "\x00\x0c\x00\x1d\x1a\x23\x28\x2f\x2f\x33\x25\x00\x00\x00\x00\x00\x00\x00\x00\x00" // , =:CHOOSE
        "\x00\x43\x00\x26\x32\x2f\x2d\x00\x11\x1a\x34\x25\x2d\x30\x2f\x00\x00\x00\x00\x00" // c FROM 1:TEMPO
        "\x00\x21\x1a\x2f\x30\x25\x2e\x00\x00\x00\x00\x00\x22\x1a\x22\x21\x23\x2b\x00\x00" // A:OPEN     B:BACK
        "\x00\x33\x25\x2c\x25\x23\x34\x1a\x2d\x2f\x32\x25\x00\x00\x00\x00\x00\x00\x00\x00" // SELECT:MORE
        ;
        memcpy(screen+280,help,80);
        tile(0,4+icon,30);run(24,31);
    }else{
        memset(attributes+60,0,300);memset(attributes+80+20*icon,9,20);memset(attributes+260,3,20);memset(attributes+280,8,80);
    }
}
extern uint8_t drum_brush;
static void drum_lab(uint8_t op){
    static const char * const labels[]={"ROLL BRUSH","PITCH DROP","VELOCITY","HUMANIZE","HAT SWING","PITCH","TEXTURE","WIDTH","DECAY"};
    uint8_t noise=track==3,n=noise?9:5,lane=rack_row,kind=noise?6+lane:lane;
    uint8_t *f=project.chain[pattern],*env=EX+1280+(lane&3),*width=project.song+14+(lane>>1);
    uint8_t i,e=proedges,v[9],mask=1<<(lane&1),id=choice;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    v[0]=drum_brush;v[1]=(f[2]&8)!=0;v[2]=f[3]&8?1:f[3]&128?2:0;
    v[3]=f[2]>>7;v[4]=f[4]&128?2:f[4]&8?1:0;
    v[5]=((*env>>3)+4)&7;v[6]=*env>>6;v[7]=noise&&(*width&mask);v[8]=*env&7;
    if(op==12){
        if(!e)return;
        dirty=1;
        if(e&J_B){nav=0;b_used=1;return;}
        if(e&J_START){transport();return;}
        if((e&J_SELECT)&&(noise||kind==4)){nav=28;choice=0;return;}
        if(e&J_UP)choice=id?id-1:n-1;
        if(e&J_DOWN)choice=id+1==n?0:id+1;
        if(d){
            static const uint8_t limits[]={4,2,3,2,3,8,4,2,8};
            uint8_t a=(v[id]+limits[id]+d)%limits[id];
            if(!id)drum_brush=a;
            else{
                remember_gesture();
                if(id==1)f[2]^=8;
                if(id==3)f[2]^=128;
                if(id==2||id==4)f[id==2?3:4]=(f[id==2?3:4]&119)|(a==2?128:a?8:0);
                if(id==5)*env=(*env&199)|(((a+4)&7)<<3);
                if(id==6)*env=(*env&63)|(a<<6);
                if(id==7)*width^=mask;
                if(id==8)*env=(*env&248)|a;
                mark_changed();
            }
        }
        if(!playing&&((e&J_A)||(d&&id>=5))){
            silence();playing_mod=LANE(pattern,kind)[cursor]&63;rack_fire(kind);playing_mod=0;preview_time=clock_read();
        }
        return;
    }
    if(op==14){
        memset(attributes+20,0,340);memset(attributes+20,9,20);
        for(i=0;i<n;i++)memset(attributes+75+i*20+(i>=5?20:0),3,5);
        memset(attributes+60+20*id+(id>=5?20:0),9,20);
        memset(attributes+40,2,20);if(noise)memset(attributes+160,5,20);
        memset(attributes+300,8,60);return;
    }
    memset(screen+20,0,340);text(1,1,"DRUM LAB");text(15,1,"P");number(16,1,pattern+1+8*bank38);
    text(1,2,"BRUSH / PATTERN FX");
    if(noise){text(1,8,"NOISE ROW");number(12,8,lane+1);}
    for(i=0;i<n;i++){
        uint8_t y=3+i+(i>=5),a=v[i];
        if(id==i)tile(0,y,30);text(2,y,labels[i]);
        if(!i){text(15,y,"X");tile(16,y,17+a);}
        else if(i==2)text(15,y,a==1?"RISE":a?"FALL":"FLAT");
        else if(i==4)text(15,y,a==1?"LITE":a?"DEEP":"OFF");
        else if(i==5){text(15,y,a<4?"-":"+");tile(16,y,16+(a<4?4-a:a-4));}
        else if(i==6)number(15,y,a+1);
        else if(i==7)text(15,y,a?"ALT":"STD");
        else if(i==8){if(a)number(15,y,a);else text(15,y,"AUTO");}
        else text(15,y,a?"ON":"OFF");
    }
    text(1,14,!id?"NEW HITS ONLY":id>=5?"ROW / ALL PATTERNS":id==4?"HATS ONLY":"PATTERN DRUMS");
    text(1,15,PAD_UD ":PICK   " PAD_LR ":SET");text(1,16,"A:TEST  START:PLAY");text(1,17,noise||kind==4?"SEL:ENGINE B:BACK":"B:BACK");
}
// Melody velocity bits 7:6 hold the roll count, independent of slide and velocity.
static void melodic_roll(uint8_t edit){
    uint8_t h=cursor,x,r,n,*vel;
    while(h&&!project.notes[pattern][track][h])--h;
    if(!project.notes[pattern][track][h]||h+project.lengths[pattern][track][h]<=cursor)h=16;
    if(edit){
        cmd=255;b_used=dirty=1;
        if(h==16){EX[0x1f84+track]=(EX[0x1f84+track]+1)&3;return;}
        remember_gesture();PRO_BANK(4);vel=MIX->pat[pattern].velocity[track];vel[h]+=64;PRO_BANK(3);
        mark_changed();return;
    }
    PRO_BANK(4);vel=MIX->pat[pattern].velocity[track];
    for(x=0;x<16;x++){
        n=project.notes[pattern][track][x];r=vel[x]>>6;
        if(!r||n<floor_note||n>=floor_note+12)continue;
        tile(4+x,15+floor_note-n,(x==cursor&&n==floor_note+11-row?17:129)+r);
    }
    if(h<16){
        text(0,17,"HOLD A:EDIT B:BACK  ");
        text(18,16,"X");tile(19,16,17+(vel[h]>>6));
    }else{
        // The brush belongs to the editor in bank 3, not the song in bank 4.
        PRO_BANK(3);
        text(0,17,"SEL+B:ROLL X  B:BACK");tile(12,17,17+EX[0x1f84+track]);
    }
    PRO_BANK(3);
}
extern volatile uint8_t input_read,input_write;
extern uint16_t phase;
extern uint8_t guide_off;
static uint8_t rec_pitch(uint8_t p,int8_t d){
    static const uint16_t masks[]={4095,0x5ad,0xab5,0x4a9,0x9ad,0x5ab,0x5b3};
    uint8_t q=p,chops=track==2&&run(25,216);
    do{
        if(d>0?q>=96:q<=(track<2?13:1))return p;
        q+=d;
    }while(!chops&&!guide_off&&scale&&scale<7&&!(masks[scale]&(1u<<((q+11-root)%12))));
    return q;
}
// Real-time take: prepare the snapshot before the first downbeat, never
// on a note edge. Monitor immediately, quantize only the stored onset.
static void release_key(void){
    uint8_t *r=EX+0x1f50,p=r[5],x=r[6],n=1;
    uint16_t elapsed,step;
    if(!r[4])return;
    r[4]=0;elapsed=clock_read()-*(uint16_t*)(r+8);
    step=(3840u/project.bpm)<<r[7];
    while(x+n<16&&elapsed>=step+step/2&&!project.notes[p][track][x+n]){elapsed-=step;n++;}
    project.lengths[p][track][x]=n;
}
static void record_take(uint8_t init){
    uint8_t *r=EX+0x1f50,e=proedges,a=play_step,x,p,j,slow,s;
    cmd=255;
    if(init==2){release_key();r[0]=r[10];e=J_A;}
    if(init==1){
        r[4]=0;EX[0x1f02]=3;r[0]=floor_note+11-row;r[1]=1;r[2]=255;r[3]=song_mode;
        if(r[0]<13&&track<2)r[0]=13;
        if(!guide_off&&scale&&scale<=6)r[0]=rec_pitch(r[0]-1,1);
        remember_change();
        song_mode=0;transport();a=0;e=0;
        memset(screen,0,360);memset(attributes,0,360);
        text(1,0,"REC / LIVE");text(13,0,track==2?"BASS":track?"PLUCK":"KEY");
        text(2,2,"PITCH");text(11,2,"GRID");text(2,5,"1   2   3   4");
        text(2,11,"PATTERN");text(12,11,"STEP");
        memset(attributes+180,track==2?5:track==1?3:2,20);
        memset(attributes+40,8,20);memset(attributes+220,8,20);
        text(0,14,"A:NOTE     " PAD_UD ":PITCH");text(0,15,PAD_LR ":QNT 1/16 1/8 1/4");
        text(0,16,linkmode==1?"MIDI IN   START:END":"START:END TAKE");text(0,17,"B:END AND RETURN");
        memset(attributes,9,20);memset(attributes+120,1,20);
        memset(attributes+140,track==2?5:track==1?3:2,20);memset(attributes+280,8,80);
    }
    if(e&(J_B|J_START)){
        release_key();heldmidi[track]=0;if(playing)transport();song_mode=r[3];EX[0x1f02]=0;dirty=1;return;
    }
    if(e&J_UP)r[0]=rec_pitch(r[0],1);
    if(e&J_DOWN)r[0]=rec_pitch(r[0],-1);
    if(e&J_RIGHT)r[1]=r[1]==4?1:r[1]*2;
    if(e&J_LEFT)r[1]=r[1]==1?4:r[1]/2;
    if(!e&&r[2]==a)return;
    r[2]=a;p=source_pat(track);if(p>=8)return;
    slow=track==2?(project.chain[p][1]&8)!=0:(project.mode[p]&64)!=0;
    s=r[1]<<slow;
    x=a&~(s-1);
    if(s==1?phase>=step_limit/2:(a&(s-1))>=s/2)x+=s;
    if(e&J_A){
        uint8_t dest=p,t=x>>slow;
        if(x>=16){dest=part((bar+1)%bars());t=0;}
        if(dest<8){
            if(init==2){
                uint8_t vel=1+(r[11]*15u+126)/127;
                r[4]=1;r[5]=dest;r[6]=t;r[7]=slow;*(uint16_t*)(r+8)=clock_read();
                PRO_BANK(4);MIX->pat[dest].velocity[track][t]=vel;PRO_BANK(3);
                remaining[track]=0;
            }else{release_key();remaining[track]=2;}
            // Monitor the sound we are actually writing. The nearest grid
            // point can be in a different pattern from the current playhead.
            proarg=dest;
            if(track==2)run(25,88+t);
            arpnote[track]=r[0];
            run(24,44+t);
            for(j=0;j<t;j++)if(project.notes[dest][track][j]&&j+project.lengths[dest][track][j]>t)project.lengths[dest][track][j]=t-j;
            project.notes[dest][track][t]=r[0];project.lengths[dest][track][t]=1;
            project_dirty=1;
        }
    }
    if(init==2){r[2]=255;return;}
    if(init||e||linkmode==1){
        uint8_t note=(r[0]-1)%12;
        static const char * const keys[]={"C ","C#","D ","D#","E ","F ","F#","G ","G#","A ","A#","B "};
        text(1,3,keys[note]);tile(3,3,17+(r[0]-1)/12);
        for(j=0;j<16;j++)tile(2+j,9,note==j?104:(0x54a&(1u<<(j%12)))?102:101);
        if(!init)set_bkg_tiles(2,9,16,1,screen+182);
    }
    number(4,3,r[0]);text(11,3,r[1]==1?"1/16":r[1]==2?"1/8 ":"1/4 ");
    number(4,12,p+1);number(13,12,(a>>slow)+1);
    for(j=0;j<16;j++){
        tile(j+2,6,a==j?30:0);
        tile(j+2,7,project.notes[p][track][j>>slow]?97:96);
    }
    if(init){
        run(21,33);set_bkg_tiles(0,0,20,18,screen);
        if(_cpu==CGB_TYPE){VBK_REG=1;set_bkg_tiles(0,0,20,18,attributes);VBK_REG=0;}
    }else{
        if(e||linkmode==1)set_bkg_tiles(0,3,20,1,screen+60);
        set_bkg_tiles(0,6,20,2,screen+120);set_bkg_tiles(0,12,20,1,screen+240);
    }
}
// Leave SELECT queued until a release or chord arrives. Only a solo hold
// consumes the press. The editor never sees an intermediate key or menu.
static void help_input(void){
    uint8_t *h=EX+0x1f02,e=proedges,id=EX[0x1f00],i;
    uint16_t now;
    uint8_t paint=!nav&&!studio&&!tools_open&&!sound_dialog&&!confirm_action&&(!page||page==1||page==7||page==2);
    uint8_t can_rec=paint&&page==1&&!drum_piano&&track<3&&!playing;
    // Open the visible bar when the Playlist is following playback.
    if(paint&&page==2&&playing&&song_mode&&!EX[0x1f87]&&(prokeys&J_B)&&(e&J_START))cursor=song_pos;
    // A deliberate edit pins the displayed pattern until transport restarts.
    if(playing&&!EX[0x1f87]&&h[0]==0&&!nav&&!studio&&!tools_open&&!sound_dialog&&!confirm_action&&
       (e&(J_LEFT|J_RIGHT|J_UP|J_DOWN|J_A))&&!(prokeys&J_START)&&(paint||!page)){
        uint8_t p=source_pat(page==7||drum_piano?3:track);
        if(page==2){if(song_mode)cursor=song_pos;}
        else if(p<8)pattern=p;
        EX[0x1f87]=1;dirty=1;
    }
    if(EX[0x1f42]&&h[0]!=2&&((e&(J_START|J_B))||!(nav==18||(studio&&(tab==8||tab==9||(tab==12&&mod_page==3)))))){
        run(16,27);
        if(e&J_START){proedges&=~J_START;return;}
    }
    if(h[0]==3){record_take(0);return;}
    if(h[0]!=2){
        if(nav==15||nav==29||old_keys||prokeys!=J_SELECT||e!=J_SELECT||input_read!=input_write){h[0]=0;return;}
        // Resolve a short SELECT on release, without waiting another frame.
        // Only sample a held SELECT: direction repeat remains on VBlank.
        if(playing&&!linkmode&&(_cpu==CGB_TYPE||(uint8_t)(LYC_REG-LY_REG)>3)){
            extern uint8_t input_previous;
            extern void sample_input(void);
            CRITICAL {if(input_previous==J_SELECT)sample_input();}
            if(input_read!=input_write){h[0]=0;return;}
        }
        now=clock_read();
        if(!h[0]){h[0]=1;*(uint16_t*)(h+2)=now;}
        if((uint16_t)(now-*(uint16_t*)(h+2))<160){
            CRITICAL {input_read=(input_read+15)&15;}
            cmd=255;return;
        }
        h[0]=2;h[1]=h[2]=h[3]=0;
        memcpy(h+6,screen+320,40);
        if(nav==1)EX[0x1f00]=id=19;
        if(nav==2)EX[0x1f00]=id=31;
        if(paint&&!selecting&&!phrase_place&&((page==1&&(drum_piano||track<3))||(page==7&&!rack_plus))){
            cmd=255;h[3]=1;run(23,60);return;
        }
    }else{
        cmd=255;
        if(h[3]==2&&(e&(J_B|J_SELECT))){h[3]=1;run(23,60);return;}
        if(e&J_B){h[0]=0;dirty=1;return;}
        if(can_rec&&(e&J_START)){record_take(1);return;}
        if(paint&&(e&(J_LEFT|J_RIGHT))){
            if((e&J_LEFT)&&undo_valid){undo_change();h[0]=0;return;}
            if((e&J_RIGHT)&&redo_valid){redo_change();h[0]=0;return;}
            return;
        }
        if(h[3]==1){
            if(e&J_SELECT){h[3]=2;h[1]=0;}
            else{if(e&(J_UP|J_DOWN|J_A))run(23,61);return;}
        }
        if(!(e&J_SELECT)){
            if(!(e&(J_UP|J_DOWN|J_LEFT|J_RIGHT|J_A)))return;
            i=EX[0x1f01];
            if(i<2)return;
            h[1]=(h[1]+((e&(J_LEFT|J_UP))?i-1:1))%i;
        }
    }
    cmd=255;
    if(id){
        run(20,13);
        if(studio&&tab==12){memset(screen+41,0,15);text(1,2,mod_page==4?"ENVELOPE":mod_page==8?"MOD TABLE":mod_page==5?"MOTION SEQ":mod_page==6?"FX STAMPS":mod_page==7?"SOUND LAB":mod_page?"MOD / PRESET":staff==2?"BASS OSC":"PULSE OSC");}
        else if(nav==3){memset(screen+41,0,15);text(1,2,"HOME");}
        else if(nav==7){memset(screen+41,0,15);text(1,2,"SOUNDS");}
        else if(nav==5){memset(screen+41,0,15);text(1,2,"INSTRUMENT");}
    }
    else{
        EX[0x1f01]=1;
        memset(screen,0,360);memset(attributes,0,360);
        memset(attributes,8,20);memset(attributes+40,3,20);
        text(1,2,"THIS WINDOW");memcpy(screen+100,h+6,20);memcpy(screen+140,h+26,20);
        text(1,10,", : UP/DOWN");text(1,12,"= : LEFT/RIGHT");
    }
    memset(screen,0,20);text(1,0,"MORE / SHORTCUTS");
    memset(screen+320,0,40);memset(attributes+320,8,40);
    text(1,16,EX[0x1f01]>1?PAD_UD ":CHANGE PAGE":"SEL : SELECT");
    if(can_rec){memset(screen+320,0,20);text(0,16,PAD_UD ":PAGE START:REC");}
    if(paint&&(undo_valid||redo_valid)){
        text(0,17,undo_valid&&redo_valid?PAD_LEFT ":UNDO " PAD_RIGHT ":REDO B:BACK":undo_valid?PAD_LEFT ":UNDO    B:BACK":PAD_RIGHT ":REDO   B:BACK");
    }else text(1,17,h[3]==2?"B:QUICK EDIT":"B:BACK TO EDITOR");
    if((options&144)==144){memset(screen+320,0,40);memset(attributes+320,0,40);}else run(21,31);set_bkg_tiles(0,0,20,18,screen);
    if(_cpu==CGB_TYPE){VBK_REG=1;set_bkg_tiles(0,0,20,18,attributes);VBK_REG=0;}
}
void flow_bank(uint8_t op){
    if(op==23){
        uint8_t i,x,n,j,r,p=source_pat(drum_piano?3:track),*line;
        uint8_t c=drum_piano?4:track==2?5:track+2;
        for(i=0;i<12;i++){
            line=screen+84+20u*i;
            static const uint8_t grid[]={111,109,109,109,111,108,108,108,111,109,109,109,111,108,108,108};
            memcpy(line,grid,16);
            if(_cpu==CGB_TYPE)memset(attributes+84+20u*i,6,16);
        }
        if(p<8)for(x=0;x<16;x++){
            if(drum_piano){
                if(!(project.hits[p][drum_kind]&(1u<<x)))continue;
                n=LANE(p,drum_kind)[x]&63;if(!n)n=25;r=LANE(p,drum_kind)[x]>>6;
            }else{
                n=project.notes[p][track][x];if(!n)continue;
                PRO_BANK(4);r=MIX->pat[p].velocity[track][x]>>6;PRO_BANK(3);
            }
            if(n<floor_note||n>=floor_note+12)continue;
            i=15+floor_note-n;
            line=screen+20u*i+4;
            for(j=x;j<16&&(j==x||(!drum_piano&&j<x+project.lengths[p][track][x]&&!project.notes[p][track][j]));j++){
                line[j]=j==x?(r?129+r:171):173;
                attributes[20u*i+4+j]=c;
            }
            if(j>x+1){if(!r)line[x]=172;line[j-1]=174;}
        }
        if(p<8&&track<3&&!drum_piano)run(21,25);
        if(p<8&&_cpu==CGB_TYPE&&track<2&&!drum_piano)run(24,68);
        if(p<8&&_cpu==CGB_TYPE&&track==2&&!drum_piano)run(25,15);
        // The single-speed DMG shares its first beat with the PCM attack.
        set_bkg_tiles(0,4,20,_cpu==CGB_TYPE?12:6,screen+80);
        if(_cpu==CGB_TYPE){VBK_REG=1;set_bkg_tiles(0,4,20,12,attributes+80);VBK_REG=0;}
        return;
    }
    if(op==22){
        uint8_t v=EX[0x1f84+track],*p=MIX->pat[pattern].velocity[track]+cursor;
        uint16_t bits;GET_SLIDES(bits,pattern,track);bits&=~(1u<<cursor);SET_SLIDES(pattern,track,bits);
        if(track<3)run(25,10);
        PRO_BANK(4);*p=(*p&63)|(v<<6);PRO_BANK(3);return;
    }
    if(op==21){
        EX[0x1f01]=1;
        text(1,2,"POCKET WORM");
        text(1,4,PAD_UP " " PAD_UP " " PAD_DOWN " " PAD_DOWN " " PAD_LEFT " " PAD_RIGHT " " PAD_LEFT " " PAD_RIGHT);
        text(1,6,"FOLLOW IN ORDER");
        text(1,8,"A        PAUSE");
        text(1,9,PAD_LR " PAUSED MAP 0-5");
        text(1,10,PAD_UP " PAUSED TOP 5");
        text(1,11,PAD_DOWN " PAUSED WALLS");
        text(1,13,"SELECT   AUTO");
        text(1,12,"START    MUSIC");
        text(1,14,"B        EXIT GAME");
        text(1,16,PAD_LR ":CHANGE TOPIC");
        text(1,17,"SEL/B:BACK");
        return;
    }
    if(op==19){record_take(2);return;}
    if(op==20){release_key();return;}
    if(op==18){if(nav!=45)help_input();return;}
    if(op==16||op==17){melodic_roll(op==16);return;}
    if(op==15){uint16_t cell;for(cell=80;cell<320;cell++)if(attributes[cell]==4||attributes[cell]==5)attributes[cell]=drum_piano||track==3?4:5;return;}
    if(op>=12){drum_lab(op);return;}
    if(op>=8){windows(op);return;}
    uint8_t i,sel=nav==9?choice:row==3?2:1;
    if(op>=5){delete_channel(op);return;}
    if(op>=3){modal(op==4);return;}
    if(!op){browse();return;}
    if(nav==22&&choice){
        if(op==2){
            memset(attributes+20,0,340);memset(attributes+20,8,20);
            memset(attributes+140,9,20);memset(attributes+320,8,40);return;
        }
        memset(screen+20,0,340);
        text(1,1,choice==1?"SAVE AS":"USE AS TEMPLATE");
        if(proarg>=20){
            text(2,7,"NO FREE SLOT");
        }else{
            if(choice==1)text(2,4,project.name);
            else{number(1,4,field+1);slot_label(field,4);}
            text(2,7,"NEW SLOT");number(13,7,proarg+1);
            if(choice==2&&project_dirty)text(1,10,"DISCARD EDITS?");
            text(1,16,"A:CONFIRM");
        }
        text(1,17,"B:CANCEL");return;
    }
    if(op==2){
        memset(attributes+20,0,340);memset(attributes+20,8,20);
        memset(attributes+40,3,20);
        if(nav==22){
            if(!screen[34]){memset(attributes+320,8,40);return;}
            for(i=0;i<9;i++){
                uint16_t at=100+20*i;
                if(screen[at]==30)memset(attributes+at,9,20);
                else memset(attributes+at+1,3,2);
            }
            memset(attributes+280,3,20);memset(attributes+300,8,20);
        }else run(22,147);
        memset(attributes+320,8,40);return;
    }
    memset(screen+20,0,340);
    if(nav==22){
        uint8_t ids[20],pos,count=song_rows(ids,&pos),start=pos>4?pos-4:0;
        if(!count){
            text(1,1,"OPEN SONG");text(2,7,"NO SAVED SONGS");
            text(1,9,"CREATE OR ADD SAV");
            text(1,16,"A:NEW SONG");text(1,17,"B:BACK");return;
        }
        if(start+9>count)start=count>9?count-9:0;
        field=ids[pos];
        text(1,1,"OPEN SONG");number(14,1,pos+1);tile(16,1,15);number(17,1,count);
        text(1,2,"NOW");text(6,2,project.name);
        text(1,4,"SLOT SONG");
        for(i=0;i<9&&start+i<count;i++){
            uint8_t id=ids[start+i];
            number(1,5+i,id+1);slot_label(id,5+i);
            if(id==field)tile(0,5+i,30);
        }
        if(message==3)text(1,14,"INVALID SAVE");
        else{text(1,14,"SAVE SLOT");number(11,14,field+1);}
        text(1,15,PAD_UD ":PICK " PAD_LR ":PAGE");
        text(1,16,"SEL:USE AS TEMPLATE");
        text(1,17,"A:OPEN    B:BACK");
    }else{
        text(1,1,"SONGS");text(11,1,song_mode?"SONG":"LOOP");
        text(1,2,project.name);
        if(message==4)text(1,2,"SONG MEMORY FULL");else if(message)text(13,2,message==1?"SAVED":message==2?"LOADED":"ERROR");
        run(22,146);
        text(1,16,sel==0?PAD_LR ":SLOT A:LIST":sel==4?PAD_LR ":BPM  A:SETUP":"A:OPEN    B:BACK");
        text(1,17,sel==2?"ALL SONGS":sel==0||sel==4?PAD_UD ":CHOOSE B:BACK":PAD_UD ":CHOOSE");
    }
}
