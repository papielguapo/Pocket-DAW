// Bank 21. The monitor owns wave_plot while it is on screen.
// No rendering or meter work runs in an audio interrupt.
extern uint8_t pcm_blocks[4][16];
extern volatile uint8_t pcm_was_active;
static const char * const inputs[]={"MIX","PU1","PU2","WAV","NOI"};
static uint8_t source,held[4],strength[4],chip,freeze,beam;
#define XY wave_plot
#define gridbuf (wave_plot+576)
#define scopebuf (wave_plot+1152)
#define traceL ((int8_t*)wave_plot+1200)
#define traceR ((int8_t*)wave_plot+1220)
#define taps (wave_plot+1250)
#define phases (wave_plot+1300)
#define samples (wave_plot+1320)
#define largeXY wave_plot[1363]

#define largeGrid (wave_plot+1400)
// Four subcells per tile. Preserve overlapping traces until the last hit expires.
#define modeXY wave_plot[1360]
#define headVU wave_plot[1361]
#define PCM12 (*(volatile uint8_t*)0xff76)
#define PCM34 (*(volatile uint8_t*)0xff77)
#define visits wave_plot
#define dots (wave_plot+800)
#define pathX (wave_plot+1630)
#define pathY (wave_plot+1702)
static const uint8_t diamondTiles[]={
    0,128,0,64,0,32,0,16,0,8,0,4,0,2,0,1,
    0,1,0,2,0,4,0,8,0,16,0,32,0,64,0,128,
    1,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,34,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    112,112,112,112,112,112,112,112,0,0,0,0,0,0,0,0,
    7,7,7,7,7,7,7,7,0,0,0,0,0,0,0,0,
    119,119,119,119,119,119,119,119,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,112,112,112,112,112,112,112,112,
    112,112,112,112,112,112,112,112,112,112,112,112,112,112,112,112,
    7,7,7,7,7,7,7,7,112,112,112,112,112,112,112,112,
    119,119,119,119,119,119,119,119,112,112,112,112,112,112,112,112,
    0,0,0,0,0,0,0,0,7,7,7,7,7,7,7,7,
    112,112,112,112,112,112,112,112,7,7,7,7,7,7,7,7,
    7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
    119,119,119,119,119,119,119,119,7,7,7,7,7,7,7,7,
    0,0,0,0,0,0,0,0,119,119,119,119,119,119,119,119,
    112,112,112,112,112,112,112,112,119,119,119,119,119,119,119,119,
    7,7,7,7,7,7,7,7,119,119,119,119,119,119,119,119,
    119,119,119,119,119,119,119,119,119,119,119,119,119,119,119,119,
    0,128,0,64,0,32,0,16,0,8,0,4,0,2,0,1,
    112,240,112,112,112,112,112,112,0,8,0,4,0,2,0,1,
    7,135,7,71,7,39,7,23,0,8,0,4,0,2,0,1,
    119,247,119,119,119,119,119,119,0,8,0,4,0,2,0,1,
    0,128,0,64,0,32,0,16,112,120,112,116,112,114,112,113,
    112,240,112,112,112,112,112,112,112,120,112,116,112,114,112,113,
    7,135,7,71,7,39,7,23,112,120,112,116,112,114,112,113,
    119,247,119,119,119,119,119,119,112,120,112,116,112,114,112,113,
    0,128,0,64,0,32,0,16,7,15,7,7,7,7,7,7,
    112,240,112,112,112,112,112,112,7,15,7,7,7,7,7,7,
    7,135,7,71,7,39,7,23,7,15,7,7,7,7,7,7,
    119,247,119,119,119,119,119,119,7,15,7,7,7,7,7,7,
    0,128,0,64,0,32,0,16,119,127,119,119,119,119,119,119,
    112,240,112,112,112,112,112,112,119,127,119,119,119,119,119,119,
    7,135,7,71,7,39,7,23,119,127,119,119,119,119,119,119,
    119,247,119,119,119,119,119,119,119,127,119,119,119,119,119,119,
    0,1,0,2,0,4,0,8,0,16,0,32,0,64,0,128,
    112,113,112,114,112,116,112,120,0,16,0,32,0,64,0,128,
    7,7,7,7,7,7,7,15,0,16,0,32,0,64,0,128,
    119,119,119,119,119,119,119,127,0,16,0,32,0,64,0,128,
    0,1,0,2,0,4,0,8,112,112,112,112,112,112,112,240,
    112,113,112,114,112,116,112,120,112,112,112,112,112,112,112,240,
    7,7,7,7,7,7,7,15,112,112,112,112,112,112,112,240,
    119,119,119,119,119,119,119,127,112,112,112,112,112,112,112,240,
    0,1,0,2,0,4,0,8,7,23,7,39,7,71,7,135,
    112,113,112,114,112,116,112,120,7,23,7,39,7,71,7,135,
    7,7,7,7,7,7,7,15,7,23,7,39,7,71,7,135,
    119,119,119,119,119,119,119,127,7,23,7,39,7,71,7,135,
    0,1,0,2,0,4,0,8,119,119,119,119,119,119,119,247,
    112,113,112,114,112,116,112,120,119,119,119,119,119,119,119,247,
    7,7,7,7,7,7,7,15,119,119,119,119,119,119,119,247,
    119,119,119,119,119,119,119,127,119,119,119,119,119,119,119,247,
};
static void dot(uint8_t x,uint8_t y,uint8_t add){
    uint8_t *count=visits+28u*y+x,k,mask,t;
    if(add){if((*count)++)return;}
    else if(--(*count))return;
    k=(y>>1)*14+(x>>1);mask=1<<((x&1)+2*(y&1));
    dots[k]^=mask;t=largeGrid[k];if(dots[k])t=(t==200?222:t==201?238:206)+dots[k];
    set_bkg_tiles(3+(x>>1),2+(y>>1),1,1,&t);
}
static const uint8_t bars_art[]={
    0,0,126,0,126,0,126,0,126,0,126,0,126,0,0,0,
    0,0,0,126,126,126,126,126,126,126,126,126,0,126,0,0,
    0,0,0,126,0,66,0,66,0,66,0,66,0,126,0,0
};
static void point(uint8_t *buf,uint8_t x,uint8_t y,uint8_t shade){
    uint8_t *q=buf+96u*(y>>3)+16*(x>>3)+2*(y&7),mask=128>>(x&7);
    if(shade&1)q[0]|=mask;
    if(shade&2)q[1]|=mask;
}
// A view switch should not hold the transport for a full XY upload.
// The monitor owns wave_plot. Playback uses bank 3 and separate PCM blocks.
static void scope_tiles(uint8_t first,uint8_t count,const uint8_t *tiles){
    uint8_t batch=_cpu==CGB_TYPE?18:9;
    while(playing&&count>batch){
        set_bkg_data(first,batch,tiles);
        run(1,0);
        first+=batch;count-=batch;tiles+=16u*batch;
    }
    set_bkg_data(first,count,tiles);
    if(playing)run(1,0);
}
static void grid_init(void){
    run(34,18);
    if(playing)run(1,0);
    scope_tiles(164,36,XY);
}
static int8_t bound(int16_t v){return v>11?11:v< -11?-11:v;}
// Reconstruct simultaneous left and right points when PCM taps are absent.
static int8_t model(uint8_t j,uint8_t i){
    static const uint8_t widths[]={4,8,16,24};
    uint8_t v,k,a,n,w=project.inst[2].wave;
    if(!strength[j])return 0;
    if(j==3){
        a=phases[3];phases[3]=(a>>1)|(((a^(a>>1))&1)<<6);
        return (a&1)?strength[3]:-(int8_t)strength[3];
    }
    if(j==2&&pcm_was_active){
        v=0;for(k=0;k<4;k++)v+=pcm_blocks[k][i&15]>>4;
        return bound((int16_t)v-32);
    }
    if(!j&&PU_LOCK)j=2;
    n=arpnote[j];if(!n||n>96)n=25;
    phases[j]+=2+(n>>3);k=phases[j]&31;
    if(j<2||PU_LOCK){
        v=strength[j==2?0:j];
        return k<widths[project.inst[j].duty&3]?v:-(int8_t)v;
    }
    v=k>>1;
    if(w>=9&&w<PU_BASS){a=w==9?project.user_wave[v]:bass_cycles[w-FIRST_BASS][v];v=k&1?a&15:a>>4;}
    else if(!w)v=k<16?k:31-k;
    else if(w==2)v=v<8?15:0;
    return (((int16_t)v-8)*strength[2])>>3;
}
static void capture_pair(void){
    uint8_t i,j,a,b,route=NR51_REG;
    int16_t l,r,sumL=0,sumR=0;
    int8_t v;
    chip=0;
    if(_cpu==CGB_TYPE){
        for(i=0;i<36;i+=2){taps[i]=PCM12;taps[i+1]=PCM34;}
        for(i=0;i<18;i++){
            a=taps[2*i];b=taps[2*i+1];l=r=0;
            for(j=0;j<4;j++){
                if(source&&j+1!=source)continue;
                v=j==0?a&15:j==1?a>>4:j==2?b&15:b>>4;
                if(route&(16u<<j))l+=v;
                if(route&(1u<<j))r+=v;
            }
            traceL[i]=l;traceR[i]=r;sumL+=l;sumR+=r;
            if(l!=traceL[0]||r!=traceR[0])chip=1;
        }
    }
    if(chip){
        sumL=(sumL+9)/18;sumR=(sumR+9)/18;
        for(i=0;i<18;i++){
            traceL[i]=bound(traceL[i]-sumL);traceR[i]=bound(traceR[i]-sumR);
        }
    }
}
// The DMG has no PCM tap registers. Plot one modelled stereo point per update.
static void mono_scope(void){
    uint8_t i,x,y,route=NR51_REG;
    int8_t l=0,r=0,v;
    for(i=0;i<4;i++){
        if(source&&source!=i+1)continue;
        v=peaks[i]>>1;
        if(!v)continue;
        phases[i]+=i*2+3;
        if(phases[i]&16)v=-v;
        if(route&(16u<<i))l+=v;
        if(route&(1u<<i))r+=v;
    }
    l=bound(l);r=bound(r);
    x=13+((r-l)>>1);y=13-((r+l)>>1);
    dot(pathX[beam],pathY[beam],0);
    pathX[beam]=x;pathY[beam]=y;dot(x,y,1);
    if(++beam==72)beam=0;
}
static void sweep(void){
    uint8_t i,j,a,b,lo,hi,x,y,*col=scopebuf;
    int8_t v,l=0,r=0;
    if(!beam){uint8_t old=chip;capture_pair();if((!largeXY||!modeXY)&&old!=chip){text(16,1,chip?"APU":"SIM");set_bkg_tiles(16,1,3,1,screen+36);}}
    if(chip){l=traceL[beam];r=traceR[beam];}
    else for(j=0;j<4;j++){
        if(source&&source!=j+1)continue;
        v=model(j,beam);
        if(NR51_REG&(16u<<j))l+=v;
        if(NR51_REG&(1u<<j))r+=v;
    }
    l=bound(l);r=bound(r);
    if(largeXY&&modeXY){
        uint8_t k=beam*4,prev=k?k-1:71;
        x=13+((r-l)*6)/11;y=13-((r+l)*6)/11;

        a=pathX[prev];b=pathY[prev];
        if(a==255){a=x;b=y;}
        for(i=1;i<=4;i++,k++){
            if(pathX[k]!=255)dot(pathX[k],pathY[k],0);
            pathX[k]=(a*(4-i)+x*i+2)>>2;
            pathY[k]=(b*(4-i)+y*i+2)>>2;
            dot(pathX[k],pathY[k],1);
        }

    }else if(modeXY){
        x=23-l+r;y=23-l-r;
        point(XY,x,y,3);point(XY,x+1,y,3);point(XY,x,y+1,3);point(XY,x+1,y+1,3);
        // Publish the current dot immediately. Retire two tiles per sweep
        // instead of blocking on a full row or wiping a freshly drawn dot.
        i=(y>>3)*6+(x>>3);
        set_bkg_data(164+i,1,XY+16u*i);
        i=beam*2;
        set_bkg_data(164+i,2,XY+16u*i);
        memcpy(XY+16u*i,gridbuf+16u*i,32);
    }else{
        // Reuse the same 18-column sweep. Only one column is uploaded.
        uint8_t height=largeXY?7:3;
        memset(col,0,height*2);
        for(j=0;j<2;j++,col+=height){
            a=phases[4+j];b=largeXY?13-(j?r:l):(11-(j?r:l))>>1;phases[4+j]=b;
            lo=a>>2;hi=b>>2;
            if(lo==hi)col[lo]=128+4*(a&3)+(b&3);
            else{
                col[lo]=(lo<hi?144:148)+(a&3);col[hi]=(lo<hi?152:156)+(b&3);
                for(i=(lo<hi?lo:hi)+1;i<(lo<hi?hi:lo);i++)col[i]=160;
            }
        }
        set_bkg_tiles(1+beam,2,1,height*2,scopebuf);
    }
    if(++beam==18)beam=0;
}
// Peak of routed voices and RMS of eight recent envelope readings.
// dB reference = full 4-bit level (15). No claim of analog calibration.
static void db(uint8_t x,uint8_t y,uint16_t energy){
    static const uint16_t threshold[]={1605,1275,1013,805,640,508,404,321,255,203,161,128,102,81,64,51,41,33,26,21,17,13,11,9,7,6,5,4,3,2,2,2,1};
    uint8_t d=0;
    if(!energy){text(x,y,"-INF");return;}
    while(d<32&&energy<threshold[d])d++;
    text(x,y,d?" -":"  ");number(x+2,y,d);
}
static void stereo(uint8_t refresh){
    uint8_t i,x,side,v,p,j,route=NR51_REG,active=NR52_REG;
    uint8_t level[2]={0,0};
    strength[0]=peaks[TAKEN(0)?2:0];strength[1]=peaks[TAKEN(1)?2:1];
    strength[2]=PU_LOCK?0:peaks[2];strength[3]=0;
    for(j=4;j<13;j++){
        if(!peaks[j])continue;
        i=(j>=9||(j==7&&is_noise(4)))?3:2;
        if(peaks[j]>strength[i])strength[i]=peaks[j];
    }
    for(i=0;i<4;i++){
        v=strength[i];
        if(!playing||((!largeXY||_cpu==CGB_TYPE)&&!(active&(1u<<i))))v=0;
        strength[i]=v;
        if(!v||(source&&source!=i+1))continue;
        if((route&(16u<<i))&&level[0]<v)level[0]=v;
        if((route&(1u<<i))&&level[1]<v)level[1]=v;
    }
    if(largeXY)return;
    // The stereo snapshot is complete. Let the sequencer run before
    // calculating the two RMS readouts, especially on single-speed DMG.
    if(playing)run(1,0);
    for(side=0;side<2;side++){
        if(side&&playing&&!refresh)run(1,0);
        uint8_t y=side?12:9,*dst=screen+20u*y+2,*history=samples+side*8;
        uint16_t sum=0;
        v=level[side];if(v>15)v=15;
        if(refresh&&v+1<history[(headVU+7)&7])v=history[(headVU+7)&7]-1;
        if(refresh&&(headVU&1)!=side&&v!=history[(headVU+7)&7]){
            for(x=0;x<16;x++)dst[x]=v&&x<=v?162:held[side]&&x==held[side]?163:161;
            set_bkg_tiles(2,y,16,1,dst);
        }
        history[headVU]=v;
        // Stagger the more expensive numeric display across the two sides.
        if(refresh&&(headVU&1)!=side)continue;
        for(j=0;j<8;j++)sum+=history[j]*history[j];
        p=held[side];
        if(!playing){p=0;sum=0;}
        else if(v>=p){p=v;held[side+2]=3;}
        else if(held[side+2])--held[side+2];else --p;
        held[side]=p;
        db(4,y+1,8u*p*p);db(12,y+1,sum);
        for(x=0;x<16;x++)dst[x]=v&&x<=v?162:p&&x==p?163:161;
        if(refresh)set_bkg_tiles(0,y,20,2,dst-2);
    }
    headVU=(headVU+1)&7;
}
extern uint16_t phase,consumed;
static void monitor_view(uint8_t op){
    uint8_t i,x,y,e=proedges;
    if(op==9){
        largeXY=source=freeze=0;run(11,16);memset(wave_plot,0,1362);
        set_bkg_data(161,3,bars_art);modeXY=1;phases[3]=91;return;
    }
    if(modeXY==2){
        if(op==6&&(e&J_B)){
            if(largeXY)largeXY=freeze=0;else nav=0;
            dirty=b_used=1;return;
        }
        if(op==6&&(e&(J_UP|J_DOWN))){
            modeXY=(e&J_DOWN)?1:0;largeXY=freeze=0;dirty=1;
            return;
        }
        if(op==6&&(e&J_SELECT)){nav=1;dirty=1;return;}
        if(op==6&&!e&&(!playing||dirty||freeze||prokeys||phase>step_limit-(step_limit>>2)))return;
        if(op==6&&(e&J_A)){if(!largeXY)largeXY=1;else freeze^=1;dirty=1;return;}
        if(op==6&&(e&J_START)){freeze=0;transport();dirty=1;return;}
        proarg=freeze;run(12,op+24);
        if(!largeXY){
            if(op==7){source=headVU=0;memset(samples,0,16);memset(held,0,4);stereo(0);}
            else if(op==6&&wave_plot[13]==1&&!e)stereo(1);
        }
        return;
    }
    if(op==6){
        if(largeXY&&(e&J_B)){largeXY=freeze=0;dirty=b_used=1;return;}
        if(!largeXY&&(e&J_A)){freeze=0;largeXY=dirty=1;return;}
        if(e&J_B){nav=0;dirty=b_used=1;return;}
        if(e&J_SELECT){nav=1;dirty=1;return;}
        if(e&J_START){freeze=0;transport();return;}
        if(e&15){
            if(e&(J_LEFT|J_RIGHT))source=(source+(e&J_LEFT?4:1))%5;
            else {
                largeXY=0;modeXY=(modeXY+(e&J_DOWN?2:1))%3;
                if(modeXY==2){memset(wave_plot,0,16);wave_plot[12]=3;}
            }
            freeze=0;dirty=1;return;
        }
        if((e&J_A)&&playing&&!dirty){
            freeze^=1;if(largeXY){text(3,17,freeze?"LIVE":"HOLD");set_bkg_tiles(3,17,4,1,screen+343);return;}text(1,1,freeze?"HOLD ":"SCOPE");text(3,17,freeze?"LIVE":"HOLD");
            set_bkg_tiles(1,1,5,1,screen+21);set_bkg_tiles(3,17,4,1,screen+343);
        }
        if(!dirty&&playing&&!freeze&&!prokeys){
            // Leave time for the next sequencer step after a long audio tick.
            if(largeXY&&modeXY&&_cpu!=CGB_TYPE){if(phase<step_limit-(step_limit>>2))mono_scope();return;}
            if((!largeXY||!modeXY)&&((int16_t)(clock_read()-consumed)>7||phase>step_limit-(step_limit>>2)))return;
            if(!largeXY&&(beam&1)&&!wave_plot[1362]){wave_plot[1362]=1;stereo(1);return;}
            wave_plot[1362]=0;
            if(largeXY&&!(beam%3))stereo(1);
            sweep();
            if(_cpu==CGB_TYPE&&largeXY&&!(beam%2)&&(uint16_t)(clock_read()-consumed)<4)sweep();
        }
    }else if(op==7){
        memset(screen+20,0,340);memset(samples,0,16);memset(held,0,4);
        text(1,1,freeze?"HOLD ":"SCOPE");tile(8,1,28);text(10,1,inputs[source]);tile(14,1,30);
        wave_plot[1362]=chip=headVU=beam=0;phases[4]=phases[5]=5;
        if(largeXY&&!modeXY){
            phases[4]=phases[5]=13;
            text(0,5,"L");text(0,12,"R");text(16,1,"SIM");
            text(1,16,PAD_LR ":SOURCE " PAD_UD ":VIEW");
            text(1,17,playing?"A:HOLD      B:BACK":"START:PLAY  B:BACK");
            stereo(0);return;
        }
        if(largeXY){
            memset(screen+20,0,340);
            memset(visits,0,996);memset(pathX,13,144);
            // Start the whole trail at stereo centre with matching reference counts.
            visits[28*13+13]=72;dots[6*14+6]=8;
            scope_tiles(200,54,diamondTiles);
            for(y=0;y<14;y++){
                uint8_t *out=screen+43+20u*y,*grid=largeGrid+14u*y;
                for(x=0;x<14;x++){
                    i=x+y==6||x+y==20?201:x==7+y||y==7+x?200:x==6?202:y==6?203:0;
                    *grid++=i;*out++=i;
                }
                if(playing&&!(y&3))run(1,0);
            }
            tile(9,8,214);text(1,1,"XY");text(8,1,inputs[source]);text(0,4,"L");text(19,4,"R");
            text(1,16,PAD_LR ":SOURCE " PAD_UD ":VIEW");
            text(1,17,playing?"A:HOLD      B:BACK":"START:PLAY  B:BACK");return;
        }
        if(modeXY){
            grid_init();
            for(y=0;y<6;y++)for(x=0;x<6;x++)tile(7+x,y+2,164+y*6+x);
            text(3,3,"L");text(16,3,"R");text(1,6,"SIDE");text(15,6,"SIDE");
        }else{
            for(y=2;y<8;y++)memset(screen+y*20+1,0,18);
            text(0,3,"L");text(0,6,"R");
        }
        if(playing)run(1,0);
        text(16,1,chip?"APU":"SIM");
        for(y=9;y<=12;y+=3){
            text(0,y,y==9?"L":"R");text(2,y+1,"PK");text(9,y+1,"RMS");text(18,y+1,"DB");
        }
        for(i=0;i<4;i++)text(1+i*5,15,inputs[i+1]);
        text(1,16,PAD_LR ":SOURCE " PAD_UD ":VIEW");
        text(1,17,"A:FULL      B:BACK");
        stereo(0);
    }else{
        if(largeXY){memset(attributes+20,2,300);if(!modeXY){memset(attributes+20,8,20);memset(attributes+28,9,7);memset(attributes+36,11,3);}memset(attributes+320,8,40);return;}memset(attributes+20,8,20);memset(attributes+28,9,7);
        memset(attributes+36,11,3);memset(attributes+40,2,120);

        memset(attributes+160,0,200);
        for(i=0;i<4;i++)memset(attributes+301+i*5,source==i+1?9:8,3);
        for(y=9;y<=12;y+=3){
            attributes[20*y]=2;
            for(x=2;x<18;x++)attributes[20*y+x]=x>=16?4:x>=13?1:2;
            memset(attributes+20*y+24,2,4);memset(attributes+20*y+32,2,4);
        }
        memset(attributes+320,8,40);
    }
}
