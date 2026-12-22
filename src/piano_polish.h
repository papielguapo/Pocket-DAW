// Included by workflow.c. Keep the sampler FX in their original positions.
uint8_t is_noise(uint8_t kind);
uint8_t rack_hidden(uint8_t kind);
extern uint8_t guide_off;
static void piano_note_info(void){
    uint8_t h=cursor,n,len,v,p;
    while(h&&!project.notes[pattern][track][h])--h;
    n=project.notes[pattern][track][h];len=project.lengths[pattern][track][h];
    if(!guide_off&&scale&&!(track==2&&run(25,216)))for(p=0;p<12;p++)
        if(p!=row&&(floor_note+10-p)%12==root)tile(3,p+4,10);
    if(track==2)run(25,12);else if(track<2)run(24,63);
    if(!n||cursor>=h+len){
        n=floor_note+11-row;p=(n-1)%12;
        memset(screen+44,0,6);
        tile(5,2,"CCDDEFFGGAAB"[p]-32);
        if(p==1||p==3||p==6||p==8||p==10)tile(6,2,3);
        tile(screen[46]?7:6,2,17+(n-1)/12);
        return;
    }
    PRO_BANK(4);v=MIX->pat[pattern].velocity[track][h];PRO_BANK(3);
    // BASS C#3 L04 V15 X3, with a gutter between every field.
    p=(n-1)%12;
    memset(screen+44,0,16);
    tile(5,2,"CCDDEFFGGAAB"[p]-32);
    if(p==1||p==3||p==6||p==8||p==10)tile(6,2,3);
    tile(screen[46]?7:6,2,17+(n-1)/12);
    text(9,2,"L");number(10,2,len);
    text(13,2,"V");number(14,2,VEL(v));
    text(17,2,"X");tile(18,2,17+(v>>6));
}
static void adjust_pitch(uint8_t *note,int8_t d){
    static const uint16_t masks[]={4095,0x5ad,0xab5,0x4a9,0x9ad,0x5ab,0x5b3};
    uint8_t n=*note;
    if(d){
        uint8_t chops=track==2&&run(25,216);
        do{
            if(d>0?n>=96:n<=(track<2?13:1))return;
            n+=d;
        }while(!chops&&!guide_off&&scale&&scale<7&&!(masks[scale]&(1u<<((n+11-root)%12))));
        remember_change();*note=n;mark_changed();
        // Keep the edited note under the cursor after Back, including at the edges.
        if(n<floor_note)floor_note=n;
        if(n>floor_note+11)floor_note=n-11;
        row=floor_note+11-n;octave=(n-1)/12;
    }
    if(!playing&&((proedges&J_A)||(d&&(options&1)))){
        silence();if(track==2)run(25,112+n);else{proarg=n;run(24,61);}preview_time=clock_read();
    }
}
// Copy one complete note immediately after its end. Never overwrite a
// note, a shared WAV hit, or the next bar. Keep time-based automation.
static uint8_t copy_target(void){
    uint8_t n=project.lengths[pattern][track][cursor],x,k,d=cursor+n;
    if(!n||d+n>16)return 0;
    for(x=d;x<d+n;x++){
        if(project.notes[pattern][track][x])return 0;
        if(track==2&&!PU_LOCK)for(k=0;k<6;k++)
            if((project.hits[pattern][k]&(1u<<x))&&!is_noise(k)&&!rack_hidden(k))return 0;
    }
    return d;
}
static void duplicate_note(void){
    uint8_t d=copy_target(),t=track,p=pattern;
    uint16_t bits,mask=1u<<d;
    if(!d)return;
    remember_change();
    project.notes[p][t][d]=project.notes[p][t][cursor];
    project.lengths[p][t][d]=project.lengths[p][t][cursor];
    GET_SLIDES(bits,p,t);
    if(bits&(1u<<cursor))bits|=mask;else bits&=~mask;
    SET_SLIDES(p,t,bits);
    PRO_BANK(4);MIX->pat[p].velocity[t][d]=MIX->pat[p].velocity[t][cursor];
    if(t==2&&project.inst[2].wave==3){
        uint8_t *a=MIX->pat[p].automation[2];
        a[d]=(a[d]&31)|(a[cursor]&224);
    }
    PRO_BANK(3);if(t==2){proarg=d;run(25,11);}else if(t<2)pulse_put(p,t,d,pulse_get(p,t,cursor));cursor=d;mark_changed();
}
static void edit_piano_note(void){
    uint8_t e=proedges,v,l,x,*p,t=track;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    if(choice>=7){
        if(!(e&J_A))return;
        nav=0;
        if(choice==(t==2&&project.inst[2].wave==3?(run(25,0)?11:9):7)){tools_open=1;tool_choice=0;}
        else{studio=1;tab=12;staff=t;focus=0;selected=4;mod_page=0;}
        return;
    }
    if(choice==6){
        if(d>0)brush=brush==16?1:brush<<1;
        if(d<0)brush=brush==1?16:brush>>1;
        return;
    }
    p=project.notes[pattern][t]+cursor;
    if(!*p||t>=3)return;
    if(choice==5){
        if(e&J_A){remember_change();if(t<3)run(25,7);*p=0;nav=0;mark_changed();}
        return;
    }
    if(!choice&&(e&J_A)){duplicate_note();return;}
    if(choice==4){adjust_pitch(p,d);return;}
    if(choice==2){
        uint16_t bits,mask=1u<<cursor;
        GET_SLIDES(bits,pattern,t);
        if(d>0&&(bits&mask)){
            remember_change();PRO_BANK(4);v=MIX->motionClock;
            MIX->motionClock=(v&63)|((((v>>6)+1)%3)<<6);
            PRO_BANK(3);mark_changed();return;
        }
        if(d<0&&!(bits&mask))return;
        remember_change();bits^=mask;SET_SLIDES(pattern,t,bits);mark_changed();
        return;
    }
    if(choice==3||choice==1){
        if(choice==1&&(e&J_A)){run(16,28);return;}
        p=MIX->pat[pattern].velocity[t]+cursor;
        PRO_BANK(4);v=*p;PRO_BANK(3);
        if(choice==3)v=(v&63)|((((v>>6)+(d<0?3:1))&3)<<6);
        else{
            l=VEL(v);
            if((d<0&&!l)||(d>0&&l==15))return;
            v=PACK(v,l+d);
        }
        remember_change();PRO_BANK(4);*p=v;PRO_BANK(3);mark_changed();return;
    }
    if(!d)return;
    p=project.lengths[pattern][t]+cursor;l=*p;
    if(d<0){if(l<=1)return;}
    else if(cursor+l>=16||project.notes[pattern][t][cursor+l])return;
    if(t==2&&!PU_LOCK&&d>0)for(x=0;x<6;x++)
        if(!is_noise(x)&&!rack_hidden(x)&&(project.hits[pattern][x]&(1u<<(cursor+l))))return;
    remember_change();*p+=d;mark_changed();
}
static void piano_polish(uint8_t op){
    if(op==42){piano_note_info();return;}
    if(op==40){edit_piano_note();return;}
    // Keep the most relevant action visible while adjusting a note.
    if(nav==8){
        if(track<2&&choice==11){text(0,17,PAD_LR ":SET A:TRY B:BACK");return;}
        if(!choice){text(0,17,copy_target()?PAD_LR ":LEN A:DUP B:BACK":PAD_LR ":LEN LIMIT B:BACK");return;}
        if(choice==4){text(0,17,PAD_LR ":SET A:TRY B:BACK");return;}
        if(choice==2){
            uint8_t speed;
            PRO_BANK(4);speed=MIX->motionClock>>6;PRO_BANK(3);
            text(0,17,"A:ON/OFF " PAD_RIGHT ":ALL ");text(15,17,speed==1?"FAST":speed==2?"SLOW":"NORM");return;
        }
        if(choice==3){text(0,17,"A:ROLL X1-4   B:BACK");return;}
        if(choice==1){text(0,17,PAD_LR ":+- A:LANE B:BACK");return;}
        if(choice>=7&&choice<9&&track==2&&project.inst[2].wave==3){
            text(0,17,PAD_LR ":SET A:TRY B:BACK");return;
        }
    }else{
        if(choice==3||choice==4||choice==6){text(0,17,PAD_LR ":+- A:LANE B:BACK");return;}
        if(choice==5){text(0,17,"A:ROLL X1-4   B:BACK");return;}
        if(choice>=9){text(0,17,PAD_LR ":SET A:TRY B:BACK");return;}
    }
    if(choice==(nav==8?5:8)){text(0,17,"A:DELETE B:BACK");return;}
    text(0,17,nav==8&&(choice<2||choice==4||choice==6)?PAD_LR ":SET       B:BACK":"A:OPEN        B:BACK");
}
