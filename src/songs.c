#pragma bank 11
#include "studio.h"
#include "bass.h"
#include "smp_save.h"
extern uint8_t guide_off;
#include "lanes.h"
uint16_t checksum(const uint8_t *bytes,uint16_t size);
static void defaults(void){
    PRO_BANK(2);SML_BRUSH=0;memset(SML_ACTIVE,0,SML_BYTES);
    PRO_BANK(4);memset(MIX,0,sizeof(Mix));memset(EX+0x1da0,0,120);memset(MIX->level,15,13);run(12,0);PRO_BANK(3);
    master=15;solo=root=guide_off=scale=drive=glide=decay=0;
}
/* The first seven slots keep the v8 layout. Each new save shares
   one 8 KiB bank with a legacy mix, without overlapping it. */
// Three independent template records after the settings and high score.
// Their mixer blocks occupy the unused lower halves of banks 12..14.
#undef SLOTBANK
#undef SLOTPTR
#define SLOTBANK (save_slot>=17?15:save_slot<7?0:save_slot-2)
#define SLOTPTR (save_slot>=17?0xA300+(uint16_t)(save_slot-17)*0x990:save_slot<7?0xA000+(uint16_t)save_slot*1152:0xB300)
#define MIXBANK (save_slot>=17?save_slot-5:save_slot<7?save_slot+5:save_slot-2)
#define MIXDATA (save_slot>=17||save_slot<7?(uint8_t*)MIX:(uint8_t*)0xA980)
static uint16_t mix_sum(uint8_t bank,uint8_t version){
    uint16_t result;
    PRO_BANK(bank);result=checksum(MIXDATA,version==8?OLD_MIX:BASE_MIX);PRO_BANK(SLOTBANK);return result;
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
    project.length=1;
    PRO_BANK(4);for(p=4;p<13;p++)MIX->mute[p]=p==7?128:2;PRO_BANK(3);
    init_arrangement();project.song[8]=1;strcpy(project.name,"UNTITLED");
}
/* A single project in battery-backed MBC5 RAM. Header committed last. */
uint16_t checksum(const uint8_t *bytes, uint16_t size) {
    uint16_t sum=0x1234;
    while(size--) sum=(sum<<1 | sum>>15) ^ *bytes++;
    return sum;
}
// Reject reserved sample IDs, and omit the extension on an unlocked song.
static uint8_t has_locks(const uint8_t *p){
    uint8_t i,used=0;
    for(i=0;i<SML_BYTES;i++){
        uint8_t v=p[i];
        if(v>=0xe0||(v&15)>13)return 0;
        used|=v;
    }
    return used;
}
// Commit the optional record before the base song's final 'P'. The binding
// prevents an old side record following a different song into the same slot.
static void save_locks(uint16_t sum){
    uint8_t *r=SML_RECORD(save_slot);
    PRO_BANK(2);
    memset(r,0,SML_RECORD_BYTES);
    if(has_locks(SML_ACTIVE)){
        memcpy(r+8,SML_ACTIVE,SML_BYTES);
        r[4]=sum;r[5]=sum>>8;
        sum=checksum(SML_ACTIVE,SML_BYTES);
        r[6]=sum;r[7]=sum>>8;
        r[1]='M';r[2]='L';r[3]='1';r[0]='S';
    }
    PRO_BANK(SLOTBANK);
}
static void load_locks(uint8_t version,uint16_t sum){
    const uint8_t *r=SML_RECORD(save_slot);
    PRO_BANK(2);
    SML_BRUSH=0;
    if(version==9&&r[0]=='S'&&r[1]=='M'&&r[2]=='L'&&r[3]=='1'&&
       (r[4]|((uint16_t)r[5]<<8))==sum&&
       (r[6]|((uint16_t)r[7]<<8))==checksum(r+8,SML_BYTES)&&has_locks(r+8))
        memcpy(SML_ACTIVE,r+8,SML_BYTES);
    else memset(SML_ACTIVE,0,SML_BYTES);
    PRO_BANK(3);
}
uint8_t valid_project(const Project *candidate,uint8_t version){
    uint8_t p,ch,step;
    if(candidate->bpm<40||candidate->bpm>240||!candidate->length||candidate->length>16)return 0;
    for(p=0;p<16;++p)if(candidate->song[p]>((version>=6&&p>=8&&p<14)?12:7))return 0;
    for(ch=0;ch<4;++ch){
        if(candidate->inst[ch].volume>15||candidate->inst[ch].duty>3||candidate->inst[ch].decay>7||candidate->inst[ch].wave>=(ch==2?PU_BASS+1:10))return 0;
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
    if(save_slot>=17){dest=(uint8_t*)(SLOTPTR+1152);PRO_BANK(15);}else if(save_slot>=7){dest=(uint8_t*)0xB780;PRO_BANK(SLOTBANK);}else SWITCH_RAM_MBC5(1+(save_slot>>2));
    if(write)memcpy(dest,wave_plot,EXTRA);else memcpy(wave_plot,dest,EXTRA);
    sum=checksum(wave_plot,EXTRA);SWITCH_RAM_MBC5(SLOTBANK);return sum;
}
static void label_trailer(Mix *m,uint8_t write){
    uint8_t i;
    uint16_t code=checksum((uint8_t*)m,BASE_MIX);
    uint8_t legacy=!write&&m->labelTag[1]=='R';
    code^=checksum((uint8_t*)m->labels,81);
    if(!legacy)code^=checksum((uint8_t*)m+2399,33);
    if(write){
        m->labelTag[0]='D';m->labelTag[1]='S';m->labelTag[2]=code;m->labelTag[3]=code>>8;
    }else{
        uint8_t invalid=m->labelTag[0]!='D'||(!legacy&&m->labelTag[1]!='S')||m->labelTag[2]!=(uint8_t)code||m->labelTag[3]!=(code>>8);
        if(invalid)memset(m->labels,0,81);
        if(invalid||legacy)memset((uint8_t*)m+2399,0,33);
        for(i=0;i<9;i++)m->labels[i][8]=0;
    }
}
void store_song(void) {
    uint16_t i,sum;uint8_t *hits=((uint8_t *)&project)+1119;
    volatile uint8_t *ram=(volatile uint8_t *)SLOTPTR;
    PRO_BANK(4);MIX->masterVol=master;
    // Keep v9 checksums readable by older ROMs. Bind optional aliases to the mix.
    label_trailer(MIX,1);
    PRO_BANK(3);transfer(1);memcpy(wave_plot,EX,EXTRA);SWITCH_RAM_MBC5(SLOTBANK);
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
    save_locks(sum);
    ram[0]='P'; SWITCH_RAM_MBC5(3);
    PRO_BANK(15);if(save_slot<17)EX[1]=save_slot;EX[60+save_slot]=master+1;PRO_BANK(3);project_dirty=0;undo_was_dirty=redo_was_dirty=1;run(23,8);event_sound();message=1; message_time=clock_read();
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
        PRO_BANK(15);if(save_slot<17)EX[1]=save_slot;master=EX[60+save_slot]&&EX[60+save_slot]<=16?EX[60+save_slot]-1:15;solo=0;PRO_BANK(3);barbase=baridx=pattern=0;memcpy(EX,wave_plot,EXTRA);if(version>=8){
            transfer(0);PRO_BANK(4);memset(EX+0x1da0,0,120);
            if(version==8){memset((uint8_t*)MIX+OLD_MIX,0,77);MIX->masterVol=15;}
            label_trailer(MIX,0);
            master=MIX->masterVol&15;PRO_BANK(3);
            load_locks(version,sum);
        }else defaults();
        PRO_BANK(4);guide_off=MIX->scale&128;scale=MIX->scale&7;root=MIX->root;PRO_BANK(3);
    }message=ok?2:3; message_time=clock_read(); return ok;
}

// 18 x 6 tiles, followed by thin faders and a scroll rail. Only the
// custom wave editor also uses this part of VRAM. It redraws on entry.
void scope_bytes(uint8_t kind);
uint8_t alt_noise(uint8_t lane);
// The address of a pixel row within a column of six 8x8 tiles.
static const uint16_t scope_rows[]={
    0,2,4,6,8,10,12,14,288,290,292,294,296,298,300,302,
    576,578,580,582,584,586,588,590,864,866,868,870,872,874,876,878,
    1152,1154,1156,1158,1160,1162,1164,1166,1440,1442,1444,1446,1448,1450,1452,1454
};
// Keep the control tiles separate from the sample scratch buffer.
static const uint8_t panel_art[]={
    0x00,0x00,0x00,0x00,0x00,0x00,0xff,0x00,0x00,0xff,0x00,0x00,0x00,0x00,0x00,0x00, // 236 groove
    0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00,0x00,0x00, // 237 level
    0x00,0x00,0x00,0x00,0x00,0x00,0xff,0x00,0x00,0xff,0x08,0x00,0x08,0x00,0x00,0x00, // 238 groove detent
    0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0x08,0x00,0x08,0x00,0x00,0x00, // 239 level detent
    0x00,0x3c,0x3f,0x7e,0x27,0x66,0xa7,0xe6,0xa7,0xe6,0x3f,0x7e,0x3e,0x00,0x00,0x00, // 240 fader
    0x3f,0x00,0x43,0x3c,0x41,0x3c,0x41,0x3c,0x41,0x3c,0x43,0x3c,0x3f,0x00,0x00,0x00, // 241 toggle off left
    0xfc,0x00,0x02,0x00,0x02,0x00,0x02,0x00,0x02,0x00,0x02,0x00,0xfc,0x00,0x00,0x00, // 242 toggle off right
    0x3f,0x00,0x7e,0x3e,0x7e,0x3e,0x7e,0x3e,0x7e,0x3e,0x7e,0x3e,0x3f,0x00,0x00,0x00, // 243 toggle on left
    0xfc,0x00,0x02,0x7c,0x02,0x7c,0x02,0x7c,0x02,0x7c,0x7e,0x00,0xfc,0x00,0x00,0x00, // 244 toggle on right
    0x28,0x10,0x28,0x10,0x28,0x10,0x28,0x10,0x28,0x10,0x28,0x10,0x28,0x10,0x28,0x10, // 245 rail
    0x00,0x3c,0x3e,0x7c,0x3e,0x7c,0x3e,0x7c,0x3e,0x7c,0x3e,0x7c,0x02,0x40,0x3e,0x7c, // 246 thumb top
    0x02,0x40,0x3e,0x7c,0x02,0x40,0x3e,0x7c,0x3e,0x7c,0x3e,0x7c,0x7e,0x3c,0x3c,0x00, // 247 thumb bottom
    0x00,0x00,0x18,0x00,0x24,0x18,0x42,0x3c,0x00,0x00,0x28,0x10,0x28,0x10,0x28,0x10, // 248 rail start
    0x28,0x10,0x28,0x10,0x28,0x10,0x00,0x00,0x42,0x3c,0x24,0x18,0x18,0x00,0x00,0x00, // 249 rail end
    0x00,0x00,0x00,0x00,0x08,0x00,0x0f,0x0f,0x0f,0x0f,0x08,0x00,0x08,0x00,0x00,0x00, // 250 left stop
    0x00,0x00,0x00,0x00,0x08,0x00,0xf8,0x00,0x00,0xf8,0x08,0x00,0x08,0x00,0x00,0x00, // 251 right stop
    0x00,0x3c,0x3f,0x7e,0x27,0x66,0x27,0x66,0x27,0x66,0x3f,0x7e,0x3e,0x00,0x00,0x00, // 252 left grip
    0x00,0x3c,0x3f,0x7e,0x27,0x66,0xa6,0xe6,0xa6,0xe6,0x3f,0x7e,0x3e,0x00,0x00,0x00, // 253 right grip
};
uint8_t is_noise(uint8_t k);
uint8_t noise_env(uint8_t k);
uint8_t noise_code(uint8_t k,uint8_t note);
extern uint8_t fader_row,fader_fill;
static void panel_fader(uint8_t upload){
    uint8_t x,v,y=fader_row,fill=fader_fill;
    uint16_t pos=(uint16_t)y*20;
    if(!upload){
        for(x=0;x<16;x++){
            uint8_t track_tile=x==0?250:x==15?251:(x%4==0?238:236)+(x<fill);
            if(x==fill)track_tile=!x?252:x==15?253:240;
            tile(2+x,y+1,track_tile);
        }
        return;
    }
    set_bkg_tiles(0,y,20,2,screen+pos);
    if(_cpu==CGB_TYPE){
        pos+=20;
        for(x=2;x<18;x++){
            v=screen[pos+x];
            attributes[pos+x]=(v==240||v>=252||v==237||v==239||v==250)?1:6;
        }
        VBK_REG=1;set_bkg_tiles(0,y+1,20,1,attributes+pos);VBK_REG=0;
    }
}
static void render_scope(void){
    uint8_t x,y,k,v,z,top,bottom,last=24,level=project.inst[proarg].volume;
    uint8_t kind=propmode,shape=project.inst[proarg].wave,amount=0;
    uint16_t noise=0x5a31;
    uint8_t noisy=kind<10&&is_noise(kind),code=0,tail=0,period=1;
    if(noisy){
        code=noise_code(kind,25);tail=noise_env(kind)&7;
        if(!tail)tail=kind==4?1:rack_voice(kind)-5;
        period=1+((code>>4)*(1+(code&7))>>4);
    }
    int16_t raw;
    uint8_t mask=128,*column=wave_plot,*dot;
    if(proarg==3){PRO_BANK(4);level=(level*(MIX->level[3+kind]&15)+7)/15;PRO_BANK(3);}
    if(nav==7)level=12;
    if(kind<6&&!noisy){
        uint8_t idx=kind?3+kind:2;
        scope_bytes(kind);
        // The clip renderer handles reverse, start and gate in one pass.
        if(mixpage==2){run(22,120);goto upload_scope;}
        PRO_BANK(4);amount=kind?(MIX->level[idx]>>4)&7:MIX->drive;PRO_BANK(3);
    }
    memset(wave_plot,0,SCOPE_BYTES);
    // Fine dotted grid and center reference.
    for(x=0;x<18;x++)for(y=0;y<6;y++){
        uint8_t *p=wave_plot+288u*y+16u*x;
        p[0]=y==3?0xaa:0x80;
        if(x%3==0){p[4]=p[8]=p[12]=128;}
    }
    for(x=0;x<144;x++){
        k=(x>>1)&31;
        if(kind<6&&!noisy){
            v=SCOPE_RAW[x];
            raw=(int16_t)(v>>4)+(v&15)-16;
            if(amount)raw=raw*(amount+2)/2;
        }else if(kind<10){
            // Short LFSR illustration (the NOISE channel has no sample RAM).
            if(!(x%period)){uint8_t bit=(noise^(noise>>1))&1;
            noise=(noise>>1)|((uint16_t)bit<<14);
            if(code&8)noise=(noise&~64)|(bit<<6);}
            v=x/(4+tail*3);raw=(noise&1?1:-1)*(v<15?15-v:0);
        }else if(proarg<2){
            v=project.inst[proarg].duty;
            raw=k<(v==3?24:4<<v)?13:-13;
        }else{
            v=k>>1;
            if(shape==PU_BASS){v=project.inst[2].duty;v=k<(v==3?24:4<<v)?15:0;}
            else if(shape>=9){z=shape==9?project.user_wave[v]:bass_cycles[shape-FIRST_BASS][v];v=k&1?z&15:z>>4;}
            else if(!shape)v=k<16?k:31-k;
            else if(shape==2)v=v<8?15:0;
            raw=(int16_t)v*2-15;
        }
        if(raw>15)raw=15;if(raw< -15)raw=-15;
        y=23-(raw*level)/10;
        if(!x)last=y;
        top=last<y?last:y;bottom=last>y?last:y;
        if(!(x&1)){
            for(z=y<23?y:24;z<(y<23?24:y);z+=2)column[scope_rows[z]]|=mask;
        }
        for(z=top;z<=bottom+1;z++){
            dot=column+scope_rows[z];*dot|=mask;dot[1]|=mask;
        }
        mask>>=1;if(!mask){mask=128;column+=16;}
        last=y;
    }
upload_scope:
    set_bkg_data(128,108,wave_plot);
    set_bkg_data(236,sizeof(panel_art)/16,panel_art);
}
static const uint8_t mixer_art[]={
    0x02,0x00,0x72,0x00,0x02,0x00,0x02,0x00,0x02,0x00,0x32,0x00,0x02,0x00,0x02,0x00, // 128 strip fader
    0x40,0x00,0x4e,0x00,0x40,0x00,0x40,0x00,0x40,0x00,0x4c,0x00,0x40,0x00,0x40,0x00, // 129 strip fader
    0x00,0x3f,0x3f,0x7f,0x3f,0x7f,0x20,0x60,0x7f,0x3f,0x3f,0x00,0x01,0x03,0x01,0x03, // 130 strip fader
    0x00,0xfc,0xfc,0xfe,0xfc,0xfe,0x04,0x06,0xfe,0xfc,0xfc,0x00,0x80,0xc0,0x80,0xc0, // 131 strip fader
    0x02,0x00,0x72,0x00,0x00,0x3f,0x3f,0x7f,0x3f,0x7f,0x20,0x60,0x7f,0x3f,0x3f,0x00, // 132 strip fader
    0x40,0x00,0x4e,0x00,0x00,0xfc,0xfc,0xfe,0xfc,0xfe,0x04,0x06,0xfe,0xfc,0xfc,0x00, // 133 strip fader
    0x01,0x03,0x71,0x03,0x01,0x03,0x01,0x03,0x01,0x03,0x31,0x03,0x01,0x03,0x01,0x03, // 134 strip fader
    0x80,0xc0,0x8e,0xc0,0x80,0xc0,0x80,0xc0,0x80,0xc0,0x8c,0xc0,0x80,0xc0,0x80,0xc0, // 135 strip fader
    0x00,0x00,0x7e,0x00,0x7e,0x00,0x00,0x00,0x00,0x00,0x7e,0x00,0x7e,0x00,0x00,0x00, // 136 level 0
    0x00,0x00,0x7e,0x00,0x7e,0x00,0x00,0x00,0x00,0x7e,0x7e,0x7e,0x7e,0x7e,0x00,0x00, // 137 level 1
    0x00,0x7e,0x7e,0x7e,0x7e,0x7e,0x00,0x00,0x00,0x7e,0x7e,0x7e,0x7e,0x7e,0x00,0x00, // 138 level 2
    0x00,0x00,0x00,0x00,0x38,0x00,0x44,0x38,0x7c,0x00,0x38,0x00,0x00,0x00,0x00,0x00, // 139 unlit
    0x00,0x00,0xff,0x00,0xff,0x00,0x00,0x00,0x00,0x00,0xff,0x00,0xff,0x00,0x00,0x00, // 140 meter level 0 hold 0
    0x00,0x00,0xff,0x00,0xff,0x00,0x00,0x00,0xff,0xff,0xff,0x00,0xff,0x00,0x00,0x00, // 141 meter level 0 hold 1
    0xff,0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00,0x00,0xff,0x00,0xff,0x00,0x00,0x00, // 142 meter level 0 hold 2
    0x00,0x00,0xff,0x00,0xff,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0x00,0x00, // 143 meter level 1 hold 0
    0x00,0x00,0xff,0x00,0xff,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0x00,0x00, // 144 meter level 1 hold 1
    0xff,0xff,0xff,0x00,0xff,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0x00,0x00, // 145 meter level 1 hold 2
    0x00,0xff,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0x00,0x00, // 146 meter level 2 hold 0
    0x00,0xff,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0x00,0x00, // 147 meter level 2 hold 1
    0x00,0xff,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0x00,0x00, // 148 meter level 2 hold 2
};
// The monitor sweeps across VRAM using precomputed line segments.
static const uint8_t sweep_art[]={
    0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // 128 slope
    0xe0,0xe0,0xfe,0xfe,0x3f,0x3f,0x03,0x03,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // 129 slope
    0xc0,0xc0,0xf0,0xf0,0x7c,0x7c,0x1f,0x1f,0x07,0x07,0x01,0x01,0x00,0x00,0x00,0x00, // 130 slope
    0xc0,0xc0,0xe0,0xe0,0x70,0x70,0x3c,0x3c,0x1e,0x1e,0x07,0x07,0x03,0x03,0x01,0x01, // 131 slope
    0x83,0x03,0x3f,0x3f,0xfe,0xfe,0xe0,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // 132 slope
    0x80,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // 133 slope
    0x80,0x00,0x00,0x00,0xe0,0xe0,0xfe,0xfe,0x3f,0x3f,0x03,0x03,0x00,0x00,0x00,0x00, // 134 slope
    0x80,0x00,0x00,0x00,0xc0,0xc0,0xf0,0xf0,0x7c,0x7c,0x1f,0x1f,0x07,0x07,0x01,0x01, // 135 slope
    0x81,0x01,0x07,0x07,0x1f,0x1f,0x7c,0x7c,0xf0,0xf0,0xc0,0xc0,0x00,0x00,0x00,0x00, // 136 slope
    0x80,0x00,0x00,0x00,0x03,0x03,0x3f,0x3f,0xfe,0xfe,0xe0,0xe0,0x00,0x00,0x00,0x00, // 137 slope
    0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00, // 138 slope
    0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xe0,0xe0,0xfe,0xfe,0x3f,0x3f,0x03,0x03, // 139 slope
    0x81,0x01,0x03,0x03,0x07,0x07,0x1e,0x1e,0x3c,0x3c,0x70,0x70,0xe0,0xe0,0xc0,0xc0, // 140 slope
    0x80,0x00,0x00,0x00,0x01,0x01,0x07,0x07,0x1f,0x1f,0x7c,0x7c,0xf0,0xf0,0xc0,0xc0, // 141 slope
    0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x03,0x03,0x3f,0x3f,0xfe,0xfe,0xe0,0xe0, // 142 slope
    0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff, // 143 slope
    0xc0,0xc0,0xc0,0xc0,0x60,0x60,0x60,0x60,0x30,0x30,0x30,0x30,0x18,0x18,0x18,0x18, // 144 out
    0x80,0x00,0x00,0x00,0xc0,0xc0,0xc0,0xc0,0x60,0x60,0x70,0x70,0x38,0x38,0x18,0x18, // 145 out
    0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xc0,0xc0,0xe0,0xe0,0x70,0x70,0x38,0x38, // 146 out
    0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xe0,0xe0,0xf0,0xf0, // 147 out
    0xf0,0xf0,0xe0,0xe0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // 148 out
    0xb8,0x38,0x70,0x70,0xe0,0xe0,0xc0,0xc0,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // 149 out
    0x98,0x18,0x38,0x38,0x70,0x70,0x60,0x60,0xc0,0xc0,0xc0,0xc0,0x00,0x00,0x00,0x00, // 150 out
    0x98,0x18,0x18,0x18,0x30,0x30,0x30,0x30,0x60,0x60,0x60,0x60,0xc0,0xc0,0xc0,0xc0, // 151 out
    0x87,0x07,0x01,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // 152 in
    0x86,0x06,0x03,0x03,0x03,0x03,0x01,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // 153 in
    0x86,0x06,0x06,0x06,0x03,0x03,0x03,0x03,0x01,0x01,0x01,0x01,0x00,0x00,0x00,0x00, // 154 in
    0x84,0x04,0x06,0x06,0x06,0x06,0x03,0x03,0x03,0x03,0x01,0x01,0x01,0x01,0x01,0x01, // 155 in
    0x81,0x01,0x01,0x01,0x01,0x01,0x03,0x03,0x03,0x03,0x06,0x06,0x06,0x06,0x04,0x04, // 156 in
    0x80,0x00,0x00,0x00,0x01,0x01,0x01,0x01,0x03,0x03,0x03,0x03,0x06,0x06,0x06,0x06, // 157 in
    0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x01,0x03,0x03,0x03,0x03,0x06,0x06, // 158 in
    0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x01,0x07,0x07, // 159 in
    0x88,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08,0x08, // 160 join
    0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00, // 161 grid
};
static const uint8_t shapes[][16]={
    {1,35,69,103,136,154,188,222,254,220,186,152,135,101,67,33},
    {255,255,255,255,255,255,255,255,0,0,0,0,0,0,0,0},
    {0,17,34,51,68,85,102,119,136,137,154,171,188,205,222,239},
    {255,238,221,204,187,170,153,136,135,118,101,84,67,50,33,16},
    {137,172,222,239,255,238,220,169,134,83,33,16,0,17,35,86},
    {255,255,255,255,0,0,0,0,0,0,0,0,0,0,0,0},
    {255,255,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {255,255,255,255,255,255,255,255,255,255,255,255,0,0,0,0},
    {137,188,222,238,220,186,152,136,135,119,101,67,33,17,35,70},
    {138,205,220,186,170,188,221,202,133,50,35,69,85,67,34,53},
    {3,104,188,239,255,236,184,99,3,104,188,239,255,236,184,99},
    {0,0,34,34,68,68,102,102,153,153,187,187,221,221,255,255}
};
static void wave_picker(uint8_t apply){
    static const char * const titles[]={"YOUR WAVE","TRIANGLE","SQUARE","SAW UP","SAW DOWN","SINE","PULSE 25","PULSE 12","PULSE 75","ORGAN","REED","RECTIFIED","STAIRS"};
    uint8_t saved[16],old=project.inst[2].wave,x,y,t=128;
    if(apply){remember_change();mark_changed();}
    memcpy(saved,project.user_wave,16);
    if(focus)memcpy(project.user_wave,shapes[focus-1],16);
    project.inst[2].wave=9;
    if(apply){
        staff=track=2;studio=drum_piano=mod_page=focus=0;page=5;
        if(!playing){silence();preview_time=clock_read();trigger(2,25);}
        return;
    }
    run(13,4);memset(screen+20,0,340);memset(attributes+20,0,340);
    text(1,1,"WAV DESIGN");number(13,1,focus+1);tile(15,1,15);number(16,1,13);tile(19,1,5);
    text(1,2,"BASS / WAV");text(15,2,"OSC");
    proarg=2;propmode=10;render_scope();
    project.inst[2].wave=old;memcpy(project.user_wave,saved,16);
    for(y=3;y<=8;y++)for(x=1;x<19;x++)tile(x,y,t++);
    tile(1,9,28);text(4,9,titles[focus]);tile(17,9,30);
    text(1,11,"USES BASS CHANNEL");
    text(1,13,focus?"REPLACES DRAW WAVE":"EDIT CURRENT WAVE");
    text(1,15,"PU1 PU2 UNCHANGED");
    text(1,17,"A:DRAW    B:CANCEL");
    memset(attributes+20,9,20);memset(attributes+33,8,5);memset(attributes+40,3,20);
    memset(attributes+60,2,120);memset(attributes+181,9,17);memset(attributes+220,1,20);
    memset(attributes+300,3,20);memset(attributes+340,8,20);
}
// duty, attack, decay, sustain, release, PWM, tuning, vibrato, rate, arp, octave
static const uint8_t pulse_patch[][11]={
 {2,0,3,10,3,0,0,0,0,0,0},{0,2,6,9,6,2,0,1,1,0,0},
 {1,1,7,10,5,7,0,0,2,0,0},{1,0,4,0,2,0,0,0,0,0,0},
 {0,0,10,1,7,1,2,2,5,0,1},{2,2,2,14,4,4,0,1,2,0,0},
 {2,0,3,12,2,3,1,2,3,0,0},{3,6,7,11,9,8,14,1,1,0,0},
 {2,0,3,12,2,0,0,0,0,0,2},{0,0,2,0,1,0,0,0,0,0,1},
 {1,0,4,7,3,12,0,0,4,0,0},{2,0,6,9,5,5,0,1,2,1,0},
 {1,0,6,9,5,6,0,1,2,2,0},{0,0,6,5,4,2,13,3,6,0,1},
 {3,3,9,13,8,11,1,2,1,0,0},{2,0,2,8,1,9,0,5,7,0,2}
};
static void set_pulse(void){
    const uint8_t *r=pulse_patch[proarg&15];
    uint8_t *m=MIX->mod[staff];
    MIX->level[staff]&=15;
    project.inst[staff].wave=0;project.inst[staff].duty=r[0];project.inst[staff].decay=0;
    MIX->adsr[staff][0]=1;memcpy(MIX->adsr[staff]+1,r+1,4);
    m[0]=(r[5]<<4)|r[7];m[1]=(r[6]<<4)|r[8];m[2]=(proarg<<4)|r[9];m[3]=r[10];
}
// Removing a strip sets the second mute bit. Its notes remain recoverable.
const char *kit_name(uint8_t kind);
// Swap the entire musical lane into a free physical slot. The instrument
// settings stay in their own engine so a return can recover its timbre.
static void swap_bytes(uint8_t *a,uint8_t *b,uint8_t n){
    while(n--){uint8_t v=*a;*a++=*b;*b++=v;}
}
static uint8_t change_engine(void){
    uint8_t k=track==3?rack_row+6:rack_row,i,p,d=0,a,b,tag;
    if(!k||k==4||k>9)return 0;
    tag=k>=6?k-5:k==5?4:k;
    PRO_BANK(4);
    for(i=1;i<=9;i++){
        uint8_t m=MIX->mute[i+3];
        if(i==4||(i<6)==(k<6)||!(m&2))continue;
        if(!d)d=i;
        if((m>>5)==tag){d=i;break;}
    }
    PRO_BANK(3);
    if(!d)return 0;
    remember_change();
    for(p=0;p<8;p++){
        swap_bytes((uint8_t*)&project.hits[p][k],(uint8_t*)&project.hits[p][d],2);
        swap_bytes(LANE(p,k),LANE(p,d),16);
    }
    a=k+3;b=d+3;PRO_BANK(4);
    for(p=0;p<8;p++)swap_bytes(MIX->pat[p].velocity[a],MIX->pat[p].velocity[b],16);
    swap_bytes(MIX->level+a,MIX->level+b,1);swap_bytes(MIX->pan+a,MIX->pan+b,1);
    swap_bytes((uint8_t*)DRUM_LABEL(k),(uint8_t*)DRUM_LABEL(d),9);
    i=MIX->mute[a];
    MIX->mute[a]=(MIX->mute[b]&1)|(i&28)|2|((d>=6?d-5:d==5?4:d)<<5);
    MIX->mute[b]=(MIX->mute[b]&28)|(i&225);
    PRO_BANK(3);track=d<6?2:3;rack_row=d<6?d:d-6;
    if(drum_piano)drum_kind=d;
    EX[0x1f32]=d+1;
    mark_changed();return d;
}
#define NAMEBUF ((char*)0xbf35)
#define LETTER EX[0x1f33]
#define PRESET EX[0x1f34]
static void row_options(uint8_t op){
    static const char * const items[]={"WAV SAMPLES","NOISE SYNTH","ENGINE/EDIT","CHANGE SOUND","RENAME","MOVE UP","MOVE DOWN"};
    static const char * const names[]={"HI-HAT","SNARE","CLAP","PERC","CRASH","OPEN HAT","RIM","SHAKER","KICK","FX","CUSTOM","AUTO"};
    static const char alphabet[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
    uint8_t k=track==3?6+rack_row:rack_row,e=proedges,i,b=choice<11?9:11,n=b==9?2:5;
    int8_t delta=e&(J_DOWN|J_RIGHT)?1:e&(J_UP|J_LEFT)?-1:0;
    if(op==22){
        if(!e)return;dirty=1;
        if(e&J_START){transport();return;}
        if(e&J_B){
            b_used=1;
            if(choice==17)choice=16;
            else if(choice==16)choice=13;
            else{nav=choice=0;}
            return;
        }
        if(choice>=16){
            if(choice==16){
                if(delta)PRESET=(PRESET+12+delta)%12;
                if(!(e&J_A))return;
                for(i=0;i<9;i++)NAMEBUF[i]=0;
                if(PRESET==10){
                    PRO_BANK(4);memcpy(wave_plot,DRUM_LABEL(k),9);PRO_BANK(3);
                    for(i=0;i<8;i++)NAMEBUF[i]=wave_plot[i]?wave_plot[i]:' ';
                    LETTER=0;choice=17;return;
                }
                if(PRESET<10){const char *name=names[PRESET];for(i=0;name[i];i++)NAMEBUF[i]=name[i];}
            }else{
                if(e&(J_LEFT|J_RIGHT))LETTER=(LETTER+8+delta)%8;
                if(e&(J_UP|J_DOWN)){
                    for(i=0;i<38&&alphabet[i]!=NAMEBUF[LETTER];i++);
                    NAMEBUF[LETTER]=alphabet[(i+38-delta)%38];
                }
                if(!(e&J_A))return;
                for(i=8;i&&NAMEBUF[i-1]==' ';i--)NAMEBUF[i-1]=0;
            }
            remember_change();for(i=0;i<9;i++)wave_plot[i]=NAMEBUF[i];
            PRO_BANK(4);memcpy(DRUM_LABEL(k),wave_plot,9);PRO_BANK(3);
            mark_changed();nav=choice=0;return;
        }
        if(delta)choice=b+(choice-b+n+delta)%n;
        if(!(e&J_A))return;
        if(choice==11){nav=28;choice=EX[0x1f3e]=0;return;}
        if(choice==13){choice=16;PRESET=0;return;}
        if(choice>=14){
            uint8_t list[9],count=rack_list(list),j;
            for(i=0;i<count&&list[i]!=k;i++);
            if(!i||i==count||(choice==14?i==1:i+1==count))return;
            j=choice==14?i-1:i+1;remember_change();
            list[i]=list[j];list[j]=k;rack_rank(list,count);mark_changed();
            nav=choice=0;return;
        }
        nav=7;
        if(choice==12)run(14,3);else run(17,choice==9?18:19);
        choice=0;return;
    }
    if(op==24){
        memset(attributes+40,0,320);memset(attributes+40,9,20);
        memset(attributes+280,8,80);
        memset(attributes+20*(choice>=16?8:4+2*(choice-b)),9,20);
        if(choice>=11&&choice<=15)memset(attributes+95,choice==11?11:3,3);
        return;
    }
    memset(screen+40,0,320);text(1,2,choice>=16?"RENAME":b==9?"ADD DRUM":"DRUM CHANNEL");
    if(choice>=16){
        text(2,5,choice==16?"QUICK NAME":"CUSTOM NAME");
        text(4,8,choice==16?names[PRESET]:NAMEBUF);
        if(choice==17)tile(4+LETTER,9,62);
        text(0,14,choice==16?"CUSTOM FOR OWN NAME":PAD_LR ":CURSOR " PAD_UD ":CHAR");
        text(0,15,"SOUND KEPT");
    }else{
        for(i=0;i<n;i++)text(3,4+2*i,items[b-9+i]);
        tile(1,4+2*(choice-b),30);
        if(b==9){text(2,9,"WAV: SAMPLES");text(2,11,"NOISE: GB SYNTH");}
        else{text(15,4,is_noise(k)?"NOI":"WAV");text(0,14,k==4?"KICK FIXED":"B+" PAD_UD ":QUICK MOVE");}
    }
    text(0,16,choice==17?"A:SAVE NAME":PAD_UD ":CHOOSE A:OK");text(0,17,"B:BACK START:PLAY");
}
static void channels(uint8_t op){
    static const char * const role[]={"KICK","SNARE","CLAP","PERC","CRASH","HI-HATS","+ HATS","+ CLAP","+ CRASH"};
    static const uint8_t order[]={4,1,3,7,5,2,6,8,9};
    uint8_t i,k,e=proedges;
    if(op==22){
        if(!e)return;dirty=1;
        if(e&J_START){transport();return;}
        if(e&J_UP)choice=(choice+8)%9;
        if(e&J_DOWN)choice=(choice+1)%9;
        k=order[choice];
        if((e&J_A)&&!choice){track=2;rack_row=4;nav=28;return;}
        if((e&J_A)&&choice){
            remember_change();mark_changed();PRO_BANK(4);MIX->mute[k+3]^=2;PRO_BANK(3);
        }
        if(e&J_B){
            b_used=1;nav=0;PRO_BANK(4);if(MIX->mute[k+3]&2)k=4;PRO_BANK(3);
            track=k<6?2:3;rack_row=k<6?k:k-6;
        }
    }else if(op==23){
        memset(screen+40,0,320);text(1,2,"+ DRUM CHANNELS");tile(19,2,5);
        for(i=0;i<9;i++){
            uint8_t m,f;
            k=order[i];PRO_BANK(4);m=MIX->mute[k+3];PRO_BANK(3);
            f=rack_voice(k);
            text(2,4+i,!(m&28)?role[i]:k<6?kit_name(k):f==6?"HI-HAT":f==7?"SNARE":f==8?"CLAP":"CRASH");
            PRO_BANK(4);if(DRUM_LABEL(k)[0]){memset(screen+82+20*i,0,10);text(2,4+i,DRUM_LABEL(k));}PRO_BANK(3);
            text(12,4+i,k<6&&(k!=4||!(m&128))?"W":"N");
            text(14,4+i,!i?"FIXED":m&2?"OFF":"ON");
        }
        PRO_BANK(3);tile(0,4+choice,30);
        text(1,14,"ALL PATTERNS");text(1,15,"NOTES KEPT");
        text(1,17,choice?"A:TOGGLE    B:BACK":"A:ENGINE    B:BACK");
    }else{
        memset(attributes+40,0,320);memset(attributes+40,9,20);
        for(i=0;i<9;i++){
            attributes[92+20*i]=order[i]<6?4:5;
            memset(attributes+94+20*i,i?(screen[95+20*i]==46?2:6):3,5);
        }
        memset(attributes+80+20*choice,9,19);memset(attributes+280,3,40);
        memset(attributes+340,8,20);
    }
}
#include "midi_rx.h"
uint8_t song_bank(uint8_t op){
    if(op==26){proarg=change_engine();return proarg;}
    if(op>=22&&op<=24){if(choice>=9)row_options(op);else channels(op);return 0;}
    if(op==21){set_pulse();return 0;}
    if(op==19||op==20){wave_picker(op==20);return 0;}
    if(op==25){set_bkg_data(236,5,panel_art);return 0;}
    if(op==27||op==28){panel_fader(op==28);return 0;}
    if(op==14){render_scope();return 0;}
    if(op==18){set_bkg_data(245,5,panel_art+9*16);return 0;}
    if(op==15){set_bkg_data(128,12,mixer_art);return 0;}
    if(op==16){set_bkg_data(128,34,sweep_art);return 0;}
    if(op==17){set_bkg_data(236,9,mixer_art+12*16);return 0;}
    if(op==10){link_input();return 0;}
    if(op==11){status=have=0;return 0;}
    if(op==0)init_song();
    else if(op==1)store_song();
    else if(op==2)return read_song();
    else{
        PRO_BANK(2);
        if(op==3)memcpy(SML_UNDO,SML_ACTIVE,SML_BYTES);
        if(op==4)memcpy(SML_REDO,SML_ACTIVE,SML_BYTES);
        if(op==5)memcpy(SML_ACTIVE,SML_UNDO,SML_BYTES);
        if(op==6)memcpy(SML_ACTIVE,SML_REDO,SML_BYTES);
        if(op==7)memcpy(SML_CLIP,SML_ACTIVE+SML_PATTERN_BYTES*pattern,SML_PATTERN_BYTES);
        if(op==8)memcpy(SML_ACTIVE+SML_PATTERN_BYTES*proarg,SML_CLIP,SML_PATTERN_BYTES);
        PRO_BANK(4);
        if(op==3)memcpy(MIX+1,MIX,sizeof(Mix));
        if(op==4)memcpy(MIX+2,MIX,sizeof(Mix));
        if(op==5)memcpy(MIX,MIX+1,sizeof(Mix));
        if(op==6)memcpy(MIX,MIX+2,sizeof(Mix));
        if(op==7){
            memcpy(MIX+3,MIX->pat+pattern,sizeof(Changes));
            run(16,25);
        }
        if(op==8){
            uint8_t x,*lane=MIX->pat[proarg].velocity[3];memcpy(wave_plot,lane,16);
            memcpy(MIX->pat+proarg,MIX+3,sizeof(Changes));
            run(16,26);
            for(x=0;x<16;x++)lane[x]=(lane[x]&63)|(wave_plot[x]&192);
        }
        guide_off=MIX->scale&128;scale=MIX->scale&7;root=MIX->root;
        PRO_BANK(3);
    }
    return 0;
}


