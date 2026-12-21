// Bank 10. Four modulation bytes remain compatible with songs and presets.
// m2 bits 2..3 select a voicing, m3 bits 2..7 hold three two-bit indexes.
// The spare bit 3 of vibrato and rate encodes the table clock.
static const uint8_t offsets[4][4]={
    {0,3,7,12},{0,4,7,12},{0,5,7,12},{0,7,10,19}
};
static uint8_t table_pitch(const uint8_t *m,uint8_t step){
    return step?offsets[(m[2]>>2)&3][(m[3]>>(step*2))&3]:0;
}
static uint8_t table_rate(const uint8_t *m){
    return ((m[0]&8)>>3)|((m[1]&8)>>2);
}
static void table_edit(void){
    uint8_t *m=MIX->mod[staff],e=proedges,v,shift;
    int8_t dx=(e&J_RIGHT)?1:(e&J_LEFT)?-1:0;
    if(e&J_DOWN)focus=(focus+1)%5;
    if(e&J_UP)focus=(focus+4)%5;
    if(dx){
        if(!gesture){remember_change();gesture=1;}mark_changed();
        PRO_BANK(4);
        if(!focus)m[2]=(m[2]&243)|((m[2]+dx*4)&12);
        else if(focus==1){
            v=(table_rate(m)+dx)&3;
            m[0]=(m[0]&247)|((v&1)<<3);
            m[1]=(m[1]&247)|((v&2)<<2);
        }else{
            shift=2*(focus-1);
            v=((m[3]>>shift)+dx)&3;
            m[3]=(m[3]&~(3u<<shift))|(v<<shift);
        }
        PRO_BANK(3);
    }
    if(!playing&&(dx||(e&J_A))){
        silence();preview_time=clock_read();trigger(staff,staff<2?37:25);
    }
}
static void table_view(void){
    static const char * const banks[]={"MINOR","MAJOR","SUS 4","OPEN 7"};
    static const char * const speeds[]={"1/32S","1/16S","1/8S","1/4S"};
    uint8_t *m=MIX->mod[staff],i,x,y,v,c=staff==2?5:2+staff;
    run(13,4);
    memset(screen+20,0,340);memset(attributes+20,0,340);
    text(1,1,"ARP TABLE");text(14,1,staff==0?"PU1":staff==1?"PU2":"BASS");
    memset(attributes+20,8,20);memset(attributes+34,8+c,4);
    // Two pixels per semitone and a visible two-pixel root.
    static const uint8_t bars[]={
        0,0,0,0,0,0,0,0,0,0,0,0,255,255,255,255,
        0,0,0,0,0,0,0,0,255,255,255,255,255,255,255,255,
        0,0,0,0,255,255,255,255,255,255,255,255,255,255,255,255,
        255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255};
    set_bkg_data(128,4,bars);
    for(i=0;i<4;i++){
        uint8_t col=i&&focus==i+1?1:c;
        x=2+i*4;v=table_pitch(m,i);y=7;
        text(x,2,"+");number(x+1,2,v);
        memset(attributes+40+x,i&&focus==i+1?9:c,3);
        number(x,8,i+1);memset(attributes+160+x,col,2);
        for(++v;v;y--){
            memset(screen+20*y+x,v>=4?131:127+v,3);
            memset(attributes+20*y+x,col,3);
            v=v>4?v-4:0;
        }
    }
    text(3,9,"CHORD");text(12,9,banks[(m[2]>>2)&3]);
    text(3,10,"TIME");text(12,10,speeds[table_rate(m)]);
    for(i=1;i<=3;i++){
        y=10+i;text(3,y,"STEP");number(8,y,i+1);text(12,y,"+");number(13,y,table_pitch(m,i));
    }
    tile(1,9+focus,30);memset(attributes+181+20*focus,9,17);
    text(1,15,playing?"START:STOP":"A+START:LOOP");
    text(0,16,PAD_UD ":ROW " PAD_LR ":CHANGE");text(0,17,"A:TEST   B:BACK");
    memset(attributes+320,8,40);
}
