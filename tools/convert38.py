"""Convert a v9 cartridge image to a separate RC38 16-pattern image."""
import argparse
from pathlib import Path
from struct import pack, unpack_from

def checksum(buf,h=0x1234):
    for x in buf:
        h=((h<<1)&65535|h>>15)^x
    return h

def compress(raw):
    out=bytearray()
    for pos in range(0,len(raw),128):
        chunk=raw[pos:pos+128]
        i=0
        while i<len(chunk):
            j=i+1
            while j<len(chunk) and chunk[j]==chunk[i]:
                j+=1
            if j-i>=3:
                out.extend((127+j-i,chunk[i]))
            else:
                while j<len(chunk) and not (j+2<len(chunk) and chunk[j]==chunk[j+1]==chunk[j+2]):
                    j+=1
                out.append(j-i-1)
                out.extend(chunk[i:j])
            i=j
    return out

def convert(data):
    if len(data)!=131072 or data[0xb00:0xb08]==b"PD38V101":
        raise ValueError("Expected a 128 KiB v9 save")
    def block(b,o,n):
        return data[b*8192+o:b*8192+o+n]
    dest=bytearray(data)
    dest[:8192]=bytes(8192)
    dest[0xb00:0xb08]=b"PD38V101"
    for b in range(5,15):
        dest[b*8192:b*8192+7680]=bytes(7680)
    count=sector=0
    for i in range(20):
        if i<7:
            body=block(0,i*1152,1152)
            mix=block(i+5,0,2432)
            extra=block(1+i//4,i%4*2048,1284)
        elif i<17:
            body=block(i-2,0x1300,1152)
            mix=block(i-2,0x980,2432)
            extra=block(i-2,0x1780,1284)
        else:
            body=block(15,0x300+(i-17)*0x990,1152)
            mix=block(i-5,0,2432)
            extra=block(15,0x780+(i-17)*0x990,1284)
        if body[:3]!=b'PDA':
            if body[0]==80 or body[1:3]==b'DA':
                raise ValueError(f"Partial record in slot {i+1}")
            continue
        if body[3]!=9 or unpack_from("<H",body,6)[0]!=1143:
            raise ValueError(f"Unsupported version in slot {i+1}")
        p=body[8:1151]
        if checksum(p)^checksum(mix[:2314])^checksum(extra)!=unpack_from("<H",body,4)[0]:
            raise ValueError(f"Invalid checksum in slot {i+1}")
        if not 40<=p[1057]<=240 or not 1<=p[1056]<=16 or p[1118]:
            raise ValueError(f"Invalid project in slot {i+1}")
        def locks(tag,buf):
            return buf[8:] if buf[:4]==tag and buf[4:6]==body[4:6] and checksum(buf[8:])==unpack_from("<H",buf,6)[0] else bytes(len(buf)-8)
        pu=locks(b"PUL1",block(5+i//2,0x1e20+i%2*168,168))
        sm=locks(b"SML1",block(2,0x1504+i*72,72))
        addr=0x7e0 if not i else 0xf90+32*(i-1) if i<4 else 0x1790+32*(i-4) if i<7 else 0x1e50+32*(i-7)
        prod=block(1,addr,32)
        h=83
        for v in prod[4:]:
            h=((h<<1)&255|h>>7)^v
        prod=prod[4:] if prod[:4]==bytes([182,h])+body[4:6] else bytes(28)
        a,b=bytearray(5632),bytearray(5640)
        tail=bytes([(p[512+k]>>4)|(p[513+k]&240) for k in range(0,512,2)])+p[1119:]
        for j in range(8):
            row=(p[j*64:j*64+64]+bytes((x&15)+1 for x in p[512+j*64:576+j*64])
                 +tail[20*j:20*j+20]+tail[160+6*j:166+6*j]+tail[208+8*j:216+8*j]+tail[272+j:273+j]
                 +extra[160*j:160*j+160]+mix[272*j:272*j+272]+mix[2399+4*j:2403+4*j]
                 +pu[20*j:20*j+20]+sm[8*j:8*j+8]+mix[2257+7*j:2264+7*j]+mix[2249+j:2250+j])
            assert len(row)==635
            a[640*j:640*j+635]=row
            b[640*j+64:640*j+128]=bytes([1])*64
        a[5120:5169]=p[1075:1107]+p[1056:1057]+p[1040:1056]
        b[5120:5153]=(bytes([15])+bytes([255])*7)*4+bytes([1])
        b[5161]=1
        a[5170:5472]=(mix[2176:2399]+mix[2431:]+prod+extra[1280:]+p[1024:1040]+p[1059:1075]+p[1107:1119]+p[1057:1059])
        assert len(a)==5632 and len(b)==5640
        coded=compress(a)+compress(b)
        n=(len(coded)+255)//256
        if n>46 or sector+n>240:
            raise ValueError("SONG MEMORY FULL. No output written.")
        entry=bytearray([184,0,n])+bytearray(range(sector,sector+n))+bytearray(46-n)
        entry.extend(pack("<HH",len(coded),checksum(a+b,0xa521)))
        entry.extend(pack("<H",checksum(entry[1:],0x9357)))
        off=i*128
        dest[off:off+len(entry)]=entry
        dest[3072+12*i:3084+12*i]=p[1107:1119]
        for j in range(n):
            pos=(7+sector//30)*8192+sector%30*256
            dest[pos:pos+256]=coded[j*256:j*256+256].ljust(256,b'\0')
            sector+=1
        count+=1
    print(count,"songs,",sector,"of 240 sectors")
    return dest

if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("source",type=Path)
    ap.add_argument("output",type=Path)
    args=ap.parse_args()
    buf=convert(args.source.read_bytes())
    with args.output.open("xb") as f:
        f.write(buf)
