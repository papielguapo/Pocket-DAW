/* RC38 cartridge pool. New-format media only. All calls are stopped-only.
   SRAM 0: two generations of directory per song. 5 and 6: unpacked pages.
   7..14: 240 sectors. Never touch offsets 0x1e00..1fff (kits and locks).
   Both directory entries remain intact until the last byte commits a save.
   Working space is supplied by the editor's existing scratch buffer. */
#ifndef POOL38_H
#define POOL38_H
#include <stdint.h>
#include <string.h>
#define P38_SLOTS 20u
#define P38_PAGE 5632u /* 8 x 640-byte rows, then 512 song bytes */
#define P38_COUNT 240u
#define P38_MAX 46u
#define P38_OK 1
#define P38_FULL 2
#define P38_BAD 3
#define P38_EMPTY 4
#define P38_BANK(b) (*(volatile uint8_t *)0x4000=(b))
#define P38_RAM ((uint8_t*)0xa000)
typedef struct {
    uint8_t commit, generation, blocks;
    uint8_t sector[P38_MAX];
    uint16_t bytes,check,header;
} P38Entry;
typedef struct {
    P38Entry entry;
    uint8_t occupied[P38_COUNT],page[256],packet[128];
    uint16_t sum,length;
    uint8_t used,index;
} P38Work;
static uint16_t p38_sum(uint16_t h,const uint8_t *p,uint16_t n){
    while(n--){h=(h<<1)|(h>>15);h^=*p++;}
    return h;
}
static uint16_t p38_header(P38Entry *e){
    return p38_sum(0x9357,((uint8_t*)e)+1,sizeof(P38Entry)-3);
}
static P38Entry *p38_entry(uint8_t id){
    return (P38Entry*)(P38_RAM+64u*id);
}
static uint8_t p38_valid(P38Entry *e){
    return e->commit==0xb8 && e->blocks && e->blocks<=P38_MAX &&
        e->bytes && ((e->bytes-1)>>8)+1==e->blocks && e->header==p38_header(e);
}
static uint8_t p38_lookup(uint8_t slot){
    uint8_t i=slot*2;
    P38Entry *a=p38_entry(i),*b=p38_entry(i+1);
    if(p38_valid(a)){
        if(p38_valid(b)&&(uint8_t)(b->generation-a->generation)==1)return i+1;
        return i;
    }
    if(p38_valid(b))return i+1;
    return a->commit==0xb8||b->commit==0xb8?254:255;
}
static uint8_t *p38_sector(uint8_t s){
    P38_BANK(7+s/30);
    return P38_RAM+((uint16_t)(s%30)<<8);
}
static uint8_t p38_flush(P38Work *w){
    uint8_t *d,i=w->index;
    if(w->entry.blocks>=P38_MAX)return 0;
    while(i<P38_COUNT&&w->occupied[i])i++;
    if(i==P38_COUNT)return 0;
    w->entry.sector[w->entry.blocks++]=i;
    w->index=i+1;
    d=p38_sector(i);
    memcpy(d,w->page,256);
    return !memcmp(d,w->page,256);
}
static uint8_t p38_emit(P38Work *w,uint8_t v){
    w->page[w->used++]=v;w->length++;
    return w->used||p38_flush(w);
}
/* 128-byte chunks allow SRAM switching without per-byte bank writes.
   0..127 literal run, 128..255 repeated byte. */
static uint8_t p38_pack(P38Work *w,uint8_t n){
    uint8_t i=0,k,start;
    uint8_t *a=w->packet;
    w->sum=p38_sum(w->sum,a,n);
    while(i<n){
        start=i++;
        while(i<n&&a[i]==a[start])i++;
        if(i-start>=3){
            if(!p38_emit(w,127+i-start)||!p38_emit(w,a[start]))return 0;
        }else{
            while(i<n&&(i+2>=n||a[i]!=a[i+1]||a[i]!=a[i+2]))i++;
            if(!p38_emit(w,i-start-1))return 0;
            for(k=start;k<i;k++)if(!p38_emit(w,a[k]))return 0;
        }
    }
    return 1;
}
static uint8_t p38_save(P38Work *w,uint8_t slot){
    uint8_t i,j,id,s,bank,n,dest=slot*2;
    uint16_t off,end;
    P38Entry *e;
    if(slot>=P38_SLOTS)return P38_BAD;
    P38_BANK(0);
    memset(w,0,sizeof(*w));w->sum=0xa521;
    for(i=0;i<P38_SLOTS;i++){
        id=p38_lookup(i);
        if(id==255)continue;
        if(id==254)return P38_BAD;
        e=p38_entry(id);
        if(i==slot){dest=id^1;w->entry.generation=e->generation+1;}
        for(j=0;j<e->blocks;j++){
            s=e->sector[j];
            if(s>=P38_COUNT||w->occupied[s])return P38_BAD;
            w->occupied[s]=1;
        }
    }
    for(bank=5;bank<=6;bank++){
        end=P38_PAGE+(bank==6?8:0);
        for(off=0;off<end;off+=128){
            n=end-off>128?128:end-off;
            P38_BANK(bank);memcpy(w->packet,P38_RAM+off,n);
            if(!p38_pack(w,n))return P38_FULL;
        }
    }
    if(w->used&&!p38_flush(w))return P38_FULL;
    w->entry.bytes=w->length;w->entry.check=w->sum;
    w->entry.header=p38_header(&w->entry);
    P38_BANK(0);e=p38_entry(dest);
    e->commit=0;
    memcpy((uint8_t*)e+1,(uint8_t*)&w->entry+1,sizeof(P38Entry)-1);
    if(memcmp(e,&w->entry,sizeof(P38Entry)))return P38_BAD;
    *(volatile uint8_t*)e=0xb8;
    if(!p38_valid(e))return P38_BAD;
    p38_entry(dest^1)->commit=0;
    return P38_OK;
}
static uint8_t p38_read(P38Work *w){
    if(!w->used){
        uint8_t s=w->entry.sector[w->index++];
        memcpy(w->page,p38_sector(s),256);
    }
    w->length--;
    return w->page[w->used++];
}
static uint8_t p38_unpack(P38Work *w,uint8_t apply){
    uint8_t bank,k,n,v,size,j;
    uint16_t off,end;
    w->sum=0xa521;w->used=w->index=0;w->length=w->entry.bytes;
    for(bank=5;bank<=6;bank++){
        end=P38_PAGE+(bank==6?8:0);
        for(off=0;off<end;off+=128){
            size=end-off>128?128:end-off;
            k=0;
            while(k<size){
                if(!w->length)return 0;
                v=p38_read(w);n=(v&127)+1;
                if(n>size-k||w->length<(v&128?1:n))return 0;
                if(v&128)memset(w->packet+k,p38_read(w),n);
                else for(j=0;j<n;j++)w->packet[k+j]=p38_read(w);
                k+=n;
            }
            w->sum=p38_sum(w->sum,w->packet,size);
            if(apply){P38_BANK(bank);memcpy(P38_RAM+off,w->packet,size);}
        }
    }
    return !w->length&&w->sum==w->entry.check;
}
static uint8_t p38_load(P38Work *w,uint8_t slot){
    uint8_t id,i;
    if(slot>=P38_SLOTS)return P38_BAD;
    P38_BANK(0);id=p38_lookup(slot);
    if(id==255)return P38_EMPTY;
    if(id==254)return P38_BAD;
    memcpy(&w->entry,p38_entry(id),sizeof(P38Entry));
    memset(w->occupied,0,sizeof(w->occupied));
    for(i=0;i<w->entry.blocks;i++){
        uint8_t sector=w->entry.sector[i];
        if(sector>=P38_COUNT||w->occupied[sector])return P38_BAD;
        w->occupied[sector]=1;
    }
    if(!p38_unpack(w,0)||!p38_unpack(w,1))return P38_BAD;
    return P38_OK;
}
#endif
