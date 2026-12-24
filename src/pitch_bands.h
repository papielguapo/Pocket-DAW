// A pitch activity display, not an FFT. The monitor owns wave_plot here.
// Bin edges are half-way between adjacent centres on a log scale,
// expressed as descending periods (131072 / Hz) in pulse register units.
extern volatile uint8_t pcm_was_active;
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
        memset(attributes+180,2,20);memset(attributes+240,2,20);
        memset(attributes+320,8,40);return;
    }
    if(op==32){
        memset(attributes+20,0,340);memset(attributes+20,8,20);
        memset(attributes+36,11,3);memset(attributes+60,2,160);
        for(i=3;i<12;i++)attributes[20*i+4+sel]=1;
        memset(attributes+45,3,3);memset(attributes+49,3,3);memset(attributes+53,3,2);
        memset(attributes+31,11,4);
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
        text(1,14,"PCM");text(11,14,"NOI");
        text(1,16,PAD_LR ":BAND " PAD_UD ":VIEW");text(1,17,proarg?"A:LIVE      B:BACK":"A:HOLD      B:BACK");
        }
        if(!playing)memset(wave_plot,0,12);
    }
    if(op==30){
        if(++wave_plot[13]<3)return;
        wave_plot[13]=0;
        for(i=0;i<12;i++)if(wave_plot[i])--wave_plot[i];
        for(i=0;i<3;i++){
            uint16_t period;
            if(!(active&(1u<<i))||(i==2&&(pcm||PU_LOCK)))continue;
            x=!i&&PU_LOCK?2:i;n=arpnote[x];if(!n||n>96)continue;
            period=i==2?(2048-wave_frequencies[n-1])*2:2048-frequencies[n-1];
            for(b=0;b<11&&period<edges[b];b++){}
            v=(peaks[x]+1)>>1;if(v>8)v=8;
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
    if(!zoom)return;
    if(!proarg){wave_plot[14]=playing&&pcm;wave_plot[15]=playing&&(active&8)&&peaks[3];}
    text(5,14,wave_plot[14]?"ON ":"OFF");text(15,14,wave_plot[15]?"ON ":"OFF");
    if(op==30)set_bkg_tiles(5,14,13,1,screen+285);
}
