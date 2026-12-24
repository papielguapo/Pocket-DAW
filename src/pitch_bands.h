// A pitch activity display, not an FFT. The monitor owns wave_plot here.
// Bin edges are half-way between adjacent centres on a log scale,
// expressed as descending periods (131072 / Hz) in pulse register units.
extern volatile uint8_t pcm_was_active;
uint8_t is_noise(uint8_t kind);
extern uint8_t pcm_blocks[4][16];
// Estimate unpitched PCM activity from sign changes in a 32-sample block.
// The 808 uses its note instead, since the block is too short for sub bass.
static void rhythm_bands(uint8_t active){
    static const uint8_t band[]={0,2,3,4,5,5,5,6,6,6,6,7,7,7,7,7,7,7,8,8,8,8,8,8,8,8,8,8,9,9,9,9};
    uint8_t i,j,v,b,c,last,d;
    if(wave_plot[14])--wave_plot[14];
    if(wave_plot[15])--wave_plot[15];
    for(i=0;i<4;i++)if(pcm_active[i]){
        v=pcm_gain[i]>>4;
        if(v>wave_plot[14])wave_plot[14]=v;
        if(i==2&&!pcm_kind[i]&&!borrowed[i])continue;
        last=pcm_blocks[i][0]>>7;c=0;
        for(j=0;j<16;j++){
            d=pcm_blocks[i][j];
            c+=last^(d>>7);last=(d>>3)&1;c+=last^(d>>7);
        }
        b=band[_cpu==CGB_TYPE?c:c>>1];v=(v+1)>>1;
        if(v>wave_plot[b])wave_plot[b]=v;
    }
    for(i=1;i<=9;i++)if(peaks[3+i]&&is_noise(i)&&peaks[3+i]>wave_plot[15])
        wave_plot[15]=peaks[3+i];
    if((active&8)&&peaks[3]>wave_plot[15])wave_plot[15]=peaks[3];
    if(wave_plot[15]){
        // Broadband noise, weighted toward the NR43 clock's upper range.
        d=NR43_REG;c=d>>4;
        if((d&7)>=4)c+=2;else if((d&7)>=2)c++;
        b=c<=4?11:c>=12?1:16-c-(c>>1);
        v=(wave_plot[15]+1)>>1;
        for(j=0;j<12;j++){
            i=j>b?(j-b)*2:(b-j)>>1;
            if(v>i&&v-i>wave_plot[j])wave_plot[j]=v-i;
        }
    }
}
static void pitch_bands(uint8_t op){
    static const uint16_t edges[]={3277,2072,1311,829,522,330,207,131,83,52,33};
    static const char * const hz[]={"32","50","80","125","200","315","500","800","1250","2000","3150","5000"};
    uint8_t zoom=wave_plot[1363],i,x,y,n,v,b,sel=wave_plot[12],active=NR52_REG,pcm=pcm_was_active;
    if(op==30&&(proedges&(J_LEFT|J_RIGHT))){
        wave_plot[12]=(sel+(proedges&J_LEFT?11:1))%12;dirty=1;return;
    }
    if(!zoom&&op==32){
        memset(attributes+20,0,340);memset(attributes+20,8,20);
        memset(attributes+31,11,8);memset(attributes+40,2,100);
        for(i=2;i<8;i++)attributes[20*i+4+sel]=1;
        memset(attributes+160,5,10);memset(attributes+170,4,10);
        memset(attributes+180,2,20);memset(attributes+240,2,20);
        memset(attributes+320,8,40);return;
    }
    if(op==32){
        memset(attributes+20,0,340);memset(attributes+20,8,20);
        memset(attributes+36,11,3);memset(attributes+60,2,160);
        for(i=3;i<12;i++)attributes[20*i+4+sel]=1;
        memset(attributes+45,3,3);memset(attributes+49,3,3);memset(attributes+53,3,2);
        memset(attributes+31,11,4);
        memset(attributes+280,5,10);memset(attributes+290,4,10);
        memset(attributes+240,3,20);memset(attributes+320,8,40);return;
    }
    if(op==31){
        // Reuse two XY tiles only while the pitch view owns the monitor.
        static const uint8_t columns[]={
            126,126,126,126,126,126,126,126,126,126,126,126,126,126,126,126,
            0,126,0,126,126,0,126,126,126,126,126,126,126,126,126,126
        };
        set_bkg_data(164,2,columns);
        memset(screen+20,0,340);text(1,1,"PITCH RTA");text(16,1,"SIM");
        if(!zoom){
            text(11,1,hz[sel]);text(16,1,"HZ ");
            text(1,7,"32");text(17,7,"5K");text(4+sel,7,PAD_UP);
            for(y=9;y<=12;y+=3){
                text(0,y,y==9?"L":"R");text(2,y+1,"PK");text(9,y+1,"RMS");text(18,y+1,"DB");
            }
            text(1,15,"MIX   12 BANDS SIM");text(1,16,PAD_LR ":BAND " PAD_UD ":VIEW");
            text(1,17,"A:FULL      B:BACK");
        }else{
        text(11,1,proarg?"HOLD":"LIVE");
        text(5,2,"LOW MID HI");text(1,3,"8");text(1,7,"4");text(1,10,"1");
        text(1,11,"32");text(17,11,"5K");text(4+sel,11,PAD_UP);
        text(1,12,"BAND");number(6,12,sel+1);text(10,12,hz[sel]);text(15,12,"HZ");

        text(1,16,PAD_LR ":BAND " PAD_UD ":VIEW");text(1,17,proarg?"A:LIVE      B:BACK":"A:HOLD      B:BACK");
        }
        if(!playing){memset(wave_plot,0,12);wave_plot[14]=wave_plot[15]=0;}
    }
    if(op==30){
        if(++wave_plot[13]<3)return;
        wave_plot[13]=0;
        for(i=0;i<12;i++)if(wave_plot[i])--wave_plot[i];
        rhythm_bands(active);
        for(i=0;i<3;i++){
            uint16_t period;
            if(i==2){
                if(PU_LOCK)continue;
                if(pcm){if(!pcm_active[2]||pcm_kind[2]||borrowed[2])continue;}
                else if(!(active&4))continue;
            }else if(!(active&(1u<<i)))continue;
            x=!i&&PU_LOCK?2:i;n=arpnote[x];if(!n||n>96)continue;
            period=i==2?(2048-wave_frequencies[n-1])*2:2048-frequencies[n-1];
            for(b=0;b<11&&period<edges[b];b++){}
            v=peaks[x];
            if(!v&&i<2&&remaining[x])v=(i?NR22_REG:NR12_REG)>>4;
            if(i==2&&pcm)v=pcm_gain[2]>>4;
            if(!v&&i==2&&!pcm&&(NR32_REG&96))v=16>>(((NR32_REG>>5)&3)-1);
            v=(v+1)>>1;if(v>8)v=8;
            if(v>wave_plot[b])wave_plot[b]=v;
        }
    }
    for(y=zoom?3:2;y<(zoom?11:7);y++){
        static const uint8_t thresholds[]={8,6,4,3,1};
        v=zoom?11-y:thresholds[y-2];
        for(x=0;x<12;x++){
            uint8_t top=zoom?v+1:y==2?9:thresholds[y-3];
            tile(4+x,y,wave_plot[x]<v?0:wave_plot[x]<top?165:164);
        }
        if(op==30)set_bkg_tiles(4,y,12,1,screen+20*y+4);
    }
    y=zoom?14:8;
    if(op==31){text(0,y,"PCM");text(10,y,"NOI");}
    for(i=0;i<2;i++){
        x=4+10*i;
        for(b=0;b<5;b++)tile(x+b,y,wave_plot[14+i]>3*b?162:161);
        if(op==30)set_bkg_tiles(x,y,5,1,screen+20*y+x);
    }
}
