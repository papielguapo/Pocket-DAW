// Called from the foreground only. No drawing or extra work in the audio ISR.
extern uint8_t pcm_blocks[4][16];
extern volatile uint8_t pcm_was_active;
static const char * const inputs[]={"MIX","PU1","PU2","WAV","NOI"};
static uint8_t source,held[4],strength[4],chip,freeze;
static uint8_t beam,previous,lane;
#define TRACE (wave_plot+1800)
#define PCM12 (*(volatile uint8_t*)0xff76)
#define PCM34 (*(volatile uint8_t*)0xff77)

// Capture a short burst before panning. A DMG and some emulators lack
// these registers. Require variation before using their readings.
static void scope_live(void){
    uint8_t i,a,b,v,*pair=wave_plot+1840;
    int16_t sum=0,s;
    if(_cpu!=CGB_TYPE)return;
    for(i=0;i<36;i+=2){pair[i]=PCM12;pair[i+1]=PCM34;}
    for(i=0;i<18;i++){
        a=pair[i*2];b=pair[i*2+1];
        if(a!=pair[0]||b!=pair[1])chip=1;
        v=source==1?a&15:source==2?a>>4:source==3?b&15:source==4?b>>4:
            (a&15)+(a>>4)+(b&15)+(b>>4);
        TRACE[i]=v;sum+=v;
    }
    if(!chip)return;
    sum=(sum+9)/18;
    for(i=0;i<18;i++){
        s=(int16_t)TRACE[i]-sum;
        if(!source)s>>=1;
        TRACE[i]=s>11?0:s< -12?23:11-s;
    }
}
// Reconstruct a point from the PCM block, note pitch and noise level.
static uint8_t model_point(uint8_t i){
    static const uint8_t widths[]={4,8,16,24};
    static uint8_t pos[3],lfsr=91;
    uint8_t j,k,w,a,n,v,wave=project.inst[2].wave;
    int16_t s=0;
    for(j=0;j<3;j++){
        if(source&&source!=j+1)continue;
        n=arpnote[j];if(n<1||n>96)n=25;
        pos[j]+=2+(n>>3);k=pos[j]&31;
        if(j<2){
            s+=k<widths[project.inst[j].duty&3]?strength[j]:-(int16_t)strength[j];
        }else if(pcm_was_active){
            v=0;
            for(w=0;w<4;w++){
                a=pcm_blocks[w][i&15];v+=a>>4;
            }
            s+=v<24?-8:v>39?7:(int16_t)v-32;
        }else{
            v=k>>1;
            if(wave==PU_BASS)v=k<widths[project.inst[2].duty]?15:0;
            else if(wave>=9){a=wave==9?project.user_wave[v]:bass_cycles[wave-FIRST_BASS][v];v=k&1?a&15:a>>4;}
            else if(!wave)v=v<8?2*v:30-2*v;
            else if(wave==2)v=v<8?15:0;
            s+=(((int16_t)v-8)*strength[2])>>3;
        }
    }
    if(!source||source==4){
        lfsr=(lfsr>>1)|(((lfsr^(lfsr>>1))&1)<<6);
        s+=(lfsr&1)?strength[3]:-(int16_t)strength[3];
    }
    if(!source)s>>=1;
    return s>11?0:s< -12?23:11-s;
}
// Each column takes six tile references, leaving time for sequencer ticks.
static void sweep(void){
    uint8_t i,v,a,b,lo,hi,x=beam+1,*col=wave_plot+1900;
    if(!beam&&_cpu==CGB_TYPE){
        uint8_t was=chip;scope_live();
        if(was!=chip){text(16,1,"APU");set_bkg_tiles(16,1,3,1,screen+36);}
    }
    v=chip?TRACE[beam]:model_point(beam);
    a=previous>>2;b=v>>2;
    memset(col,161,6);
    if(a==b)col[a]=128+4*(previous&3)+(v&3);
    else{
        lo=a<b?a:b;hi=a<b?b:a;
        for(i=lo+1;i<hi;i++)col[i]=160;
        col[a]=(a<b?144:148)+(previous&3);col[b]=(a<b?152:156)+(v&3);
    }
    set_bkg_tiles(x,2,1,6,col);
    previous=v;if(++beam==18)beam=0;
}
static void meter(uint8_t i,uint8_t live_update){
    uint8_t x,y,j,t,v=0,p,*dst;
    if(playing){
        if(i<2)v=peaks[i];
        else if(i==2){
            v=peaks[2];for(j=4;j<9;j++)if(peaks[j]>v)v=peaks[j];
        }else for(j=9;j<13;j++)if(peaks[j]>v)v=peaks[j];
    }
    strength[i]=v;p=held[i];
    if(!playing)p=0;
    else if(v>=p)p=v;
    else --p;
    held[i]=p;x=1+5*i;
    dst=screen+300+x;
    for(y=0;y<8;y++,dst-=20){
        t=236+3*((v>2*y)+(v>2*y+1));
        if(p>v&&p>2*y&&p<=2*y+2)t+=p-2*y;
        if(!live_update||*dst!=t){
            dst[0]=dst[1]=dst[2]=t;
            if(live_update)set_bkg_tiles(x,15-y,3,1,dst);
        }
    }
}
void monitor(uint8_t op){
    uint8_t i,x,y,e=proedges;
    if(op==9){source=freeze=0;run(11,16);run(11,17);memset(held,0,4);return;}
    if(op==6){
        if(e&J_B){nav=0;dirty=b_used=1;return;}
        if(e&J_SELECT){nav=1;dirty=1;return;}
        if(e&J_START){freeze=0;transport();return;}
        if(e&(J_LEFT|J_RIGHT)){
            source=(source+(e&J_LEFT?4:1))%5;beam=0;previous=11;
            text(10,1,inputs[source]);set_bkg_tiles(10,1,3,1,screen+30);
            if(_cpu==CGB_TYPE){
                for(i=0;i<4;i++)memset(attributes+321+5*i,source==i+1?9:8,3);
                VBK_REG=1;set_bkg_tiles(1,16,18,1,attributes+321);VBK_REG=0;
            }
            if(freeze)e|=J_A;
        }
        if((e&J_A)&&playing&&!dirty){
            freeze^=1;
            text(1,1,freeze?"HOLD ":"SCOPE");text(3,17,freeze?"LIVE":"HOLD");
            set_bkg_tiles(1,1,5,1,screen+21);set_bkg_tiles(3,17,4,1,screen+343);
        }
        if(!dirty&&playing&&!freeze){
            meter(lane,1);lane=(lane+1)&3;sweep();
            if(_cpu==CGB_TYPE)sweep();
        }
    }else if(op==7){
        memset(screen+20,0,340);
        text(1,1,freeze?"HOLD ":"SCOPE");tile(8,1,28);text(10,1,inputs[source]);tile(14,1,30);
        beam=0;previous=11;
        for(y=2;y<8;y++)memset(screen+y*20+1,y==4?143:161,18);
        text(16,1,chip?"APU":"SIM");
        for(i=0;i<4;i++)text(1+i*5,16,inputs[i+1]);
        text(1,17,playing?freeze?"A:LIVE      B:BACK":"A:HOLD      B:BACK":"START:PLAY  B:BACK");
        for(i=0;i<4;i++)meter(i,0);
    }else{
        memset(attributes+20,8,20);memset(attributes+28,9,7);
        memset(attributes+36,11,3);memset(attributes+40,2,120);
        memset(attributes+160,0,200);
        for(i=0;i<4;i++){
            x=1+i*5;memset(attributes+320+x,source==i+1?9:8,3);
            for(y=8;y<16;y++)memset(attributes+y*20+x,y==8?5:y<11?1:2,3);
        }
        memset(attributes+340,8,20);
    }
}
