#pragma bank 11
#include "studio.h"
uint16_t checksum(const uint8_t *bytes,uint16_t size);
static void defaults(void){
    PRO_BANK(4);memset(MIX,0,sizeof(Mix));memset(MIX->level,15,13);run(12,0);PRO_BANK(3);
    master=15;solo=root=scale=drive=glide=decay=0;
}
/* The first seven slots keep the v8 layout. Each new save shares
   one 8 KiB bank with a legacy mix, without overlapping it. */
#define MIXBANK (save_slot<7?save_slot+5:save_slot-2)
#define MIXDATA (save_slot<7?(uint8_t*)MIX:(uint8_t*)0xA980)
static uint16_t mix_sum(uint8_t bank,uint8_t version){
    uint16_t result;
    PRO_BANK(bank);result=checksum(MIXDATA,version==8?OLD_MIX:sizeof(Mix));PRO_BANK(SLOTBANK);return result;
}
static void transfer(uint8_t writing){
    uint16_t i=0,n;
    uint8_t from=writing?4:MIXBANK,to=writing?MIXBANK:4;
    while(i<sizeof(Mix)){
        n=sizeof(Mix)-i;if(n>1024)n=1024;
        PRO_BANK(from);memcpy(wave_plot,(writing?(uint8_t*)MIX:MIXDATA)+i,n);
        PRO_BANK(to);memcpy((writing?MIXDATA:(uint8_t*)MIX)+i,wave_plot,n);i+=n;
    }
    PRO_BANK(3);
}
void init_song(void) {
    uint8_t p,s;
    defaults();memset(&project,0,sizeof(project));memset(EX,0,EXTRA);
    memset(project.lengths,1,sizeof(project.lengths));
    project.bpm=140; project.length=4;
    for(p=0;p<16;++p){s=p<8?p*2:30-p*2;project.user_wave[p]=(s<<4)|s;}
    for(p=0;p<4;++p) {
        project.inst[p].volume=12; project.inst[p].duty=2;
        project.inst[p].decay=p==3?1:3;
    }
    project.inst[0].duty=0;project.inst[0].volume=7;project.inst[0].decay=2;
    project.inst[1].duty=1;project.inst[1].volume=10;
    project.inst[2].wave=3;project.inst[3].volume=10;
    project.song[12]=1;
    for(p=0;p<3;p++){
        static const uint8_t pad[]={25,28,32,28,25,28,32,35};
        static const uint8_t lead[]={44,40,37,35};
        for(s=0;s<8;s++){
            project.notes[p][0][s*2]=pad[s]-p;
            project.lengths[p][0][s*2]=2;
        }
        for(s=0;s<4;s++){
            project.notes[p][1][s*4]=lead[s]-p;
            project.lengths[p][1][s*4]=s==0?3:2;
        }
        project.notes[p][2][0]=1;project.notes[p][2][6]=4;project.notes[p][2][10]=p?6:1;
        project.lengths[p][2][0]=4;project.lengths[p][2][6]=3;project.lengths[p][2][10]=4;
        project.hits[p][4]=0x441;project.hits[p][1]=0x100;project.hits[p][6]=p==2?0xD555:0x5555;
    }
    project.song[0]=0;project.song[1]=1;project.song[2]=0;project.song[3]=2;init_arrangement();project.song[8]=1;strcpy(project.name,"UNTITLED");
}
/* A single project in battery-backed MBC5 RAM. Header committed last. */
uint16_t checksum(const uint8_t *bytes, uint16_t size) {
    uint16_t sum=0x1234;
    while(size--) sum=(sum<<1 | sum>>15) ^ *bytes++;
    return sum;
}
uint8_t valid_project(const Project *candidate,uint8_t version){
    uint8_t p,ch,step;
    if(candidate->bpm<40||candidate->bpm>240||!candidate->length||candidate->length>16)return 0;
    for(p=0;p<16;++p)if(candidate->song[p]>((version>=6&&p>=8&&p<14)?12:7))return 0;
    for(ch=0;ch<4;++ch){
        if(candidate->inst[ch].volume>15||candidate->inst[ch].duty>3||candidate->inst[ch].decay>7||candidate->inst[ch].wave>9)return 0;
        for(p=0;p<PATTERNS;++p)for(step=0;step<STEPS;++step){
            if(candidate->notes[p][ch][step]>96||(version<5&&(candidate->lengths[p][ch][step]<1||candidate->lengths[p][ch][step]>16)))return 0;
        }
    }
    return 1;
}
/* Auxiliary pattern data, four slots per SRAM bank. */
uint16_t side_data(uint8_t write){
    uint8_t *dest=(uint8_t *)(0xA000+((uint16_t)(save_slot&3)<<11));
    uint16_t sum;
    if(save_slot>=7){dest=(uint8_t*)0xB780;PRO_BANK(SLOTBANK);}else SWITCH_RAM_MBC5(1+(save_slot>>2));
    if(write)memcpy(dest,wave_plot,EXTRA);else memcpy(wave_plot,dest,EXTRA);
    sum=checksum(wave_plot,EXTRA);SWITCH_RAM_MBC5(SLOTBANK);return sum;
}
void store_song(void) {
    uint16_t i,sum;uint8_t *hits=((uint8_t *)&project)+1119;
    volatile uint8_t *ram=(volatile uint8_t *)SLOTPTR;
    PRO_BANK(4);MIX->masterVol=master;PRO_BANK(3);transfer(1);memcpy(wave_plot,EX,EXTRA);SWITCH_RAM_MBC5(SLOTBANK);
    ram[0]=0;
    /* v5 stores lengths as 0..15 and uses the upper nibbles for drum steps. */
    for(i=0;i<1119;++i)ram[8+i]=((uint8_t *)&project)[i];
    for(i=0;i<512;i++){
        uint8_t v=ram[520+i]-1;
        if(i<512)v|=(i&1)?hits[i>>1]&240:hits[i>>1]<<4;
        ram[520+i]=v;
    }
    for(i=0;i<24;i++)ram[1127+i]=hits[256+i];
    sum=checksum((const uint8_t *)(ram+8),1143)^side_data(1);sum^=mix_sum(MIXBANK,9);
    ram[1]='D'; ram[2]='A'; ram[3]=9;
    ram[4]=(uint8_t)sum; ram[5]=sum>>8;
    ram[6]=(1143&255);ram[7]=1143>>8;
    ram[0]='P'; SWITCH_RAM_MBC5(3);
    PRO_BANK(15);EX[1]=save_slot;EX[60+save_slot]=master+1;PRO_BANK(3);project_dirty=0;undo_was_dirty=redo_was_dirty=1;event_sound();message=1; message_time=clock_read();
}
uint8_t read_song(void) {
    uint16_t i, sum, size;
    volatile uint8_t *ram=(volatile uint8_t *)SLOTPTR;
    uint8_t ok=0,version;
    ENABLE_RAM_MBC5; SWITCH_RAM_MBC5(SLOTBANK);
    version=ram[3];size=ram[6]|((uint16_t)ram[7]<<8);
    if(ram[0]=='P' && ram[1]=='D' && ram[2]=='A' && (((ram[3]>=6&&ram[3]<=9)&&size==1143)||((ram[3]==4||ram[3]==5) && size==1119) || (ram[3]==3 && size==1075) || (ram[3]==2 && size==1059))) {
        sum=checksum((const uint8_t *)(ram+8),size);if(version>=8)sum^=mix_sum(MIXBANK,version);if(ram[3]>=7)sum^=side_data(0);else memset(wave_plot,0,EXTRA);
        if(ram[3]>=4){
            if(ram[8+1118])ok=2;
            for(i=0;i<32;i++){uint8_t v=ram[8+1075+i];if(((v&15)>7&&(v&15)!=15)||((v>>4)>7&&(v>>4)!=15))ok=2;}
        }
        if(ok==2)ok=0;else if(sum==(ram[4]|((uint16_t)ram[5]<<8))&&valid_project((const Project *)(ram+8),ram[3])) {
            for(i=0;i<size&&i<1119;++i) ((uint8_t *)&project)[i]=ram[8+i];
            memset(((uint8_t *)&project)+1119,0,280);
            if(ram[3]>=5){
                uint8_t *hits=((uint8_t *)&project)+1119,*lens=(uint8_t *)project.lengths;
                for(i=0;i<512;i++){
                    if(ram[3]>=6||i<416)hits[i>>1]|=(i&1)?lens[i]&240:lens[i]>>4;
                    lens[i]=(lens[i]&15)+1;
                }
            }
            if(ram[3]>=6)for(i=0;i<24;i++)((uint8_t *)&project)[1375+i]=ram[1127+i];
            if(ram[3]==2)for(i=0;i<16;++i){uint8_t level=i<8?i*2:30-i*2;project.user_wave[i]=(level<<4)|level;}
            if(ram[3]<4){init_arrangement();strcpy(project.name,"IMPORTED");}
            if(ram[3]<6)memset(project.song+8,0,8);
            project_dirty=undo_valid=redo_valid=selection_valid=0;ok=1;
        }
    }
    SWITCH_RAM_MBC5(3);
    if(ok){
        PRO_BANK(15);EX[1]=save_slot;master=EX[60+save_slot]&&EX[60+save_slot]<=16?EX[60+save_slot]-1:15;solo=0;PRO_BANK(3);barbase=baridx=pattern=0;memcpy(EX,wave_plot,EXTRA);if(version>=8){
            transfer(0);PRO_BANK(4);
            if(version==8){memset((uint8_t*)MIX+OLD_MIX,0,77);MIX->masterVol=15;}
            master=MIX->masterVol&15;PRO_BANK(3);
        }else defaults();
        PRO_BANK(4);scale=MIX->scale;root=MIX->root;PRO_BANK(3);
    }message=ok?2:3; message_time=clock_read(); return ok;
}

// New templates share the 16-bar playlist in desktop.c. Each note number
// is a semitone above C1 (1). Zero marks space until the next attack.
static void underground(uint8_t jerk){
    static const uint8_t lead[2][4][16]={
        {{56,0,51,0,52,0,56,0,44,0,0,0,0,52,44,0},
         {44,0,52,0,44,0,0,0,0,0,49,0,44,0,47,0},
         {47,51,0,0,0,0,0,0,51,0,0,0,46,0,51,0},
         {51,0,0,46,0,51,46,0,0,0,54,51,46,0,0,0}},
        {{51,0,54,0,51,0,47,0,44,52,51,52,49,0,0,52},
         {44,0,0,47,44,0,56,51,0,0,0,52,44,0,47,0},
         {52,0,44,0,0,0,0,51,0,0,0,52,0,0,44,0},
         {44,47,51,0,0,0,0,0,51,0,0,0,47,0,52,51}}
    };
    static const uint8_t chords[2][4][4]={
        {{40,39,40,44},{37,40,44,40},{39,44,47,39},{42,39,46,42}},
        {{33,37,32,33},{37,33,37,32},{40,35,40,35},{39,42,35,40}}
    };
    static const uint8_t bass[2][4]={{1,1,8,3},{9,9,13,13}};
    static const uint16_t attacks[2][4]={{0x0001,0x0410,0x1041,0x0141},{0x1041,0x0410,0x1001,0x0011}};
    static const uint16_t hats[2][4]={{0x5455,0x5445,0x1455,0x5445},{0x1443,0x4453,0x1441,0x4451}};
    uint8_t p,j,t,l,n,x;
    uint16_t hits;
    strcpy(project.name,jerk?"SHINE N PCE":"GASSED UP");
    project.bpm=jerk?162:149;
    project.inst[0].volume=jerk?6:7;project.inst[0].duty=jerk?2:1;
    project.inst[0].decay=jerk?4:2;
    project.inst[1].volume=10;project.inst[1].duty=jerk?1:0;project.inst[1].decay=jerk?3:2;
    project.inst[2].volume=13;project.inst[3].volume=10;
    project.song[8]=jerk?6:1;
    for(p=0;p<8;p++){
        j=p&3;hits=attacks[jerk][j];
        if(p>=4)hits|=jerk?0x4000:0x1000;
        for(t=0;t<16;t++){
            if(!(t&3)){
                project.notes[p][0][t]=chords[jerk][j][t>>2];
                project.lengths[p][0][t]=jerk?4:3;
            }
            n=lead[jerk][j][t];
            if(n){
                project.notes[p][1][t]=n+(p>=4&&t>=12?12:0);
                for(l=1;l<4&&t+l<16&&!lead[jerk][j][t+l];l++);
                project.lengths[p][1][t]=l;
            }
            if(hits&(1u<<t)){
                x=bass[jerk][j];
                if(!jerk&&j==3&&t>=8)x=11;
                if(p>=4&&t>=12)x+=12;
                project.notes[p][2][t]=x;
                for(l=1;l<(jerk?6:9)&&t+l<16&&!(hits&(1u<<(t+l)));l++);
                project.lengths[p][2][t]=l;
            }
        }
        project.hits[p][jerk?8:7]=0x0100;
        project.hits[p][6]=hats[jerk][j];
        if(p>=4){
            project.hits[p][6]|=0x8000;
            LANE(p,6)[15]=128;
            if(jerk)project.fx[p][1]=0x4000;
        }
    }
    PRO_BANK(4);
    MIX->scale=scale=1;MIX->root=root=jerk?0:7;
    MIX->swing=jerk?0:1;MIX->drive=jerk?2:0;
    for(p=0;p<8;p++)for(t=0;t<16;t+=2)
        MIX->pat[p].velocity[9][t]=(t&2)?10:14;
    PRO_BANK(3);
}
#include "midi_rx.h"
uint8_t song_bank(uint8_t op){
    if(op==12||op==13){underground(op-12);return 0;}
    if(op==10){link_input();return 0;}
    if(op==11){status=have=0;return 0;}
    if(op==0)init_song();
    else if(op==1)store_song();
    else if(op==2)return read_song();
    else{
        PRO_BANK(4);
        if(op==3)memcpy(MIX+1,MIX,sizeof(Mix));
        if(op==4)memcpy(MIX+2,MIX,sizeof(Mix));
        if(op==5)memcpy(MIX,MIX+1,sizeof(Mix));
        if(op==6)memcpy(MIX,MIX+2,sizeof(Mix));
        if(op==7)memcpy(MIX+3,MIX->pat+pattern,sizeof(Changes));
        if(op==8)memcpy(MIX->pat+proarg,MIX+3,sizeof(Changes));
        scale=MIX->scale;root=MIX->root;
        PRO_BANK(3);
    }
    return 0;
}


