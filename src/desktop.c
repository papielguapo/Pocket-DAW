#pragma bank 13
#include "studio.h"
extern uint8_t media38,bank38;
void ask_confirm(uint8_t action,uint8_t target);
static uint8_t extra_occupied(uint8_t n){
    uint8_t *p=EX+0x300u+(uint16_t)(n-17)*0x990u,yes;
    if(media38==1)return run(34,32+n);
    PRO_BANK(15);yes=p[0]=='P'||(p[1]=='D'&&p[2]=='A');PRO_BANK(3);
    return yes;
}
#include "bass.h"
#include "lanes.h"
const char *kit_name(uint8_t kind);
// Keep the Alpha 8 Studio renderer addresses when moving the FX labels here.
uint8_t mixer_holding,scope_kind,scope_cursor[4];
static const char * const fx_labels[]={"HAT ROLL  1/32","808 SLIDE +7","HALF STEP CUT"};
uint8_t nav,icon,cmd,field,choice,zone,master,solo,strip,mixpage,options,propmode,barbase,baridx;
uint8_t launch_grid;
static uint8_t memory_view;
static uint8_t prior,pending,lastpage,lastcursor,lastrow,lasttrack,lastfloor,selectwait;

static const char * const home[]={"CONTINUE","NEW SONG","OPEN SONG","TEMPLATES","SETTINGS"};
static const char * const settings[]={"AUTO PREVIEW","PROFILE","START MENU","LINK","GUIDE","THEME","GHOST NOTES","ABOUT"};
static const char * const links[]={"OFF","MGB IN","LSDJ OUT","SYNC IN","GB HOST","GB FOLLOW"};
static const char * const heads[]={"","","","POCKET DAW 2.0","NEW SONG","INSTRUMENT","","","","SONGS","","","SETTINGS","DISCARD SONG?"};
// A copy never targets an occupied or partially committed song.
uint8_t slot_occupied(void);
uint8_t load_project(void);
static uint8_t free_song(void){
    uint8_t old=save_slot,n;
    for(n=0;n<20;n++){
        save_slot=n;
        if(!(n<17?slot_occupied():extra_occupied(n)))break;
    }
    save_slot=old;
    return n;
}
static void copy_song(uint8_t e){
    uint8_t old=save_slot,dest,mode=choice;
    if(e&J_B){
        b_used=1;dirty=1;message=0;
        if(mode==1){nav=9;choice=10;}else choice=0;
        return;
    }
    if(!(e&J_A))return;
    dest=free_song();if(dest>=20)return;
    if(playing)transport();
    dirty=1;
    if(mode==1){
        save_slot=dest;run(11,1);
        if(message!=1)save_slot=old;
        nav=9;choice=0;
    }else{
        save_slot=field;page=4;nav=drum_piano=0;row=3;
        if(load_project()){
            save_slot=dest;project_dirty=1;event_sound();
        }else{save_slot=old;nav=22;choice=0;}
    }
}
static const uint8_t counts[]={0,0,0,5,5,11,0,0,0,12,0,0,8,2};
static const uint8_t tabs[]={0,0,12,0,5,8,9,6,10};
static void enter(uint8_t n){if(n==4)field=0;if(n==5)run(11,18);nav=n;choice=0;dirty=1;}
static void rack(void){rack_plus=0;if(page==7||drum_piano)track=3;page=nav=drum_piano=studio=row=0;dirty=1;}
static void synth(uint8_t t){
    nav=0;studio=1;mod_page=focus=gesture=0;staff=track;tab=t;selected=t==12?4:t==10?10:0;dirty=1;
}
// Keep the current step and follow the last active drum, even after
// switching between noise and sample engines.
static uint8_t last_drum(void){
    uint8_t k=EX[0x1f32]-1;
    return !k||k>9||rack_hidden(k)?4:k;
}
static void drum_target(uint8_t open_rack){
    uint8_t k=last_drum();
    track=k<6?2:3;rack_row=k<6?k:k-6;rack_plus=0;
    if(open_rack){page=7;nav=0;}else{nav=28;choice=0;}
}
static void browser(void){
    if(track==3&&!drum_piano&&page!=7){
        drum_target(1);rack_plus=1;
    }
    enter(7);run(14,3);
}
static void mixer(void){enter(6);run(11,15);strip=page==7||drum_piano?4:track+1;mixpage=field=0;}
// Bank 4, after the last My Sounds comparison snapshot and before history.
// The explicit grid and clip entries still use their own step.
#define VIEW (EX+0x1fcc)
static void clear_views(void){
    PRO_BANK(4);memset(VIEW,0,12);PRO_BANK(3);
}
static void save_view(void){
    uint8_t *p=VIEW+4*track;
    PRO_BANK(4);p[0]=cursor+1;p[1]=row;p[2]=floor_note;p[3]=octave;PRO_BANK(3);
}
static uint8_t recall_view(void){
    uint8_t *p=VIEW+4*track;
    PRO_BANK(4);lastpage=p[0];lastrow=p[1];lastfloor=p[2];lasttrack=p[3];PRO_BANK(3);
    if(!lastpage)return 0;
    page=1;row=lastrow;floor_note=lastfloor;cursor=lastpage-1;octave=lasttrack;
    return 1;
}
static void piano(void){
    if(page==7||drum_piano){
        uint8_t note;
        drum_kind=rack_row+(track==2?0:6);drum_piano=1;
        note=LANE(pattern,drum_kind)[cursor];repeat_mode=note>>6;
        note&=63;if(!note)note=25;
        floor_note=note<7?1:note>58?52:note-6;row=floor_note+11-note;page=1;
    }else if(track==3)drum_target(1);
    else if(!recall_view())cmd=1;
    nav=0;dirty=1;
}
static uint8_t removable(void){
    return page==7&&!rack_plus&&(track==3||(track==2&&rack_row&&rack_row!=4));
}
static void delete_prompt(void){
    field=rack_row+(track==3?6:0);enter(23);
}
static uint8_t has_slide(void){return track<3&&page!=7&&!drum_piano;}
uint8_t is_noise(uint8_t k);
static uint8_t pcm_row(void){
    uint8_t k=drum_piano?drum_kind:rack_row;
    return (page==7||drum_piano)&&(track==3||k);
}
static void action(void){
    uint8_t alias=has_slide()&&run(25,240);
    if(alias&&choice==10){run(25,253);return;}
    if(choice==13+alias&&has_slide()){run(31,40);return;}
    if(choice==((removable()||has_slide())?12+alias:11)){nav=30;field=2;choice=0;dirty=1;return;}
    if(has_slide()&&choice==6){run(16,4);return;}
    uint8_t item=choice-(has_slide()&&choice>6)-(alias&&choice>10);
    // FX draws its own wave and control tiles. Stay in Instrument until
    // the panel takes over, without switching via the rack or mixer art.
    if(item==3&&((track==2&&has_slide())||pcm_row())){
        enter(6);strip=page==7||drum_piano?4:track+1;field=0;
        run(14,10);return;
    }
    nav=0;
    if(!choice)piano();
    else if(item==1)browser();
    else if(item==2&&(page==7||drum_piano)){nav=28;choice=0;}
    else if(item==2&&track==3)drum_target(0);
    else if(item==3){page=8;drum_piano=fx_row=cursor=0;}
    else if(item==4)mixer();
    else if(item==6&&!(prokeys&J_SELECT)){nav=31;run(24,19);}
    else if(item==9){tools_open=1;tool_choice=0;}
    else if(item==11&&removable()){delete_prompt();}
    else if(item==10){page=9;bar_cursor=drum_piano=0;}
    else {
        synth(tabs[item]);
        if(page==7||drum_piano){
            if(tab==8)staff=3+rack_row+(track==2?0:6);
            if(tab==9)staff=3;
        }else if(tab==8&&track==3)staff=3+last_drum();
    }
}
static void create(uint8_t n){
    if(playing)transport();
    {
    fresh_project();
    {
        memset(project.notes,0,sizeof(project.notes));memset(project.lengths,1,sizeof(project.lengths));
        memset(project.hits,0,sizeof(project.hits));memset(project.fx,0,sizeof(project.fx));project.length=1;
        project.bpm=120;strcpy(project.name,"UNTITLED");init_arrangement();
        {uint8_t i;PRO_BANK(4);for(i=4;i<13;i++)MIX->mute[i]=i==7?128:2;PRO_BANK(3);}
    }
    }
    if(n>=10&&n<=13)run(20,n+30);
    clear_views();lastpage=lastcursor=zone=pattern=barbase=baridx=cursor=track=song_mode=undo_valid=redo_valid=selection_valid=solo=0;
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
    uint8_t e=proedges,n=nav==5&&(removable()||has_slide())?12:counts[nav],old_icon=icon,refresh=dirty;
    int8_t dx=e&J_LEFT?-1:e&J_RIGHT?1:0,dy=e&J_UP?-1:e&J_DOWN?1:0;
    if(nav==12&&memory_view==2){
        if(e&(J_A|J_B)){memory_view=0;b_used=dirty=1;run(26,34);}
        else if(e&J_START)transport();
        else run(26,33);
        return;
    }
    if(!e)return;dirty=1;
    if(nav==5){
        n+=has_slide()?2+(run(25,240)!=0):1;
        if(dx>0&&choice==1&&has_slide()){run(31,40);return;}
        if(dx<0){choice=choice<6?6:choice<12&&n>12?12:0;return;}
        if(dx>0&&!choice){browser();return;}
        if(dx>0&&(choice==2||choice==(has_slide()?7:6))){nav=31;run(24,choice==2?20:21);return;}
        if(choice==3&&dx>0){nav=30;field=2;choice=0;return;}
        // Right opens safe rows. Removing a drum still requires A and confirmation.
        if(dx>0&&!(choice==11&&removable())){action();return;}
    }
    if(nav==12){
        if(e&J_SELECT){memory_view^=1;return;}
        if(memory_view){if(e&J_B){memory_view=0;b_used=1;}return;}
    }
    if(e&J_B){
        b_used=1;
        if(nav==4||nav==12){uint8_t from=nav;enter(prior);choice=from==12?(prior==3?4:7):(prior==3?1:5);return;}
        if(nav==13){enter(prior);return;}
        if(nav==9&&page==4){rack();return;}
        nav=0;return;
    }
    if(e&J_START){if(nav==3)rack();else transport();return;}
    if((nav==3&&dx>0)||(nav==1&&icon==8&&dy>0)){run(34,13);return;}
    if(nav==1&&(e&J_SELECT)){nav=29;choice=0;return;}
    if(nav==1||nav==2){
        if(e&J_SELECT){nav=0;return;}
        if(nav==1){
            if(dy<0&&!icon){nav=2;field=0;return;}
            icon=(icon+9+dx+dy)%9;
            if(e&J_A){
                if(icon==8){nav=29;choice=0;}
                else open_tab();
            }
            else if(_cpu!=CGB_TYPE&&!refresh){
                // Update the cursor and the single context line on DMG.
                uint8_t y=4+icon;
                old_icon+=4;
                tile(0,old_icon,0);tile(0,y,30);
                set_bkg_tile_xy(0,old_icon,0);set_bkg_tile_xy(0,y,30);run(24,32);
                dirty=0;
            }
        }else{
            if(dy>0){nav=1;return;}
            if(dy<0)field=(field+1)%3;
            if(field==0)bpm(dx);
            if(field==1&&dx)song_mode^=1;
            if(field==2){
                if(media38==1&&((dx>0&&pattern==7)||(dx<0&&!pattern))){
                    if(!run(34,3))return;
                    pattern=dx>0?0:7;
                }else pattern=(pattern+8+dx)&7;
                barbase=pattern;baridx=0;
            }
            if(e&J_A)field=(field+1)%3;
        }
        return;
    }
    choice=(choice+n+dy)%n;
    if(nav==9){
        if(!choice&&dx&&!playing)save_slot=(save_slot+20+dx)%20;
        if(choice==4)bpm(dx);
    }
    if(nav==12&&choice==7&&(e&J_A)){memory_view=2;run(26,30);return;}
    if(nav==12&&choice==6&&(dx||(e&J_A))){options^=8;PRO_BANK(15);EX[2]=options;PRO_BANK(3);return;}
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

    }else if(nav==13){if(choice)create(pending);else enter(prior);}
    else if(nav==5)action();
    else if(nav==12){options^=1<<choice;PRO_BANK(15);EX[2]=options;PRO_BANK(3);}
    else if(nav==9){
        if(choice==2||!choice){prior=9;field=save_slot;message=0;enter(22);return;}
        if(choice==1){
            if(playing)transport();
            page=4;drum_piano=nav=0;row=choice;
            if(save_slot<17)request_save();
            else if(extra_occupied(save_slot))ask_confirm(1,save_slot);
            else run(11,1);
        }else if(choice==4){enter(19);run(16,15);}
        else if(choice==3){nav=drum_piano=0;begin_name();}
        else if(choice==5||choice==7){prior=9;enter(choice==5?4:12);}
        else if(choice==6){nav=0;tools_open=1;tool_choice=0;}
        else if(choice==8)synth(10);else if(choice==10){prior=9;enter(22);choice=1;message=0;}else if(choice==11){enter(14);dj_track=0;dj_pat=pattern;}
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
        text(11,3,PAD_UP "+SEL");
        text(2,4,scene?"BAR  ":"CUE P");number(7,4,scene?scene_pos%project.length+1:dj_pat+1);
        if(dj_next){text(10,4,"NEXT");number(15,4,dj_next>8?dj_next-8:dj_next);}
        else text(10,4,playing?"PLAY":dj_hold?"HOLD":linkmode==3||linkmode==5?"WAIT":"STOP");
        for(x=0;x<16;x++)tile(2+x,6,x%4?8:6);
        for(x=0;x<4;x++){
            y=8+2*x;tile(2,y,project.muted&(1<<x)?6:7);text(4,y,titles[x]);
            text(13,y,project.muted&(1<<x)?"MUTE":"ON");
        }
        tile(0,dj_track?6+dj_track*2:4,30);
        text(1,15,"A+SEL:PERFORM");text(0,16,dj_track?"A:MUTE " PAD_LR ":PATTERN":PAD_LR ":PAT A:QUEUE");
        text(0,17,scene?PAD_DOWN "+SEL:PAT B:EXIT":PAD_DOWN "+SEL:BAR B:EXIT");
    }else{
        memset(attributes+40,0,320);memset(attributes+40,8,20);
        for(x=0;x<4;x++)memset(attributes+160+40*x,x<2?x+2:x==2?5:4,20);
        memset(attributes+(dj_track?120+40*dj_track:80),9,18);
        memset(attributes+122,2,16);
    }
}
extern uint8_t conflict;
uint8_t rack_hidden(uint8_t kind);
static void input(void){
    uint8_t e=proedges,k=prokeys;
    if(nav==45||nav==46){cmd=255;if(e)run(34,8);return;}
    if(nav==15){cmd=255;run(26,0);return;}
    // Select held through the code isolates it from parameter editors.
    if(k&J_SELECT && (guard || (k&J_B && e&J_UP))){
        guard=1;cmd=255;
        if(worm_code(e&15)){guard=0;selectwait=0;run(26,5);}
        return;
    }
    if(guard){guard=0;secret=0;}
    if(worm_code(k&240?k:e)){cmd=255;run(26,5);return;}
    if(!k)edit_gesture=0;
    if(page!=7)rack_plus=0;
    else if(!nav&&!studio&&e==J_B)EX[0x1f32]=1+rack_row+(track==2?0:6);
    if(page==4){zone=0;cursor=0;}
    if(page!=1&&baridx){pattern=barbase;baridx=0;}
    if(studio||confirm_action||tools_open||sound_dialog||page==6||selecting||phrase_place)return;
    cmd=255;
    if(nav==5&&choice>=16){run(31,((choice&128)?41:51));return;}
    if(nav==31){run(24,22);return;}
    if(nav==30){run(22,128);return;}
    if(nav>=25){run(nav==25?19:20,0);return;}
    if(nav==24){run(18,12);return;}
    if(nav==23){run(18,5);return;}

    if(nav){
        if(nav==4||nav==22||nav==21){
            if(nav==22&&choice){copy_song(e);return;}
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
        if(nav==17)run(11,22);else if(nav==16)run(10,6);else if(nav==15)run(26,0);else if(nav==14)dj_panel(0);else if(nav==6||nav==7)run(14,0);
        else if(nav==8||nav==10||nav==11)run(15,0);
        else menus();
        return;
    }
    if(page==1&&!drum_piano&&track<3&&(e||k!=old_keys))save_view();
    if((k&J_SELECT)&&(e&J_START)){selectwait=0;if(page==2&&!playing&&run(34,6))return;cmd=0;return;}
    if(page==9&&e==J_SELECT&&k==J_SELECT){uint8_t p=part(bar_cursor);remember_gesture();project.mode[p]^=64;if(!(project.mode[p]&64)){project.chain[p][1]^=8;if(!(project.chain[p][1]&8))project.chain[p][1]^=128;}dirty=1;return;}
    if(e==J_SELECT&&!(k&J_B)){selectwait=1;return;}
    if(selectwait){
        if(e)selectwait=0;
        else if(!(k&J_SELECT)){
            selectwait=0;icon=page==1?2:page==2?3:page==4?5:0;enter(1);return;
        }else return;
    }
    if(e&J_START&&(linkmode==3||linkmode==5)&&!(k&J_B)){
        dj_hold^=1;linkticks=0;if(playing)transport();dirty=1;return;
    }
    if(page==2&&(k&J_SELECT)&&(e&(J_UP|J_DOWN))){run(33,25);return;}
    if(page==2&&(k&J_SELECT)&&(e&(J_LEFT|J_RIGHT))){run(23,50);return;}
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
            if(!zone&&(e&J_LEFT)){
                if(track!=3){synth(12);selected=2;}
                else drum_target(0);
                return;
            }
            if(!zone){zone=1;cursor=(e&J_LEFT)?15:0;}
            else if(e&J_RIGHT){
                if(cursor<15)cursor++;
                else if(pattern<7){barbase=++pattern;cursor=0;}
            }else if(cursor)cursor--;
            else if(pattern){barbase=--pattern;cursor=15;}
        }
        if(e&J_B){if(zone)zone=0;else enter(3);b_used=1;return;}
        if(e&J_A){
            // Select + A opens the other action without moving the rack cursor.
            if(zone ? (k&J_SELECT) : !(k&J_SELECT))enter(5);
            else if(track==3)drum_target(1);
            else if(!zone&&recall_view())return;
            else{
                uint8_t head=cursor,pitch;
                while(head&&!project.notes[pattern][track][head])--head;
                pitch=project.notes[pattern][track][head];
                if(head!=cursor&&head+project.lengths[pattern][track][head]<=cursor)pitch=0;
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
// Full-screen editors only use row zero. Skip the rack and navigation icons
// that would immediately be erased by the editor.
static void transport_bar(uint8_t color){
    if(!color){
        memset(screen,0,20);tile(0,0,playing?(_cpu==CGB_TYPE?97:95):27);number(3,0,project.bpm%100);tile(2,0,16+project.bpm/100);
        text(5,0,"BPM");text(9,0,song_mode?"SONG":"LOOP");text(14,0,"PAT");number(17,0,pattern+1+8*bank38);
        if(project_dirty)tile(19,0,10);
    }else{
        memset(attributes,10,20);attributes[0]=playing?10:12;
        memset(attributes+2,nav==2&&!field?9:10,6);memset(attributes+9,nav==2&&field==1?9:nav>=3?15:8,4);memset(attributes+14,nav==2&&field==2?9:11,5);
    }
}
static void header(uint8_t color){
    uint8_t i,y;
    transport_bar(color);
    if(nav==6&&mixpage)return;
    if(!color){
        memset(screen+20,0,40);
        run(18,8);
        text(0,2,nav==1?"WINDOWS":nav==2?"A:NEXT " PAD_LR ":ADJUST":page==7?"DRUMS":page==2?"PLAYLIST":page==1?"PIANO":"CHANNEL RACK");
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
            if(playing&&!studio)run(1,0);
            if(!studio)run(24,35);
            if(PU_LOCK){memset(screen+80,0,40);text(2,4,"HARMONY LOCKED");text(2,5,"PU1 USED BY BASS");}
            memset(screen+320,0,40);
            text(0,16,zone?track==3?"A:DRUMS SEL+A:INST":"A:PIANO SEL+A:INST":track==3?"A:INST   SEL+A:DRUMS":"A:INST   SEL+A:PIANO");
            text(0,17,zone?PAD_LR ":STEP B:CHANNEL":PAD_LEFT ":SOUND  " PAD_RIGHT ":GRID");
            if(zone){
                uint16_t pos=103+60*track+cursor;
                screen[pos]=(screen[pos]==97||screen[pos]==99)?104:98;
                text(13,2,"STEP");number(18,2,cursor+1);
            }
        }
        if(nav==1||nav==2){memset(screen+320,0,40);text(0,16,nav==1?PAD_UP ":TEMPO MODE PAT":field==2&&media38==1?(playing?"STOP TO CHANGE BANK":PAD_LR ":PAT 01-16"):PAD_UP ":NEXT " PAD_DOWN ":ICONS");text(0,17,"A:OK B:BACK");}
    }else{
        memset(attributes+20,8,20);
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
            if(zone){attributes[103+60*track+cursor]=1;attributes[63+(cursor&12)]=9;}
            else memset(attributes+90+60*track,10+(track<2?track:5-track),10);
            if(!nav&&PU_LOCK){
                memset(attributes+80,8,20);
                memset(attributes+90,9,6);
                memset(attributes+100,0,20);
                memset(attributes+114,5,4);
            }
        }
    }
}
uint8_t slot_occupied(void);
uint8_t pattern_used(uint8_t target);
static void popup(uint8_t c){
    uint8_t i,y,n=counts[nav],start=nav==5||nav==4?4:5;
    const char *s;
    if(nav==5){proarg=has_slide()?1:removable()?2:0;run(22,140+c);return;}
    if(nav==12&&memory_view){if(memory_view==2)run(26,31+c);else run(34,4+c);return;}
    if(!c){
        memset(screen+60,0,300);if(nav!=12){text(2,3,heads[nav]);tile(18,3,5);}

        for(i=0;i<n;i++){
            y=start+i;
            if(n<=6)y=5+2*i;else if(nav==12){if(choice==7&&!i)continue;if(choice!=7&&i==7)break;y=3+2*(i-(choice==7));}
            s=nav==3?home[i]:nav==12?settings[i]:i?"YES":"CANCEL";
            text(nav==4?2:3,y,s);tile(1,y,i==choice?30:0);if(nav==3)tile(17,y,30);
            if(nav==12){if(i==7)tile(17,y,30);else if(i==6)text(15,y,options&8?"OFF":"ON");else if(i==5)text(10,y,(options&64)?"DMG":(options&32)?"CLASSIC":"STUDIO");else if(i==4)text(10,y,options&16?"BASIC":"FULL");else if(i==3)text(10,y,links[linkmode]);else if(i==1)text(11,y,options&2?"STUDIO":"LIVE");else text(15,y,options&(1<<i)?"ON":"OFF");}
        }

        if(nav==12){
            memset(screen+40,0,20);text(1,2,"SETTINGS");text(11,2,"SEL:RAM");
            text(19,choice==7?3:15,choice==7?PAD_UP:PAD_DOWN);
            text(1,16,choice==7?PAD_UD ":ROW   A:ABOUT":choice<3?PAD_UD ":ROW   A:TOGGLE":PAD_UD ":ROW    " PAD_LR ":SET");
            text(1,17,"START:PLAY  B:BACK");
        }else{
            text(1,16,nav==9?PAD_LR ":ADJUST":PAD_UD ":CHOOSE");text(1,17,"A:OPEN      B:BACK");
        }
        if(nav!=12){tile(0,3,2);tile(19,3,4);}
        
    }else{
        memset(attributes+60,0,300);memset(attributes+60,8,20);
        if(nav==12){memset(attributes+40,8,20);memset(attributes+60,0,20);}
        if(nav==4)memset(attributes+302,2,16);
        y=nav==12?3+2*(choice==7?6:choice):n<=6?5+choice*2:start+choice;memset(attributes+y*20+1,9,18);
        memset(attributes+320,8,40);
    }
}
// Palette 7 normally shades inactive steps. Modal screens can use it
// for white transport text on the same grey as BPM and PAT.
static uint8_t transport_palette;
// Isolate palette pointer selection from the bank dispatch argument.
static void sync_transport_palette(void){
    if(transport_palette!=(nav>=3)){
        static const uint16_t normal[]={RGB(2,3,5),RGB(7,9,11),RGB(14,9,7),RGB(31,18,6)};
        static const uint16_t label[]={RGB(2,3,5),RGB(7,9,11),RGB(12,15,17),RGB(28,29,30)};
        transport_palette=nav>=3;
        set_bkg_palette(7,1,transport_palette?label:normal);
    }
}
volatile __at (0xFFC4) uint8_t drum_sat;
static void draw_fx(void){

    uint8_t r,x,y,v;
    text(3,3,"1   2   3   4");

    for(r=0;r<3;r++){
        y=4+r*3;text(2,y,fx_labels[r]);if(r==fx_row)tile(0,y,30);
        for(x=0;x<16;x++){
            v=(project.fx[pattern][r]&((uint16_t)1<<x))?97:((x/4)&1)?105:96;
            if(x==cursor&&r==fx_row)v=v==97?104:98;
            tile(3+x,y+1,v);
        }
    }

}
extern uint8_t name_choice;
extern char name_buffer[12];
static void draw_name(void){
    uint8_t i,x,y;char label[2];label[1]=0;text(3,3,name_buffer);
    for(i=0;i<40;++i){x=2+(i%8)*2;y=5+(i/8)*2;if(i==name_choice)text(x,y,">");label[0]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -<+"[i];text(x+1,y,label);}
    text(1,15,"<:DELETE +:DONE");text(0,16,"A:TYPE B:CANCEL");text(0,17,"START:DONE");
}
extern uint8_t confirm_yes,confirm_target;
static void draw_confirm(void){
    run(24,34);text(3,5,confirm_action==1?"OVERWRITE SONG?":confirm_action==2?"DISCARD CHANGES?":confirm_action==3?"REPLACE SONG?":confirm_action==5?"REPLACE DRUMS?":"REPLACE PATTERN?");
    if(confirm_action==1||confirm_action==2){text(3,7,"SLOT");number(9,7,confirm_target+1);}
    if(confirm_action>=4){text(3,7,"PATTERN");number(12,7,confirm_target+1+8*bank38);}
    text(4,10,"CANCEL");text(4,12,"YES  CONTINUE");text(2,confirm_yes?12:10,">");
    text(0,16,"A:CONFIRM B:CANCEL");text(0,17,PAD_UD ":CHOOSE");
}
void desktop(uint8_t op){
    if(op==29){draw_confirm();return;}
    if(op==30){draw_name();return;}
    if(op==31){draw_fx();return;}
    if(op==8){
        clear_views();lastpage=lastcursor=zone=barbase=baridx=cursor=track=bar=play_step=song_pos=0;
        EX[0x1f8f]=0;rack();song_mode=1;enter(19);run(16,15);return;
    }
    if(op==6){cmd=worm_code(proedges);return;}
    if(op==7){if(cmd==1)run(26,5);secret=0;return;}
    if(op==4){transport_bar(0);transport_bar(1);return;}
    if(op==2)sync_transport_palette();
    if(!op){input();return;}
    if(op==3){clear_views();memset(EX+0x1f5c,0,13);EX[0x1f42]=0;EX[0x1f84]=EX[0x1f85]=EX[0x1f86]=EX[0x1f8f]=EX[0x1f32]=0;master=15;PRO_BANK(15);if(EX[0]!=81){EX[0]=81;EX[1]=0;EX[2]=7;}save_slot=EX[1]%20;options=EX[2]&127;if((options&96)==96)options&=31;PRO_BANK(3);return;}
    if(nav==15){run(26,op);return;}
    if(studio||sound_dialog)return;
    if(tools_open||confirm_action||page==6){
        uint8_t keep=nav;nav=9;header(op==2);nav=keep;
        run(18,op+2);return;
    }
    if(page==8&&!nav){
        header(op==2);
        if(op==1){
            memset(screen+40,0,320);text(1,2,"BEAT FX");number(16,2,cursor+1);
            draw_fx();text(1,14,PAD_UD ":FX   " PAD_LR ":STEP");text(1,15,"A:PAINT B:BACK");
            text(1,16,"B+" PAD_LR ":PATTERN");text(1,17,"START:PLAY");
        }else{
            uint8_t r;
            memset(attributes+40,0,320);memset(attributes+40,8,20);
            for(r=0;r<3;r++)memset(attributes+80+60*r,r==fx_row?9:2+r,20);
            attributes[103+60*fx_row+cursor]=1;memset(attributes+280,8,80);
        }
        return;
    }
    if(nav==45||nav==46){run(34,10+op);return;}
    if(nav==31){header(op==2);run(24,22+op);return;}
    if(nav==30){header(op==2);run(22,128+op);return;}
    if(nav>=25){run(nav==25?19:20,op);return;}
    if(nav==24){header(op==2);run(18,12+op);return;}
    if(nav==23){header(op==2);run(18,5+op);return;}
    if(nav==9||nav==22||(!nav&&page==4)){header(op==2);if(nav==22&&choice&&op==1)proarg=free_song();run(18,op);return;}
    if(page==9&&!nav){header(op==2);run(17,12+op);return;}
    if(nav||page==0||page==1||page==2||page==7)header(op==2);
    if(nav==5&&choice>=16){run(31,((choice&128)?41:51)+op);return;}
    if(nav==1){run(18,9+op);return;}
    if(op==2&&page==1&&!nav&&(drum_piano||track>=2)&&
       !(drum_piano&&playing&&!selecting&&!phrase_place))run(18,15);
    if(nav>=3){
        if(nav==4||nav==21)run(17,op);else if(nav==19)run(16,12+op);else if(nav==18)run(16,op);else if(nav==17)run(11,22+op);else if(nav==16)run(10,op+6);else if(nav==15)run(26,op);else if(nav==14)dj_panel(op);else if(nav==6||nav==7)run(14,op);
        else if(nav==8||nav==10||nav==11)run(15,op);
        else popup(op==2);
    }else if(!nav&&(page==1||page==2||page==7)){
        run(15,op);if(page==1&&drum_piano&&!selecting&&!phrase_place)run(16,op+4);
    }
    if(!nav&&op==1&&removable())text(0,17,"SEL+" PAD_UP ":DELETE B:BACK");

}

