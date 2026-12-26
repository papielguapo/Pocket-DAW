from pathlib import Path as P
import struct,sys,math
from pack_kit import convert,NAMES
import re
symbols=P("build/pocket-daw.noi").read_text()
assert int(re.search(r"DEF _timer_tick (0x[0-9A-Fa-f]+)",symbols)[1],16)<0x4000
rom=P("build/pocket-daw.gb")
data=bytearray(rom.read_bytes())
assert len(data)==1048576 and data[32768:49152].count(255)+data[32768:49152].count(0)==16384
bank=bytearray([136])*16384
bank[:8]=b"PDAW0301"
bank[128:384]=bytes(8+round((i-8)*v/15) for v in range(16) for i in range(16))
pos=512
for d,rate in enumerate([4096,2048]):
 for i,(name,cap) in enumerate(zip(NAMES+['start'],[3648,384,224,416,320,768,3072])):
    cap>>=d
    if i<6: raw=P('assets/kit/'+name+('.dmgpcm' if d else '.gbpcm')).read_bytes()
    elif len(sys.argv)>1:raw=convert(sys.argv[1],1.5,rate)
    else:
        # Original three-note cartridge cue, with a short pulse-like attack.
        def tone(t):
            k=min(2,int(t/.06))
            u=t-.06*k
            f=(329.63,493.88,659.26)[k]
            a=min(1,u*800)*math.exp(-u*(14 if k==2 else 11))
            if k<2:a*=min(1,(.06-u)*400)
            wave=math.sin(math.tau*f*u)
            if 3*f<rate*.48:wave+=.25*math.sin(3*math.tau*f*u)
            return 8+round(7*a*math.tanh(1.7*wave))
        raw=bytes(tone(j/rate)*16+tone((j+1)/rate) for j in range(0,int(rate*.36)&~1,2))
    raw=raw[:cap]
    struct.pack_into('<HHH',bank,8+6*(7*d+i),pos,len(raw),cap)
    bank[pos:pos+len(raw)]=raw
    pos+=cap
assert pos<=0x3600
boot=bytearray(P("assets/boot.bin").read_bytes())
# Shared title pixel corrections from the DMG proof. These tiles are unique.
def title_pixel(x,y,ink):
    tile=boot[4096+(y//8)*20+x//8]
    assert boot[4096:4456].count(tile)==1
    mask=128>>(x%8)
    for plane in range(2):
        pos=tile*16+2*(y%8)+plane
        boot[pos]=(boot[pos]&~mask)|(mask if ink&(1<<plane) else 0)
for y in range(56,63): title_pixel(44 if y<59 else 43,y,0)
title_pixel(41,74,3)
boot[4456+236]=7
for y,width in enumerate((2,3,3,4,5,6),90):
    for x in range(128,128+width):title_pixel(x,y,3)
for y,row in enumerate((
    (59,83,112,113,119,122,123,129,132,138,139,140,141,142),
    (50,55,57,58,59,80,81,82,83,114,119,120,121,122,123,129,130,131,132,133,139,140,141,142),
    (50,56,59,83,119,120,121,122,123,129,130,131,132,133,138,139,140,141,142)),106):
    for x in row:title_pixel(x,y,1)
assert len(boot)==4096+360*2+64
assert len(set(data[36*16384:36*16384+len(boot)]))==1
data[36*16384:36*16384+len(boot)]=boot
data[32768:49152]=bank
from kits import add
add(data)
def values(file,name,width):
    nums=list(map(int,re.findall(r'\d+',P("src/"+file+".h").read_text().split(name+"[")[1].split('{')[1].split('}')[0])))
    return b''.join(n.to_bytes(width,'little') for n in nums)
cache=values("theme","ui_tiles",1)+values("mini","mini",1)
for file,name in [('notes','frequencies'),('notes','wave_frequencies'),('pitch','pcm_tuning'),('pitch','pcm_drum_tuning')]:
    cache+=values(file,name,2)
assert len(cache)==2816
cache=bytearray(cache)
def glyph(index,rows):
    for y,r in enumerate(rows):
        for plane in range(2):
            cache[index*16+y*2+plane]=sum(((int(c)>>plane)&1)<<(7-x) for x,c in enumerate(r))
glyph(1,['22222222']+['11111111']*6+['00000000'])
glyph(2,['22222222']+['21111111']*6+['20000000'])
glyph(4,['22222220']+['11111110']*6+['00000000'])
glyph(5,['22222220','21111110','21311310','21133110','21133110','21311310','21111110','00000000'])
glyph(6,['00000000','01111110']+['12222221']*4+['01111110','00000000'])
glyph(7,['00000000','02222220']+['23333332']*4+['02222220','00000000'])
glyph(8,['00000000','00000000','01111110','02222220','01111110','01111110','00000000','00000000'])
glyph(9,['00000000','01111110','02222220']+['03333330']*4+['01111110'])
for i in range(8):
    glyph([59,60,61,62,63,64,91,93][i],['03333330' if y>=7-i else '01111110' for y in range(8)])
# Recessed step switches, raised lit switches and piano keys
glyph(96,['00000000','01111110','01222210','01111110','01111110','01111110','00000000','00000000'])
glyph(105,['00000000','02222220','02111120','02111120','02111120','02111120','01111110','00000000'])
glyph(97,['02222220','23333332','23333332','23333332','23333332','23333332','12222221','00000000'])
glyph(103,['00000000','23333333','33333333','33333333','33333333','33333333','12222222','00000000'])
glyph(107,['00000000','33333333','33333333','33333333','33333333','33333333','22222222','00000000'])
glyph(101,['33333332']*6+['22222221','00000000'])
glyph(102,['00000002','11111102','11111102','11111102','11111102','00000002','00000002','00000001'])
# Recessed piano cells, beat boundaries and a highlighted note attack.
glyph(108,['00000000']+['01111111']*7)
glyph(109,['00000000']+['01111111']*7)
glyph(111,['20000000']+['21111111']*7)
glyph(103,['00000000','02333333']+['03333333']*4+['02222222','00000000'])
glyph(107,['00000000']+['33333333']*5+['22222222','00000000'])
glyph(27,['00000000','00222200','02333320','02333320','02333320','02333320','00222200','00000000'])
glyph(94,['00000000','00232200','02131120','21131112','21111112','02111120','00222200','00000000'])
glyph(95,['00000000','02300000','02330000','02333000','02333300','02333000','02330000','00000000'])
# Shared bevels keep the 8px switches distinct even on monochrome LCDs.
glyph(96,['00000000','01111110','01222210','01111110','01111110','01111110','02222220','00000000'])
glyph(105,['00000000','02222220','02111120','02111120','02111120','02111120','01111110','00000000'])
glyph(97,['02222220','23333332','23333332','23333332','23333332','23333332','12222221','01111110'])
glyph(98,['33333333']+['30000003']*6+['33333333'])
glyph(104,['33333333','30000003']+['30333303']*4+['30000003','33333333'])
glyph(101,['33333332']*5+['33333322','22222221','00000000'])
glyph(102,['11111233','00000123','00000123','00000123','00000123','11111123','22222222','00000000'])
glyph(103,['00000000','02333333','03222222','03333333','03333333','03333333','02222222','00000000'])
glyph(107,['00000000','33333333','22222222','33333333','33333333','33333333','22222222','00000000'])
glyph(110,['00000000','00222220','02000002','00000000','00000000','02000002','00222220','00000000'])
glyph(111,['20000000']+['21111111']*6+['11111111'])
glyph(108,['00000000']+['01111111']*7)
glyph(109,['00000000']+['01111111']*6+['00000000'])
# Compact vertical and horizontal D-pad pairs in guide rows.
glyph(12,['00030000','00333000','03030300','00030000','03030300','00333000','00030000','00000000'])
glyph(29,['00000000','00300300','03000030','33333333','03000030','00300300','00000000','00000000'])
# Lowercase a..d are unused in the uppercase editor. Use them for single directions.
for index, rows in enumerate((
    [0x10,0x20,0x40,0xfe,0x40,0x20,0x10,0],
    [0x10,0x08,0x04,0xfe,0x04,0x08,0x10,0],
    [0x10,0x38,0x54,0x92,0x10,0x10,0x10,0],
    [0x10,0x10,0x10,0x92,0x54,0x38,0x10,0],
),65):
    glyph(index,[format(row,'08b').replace('1','3') for row in rows])
# Second CGB tile set gives button lettering a shared metal face.
raised=bytearray(cache[:2048])
for t in range(96):
    for y in range(8):
        offset=t*16+y*2
        a,b=cache[offset:offset+2]
        bg=2 if y==0 else 0 if y==7 else 1
        raised[offset]=a|((255^(a|b)) if bg==1 else 0)
        raised[offset+1]=b|((255^(a|b)) if bg==2 else 0)
# Synth graphs reuse 95 in the raised tile bank. Preserve the transport icon.
raised[97*16:98*16]=raised[95*16:96*16]
for k in range(18):
    t=112+k if k<16 else 95 if k==16 else 94
    for y in range(8):
        line=255 if k!=8 and k!=17 and y==(k if k<8 else k-9) else 0
        if k>=9 and (k==17 or (y>=k-9 if k<13 else y<=k-9)):line|=128
        raised[t*16+y*2]=line|(0x80 if y==4 else 0)
        raised[t*16+y*2+1]=line
for j,icon in enumerate([
[126,66,126,0,126,66,126,0],[0,48,126,66,66,66,126,0],
[126,90,90,90,66,66,126,0],[42,106,42,46,42,58,42,0],
[0,120,0,30,0,112,0,0],[24,90,126,102,126,90,24,0],
[0,16,20,84,84,84,84,0]]):
    for y,v in enumerate(icon):
        t=(96 if j==6 else 59+j)*16+2*y
        # Carry the bevel through the icon while keeping its lit pixels.
        raised[t]=v if y==0 else 255 if y<7 else 0
        raised[t+1]=255 if y==0 else v
for i,rows in [(91,["02222220","23333332","23033032","23033032","23333332","23333332","02333320","00222200"]),(93,["00000220","00022000","00333320","03233332","03333332","03333320","02333200","00222000"])]:
    for y,row in enumerate(rows):
        for plane in range(2):
            raised[i*16+y*2+plane]=sum(((int(c)>>plane)&1)<<(7-x) for x,c in enumerate(row))
data[0x21000:0x21800]=raised
# Flat shortcut panel alphabet (space through ? and A-Z), separate from raised UI.
flat=bytearray(cache[:64*16])
flat[4*16:8*16]=cache[65*16:69*16]
for off in range(0,len(flat),2):
    flat[off] |= 255 ^ (flat[off] | flat[off+1])
data[0x21a00:0x21e00]=flat
from kits import labels,make
bonus=["DUST SUB|SUB HIT","POP|BOX","CHIP HAT|RATTLE","CLICK|GHOST","KNOCK|TAP","BLIP|SPARK"]
labels=[a+"|"+b for a,b in zip(labels,bonus)]
base8=8*16384
data[base8+0x1800:base8+0x1900]=data[32896:33152]
pos=8192
for d,r in enumerate((4096,2048)):
    for i in range(12):
        k=i%6
        cap=[1280,288,144,224,320,432][k]>>d
        raw=make(k,([7,3,7,5,0,9] if i<6 else [4,7,0,9,3,3])[k],int(r*(1 if k==0 else .89 if i<6 else 1.18)),cap)
        struct.pack_into('<HHH',data,base8+0x1900+6*(i+12*d),pos,cap,cap)
        data[base8+pos:base8+pos+cap]=raw
        pos+=cap
assert pos==16256
cache+=b''.join(s.encode().ljust(12,b'\0') for row in labels for s in row.split('|'))
assert len(cache)==3680
data[131072:131072+len(cache)]=cache
def sym(name):
    return int(re.search(r'^DEF '+name+r' (0x[0-9A-Fa-f]+)',symbols,re.M)[1],16)
# Keep GBDK interrupt and arithmetic routines visible while a UI or audio bank is active.
# main runs only in bank 1. Mirror its trailing SDCC helpers in UI banks.
start=sym('__divsuchar')
assert sym('_main') < start
assert sym('_kit_labels')+48<=0x4000, 'Drum names must be readable from all banks'
for name in ('_slot_occupied','_ask_confirm','_request_save','_rack_fire','_transport','_silence','_clock_read','_is_noise','_mark_changed'):
    assert sym(name)<0x4000, name+' is outside fixed ROM'
assert sym('_rack_hidden')<0x4000, 'rack_hidden must be callable from all banks'
assert sym('_band_lcd') < 0x4000 and data[0x48:0x4b] == struct.pack('<BH',0xc3,sym('_band_lcd')), 'DMG STAT must vector directly to fixed ROM during PCM'
assert sym('_sample_input') < 0x4000, 'VBlank input must stay in fixed ROM'
assert sym('_bass_sample_size')<0x4000 and sym('_bass_gain')<0x4000
assert sym('s__HEAP')<=0xdeb8, 'Reserve at least 328 bytes for editor calls and audio interrupts'
assert 0x5000<start<0x8000 and sym('s__GSFINAL')<0x8000
for b in (9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,30,31,32,33,34,35,37):
    n=sym('l__CODE_'+str(b))
    assert n<start-0x4000,(b,n,start)
    data[b*16384+start-16384:(b+1)*16384]=data[start:32768]
assert sym("l__CODE_12")<0x36e0 and start>0x7bc0
# Six groups of thirteen PCM thumbnails, read from the packed bank.
for kind in range(6):
    for variant in range(13):
        b=2 if not variant else 3+(variant-1)//2
        base=b*16384
        loc=8+6*kind if not variant else (0x1900 if b==8 else 384)+6*(kind+6*((variant-1)%2))
        off,n=struct.unpack_from("<HH",data,base+loc)
        pos=12*16384+0x36e0+kind*208+variant*16
        data[pos:pos+16]=bytes(data[base+off+min(n-1,x*min(n,96)//16)]>>4 for x in range(16))
data[0x21ff0:0x21ff8]=b"PDWAVE12"
from voice import install as install_voice
install_voice(data)
# Startup calls the same banked video routines as the editor.
title_start=sym('_startup_image')
assert 0x5400<title_start<start
assert len(set(data[36*16384+len(boot):37*16384])) == 1
data[36*16384+title_start-16384:37*16384]=data[title_start:32768]
data[334:336]=bytes(2)
data[334:336]=(sum(data)&65535).to_bytes(2,'big')
rom.write_bytes(data)


