// Included by workflow.c. Keep the sampler FX in their original positions.
uint8_t is_noise(uint8_t kind);
uint8_t rack_hidden(uint8_t kind);
static void edit_piano_note(void){
    uint8_t e=proedges,v,l,x,*p,t=track;
    int8_t d=e&J_LEFT?-1:e&J_RIGHT?1:0;
    if(choice>=7){
        if(!(e&J_A))return;
        nav=0;
        if(choice==(t==2&&project.inst[2].wave==3?9:7)){tools_open=1;tool_choice=0;}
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
        if(e&J_A){remember_change();*p=0;nav=0;mark_changed();}
        return;
    }
    if(choice==4){
        if(d&&((d>0&&*p<96)||(d<0&&*p>(t<2?13:1)))){
            remember_change();*p+=d;mark_changed();
        }
        return;
    }
    if(choice==2){
        uint16_t bits,mask=1u<<cursor;
        GET_SLIDES(bits,pattern,t);
        if(d>0&&(bits&mask))return;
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
    if(op==40){edit_piano_note();return;}
    // Keep the most relevant action visible while adjusting a note.
    if(nav==8){
        if(choice==2){text(0,17,"A:SLIDE SEL:LANE B:X");return;}
        if(choice==3){text(0,17,"A:ROLL L/R:X1-4 B:X");return;}
        if(choice==1){text(0,17,"L/R:SET A:LANE B:X");return;}
        if(choice>=7&&choice<9&&track==2&&project.inst[2].wave==3){
            text(0,17,"L/R:SET A:TEST B:X");return;
        }
    }else{
        if(choice==3||choice==4||choice==6){text(0,17,"L/R:SET A:LANE B:X");return;}
        if(choice==5){text(0,17,"A:ROLL SEL:LANES B:X");return;}
        if(choice>=9){text(0,17,"L/R:SET A:TEST B:X");return;}
    }
    if(choice==(nav==8?5:8)){text(0,17,"A:DELETE B:BACK");return;}
    text(0,17,nav==8&&(choice<2||choice==4||choice==6)?"L/R:SET SEL:LANE B:X":"A:OPEN SEL:LANES B:X");
}
