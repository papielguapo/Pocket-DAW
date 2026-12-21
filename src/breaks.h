// Independent pulse, PCM and noise arrangements. Reserve WAV attacks for
// the kick and fill the remaining space with bass notes.
static void breaks(uint8_t dark){
    static const uint8_t form[]={0,1,2,3,4,5,4,6,1,7,4,5,6,4,5,7};
    static const uint16_t kicks[]={0x0405,0x0541,0x0425,0x0441,0x0505,0x2481,0x0905,0x0041};
    static const uint16_t snare[]={0x1090,0x4810,0x1290,0xe090,0x1090,0x5090,0x24b0,0xf290};
    static const uint8_t line[2][8]={
        {8,8,6,4,8,11,6,3},{6,6,2,1,6,6,9,1}
    };
    static const uint8_t notes[2][8]={
        {0,7,10,12,15,10,7,3},{0,12,7,3,0,15,12,7}
    };
    uint8_t i,x,t,k,r,b,ch,v,p,l;
    uint16_t kick,sn,hat,bit;
    strcpy(project.name,dark?"CHOPPA DARK":"AMEN CUTS");
    project.bpm=dark?155:174;
    project.inst[0].duty=dark?1:2;project.inst[0].volume=dark?7:6;
    project.inst[1].duty=dark?0:1;project.inst[1].decay=dark?1:2;
    if(!dark){project.inst[2].wave=PU_BASS;project.inst[2].duty=2;}
    project.inst[2].volume=13;project.inst[3].volume=14;
    project.song[8]=dark?6:1;
    PRO_BANK(4);MIX->drive=dark?6:2;MIX->swing=dark?0:2;
    if(!dark)for(i=9;i<=12;i++)if(i!=11)MIX->mute[i]=i==9?36:i==10?8:80;
    MIX->scale=scale=1;MIX->root=root=dark?5:7;
    for(i=4;i<13;i++)if(i!=7&&i!=9&&i!=10&&i!=12)MIX->mute[i]=2;
    PRO_BANK(3);
    for(i=0;i<8;i++){
        b=line[dark][i];
        kick=dark?(i==7?0x0011:0x1111):kicks[i];
        sn=dark?(i==7?0xee10:0x1010):snare[i];
        hat=(dark?(i>=4?0xcccc:0x4444):(i>=4?0xffff:0x5555))&~sn;
        project.hits[i][4]=kick;project.hits[i][7]=sn;
        if(i==4||i==0){project.hits[i][9]=1;hat&=0xfffe;}
        project.hits[i][6]=hat;
        for(t=0;t<16;t++){
            bit=1u<<t;
            if(dark&&(t&3)==2){
                project.notes[i][0][t]=b+24+((t&4)?7:0);
                project.lengths[i][0][t]=dark?1:3;
            }
            if((dark?0x4942:0x24a4)&bit){
                project.notes[i][1][t]=b+36+notes[dark][((t>>1)+i)&7];
                project.lengths[i][1][t]=1;
            }
            if(!(kick&bit)&&((dark?(i>=4?0x6666:0x2222):0x494a)&bit)){
                project.notes[i][2][t]=b+(t>=12&&(i&1)?12:0);
                for(l=1;l<3&&t+l<16&&!((kick|(dark?0x6666:0x494a))&(1u<<(t+l)));l++);
                project.lengths[i][2][t]=l;
            }
            if(!((sn|hat)&bit))continue;
            k=(sn&bit)?7:6;r=(t==15&&i>=3)?(i==7?3:2):0;
            LANE(i,k)[t]=(r<<6)|(k==7?((t&3)?21:25):((t&2)?29:25));
            v=k==7?((t&3)?9:16):((t&1)?6:11);
            if(r)v=32+12;
            PRO_BANK(4);MIX->pat[i].velocity[3+k][t]=v|(k==6?((t&4)?64:128):0);PRO_BANK(3);
        }
    }
    for(x=0;x<16;x++){
        p=form[x];if(x<8)project.song[x]=p;
        for(ch=0;ch<4;ch++){
            v=p;
            if((x<2&&ch==2)||(x==0&&ch==1)||(x==8&&ch>=2)||(x==9&&ch==2)||(x==15&&ch==0))v=15;
            clip_set(ch,x,v);
        }
    }
}
