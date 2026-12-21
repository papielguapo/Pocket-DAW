#pragma bank 13
#include "studio.h"
#include "bass.h"
#include "lanes.h"
const char *kit_name(uint8_t kind);
uint8_t nav,icon,cmd,field,choice,zone,master,solo,strip,mixpage,options,propmode,barbase,baridx;
uint8_t launch_grid;
static uint8_t memory_view;
static uint8_t prior,pending,lastpage,lastcursor,lastrow,lasttrack,lastfloor,selectwait;

static const char * const home[]={"CONTINUE","NEW SONG","OPEN SONG","TEMPLATES","SETTINGS"};
static const char * const actions[]={"PIANO ROLL","CHANGE SOUND","OSC / ADSR","EFFECTS","MIXER","VELOCITY","AUTOMATION","GROOVE / SCALE","LIVE FX","EDIT TOOLS","PATTERN BARS","DELETE CHANNEL"};
static const char * const settings[]={"AUTO PREVIEW","PROFILE","START MENU","LINK","GUIDE","THEME"};
static const char * const links[]={"OFF","MGB IN","LSDJ OUT","SYNC IN","GB HOST","GB FOLLOW"};
static const char * const heads[]={"","","","POCKET DAW 2.0","NEW SONG","INSTRUMENT","","","","SONGS","","","SETTINGS","DISCARD SONG?"};
static const uint8_t counts[]={0,0,0,5,5,11,0,0,0,11,0,0,6,2};
static const uint8_t tabs[]={0,0,12,0,5,8,9,6,10};
static void enter(uint8_t n){if(n==4)field=0;if(n==5)run(11,18);nav=n;choice=0;dirty=1;}
static void rack(void){rack_plus=0;if(page==7||drum_piano)track=3;page=nav=drum_piano=studio=row=0;dirty=1;}
static void synth(uint8_t t){
    nav=0;studio=1;mod_page=focus=gesture=0;staff=track;tab=t;selected=t==12?4:t==10?10:0;dirty=1;
}
static void browser(void){enter(7);run(14,3);}
static void mixer(void){enter(6);run(11,15);strip=page==7||drum_piano?4:track+1;mixpage=field=0;}
static void piano(void){
    if(page==7||drum_piano){
        drum_kind=rack_row+(track==2?0:6);drum_piano=1;repeat_mode=LANE(pattern,drum_kind)[cursor]>>6;floor_note=19;row=5;page=1;
    }else if(track==3)cmd=2;
    else if(lastpage&&lasttrack==track){page=1;row=lastrow;floor_note=lastfloor;cursor=lastpage-1;}
    else cmd=1;
    nav=0;dirty=1;
}
static uint8_t removable(void){
    return page==7&&!rack_plus&&(track==3||(track==2&&rack_row&&rack_row!=4));
}
static void delete_prompt(void){
    field=rack_row+(track==3?6:0);enter(23);
}
static void action(void){
    nav=0;
    if(!choice)piano();
    else if(choice==1)browser();
    else if(choice==2&&(page==7||drum_piano)){nav=11;choice=1;run(15,5);}
    else if(choice==2&&track==3)cmd=3;
    else if(choice==3){page=8;drum_piano=fx_row=cursor=0;}
    else if(choice==4)mixer();
    else if(choice==9){tools_open=1;tool_choice=0;}
    else if(choice==11&&removable()){delete_prompt();}
    else if(choice==10){page=9;bar_cursor=drum_piano=0;}
    else {synth(tabs[choice]);if(tab==8&&(page==7||drum_piano))staff=3+rack_row+(track==2?0:6);}
}
// Four-bar motifs with an alternate section, drums and bass on separate lanes.
static void original_motif(uint8_t g){
    static const char * const titles[]={"MASK OFF","DIOR","DESPACITO","NY STATE","MTG CORAL"};
    static const uint8_t tempos[]={150,142,89,84,133};
    static const uint8_t roots[]={2,7,11,0,2};
    static const uint8_t bass[5][4]={{3,3,1,3},{8,8,4,6},{12,8,3,10},{1,1,1,1},{3,3,11,10}};
    static const uint8_t lead[5][4][16]={
        {{51,0,0,0,53,54,56,0,58,0,0,0,54,0,56,0},
         {0,0,0,0,0,0,0,0,0,0,0,0,58,56,54,0},
         {53,0,0,0,56,54,53,0,51,0,0,0,49,0,51,0},
         {0,0,0,0,0,0,0,0,0,0,0,0,39,0,46,0}},
        {{56,0,51,0,0,0,0,0,58,0,59,0,58,0,56,0},
         {58,0,0,0,0,0,0,0,59,0,0,0,0,0,0,0},
         {56,0,51,0,0,0,0,0,58,0,59,0,58,0,56,0},
         {58,0,0,0,0,0,0,0,59,0,0,0,58,0,51,0}},
        {{51,0,0,0,50,0,0,0,48,0,0,0,43,0,43,43},
         {43,0,43,0,48,48,48,0,48,0,48,46,48,0,44,0},
         {44,0,44,44,44,0,48,48,48,48,48,50,51,0,46,0},
         {46,0,46,46,46,0,51,51,51,51,51,53,53,0,50,0}},
        {{0,0,0,32,42,0,32,0,41,0,0,32,39,0,32,0},
         {0,0,0,32,42,0,32,0,41,0,32,0,39,0,0,0},
         {0,0,0,32,42,0,32,0,41,0,0,32,39,0,32,0},
         {0,0,0,32,42,0,32,0,41,0,0,32,39,0,0,0}},
        {{51,51,0,51,0,56,56,0,54,54,0,54,0,53,53,50},
         {51,51,0,51,0,56,56,0,54,54,0,54,0,53,53,50},
         {51,51,0,51,0,56,56,0,54,54,0,54,0,53,53,50},
         {51,51,0,51,0,56,56,0,54,54,0,54,0,53,53,50}}
    };
    static const uint16_t sn[]={0x100,0x2010,0x4848,0x1010,0x1248};
    static const uint16_t kicks[]={0x2441,0x4821,0x1111,0x0541,0x2525};
    static const uint16_t hats[]={0x5555,0x9249,0x2222,0x5555,0xaaaa};
    uint8_t i,j,t,l,b,v;
    project.bpm=tempos[g];strcpy(project.name,titles[g]);
    project.inst[1].duty=g==0?2:g==4?0:1;project.inst[1].volume=12;
    project.inst[1].decay=g==1?1:g==3?6:3;
    project.inst[0].volume=6;project.inst[2].volume=13;project.inst[3].volume=9;
    if(g==4)project.inst[2].wave=0;
    for(i=0;i<8;i++){
        j=i&3;b=bass[g][j];
        for(t=0;t<16;t++){
            v=lead[g][j][t];
            if(v){
                project.notes[i][1][t]=v+(i>=4&&g==4?12:0);
                for(l=1;l<6&&l+t<16&&!lead[g][j][l+t];l++);
                project.lengths[i][1][t]=g==3?1:l;
            }
            if(!(t&3)){
                project.notes[i][0][t]=b+24+(t==4?7:t==8?12:i>=4?7:0);
                project.lengths[i][0][t]=g==2?2:3;
            }
            if(kicks[g]&(1u<<t)){
                project.notes[i][2][t]=b+(i>=4&&t>=10?12:0);
                for(l=1;l<4&&l+t<16&&!(kicks[g]&(1u<<(t+l)));l++);
                project.lengths[i][2][t]=l;
            }
        }
        project.hits[i][7]=sn[g];
        project.hits[i][6]=(hats[g]|(i>=4?0x8000:0))&~sn[g];
        if(i>=4)LANE(i,6)[15]=128;
        if(g==1&&i>=4)project.fx[i][1]=0x20;
    }
    PRO_BANK(4);MIX->swing=g==3?5:0;MIX->root=root=roots[g];MIX->scale=scale=g==3?0:1;PRO_BANK(3);
}
static void cover(uint8_t g){
    uint8_t i,v,ch;
    memset(project.notes,0,sizeof(project.notes));memset(project.lengths,1,sizeof(project.lengths));
    memset(project.hits,0,sizeof(project.hits));memset(project.fx,0,sizeof(project.fx));
    project.length=16;
    if(g==10){run(11,26);return;}
    if(g==9){run(17,5);return;}
    if(g>=7){run(16,g);return;}
    if(g<5)original_motif(g);
    else run(11,12+g-5);
    for(i=0;i<16;i++){
        v=(i&3)+((i>=4&&i<8)||i>=12?4:0);
        if(i<8)project.song[i]=v;
        for(ch=0;ch<4;ch++)clip_set(ch,i,(i<2&&ch>=2)||(i==8&&ch==3)||(i==15&&ch==2)?15:v);
    }
}
static void create(uint8_t n){
    if(playing)transport();
    if(n>=17){
        uint8_t prev=save_slot,loaded;
        save_slot=n;loaded=run(11,2);save_slot=prev;
        if(!loaded){enter(4);field=0;return;}
    }else{
    fresh_project();
    if(n)cover(n-1);
    else{
        memset(project.notes,0,sizeof(project.notes));memset(project.lengths,1,sizeof(project.lengths));
        memset(project.hits,0,sizeof(project.hits));memset(project.fx,0,sizeof(project.fx));project.length=1;
        project.bpm=120;strcpy(project.name,"UNTITLED");init_arrangement();
        {uint8_t i;PRO_BANK(4);for(i=4;i<13;i++)MIX->mute[i]=i==7?128:2;PRO_BANK(3);}
    }
    }
    lastpage=lastcursor=zone=pattern=barbase=baridx=cursor=track=song_mode=undo_valid=redo_valid=selection_valid=solo=0;
    rack();song_mode=n!=0;mark_changed();enter(19);run(16,15);
}
static void open_tab(void){
    nav=0;
    if(icon==0)rack();
    if(icon==1)browser();
    if(icon==2)piano();
    if(icon==4)mixer();
    if(icon==3){if(page==7||drum_piano)track=3;if(page!=2)cursor=lastcursor;page=2;drum_piano=0;song_mode=1;}
    if(icon==5)enter(9);if(icon==7){prior=1;enter(12);}
    if(icon==6){enter(16);run(10,9);}
}
static void bpm(int8_t dx){
    if((dx<0&&project.bpm>40)||(dx>0&&project.bpm<240)){project.bpm+=dx;mark_changed();}
}
static void menus(void){
    uint8_t e=proedges,n=nav==5&&removable()?12:counts[nav],old_icon=icon,refresh=dirty;
    int8_t dx=e&J_LEFT?-1:e&J_RIGHT?1:0,dy=e&J_UP?-1:e&J_DOWN?1:0;
    if(!e)return;dirty=1;
    if(nav==12){
        if(e&J_SELECT){memory_view^=1;return;}
        if(memory_view){if(e&J_B){memory_view=0;b_used=1;}return;}
    }
    if(e&J_B){
        b_used=1;
        if(nav==4||nav==12){uint8_t from=nav;enter(prior);choice=from==12?(prior==3?4:7):(prior==3?1:5);return;}
        if(nav==13){enter(pending>0&&pending<=11?22:prior);return;}
        if(nav==9&&page==4){rack();return;}
        nav=0;return;
    }
    if(e&J_START){if(nav==3)rack();else transport();return;}
    if(nav==1&&((e&J_SELECT)||(icon==8&&(e&J_A)))){nav=29;choice=0;return;}
    if(nav==1||nav==2){
        if(e&J_SELECT){nav=0;return;}
        if(nav==1){
            if(dy<0&&!icon){nav=2;field=0;return;}
            icon=(icon+9+dx+dy)%9;
            if(e&J_A)open_tab();
            else if(_cpu!=CGB_TYPE&&!refresh){
                // Only the cursor moves in the monochrome window list.
                tile(0,4+old_icon,0);tile(0,4+icon,30);
                set_bkg_tile_xy(0,4+old_icon,0);set_bkg_tile_xy(0,4+icon,30);
                dirty=0;
            }
        }else{
            if(dy>0){nav=1;return;}
            if(dy<0)field=(field+1)%3;
            if(field==0)bpm(dx);
            if(field==1&&dx)song_mode^=1;
            if(field==2){pattern=(pattern+8+dx)&7;barbase=pattern;baridx=0;}
            if(e&J_A)field=(field+1)%3;
        }
        return;
    }
    choice=(choice+n+dy)%n;
    if(nav==9){
        if(!choice&&dx&&!playing)save_slot=(save_slot+17+dx)%17;
        if(choice==4)bpm(dx);
    }
    if(nav==12&&choice==5&&(dx||(e&J_A))){run(21,dx<0?4:3);return;}
    if(nav==12&&choice==4&&dx)e|=J_A;
    if(nav==12&&choice==3&&(dx||(e&J_A))){
        if(playing)transport();silence();
        link_reset((linkmode+6+(dx?dx:1))%6);run(11,11);return;
    }
    if(!(e&J_A))return;
    if(nav==3){
        if(!choice)rack();
        else if(choice==2){prior=3;enter(22);field=save_slot;message=0;}
        else{prior=3;enter(choice==4?12:4);}

    }else if(nav==13){if(choice)create(pending);else enter(pending>0&&pending<=11?22:prior);}
    else if(nav==5)action();
    else if(nav==12){options^=1<<choice;PRO_BANK(15);EX[2]=options;PRO_BANK(3);}
    else if(nav==9){
        if(choice==2||!choice){prior=9;field=save_slot;message=0;enter(22);return;}
        if(choice==1){
            if(playing)transport();
            page=4;drum_piano=nav=0;row=choice;
            request_save();
        }else if(choice==4){enter(19);run(16,15);}
        else if(choice==3){nav=drum_piano=0;begin_name();}
        else if(choice==5||choice==7){prior=9;enter(choice==5?4:12);}
        else if(choice==6){nav=0;tools_open=1;tool_choice=0;}
        else if(choice==8)synth(10);else if(choice==10){enter(14);dj_track=0;dj_pat=pattern;}
        else if(choice==9){prior=9;pending=0;if(project_dirty)enter(13);else create(0);}
    }
}
static uint8_t secret,guard;
static uint8_t worm_code(uint8_t e){
    static const uint8_t code[]={J_UP,J_UP,J_DOWN,J_DOWN,J_LEFT,J_RIGHT,J_LEFT,J_RIGHT};
    if(!e)return 0;
    if(e==code[secret]){
        if(++secret==8){secret=0;return 1;}
    }else secret=e==J_UP?(secret==2?2:1):0;
    return 0;
}
static uint8_t scene,scene_pos;
static void dj_panel(uint8_t op){

    static const char * const titles[]={"HARMONY","MELODY","BASS","DRUMS"};
    uint8_t x,y,e=proedges;
    if(!op){
        if(!e)return;dirty=1;
        if((e&J_SELECT)&&(prokeys&J_UP)){launch_grid=(launch_grid+1)&3;return;}
        if((e&J_SELECT)&&(prokeys&J_DOWN)){scene^=1;dj_track=0;scene_pos=0;dj_next=0;return;}

        if(e&J_B){nav=0;b_used=1;return;}
        if((e&J_SELECT)&&(prokeys&J_A)){run(16,4);return;}
        if(e&J_SELECT){prior=9;enter(12);choice=3;return;}
        if(e&J_START){
            if(linkmode==3||linkmode==5){dj_hold^=1;linkticks=0;if(playing)transport();}
            else transport();
            return;
        }
        if(e&J_UP)dj_track=(dj_track+4)%5;
        if(e&J_DOWN)dj_track=(dj_track+1)%5;
        if(e&(J_LEFT|J_RIGHT)){dj_track=0;if(scene)scene_pos=(scene_pos+((e&J_RIGHT)?1:project.length-1))%project.length;else dj_pat=(dj_pat+((e&J_RIGHT)?1:7))&7;}
        if(e&J_A){
            if(!dj_track){
                if(scene){uint8_t id=9+scene_pos%project.length;dj_next=dj_next==id?0:id;}
                else if(playing)dj_next=dj_next==dj_pat+1?0:dj_pat+1;
                else{pattern=dj_pat;baridx=song_mode=dj_next=0;}
            }else{
                uint8_t c=dj_track-1;
                project.muted^=1<<c;
                if(project.muted&(1<<c)){channel_off(c);env_active&=~(1<<c);link_note(c,0);}
                mark_changed();
            }
        }
        return;
    }
    if(op==1){
        memset(screen+40,0,320);text(0,2,"DJ LIVE");text(10,2,links[linkmode]);
        text(2,3,launch_grid==0?"Q 1 BAR":launch_grid==1?"Q 1/2":launch_grid==2?"Q 1/4":"Q STEP");
        text(11,3,"U+SEL");
        text(2,4,scene?"BAR  ":"CUE P");number(7,4,scene?scene_pos%project.length+1:dj_pat+1);
        if(dj_next){text(10,4,"NEXT");number(15,4,dj_next>8?dj_next-8:dj_next);}
        else text(10,4,playing?"PLAY":dj_hold?"HOLD":linkmode==3||linkmode==5?"WAIT":"STOP");
        for(x=0;x<16;x++)tile(2+x,6,x%4?8:6);
        for(x=0;x<4;x++){
            y=8+2*x;tile(2,y,project.muted&(1<<x)?6:7);text(4,y,titles[x]);
            text(13,y,project.muted&(1<<x)?"MUTE":"ON");
        }
        tile(0,dj_track?6+dj_track*2:4,30);
        text(1,15,"A+SEL:PERFORM");text(0,16,dj_track?"A:MUTE L/R:PATTERN":"L/R:PAT A:QUEUE");
        text(0,17,scene?"D+SEL:PAT B:EXIT":"D+SEL:BAR B:EXIT");
    }else{
        memset(attributes+40,0,320);memset(attributes+40,8,20);
        for(x=0;x<4;x++)memset(attributes+160+40*x,x+2,20);
        memset(attributes+(dj_track?120+40*dj_track:80),9,18);
        memset(attributes+122,2,16);
    }
}
extern uint8_t conflict;
uint8_t rack_hidden(uint8_t kind);
static void input(void){
    uint8_t e=proedges,k=prokeys;
    if(nav==15){cmd=255;run(14,0);return;}
    // Select held through the code isolates it from parameter editors.
    if(k&J_SELECT && (guard || (k&J_B && e&J_UP))){
        guard=1;cmd=255;
        if(worm_code(e&15)){guard=0;selectwait=0;run(14,5);}
        return;
    }
    if(guard){guard=0;secret=0;}
    if(worm_code(k&240?k:e)){cmd=255;run(14,5);return;}
    if(!k)edit_gesture=0;
    if(page!=7)rack_plus=0;
    else if(!nav&&!studio&&e==J_B)EX[0x1f32]=1+rack_row+(track==2?0:6);
    if(page==4){zone=0;cursor=0;}
    if(page!=1&&baridx){pattern=barbase;baridx=0;}
    if(studio||confirm_action||tools_open||sound_dialog||page==6||selecting||phrase_place)return;
    cmd=255;
    if(nav>=25){run(nav==25?19:20,0);return;}
    if(nav==24){run(18,12);return;}
    if(nav==23){run(18,5);return;}

    if(nav){
        if(nav==4||nav==22||nav==21){
            if(nav==22){proarg=255;if(e&J_B){b_used=1;proarg=254;}else run(18,0);}
            else run(17,0);
            if(proarg==254){uint8_t from=nav;enter(prior);choice=from==22?2:(prior==3?1:5);}
            else if(proarg!=255){pending=proarg;if(project_dirty)enter(13);else create(pending);}
            return;
        }
        if(nav==19){run(16,12);return;}
        if(nav==18){run(16,0);return;}
        if(((nav==8||(nav==11&&!conflict))&&(e&J_SELECT))||(nav==14&&(k&J_SELECT)&&(e&J_A))){
            run(16,4);return;
        }
        if(nav==17)run(11,22);else if(nav==16)run(10,6);else if(nav==15)run(14,0);else if(nav==14)dj_panel(0);else if(nav==6||nav==7)run(14,0);
        else if(nav==8||nav==10||nav==11)run(15,0);
        else menus();
        return;
    }
    if((k&J_SELECT)&&(e&J_START)){selectwait=0;cmd=0;return;}
    if(page==9&&e==J_SELECT&&k==J_SELECT){uint8_t p=part(bar_cursor);remember_gesture();project.mode[p]^=64;if(!(project.mode[p]&64)){project.chain[p][1]^=8;if(!(project.chain[p][1]&8))project.chain[p][1]^=128;}dirty=1;return;}
    if(e==J_SELECT&&!(k&J_B)){selectwait=1;return;}
    if(selectwait){
        if(e)selectwait=0;
        else if(!(k&J_SELECT)){
            selectwait=0;icon=page==1?2:page==2?3:page==4?5:0;enter(1);return;
        }else return;
    }
    if(page==1&&!drum_piano){lastrow=row;lastfloor=floor_note;lasttrack=track;lastpage=cursor+1;}
    if(e&J_START&&(linkmode==3||linkmode==5)&&!(k&J_B)){
        dj_hold^=1;linkticks=0;if(playing)transport();dirty=1;return;
    }
    if((!page||page==2)&&(old_keys&J_SELECT)&&(k&J_SELECT)&&(e&J_B)){b_used=1;enter(!page?25:26);run(!page?19:20,3);return;}
    if(PU_LOCK&&!track&&(page==0||page==1))track=1;
    if(page==2)lastcursor=cursor;
    if(page==0){
        if(!e)return;
        dirty=1;
        if(e&J_START){transport();return;}
        if(e&J_UP)track=(track+3)&3;
        if(e&J_DOWN)track=(track+1)&3;
        if(PU_LOCK&&!track)track=(e&J_UP)?3:1;
        if(e&(J_LEFT|J_RIGHT)){
            if(!zone){zone=1;cursor=(e&J_LEFT)?15:0;}
            else if(e&J_RIGHT){
                if(cursor<15)cursor++;
                else if(pattern<7){barbase=++pattern;cursor=0;}
            }else if(cursor)cursor--;
            else if(pattern){barbase=--pattern;cursor=15;}
        }
        if(e&J_B){if(zone)zone=0;else enter(3);b_used=1;return;}
        if(e&J_A){
            if(!zone)enter(5);
            else if(track==3){
                uint8_t last=EX[0x1f32]-1;
                if(!last||last>9||rack_hidden(last))last=4;
                track=last<6?2:3;page=7;rack_row=last<6?last:last-6;rack_plus=0;
            }
            else{
                uint8_t pitch=project.notes[pattern][track][cursor];
                if(!pitch)pitch=project.inst[track].wave==3?1:25;
                page=1;floor_note=pitch>6?pitch-6:1;if(floor_note>85)floor_note=85;
                row=floor_note+11-pitch;octave=(pitch-1)/12;
            }
        }
        return;
    }
    if(page==4&&(e&J_B)){rack();b_used=1;return;}
    if(page==4){if(e){choice=row==3?2:1;nav=9;menus();}return;}
    if(page==2&&e==J_B){b_used=0;return;}
    if(page==2&&!k&&(old_keys&J_B)&&!b_used){rack();return;}
    if(removable()&&(k&J_SELECT)&&(e&J_UP)){delete_prompt();return;}
    if(page==7&&!rack_plus&&(e&J_A)&&(k&J_SELECT)){enter(5);return;}
    cmd=0;
    if(page==1||page==2||page==7)run(15,0);
}
static void header(uint8_t color){
    uint8_t i,y;
    if(!color){
        memset(screen,0,60);tile(0,0,playing?(_cpu==CGB_TYPE?97:95):27);number(3,0,project.bpm%100);tile(2,0,16+project.bpm/100);
        text(5,0,"BPM");text(9,0,song_mode?"SONG":"LOOP");text(14,0,"PAT");number(17,0,pattern+1);
        if(project_dirty)tile(19,0,10);
        run(18,8);
        text(0,2,nav==1?"WINDOWS":nav==2?"A:NEXT L/R:ADJUST":page==7?"DRUMS":page==2?"PLAYLIST":page==1?"PIANO":"CHANNEL RACK");
        if(page==1&&!nav&&drum_piano){
            static const char * const perc[]={"CLOSED HAT","SNARE","CLAP","CRASH"};
            memset(screen+40,0,20);
            text(0,2,track==2?kit_name(drum_kind):perc[drum_kind-6]);text(12,2,"ROLL X");tile(18,2,17+(LANE(pattern,drum_kind)[cursor]>>6));
        }else if(page==1&&!nav){text(6,2,"L");number(7,2,brush);text(10,2,"BAR");number(13,2,baridx+1);tile(15,2,15);number(16,2,bars());}
        if(page==0&&!nav){
            for(i=0;i<4;i++){
                y=4+i*3;
                text(0,y+1,i==0?"P1":i==1?"P2":i==2?"BS":"DR");
                tile(2,y+1,2);tile(19,y+1,4);
                tile(9,y,peaks[i]?7:6);
                tile(0,y,i==track&&!zone?30:0);if(i==track&&zone)tile(2,y+1,30);}
            if(PU_LOCK){memset(screen+80,0,40);text(2,4,"HARMONY LOCKED");text(2,5,"PU1 USED BY BASS");}
            memset(screen+320,0,40);text(0,16,zone?track==3?"A:STEP RACK":"A:PIANO ROLL":"A:INST SEL+B:CREATE");
            text(0,17,zone?"L/R:STEP B:CHANNEL":"L/R:GRID B:HOME");
            if(zone){
                uint16_t pos=103+60*track+cursor;
                screen[pos]=(screen[pos]==97||screen[pos]==99)?104:98;
                text(13,2,"STEP");number(18,2,cursor+1);
            }
        }
        if(nav==1||nav==2){memset(screen+320,0,40);text(0,16,nav==1?"UP:TEMPO MODE PAT":"UP:NEXT DOWN:ICONS");text(0,17,"A:OK B:BACK");}
    }else{
        memset(attributes,10,20);memset(attributes+20,8,20);attributes[0]=playing?10:12;
        memset(attributes+2,nav==2&&!field?9:10,6);memset(attributes+9,nav==2&&field==1?9:nav>=3?15:8,4);memset(attributes+14,nav==2&&field==2?9:11,5);
        run(18,9);
        memset(attributes+40,nav?1:page==7||drum_piano?4:track==2?5:track==3?4:2+track,20);
        if(!page){
            for(i=0;i<4;i++){
                if(i>=2){memset(attributes+80+60*i,15-i,20);for(y=3;y<19;y++)if(attributes[100+60*i+y]==2+i)attributes[100+60*i+y]=7-i;}
                memset(attributes+100+60*i,10+(i<2?i:5-i),2);
                attributes[80+60*i]=8;
                attributes[89+60*i]=peaks[i]?10:8;
                attributes[99+60*i]=8;
                attributes[102+60*i]=attributes[119+60*i]=i==track&&zone?9:8;
            }
            memset(attributes+80+60*track,8,20);
            memset(attributes+81+60*track,10+(track<2?track:5-track),9);
            attributes[80+60*track]=9;
            if(zone)attributes[103+60*track+cursor]=1;
            else memset(attributes+90+60*track,10+(track<2?track:5-track),10);}
    }
}
uint8_t slot_occupied(void);
uint8_t pattern_used(uint8_t target);
static void show_memory(uint8_t color){
    uint8_t i,n=0,slot=save_slot;
    if(color){
        memset(attributes+60,0,300);memset(attributes+60,9,20);
        memset(attributes+140,2,20);memset(attributes+200,3,20);return;
    }
    memset(screen+60,0,300);
    text(2,3,"MEMORY / SRAM");
    for(i=0;i<17;i++){
        save_slot=i;
        if(slot_occupied()){n++;tile(1+i,7,97);}else tile(1+i,7,96);
    }
    save_slot=slot;
    text(1,6,"SONGS");number(12,6,n);text(14,6,"/17");
    n=0;
    for(i=0;i<8;i++){
        if(pattern_used(i)){n++;tile(1+i,10,97);}else tile(1+i,10,96);
    }
    text(1,9,"PATTERNS");number(12,9,n);text(14,9,"/08");
    text(1,12,"78 PCM + START");
    text(1,14,"128K SAVE 512K ROM");
    text(1,17,"B:SETTINGS");
}
static void instrument_list(uint8_t color){
    uint8_t total=removable()?12:11,first=choice>2?choice-2:0,i,y,j,thumb=4+(choice*9+5)/(total-1);
    if(first>total-6)first=total-6;
    if(color){
        memset(attributes+60,0,300);memset(attributes+60,8,20);
        memset(attributes+73,11,5);memset(attributes+340,8,20);
        for(y=4;y<15;y++)attributes[20*y+19]=1;
        for(i=0;i<6;i++){
            y=4+2*i;
            if(first+i==choice)memset(attributes+20*y+1,9,17);
            else attributes[20*y+17]=3;
        }
        return;
    }
    memset(screen+60,0,300);text(1,3,"INSTRUMENT");number(13,3,choice+1);
    tile(15,3,15);number(16,3,total);tile(19,3,5);
    for(y=4;y<=14;y++)tile(19,y,y==4?248:y==14?249:245);
    tile(19,thumb,246);tile(19,thumb+1,247);
    for(i=0;i<6;i++){
        const char *s;
        j=first+i;y=4+2*i;s=actions[j];
        if(track==3&&!j&&page!=7&&!drum_piano)s="DRUM RACK";
        if(track==2&&page!=7&&!drum_piano&&j==1)s="BASS SOUND";
        if(j==2)s=page==7||drum_piano?"STEP FX":track==3?"NOISE RACK":track==2?"WAVE / ADSR":s;
        if(j==choice)tile(1,y,30);
        text(3,y,s);tile(17,y,30);
    }
    text(1,17,"A:OPEN      B:BACK");
}
static void popup(uint8_t c){
    uint8_t i,y,n=counts[nav],start=nav==5||nav==4?4:5;
    const char *s;
    if(nav==5){instrument_list(c);return;}
    if(nav==12&&memory_view){show_memory(c);return;}
    if(!c){
        memset(screen+60,0,300);text(2,3,heads[nav]);tile(18,3,5);

        for(i=0;i<n;i++){
            y=start+i;
            if(n<=6)y=5+2*i;
            s=nav==3?home[i]:nav==12?settings[i]:i?"YES":"CANCEL";
            text(nav==4?2:3,y,s);tile(1,y,i==choice?30:0);if(nav==3)tile(17,y,30);
            if(nav==12){if(i==5)text(10,y,(options&64)?"DMG":(options&32)?"CLASSIC":"STUDIO");else if(i==4)text(10,y,options&16?"BASIC":"FULL");else if(i==3)text(10,y,links[linkmode]);else if(i==1)text(11,y,options&2?"STUDIO":"LIVE");else text(15,y,options&(1<<i)?"ON":"OFF");}
        }

        if(nav==12)text(11,3,"SEL:RAM");text(1,16,nav==9?"L/R:ADJUST":"UP/DOWN:CHOOSE");text(1,17,"A:OPEN      B:BACK");
        tile(0,3,2);tile(19,3,4);
        
    }else{
        memset(attributes+60,0,300);memset(attributes+60,8,20);
        if(nav==4)memset(attributes+302,2,16);
        y=n<=6?5+choice*2:start+choice;memset(attributes+y*20+1,9,18);
        memset(attributes+320,6,20);memset(attributes+340,8,20);
    }
}
// Palette 7 normally shades inactive steps. Modal screens can use it
// for white transport text on the same grey as BPM and PAT.
static uint8_t transport_palette;
void desktop(uint8_t op){
    if(op==6){cmd=worm_code(proedges);return;}
    if(op==7){if(cmd==1)run(14,5);secret=0;return;}
    if(op==4){header(0);header(1);return;}
    if(op==2&&transport_palette!=(nav>=3)){
        static const uint16_t normal[]={RGB(2,3,5),RGB(7,9,11),RGB(14,9,7),RGB(31,18,6)};
        static const uint16_t label[]={RGB(2,3,5),RGB(7,9,11),RGB(12,15,17),RGB(28,29,30)};
        transport_palette=nav>=3;
        set_bkg_palette(7,1,transport_palette?label:normal);
    }
    if(!op){input();return;}
    if(op==3){EX[0x1f84]=EX[0x1f85]=EX[0x1f86]=EX[0x1f8f]=EX[0x1f32]=0;master=15;PRO_BANK(15);if(EX[0]!=81){EX[0]=81;EX[1]=0;EX[2]=7;}save_slot=EX[1]%17;options=EX[2]&119;if((options&96)==96)options&=31;PRO_BANK(3);return;}
    if(nav==15){run(14,op);return;}
    if(studio||sound_dialog)return;
    if(tools_open||confirm_action||page==6){
        uint8_t keep=nav;nav=9;header(op==2);nav=keep;
        run(18,op+2);return;
    }
    if(nav>=25){run(nav==25?19:20,op);return;}
    if(nav==24){header(op==2);run(18,12+op);return;}
    if(nav==23){header(op==2);run(18,5+op);return;}
    if(nav==9||nav==22||(!nav&&page==4)){header(op==2);run(18,op);return;}
    if(page==9&&!nav){header(op==2);run(17,12+op);return;}
    if(nav||page==0||page==1||page==2||page==7)header(op==2);
    if(nav==1){run(18,9+op);return;}
    if(op==2&&page==1&&!nav&&(drum_piano||track>=2))run(18,15);
    if(nav>=3){
        if(nav==4||nav==21)run(17,op);else if(nav==19)run(16,12+op);else if(nav==18)run(16,op);else if(nav==17)run(11,22+op);else if(nav==16)run(10,op+6);else if(nav==15)run(14,op);else if(nav==14)dj_panel(op);else if(nav==6||nav==7)run(14,op);
        else if(nav==8||nav==10||nav==11)run(15,op);
        else popup(op==2);
    }else if(!nav&&(page==1||page==2||page==7)){
        run(15,op);if(page==1&&!selecting&&!phrase_place)run(16,op+4);
    }
    if(!nav&&op==1&&removable())text(0,17,"SEL+UP:DELETE B:BACK");
    if((nav==8||(nav==11&&!conflict))&&op==1)text(0,17,"SEL:LANES  B:BACK   ");
}

