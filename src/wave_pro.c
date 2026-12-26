#pragma bank 30
#include "studio.h"
extern void music_deadline(void);
#include "bass.h"
// Code follows boot_reserve and ends before the mirrored startup routine.
// Edit buffer is CREATE scratch, not the song or the sequencer.
#define W (EX+0x1eb1u)
#define TAB W[25]
#define ROW W[26]
#define STATUS W[27]
#define FRAME W[28]
#define LAST W[29]
#define MODE W[30]
#define PENDING W[65]
#define BASE (W+32)
#define AVAL (wave_plot+1300)
extern uint16_t morph_age;
extern uint8_t morph_last;
extern volatile uint8_t wave_hi;
static const uint8_t lengths[]={5,3,3,5,5};
static const uint8_t limits[]={20,20,17,32,3, 4,16,16,0,0, 5,16,4,0,0, 22,12,5,4,16, 5,16,16,16,16};
static const char * const labels[]={
 "SOURCE","HARMONIC","BLEND","PHASE","OCTAVE",
 "FILTER","CUTOFF","RESONANCE","","",
 "DRIVE","AMOUNT","BITS","","",
 "START","END","RATE","MODE","FRAME",
 "MOTION","STEP 1","STEP 2","STEP 3","STEP 4"};
static const char * const filters[]={"OFF","LOW PASS","HIGH PASS","BAND PASS"};
static const char * const distort[]={"OFF","CLIP","FOLD","SATURATE","BITCRUSH"};
static const char * const rates[]={"FAST","QUICK","MEDIUM","SLOW","DRIFT"};
static const char * const modes[]={"LOOP","PING PONG","ONE SHOT","REVERSE"};
static const char * const mods[]={"LINEAR","LFO","ENV IN","ENV OUT","STEPS"};
static const uint8_t curve[]={0,1,2,5,8,11,13,14,15,14,13,11,8,5,2,1};
static const uint8_t delta[16][16]={
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1},
    {0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2},
    {0,0,0,1,1,1,1,1,2,2,2,2,2,3,3,3},
    {0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4},
    {0,0,1,1,1,2,2,2,3,3,3,4,4,4,5,5},
    {0,0,1,1,2,2,2,3,3,4,4,4,5,5,6,6},
    {0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7},
    {0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8},
    {0,1,1,2,2,3,4,4,5,5,6,7,7,8,8,9},
    {0,1,1,2,3,3,4,5,5,6,7,7,8,9,9,10},
    {0,1,1,2,3,4,4,5,6,7,7,8,9,10,10,11},
    {0,1,2,2,3,4,5,6,6,7,8,9,10,10,11,12},
    {0,1,2,3,3,4,5,6,7,8,9,10,10,11,12,13},
    {0,1,2,3,4,5,6,7,7,8,9,10,11,12,13,14},
    {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15}
};
static uint8_t blend(uint8_t a,uint8_t b,const uint8_t *d){
    return a>b?a-d[a-b]:a+d[b-a];
}
static uint8_t at_phase(uint16_t age,uint8_t rate,uint8_t mode,uint8_t shape,const uint8_t *steps){
    uint16_t n=age>>(rate+2);
    uint8_t t;
    if(mode==2)t=n>15?15:n;
    else if(mode==1){t=n&31;if(t>15)t=31-t;}
    else t=mode==3?15-(n&15):n&15;
    if(shape==1)return mode==1?curve[t>>1]:curve[t];
    if(shape==2)return delta[t][t];
    if(shape==3)return 15-delta[15-t][15-t];
    if(shape==4)return steps[t>>2]>>4;
    return t;
}
static uint8_t gain(uint8_t x){
    int16_t v=((int16_t)x-8)*(drive+2);
    return v<=-16?0:v>=14?15:8+(v>>1);
}
static void interpolate(uint8_t *dest,const uint8_t *start,uint8_t end,uint8_t t,uint8_t boost){
    uint8_t i,x,y,a,b;
    const uint8_t *target=bass_cycles[end],*d=delta[t];
    for(i=0;i<16;i++){
        x=start[i];y=target[i];a=blend(x>>4,y>>4,d);b=blend(x&15,y&15,d);
        if(boost){a=gain(a);b=gain(b);}
        dest[i]=(a<<4)|b;
    }
}
// Keep the DAC running during interpolation. Only the 16-byte upload
// requires disabling channel 3. Never touch the UI's plotting workspace.
static uint8_t morph_buffer[16];
static void play_frame(Mix *mix){
    uint8_t *m=mix->mod[2],*a=mix->adsr[2],t,end,flags,rate;

    PRO_BANK(4);
    end=(m[0]>>4)-5;flags=a[0];
    rate=((m[0]>>3)&1)|((m[1]>>2)&2)|((flags>>5)&4);
    t=at_phase(morph_age,rate>4?4:rate,(flags>>2)&3,(flags>>4)&7,a+1);
    PRO_BANK(3);
    // A late tick must not skip an intermediate linear one-shot frame.
    // Other shapes have intentional jumps. Loops stay synced to the clock.
    if((flags&0x7c)==8 && t>morph_last+1)t=morph_last+1;
    if(t==morph_last||end>=11)return;
    interpolate(morph_buffer,project.user_wave,end,t,drive);
    // Keep all interpolation, bank switches and pointer setup outside
    // the WAV mute interval. No loop, call or interrupt masking here.
    __asm
        ld hl,#_morph_buffer
        xor a
        ldh (_NR30_REG),a
        ld a,(hl+)
        ldh (0x30),a
        ld a,(hl+)
        ldh (0x31),a
        ld a,(hl+)
        ldh (0x32),a
        ld a,(hl+)
        ldh (0x33),a
        ld a,(hl+)
        ldh (0x34),a
        ld a,(hl+)
        ldh (0x35),a
        ld a,(hl+)
        ldh (0x36),a
        ld a,(hl+)
        ldh (0x37),a
        ld a,(hl+)
        ldh (0x38),a
        ld a,(hl+)
        ldh (0x39),a
        ld a,(hl+)
        ldh (0x3a),a
        ld a,(hl+)
        ldh (0x3b),a
        ld a,(hl+)
        ldh (0x3c),a
        ld a,(hl+)
        ldh (0x3d),a
        ld a,(hl+)
        ldh (0x3e),a
        ld a,(hl+)
        ldh (0x3f),a
        ld a,#0x80
        ldh (_NR30_REG),a
        ld a,(#_wave_hi)
        ldh (_NR34_REG),a
    __endasm;
    morph_last=t;
}
static uint8_t sample(uint8_t shape,uint8_t i){
    uint8_t z=bass_cycles[shape][(i&31)>>1];
    return i&1?z&15:z>>4;
}
static uint8_t clip(int16_t x){return x<0?0:x>15?15:x;}
static uint8_t color_sample(int16_t x){
    uint8_t type=W[10],amount=W[11],shift=3-W[12];
    if(!type)return clip(x+8);
    if(type==4)return (clip(x+8)>>shift)<<shift;
    x=(x*(4+amount))>>2;
    if(type==2){x=(x+8)&31;return x>=16?31-x:x;}
    if(type==3){
        int16_t t=x<0?-x:x;
        x=(x*10)/(8+t);
    }
    return clip(x+8);
}
static void render_source(void){
    uint8_t i,j,x,y,f=W[5],cut=W[6],res=W[7],last=0;
    int16_t s,low=0,band=0,hi,coeff=3+cut+cut/2,damp=42-res*2;
    if(W[15]){memcpy(BASE,W[15]==21?project.user_wave:bass_cycles[W[15]-1],16);return;}
    for(i=0;i<32;i++){
        x=sample(W[0],i);y=sample(W[1],(i<<W[4])+W[3]);
        AVAL[i]=(x*(16-W[2])+y*W[2]+8)>>4;
    }
    // Periodic state-variable filter. Settle the two delay elements over
    // three cycles before quantizing the fourth. Q4 state, Q5 coefficients.
    for(j=f?0:96;j<128;j++){
        i=j&31;s=AVAL[i]-8;
        if(f){
            low+=(coeff*band)>>5;
            hi=s*16-low-((band*damp)>>5);
            band+=(coeff*hi)>>5;
            if(playing&&!(j&15))run(1,0);
            if(j<96)continue;
            s=(f==1?low:f==2?hi:band)>>4;
        }
        if(playing&&!(i&7))run(1,0);
        y=color_sample(s);
        if(i&1)BASE[i>>1]=(last<<4)|y;
        last=y;
    }
}

// Bank 15, bytes 696..767. Template storage starts at 768.
// The recipe is optional. Validate both the controls and the rendered wave.
// Only five controls exceed 15. Pack the sixteen remaining controls
// in pairs in WRAM. The cartridge record still uses the original bytes.
static uint8_t recipe[13],recipe_valid;
static const uint8_t recipe_index[]={0,1,2,3,5,6,7,8,0,0,9,10,11,0,0,4,12,13,14,15,16,17,18,19,20};
static void set_control(uint8_t i,uint8_t v){
    uint8_t n=recipe_index[i];
    if(n<5)recipe[n]=v;
    else if(n&1)recipe[(n+5)>>1]=v&15;
    else recipe[(n+5)>>1]|=v<<4;
}
static uint8_t get_control(uint8_t i){
    uint8_t n=recipe_index[i];
    if(n<5)return recipe[n];
    return n&1?recipe[(n+5)>>1]&15:recipe[(n+5)>>1]>>4;
}
static uint16_t wave_id;
static uint16_t fingerprint(const uint8_t *wave){
    uint8_t i;
    uint16_t h=0x9d37;
    for(i=0;i<16;i++)h=(h*33)^wave[i];
    return h;
}
static void recipe_io(uint8_t op){
    uint8_t i,j=3,ok=1;
    uint8_t *slot=EX+696u+(op&3)*24u;
    uint16_t h=fingerprint(project.user_wave);
    if(project.inst[2].wave!=9)ok=0;
    PRO_BANK(15);
    if(op<11){
        slot[0]=0;
        if(ok&&recipe_valid&&wave_id==h){
            for(i=0;i<25;i++)if(limits[i]){
                uint8_t v=get_control(i);slot[j++]=v;h=h*33^v;
            }
            slot[1]=h;slot[2]=h>>8;slot[0]=0x57;
        }
    }else{
        recipe_valid=0;wave_id=h;
        if(slot[0]==0x57&&ok){
            for(i=0;i<25;i++)if(limits[i]){
                uint8_t v=slot[j++];if(v>=limits[i])ok=0;
                set_control(i,v);h=h*33^v;
            }
            if(ok&&slot[1]==(uint8_t)h&&slot[2]==(h>>8))recipe_valid=1;
        }
    }
    PRO_BANK(4);
}
// Audition the selected shape on the idle WAV voice without replacing
// the song's patch, changing undo history or interrupting transport.
static void audition(uint8_t index){
    uint16_t freq;
    uint8_t t=FRAME;
    if(playing||linkmode||!(options&1))return;
    if(index>=21)t=W[index];
    else if(index==16)t=15;
    else if(index==17||index==18||index==20)t=8;
    if(W[16]&&t)interpolate(wave_plot+1280,BASE,W[16]-1,t,drive);
    else interpolate(wave_plot+1280,BASE,0,0,drive);
    freq=wave_frequencies[24];
    silence();
    memcpy((void*)0xff30,wave_plot+1280,16);
    NR30_REG=128;NR32_REG=0x40;NR33_REG=freq;NR34_REG=128|(freq>>8);
    preview_time=clock_read();
}
static void init(void){
    memset(W,0,48);PENDING=W[64]=0;
    W[1]=3;W[2]=4;W[4]=1;W[6]=10;W[7]=3;W[11]=6;W[12]=1;
    W[16]=2;W[17]=1;W[18]=1;
    W[22]=5;W[23]=10;W[24]=15;
    if(project.inst[2].wave==9&&recipe_valid&&wave_id==fingerprint(project.user_wave)){
        uint8_t i;for(i=0;i<25;i++)if(limits[i])W[i]=get_control(i);
        FRAME=W[19];STATUS=5;
    }
    LAST=clock_read();
    render_source();
}
static void apply(Mix *mix){
    uint8_t *m=mix->mod[2],*a=mix->adsr[2],i,r=W[17],shape=W[20],end=W[16],mode=W[18];
    if(playing){STATUS=4;return;}
    if(STATUS==2){
        track=staff=2;page=drum_piano=0;studio=1;nav=0;selected=2;
        tab=12;focus=gesture=0;mod_page=8;run(12,16);return;
    }
    if(STATUS!=1){STATUS=1;return;}
    remember_change();
    render_source();
    memcpy(project.user_wave,BASE,16);
    project.inst[2].wave=9;
    for(i=0;i<25;i++)if(limits[i])set_control(i,W[i]);
    wave_id=fingerprint(project.user_wave);recipe_valid=1;
    for(i=0;i<4;i++)wave_plot[i]=W[21+i]<<4;
    PRO_BANK(4);
    if(((a[0]>>4)&7)==4&&(m[0]>>4)>=5)for(i=0;i<4;i++)a[i+1]&=15;
    if(shape==4&&end)for(i=0;i<4;i++)a[i+1]=(a[i+1]&15)|wave_plot[i];
    m[0]=(m[0]&7)|(end?(end+4)<<4:0)|((r&1)<<3);
    m[1]=(m[1]&247)|((r&2)<<2);
    a[0]=(a[0]&1)|(end?2|(mode<<2)|(shape<<4)|((r&4)<<5):0);
    mix->motionClock&=207;
    PRO_BANK(3);
    mark_changed();silence();preview_time=clock_read();trigger(2,25);
    STATUS=2;MODE=0;FRAME=W[19]=W[31]=0;LAST=clock_read();
}
static void slider(uint8_t id){
    uint8_t i,n=id==19?FRAME:(uint16_t)W[id]*15/(limits[id]-1);
    for(i=0;i<16;i++)tile(i+2,13,i==n?97:96);
}
static void edit_wave(void){
    uint8_t e=proedges,index,count;
    if(e&J_SELECT){TAB=(TAB+1)%5;ROW=0;STATUS=MODE=W[31]=0;FRAME=W[19]=0;return;}
    if(e&(J_UP|J_DOWN)){
        count=lengths[TAB];ROW=(ROW+(e&J_UP?count-1:1))%count;
        STATUS=0;return;
    }
    index=TAB*5+ROW;
    if(e&(J_LEFT|J_RIGHT)){
        count=limits[index];STATUS=W[31]=0;
        W[index]=(W[index]+(e&J_LEFT?count-1:1))%count;
        if(index<15){W[15]=0;MODE=0;FRAME=W[19]=0;}
        if(index==19){FRAME=W[19];MODE=1;}
        else if(index>=15){MODE=0;FRAME=0;}
        if(index>=21)W[20]=4;
        if(index==16&&!W[16])FRAME=0;
        // The current song keeps its applied patch. Publish numeric changes
        // immediately, then rebuild the trace once after a live gesture.
        if(playing&&(index==2||index==3||index==6||index==7||index==11||index==12)
           &&screen[160+20*ROW]==30&&screen[TAB*4]=="OFDMM"[TAB]-32){
            uint8_t y=8+ROW;
            number(16,y,W[index]+(index==12));
            set_bkg_tiles(16,y,2,1,screen+20*y+16);
            slider(index);set_bkg_tiles(2,13,16,1,screen+262);
            PENDING=1;LAST=clock_read();dirty=0;return;
        }
        if(index<=15)render_source();
        audition(index);LAST=clock_read();
    }
    if(e&J_A)apply(MIX);
}
static void display_value(uint8_t idx,uint8_t y){
    uint8_t v=W[idx];
    const char *s=0;
    switch(idx){
    case 0:case 1:s=bass_names[v];break;
    case 4:s=v==0?"UNISON":v==1?"+1 OCT":"+2 OCT";break;
    case 5:s=filters[v];break;
    case 10:s=distort[v];break;
    case 12:v++;break;
    case 15:s=v==21?"CURRENT":v?bass_names[v-1]:"OSC";break;
    case 16:s=v?bass_names[v-1]:"OFF";break;
    case 17:s=rates[v];break;
    case 18:s=modes[v];break;
    case 19:v=FRAME+1;break;
    case 20:s=mods[v];break;
    default:if(idx>=21)v++;break;
    }
    if(s)text(10,y,s);else number(16,y,v);
}
static void draw_wave(uint8_t color){
    uint8_t i,x,t=TAB,y=ROW+8,id=t*5+ROW;
    if(color){
        memset(attributes,0,360);memset(attributes,8,20);
        memset(attributes+t*4,9,4);memset(attributes+20,3,20);
        memset(attributes+40,5,100);memset(attributes+140,6,20);
        memset(attributes+142+FRAME,1,1);
        memset(attributes+260,1,20);memset(attributes+20*y,9,20);memset(attributes+280,STATUS?1:3,20);
        memset(attributes+300,8,60);return;
    }
    if(PENDING){PENDING=0;render_source();}
    text(0,0,"OSC FIL DRV MRP MOD");
    text(1,1,"WAVE PRO");text(12,1,MODE?"HOLD":"PHASE");number(18,1,FRAME+1);
    if(W[16])interpolate(wave_plot+1280,BASE,W[16]-1,FRAME,0);
    else memcpy(wave_plot+1280,BASE,16);
    // During playback only upload changed trace tiles. A screen or
    // modal transition invalidates the cache on entering the editor.
    if(!playing||!W[64]||memcmp(W+48,wave_plot+1280,16)){
        memcpy(W+48,wave_plot+1280,16);W[64]=1;
        run(25,213);
    }else{
        for(i=0;i<80;i++)tile(2+(i&15),2+(i>>4),128+i);
    }
    for(i=0;i<16;i++)tile(i+2,7,i==FRAME?97:96);
    for(i=0;i<lengths[t];i++){
        x=t*5+i;text(1,8+i,labels[x]);display_value(x,i+8);
    }
    tile(0,y,30);
    if(t==1)text(1,12,W[5]?"FILTER ACTIVE":"CHOOSE FILTER");
    if(t==2)text(1,12,W[10]==4?"SET BITS":W[10]?"SET AMOUNT":"CHOOSE DRIVE");
    if(id==2||id==3||id==6||id==7||id==11||id==12||id==19||id>=21){
        slider(id);
    }
    text(1,14,STATUS==5?"PATCH RESTORED":STATUS==1?"REPLACE BASS WAVE?":STATUS==2?"APPLIED":STATUS==4?"STOP PLAYBACK":
        t==0?"OSCILLATOR":t==1?"CYCLIC FILTER":t==2?"DISTORTION":t==3?"MORPH / 16 FRAMES":"MODULATION");
    text(1,15,PAD_UD ":ROW " PAD_LR ":EDIT");
    text(1,16,STATUS==2?"SEL:TAB A:SAVE AS":STATUS==1?"SEL:TAB A:CONFIRM":"SEL:TAB A:APPLY");
    text(1,17,"B:BACK START:PLAY");
}
// Four independent miniature traces. Rebuild only one strip per update.
extern uint8_t pcm_blocks[4][16];
extern volatile uint8_t pcm_was_active;
static void worm_scope(uint8_t op){
    static const uint8_t fruit[]={20,20,24,24,126,126,222,254,254,254,126,126,126,126,36,36};
    static const uint8_t widths[]={4,8,16,24};
    static uint8_t line[240],last,channel,t,eye,blink;
    uint8_t i,x,y,v,k,j,a,m,u,w,now=(uint8_t)sys_time;
    if(op==53){
        blink=last=now;channel=t=eye=0;
        set_bkg_data(166,1,fruit);memset(line,0,240);
        for(i=0;i<15;i++)line[16*i+8]=line[16*i+9]=255;
        for(i=0;i<4;i++)set_bkg_data(167+15*i,15,line);
        return;
    }
    if(op==51){
        eye=0;memset(screen,0,360);text((20-strlen(project.name))/2,1,project.name);
        text(0,3,"PU1");text(0,5,"PU2");text(0,7,"WAV");text(0,9,"NOI");
        for(i=0;i<60;i++)tile(4+i%15,3+2*(i/15),167+i);
        for(i=0;i<32;i++)tile(6+(i&7),13+(i>>3),128+i);
        return;
    }
    if(op==52){
        memset(attributes,0,360);
        for(i=0;i<4;i++)memset(attributes+60+40*i,i==2?5:i==3?4:i+2,20);
        for(i=0;i<4;i++)memset(attributes+266+20*i,6,8);
        return;
    }
    if(last==now)return;
    last=now;
    if((uint8_t)(now-blink)>=(eye?10:112)){
        blink=now;eye^=1;
        for(j=0;j<2;j++){
            for(x=0;x<3;x++)tile(11+x,13+j,(eye?160+3*j:133+8*j)+x);
            set_bkg_tiles(11,13+j,3,1,screen+271+20*j);
        }
    }
    if(!playing&&t>=4)return;
    t=playing?0:t+1;
    j=channel;channel=(j+1)&3;
    v=playing&&(NR52_REG&(1<<j));
    k=now&31;w=project.inst[2].wave;
    m=j<2?widths[(j?NR21_REG:NR11_REG)>>6]:0;
    a=now|1;
    // Only the LFSR trace is non-periodic. Pulse and wave repeat every 32 pixels.
    for(i=0;i<((v&&j==3)?15:v?4:1);i++){
        uint8_t *d=line+16*i;
        memset(d,0,16);
        for(x=128;x;x>>=1){
            y=4;
            if(v){
                if(j<2)y=k<m?1:6;
                else if(j==3){a=(a>>1)|(((a^(a>>1))&1)<<6);y=1+(a&3)+(a>>6);}
                else if(pcm_was_active){
                    u=0;for(uint8_t z=0;z<4;z++)u+=pcm_blocks[z][k>>1]>>4;
                    y=u<26?7:u>38?0:(39-u)>>1;
                }else if(w>=9&&w<PU_BASS){
                    u=w==9?project.user_wave[k>>1]:bass_cycles[w-FIRST_BASS][k>>1];
                    y=7-((k&1?u&15:u>>4)>>1);
                }else y=!w?(k<16?k:31-k)>>1:w==2?(k<16?1:6):k>>2;
            }
            y<<=1;
            d[y]|=x;d[y+1]|=x;
            if(j<2&&v&&(!k||k==m))for(u=4;u<=10;u+=2)d[u]|=x,d[u+1]|=x;
            k=(k+1)&31;
        }
    }
    if(!v||j!=3){
        if(!v){memcpy(line+16,line,16);memcpy(line+32,line,32);}
        memcpy(line+64,line,64);memcpy(line+128,line,112);
    }
    set_bkg_data(167+15*j,15,line);
}
// Menu shadow: state 2 is a clean snapshot. States 3..82 encode
// one of 16 song bars and 0..4 prepared lanes. Never write project RAM.
extern uint8_t rack_map[],rack_color[],rack_cache_state;
static void follow_cache(uint8_t idle){
    uint8_t base=3+5*song_pos,i,p,x,*out,*notes;
    if(idle==1){
        uint16_t bits=0;
        if((nav!=1&&nav!=2)||song_pos>=16||linkmode||live||dj_next)return;
        if(EX[0x1f87]){
            if(rack_cache_state==2)run(37,13);
            return;
        }
        i=rack_cache_state-base;
        if(i>4)i=0;
        if(i==4)return;
        if(!TAKEN(i)){
            p=source_pat(i);
            out=rack_map+63+60*i;
            notes=project.notes[p&7][i];
            if(p<8&&i==3)for(x=0;x<10;x++)bits|=project.hits[p][x];
            for(x=0;x<16;x++){
                *out++=p<8&&(*notes++||(bits&1))?97:(x&4)?105:96;
                bits>>=1;
            }
            if(_cpu==CGB_TYPE){
                uint8_t *inkrow=rack_color+63+60*i;
                notes=out-16;
                for(x=0;x<16;x++)inkrow[x]=notes[x]==97?(i<2?2+i:i==2?5:4):(x&4)?7:6;
                if(zone&&track==i)inkrow[cursor]=0;
            }
            if(zone&&track==i){out-=16;out[cursor]=out[cursor]==97?104:98;}
        }
        rack_cache_state=base+i+1;
        return;
    }
    // A rapid B, or a new bar mid-preparation, replaces all four
    // partial rows using the same live renderer as the sequencer.
    if(idle==2)goto ink;
    if(!song_mode||song_pos>=16||rack_cache_state!=base+4)run(21,1);
    else{text(14,0,"BAR");number(17,0,song_pos+1);return;}
ink:
    if(_cpu!=CGB_TYPE)return;
    if(!idle)run(1,0);
    for(i=0;i<4;i++)if(!TAKEN(i)){
        out=attributes+103+60*i;
        notes=screen+103+60*i;
        for(x=0;x<16;x++)out[x]=notes[x]==97?(i<2?2+i:i==2?5:4):(x&4)?7:6;
        if(zone&&i==track)out[cursor]=0;
    }
    if(idle==2){
        run(24,69);
        VBK_REG=1;
        for(i=0;i<4;i++)if(!TAKEN(i))set_bkg_tiles(3,5+3*i,16,1,attributes+103+60*i);
        VBK_REG=0;return;
    }
    run(1,0);
    run(24,65);run(26,11);
    run(1,0);
}
void wave_pro(uint8_t op){
    if(op==48){follow_cache(2);return;}
    if(op==47){
        uint8_t y,*row=screen+80;
        for(y=0;y<3;y++,row+=60){
            memset(row+2,0,17);row[9]=peaks[y]?7:6;row[19]=4;
        }
        return;
    }
    if(op==45||op==46){follow_cache(op==45);return;}
    if(op>=50){worm_scope(op);return;}
    if(!op){play_frame(MIX);return;}
    if(op>=8&&op<=14){recipe_io(op);return;}
    if(op==20)init();
    else if(op==21)edit_wave();
    else if(op==24){
        uint8_t n=clock_read(),i,t;
        if(PENDING){if((uint8_t)(n-LAST)>90)dirty=1;return;}
        if(playing||MODE||!W[16]||STATUS==1||(uint8_t)(n-LAST)<(20+W[17]*8))return;
        LAST=n;
        if(TAB<3&&STATUS!=2)return;
        for(i=0;i<4;i++)wave_plot[1312+i]=W[21+i]<<4;
        W[31]++;
        t=at_phase((uint16_t)W[31]<<2,0,W[18],W[20],wave_plot+1312);
        if(W[18]==2&&W[31]>=15)MODE=1;
        if(FRAME!=t){FRAME=W[19]=t;dirty=1;}
    }else draw_wave(op==23);
}
