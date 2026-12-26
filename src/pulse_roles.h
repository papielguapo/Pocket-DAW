// Bank 26. The editor uses bank 3 scratch only. No new song fields.
#include "bass.h"
#define PULSE_ACCESS
#include "smp_save.h"
#define USED_INDEX EX[0x1f5e]
static const char * const presets[]={"CHANNEL","SOFT KEYS","LEAD","PLUCK","SQUARE","BELL","BASS","SHORT","ORGAN","SOFT PAD","GLASS","BRASS","STAB","KICK DEEP","KICK HARD","SNARE TAP","SNARE ZAP","BASS SUB","BASS BITE","BASS PLUCK"};
static const char * const family[]={"HARMONY","MELODY","KICK","SNARE","BASS","MULTI"};
static const char * const tags[]={"KEY","PLK","KIK","SNR","BAS","MIX"};
static uint8_t role(uint8_t t,uint8_t id){
    return id==6||id>=17?4:id>=15?3:id>=13?2:t;
}
static uint8_t ink(uint8_t r){return r<2?r+2:r==4?5:r==5?0:4;}
static uint8_t instrument(uint8_t t,uint8_t p){
    uint8_t id,h,*a;
    if(p>=8||(TAKEN(t)))return 0;
    a=MIX->pat[p].automation[0]+2*t;
    PRO_BANK(4);id=(a[0]>>5)|((a[1]>>5)<<3);h=MIX->level[t]>>4;PRO_BANK(3);
    if(id&&id<20)return id;
    if(project.inst[t].wave)return 0;
    if(h&&h<=8)return h==8?6:h+12;
    // Recover the factory melody when the saved oscillator still matches.
    if(project.inst[t].duty==1)return project.inst[t].decay==2?3:project.inst[t].decay?0:2;
    if(!project.inst[t].duty&&project.inst[t].decay==5)return 1;
    if(project.inst[t].duty==2&&project.inst[t].decay==1)return 5;
    return 0;
}
// Read packed locks in one bank visit. Empty steps never count.
static uint8_t sounds(uint8_t t,uint8_t p,uint8_t *list){
    uint8_t x,n=0,j,id,base=instrument(t,p),*a;
    if(p<8&&(!TAKEN(t))){
        const uint8_t *notes=project.notes[p][t];
        a=PU_DATA+20*p+10*t;PRO_BANK(1);
        // The ten packed bytes cover every lock including IDs 16..19.
        // An unlocked pattern needs just the default voice, even when empty.
        for(x=0;x<10&&!a[x];x++);
        if(x==10){PRO_BANK(3);list[0]=base;return 1;}
        for(x=0;x<16;x++){
            if(!notes[x])continue;
            id=a[x>>1];id=x&1?id>>4:id&15;
            if(a[8+(x>>3)]&(1u<<(x&7)))id+=16;
            if(!id||id>19)id=base;
            for(j=0;j<n&&list[j]!=id;j++);
            if(j==n)list[n++]=id;
        }
        PRO_BANK(3);
    }
    if(!n)list[n++]=base;
    return n;
}
static uint8_t classify(uint8_t t,uint8_t p,uint8_t *list,uint8_t *count){
    uint8_t i,r;
    *count=sounds(t,p,list);r=role(t,list[0]);
    for(i=1;i<*count;i++)if(role(t,list[i])!=r)return 5;
    return r;
}
// Only valid between the text and palette passes of the same rack draw.
static uint8_t rack_ink[2];
static void pulse_ui(uint8_t op){
    uint8_t t=track,p=pattern,list[16],n,r,id,x,y,c,j;
    if(op==24||op==25){
        t=op-24;r=classify(t,playing?source_pat(t):p,list,&n);
        if(r>=2)text(2,proarg,family[r]);
        else text(2,proarg,t?"PLUCK":"KEY");
        if(staff!=t)memset(attributes+20*proarg+2,ink(r),7);
        return;
    }
    if(op==10||op==11){
        for(t=0;t<2;t++){
            if(TAKEN(t))continue;
            if(playing&&op==10)run(1,0);
            y=4+3*t;
            if(op==11){memset(attributes+20*y+1,rack_ink[t],8);continue;}
            r=classify(t,p,list,&n);rack_ink[t]=8+ink(r);
            memset(screen+20*y+2,0,7);text(2,y,family[r]);
            if(n>1){
                memset(screen+20*y+10,0,10);number(10,y,n);text(13,y,"SOUNDS");
            }else if(list[0]&&(list[0]<13||list[0]!=instrument(t,p))){
                memset(screen+20*y+10,0,10);text(10,y,presets[list[0]]);
            }else if(!list[0]&&!project.inst[t].wave&&project.inst[t].decay==0){
                memset(screen+20*y+10,0,10);text(10,y,project.inst[t].duty==1?"LEAD":"SQUARE");
            }
        }
        return;
    }
    if(op==12||op==13){
        // Keep one viewport while playback advances. Reused clips only
        // need one role lookup per row. Always yield from work bank 3.
        uint8_t pos=cursor,cache[PATTERNS];
        for(t=0;t<2;t++){
            if(TAKEN(t))continue;
            p=clip_get(t,pos);
            r=classify(t,p,list,&n);y=5+t*2;
            if(op==12){text(0,y,tags[r]);continue;}
            memset(attributes+20*y,ink(r)+(track==t?8:0),3);
            memset(cache,255,sizeof(cache));
            if(p<PATTERNS)cache[p]=r;
            for(x=0;x<4;x++){
                p=clip_get(t,(pos&12)+x);if(p>=PATTERNS)continue;
                if(cache[p]==255){
                    if(playing)run(1,0);
                    cache[p]=classify(t,p,list,&n);
                }
                c=ink(cache[p]);if(!c)c=t+2;
                memset(attributes+20*y+4+4*x,c,4);
                memset(attributes+20*y+24+4*x,c,4);
            }
        }
        return;
    }
    if(op==14||op==15){
        for(t=0;t<2;t++){
            if(TAKEN(t))continue;
            r=classify(t,playing?source_pat(t):p,list,&n);x=4+4*t;
            if(op==14){if(r>=2)text(x,3,tags[r]);}
            else if(strip!=t+1)memset(attributes+60+x,ink(r),3);
        }
        return;
    }
    if(op==19&&strip&&strip<3){
        t=strip-1;r=classify(t,playing?source_pat(t):p,list,&n);
        memset(screen+41,0,14);text(1,2,family[r]);return;
    }
    if(t>=2)return;
    if(op==16){
        if(PU_PAINT(t)&&PU_PAINT(t)<=19){text(0,2,"P");number(1,2,PU_PAINT(t));tile(3,2,0);}
        return;
    }
    n=sounds(t,p,list);
    j=USED_INDEX%n;
    if(op==17){
        if(choice==9){
            if(proedges&J_A)PU_PAINT(t)=list[j];
            else USED_INDEX=(j+n+(proedges&J_RIGHT?1:-1))%n;
        }else if(proedges&J_A){
            id=pulse_get(p,t,cursor);
            PU_PAINT(t)=PU_PAINT(t)?0:id?id:instrument(t,p);
        }
        else PU_PAINT(t)=(PU_PAINT(t)+(proedges&J_RIGHT?1:19))%20;
        return;
    }
    if(op==18){
        text(0,17,choice==9?PAD_LR ":LIST A:USE B:BACK":PAD_LR ":PICK A:ON/OFF B:X");return;
    }
    y=9+2*(op-20);
    if(proarg==9){
        text(2,y,"USED");number(7,y,j+1);tile(9,y,15);number(10,y,n);
        text(2,y+1,presets[list[j]]);
    }else{
        id=PU_PAINT(t);if(id>19)id=0;text(2,y,"PAINT");text(8,y,id?presets[id]:"OFF");
    }
}
