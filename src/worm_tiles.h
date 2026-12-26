// Match cream fill and dark outlines on the DMG white background.
static void worm_tiles(uint8_t dst,uint8_t count,const uint8_t *src){
    uint8_t buf[16],i,l,h;
    if(_cpu==CGB_TYPE){set_bkg_data(dst,count,src);return;}
    uint8_t face=dst==128||dst==192,idx=0;
    while(count--){
        for(i=0;i<16;i+=2){
            l=*src++;h=*src++;
            buf[i]=l;buf[i+1]=l^h;
#ifdef ABOUT_FACE
            if(face&&(idx==5||idx==6||idx==7||idx==13||idx==14||idx==15)){
                uint8_t y=i/2+(idx>=8?8:0);
                if(y>=5&&y<=9){
                    uint8_t eyes=(idx&7)==5?15:(idx&7)==6?128:248;
                    eyes&=~(l|h);buf[i]|=eyes;buf[i+1]|=eyes;
                }
            }
#endif
        }
        set_bkg_data(dst++,1,buf);idx++;
    }
}
