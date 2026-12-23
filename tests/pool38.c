#include <gb/gb.h>
#include "../src/pool38.h"
static P38Work work;
volatile uint8_t status,slot,stage;
void main(void){
    uint8_t b,i,r;
    uint16_t j;
    ENABLE_RAM_MBC5;
    P38_BANK(0);memset(P38_RAM,0,2560);
    for(b=5;b<=14;b++){P38_BANK(b);P38_RAM[0x1e00]=b;}
    for(slot=0;slot<20;slot++){
        for(b=5;b<=6;b++){
            P38_BANK(b);memset(P38_RAM,0,P38_PAGE+8);
            for(i=0;i<8;i++){
                for(j=0;j<64;j++){
                    P38_RAM[640u*i+j]=(j<48&&!(j%4))?37+slot+(b-5)*8+i:0;
                    P38_RAM[640u*i+64+j]=1;
                }
                memset(P38_RAM+640u*i+323,12,208);
                P38_RAM[640u*i+128]=P38_RAM[640u*i+129]=17;
                P38_RAM[640u*i+64]=i+1;
            }
            P38_RAM[5120]=0x78;P38_RAM[5121]=0xf0;
            P38_RAM[P38_PAGE]=15;
        }
        if(p38_save(&work,slot)!=P38_OK){status=11;return;}
    }
    stage=1;
    for(slot=0;slot<20;slot++){
        if(p38_load(&work,slot)!=P38_OK){status=12;return;}
        for(b=5;b<=6;b++){
            P38_BANK(b);
            for(i=0;i<8;i++)if(P38_RAM[640u*i]!=37+slot+(b-5)*8+i||P38_RAM[640u*i+64]!=i+1){status=13;return;}
        }
        if(P38_RAM[5120]!=0x78||P38_RAM[5121]!=0xf0||P38_RAM[P38_PAGE]!=15){status=14;return;}
    }
    if(p38_load(&work,0)!=P38_OK){status=21;return;}
    stage=2;
    for(i=0;i<60;i++)wait_vbl_done();
    for(b=5;b<=6;b++){P38_BANK(b);for(j=0;j<P38_PAGE+8;j++)P38_RAM[j]=j;}
    for(slot=0;slot<20;slot++){
        r=p38_save(&work,slot);
        if(r==P38_FULL)break;
        if(r!=P38_OK){status=15;return;}
    }
    if(slot>=20||!slot||p38_load(&work,slot)!=P38_OK){status=16;return;}
    P38_BANK(5);if(P38_RAM[0]!=37+slot){status=17;return;}
    P38_BANK(0);i=p38_entry(p38_lookup(0))->sector[0];
    {
        P38Entry *e=p38_entry(p38_lookup(0));
        uint8_t original=e->sector[1];
        e->sector[1]=i;e->header=p38_header(e);
        if(p38_load(&work,0)!=P38_BAD){status=22;return;}
        e->sector[1]=original;e->header=p38_header(e);
    }
    p38_sector(i)[1]^=1;
    if(p38_load(&work,0)!=P38_BAD){status=18;return;}
    P38_BANK(5);if(P38_RAM[0]!=37+slot){status=19;return;}
    for(b=5;b<=14;b++){P38_BANK(b);if(P38_RAM[0x1e00]!=b){status=20;return;}}
    status=99;
    while(1)wait_vbl_done();
}