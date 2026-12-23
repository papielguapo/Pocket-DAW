"""Check v10 song records and recover intact slots into a new file."""
from pathlib import Path
from struct import unpack_from
import sys
from convert38 import checksum

def offset(s):
    return (7+s//30)*8192+s%30*256

def song(data,slot):
    entries=[]
    marked=False
    for j in (0,64):
        p=128*slot+j
        e=data[p:p+55]
        if e[0]!=184:
            continue
        marked=True
        length,crc,head=unpack_from("<HHH",e,49)
        if 1<=e[2]<=46 and (length+255)//256==e[2] and checksum(e[1:53],0x9357)==head:
            entries.append(e)
    if not entries:
        if marked:
            raise ValueError("directory")
        return
    e=entries[0]
    if len(entries)==2 and (entries[1][1]-e[1])%256==1:
        e=entries[1]
    sectors=e[3:3+e[2]]
    if max(sectors)>=240 or len(set(sectors))!=len(sectors):
        raise ValueError("sector map")
    length,crc=unpack_from("<HH",e,49)
    buf=b"".join(data[offset(s):offset(s)+256] for s in sectors)[:length]
    raw=bytearray()
    i=0
    while i<len(buf):
        c=buf[i]
        n=(c&127)+1
        i+=1
        size=1 if c&128 else n
        if i+size>length or n>128-len(raw)%128 or len(raw)+n>11272:
            raise ValueError("packet")
        raw.extend(buf[i:i+1]*n if c&128 else buf[i:i+n])
        i+=size
    if len(raw)!=11272 or checksum(raw,0xa521)!=crc:
        raise ValueError("song checksum")
    return raw,e,sectors

def rescue(data):
    if len(data)!=131072 or data[2816:2824]!=b"PD38V101":
        raise ValueError("Expected a v10 save")
    out=bytearray(data)
    used=set()
    bad=[]
    for slot in range(20):
        try:
            item=song(data,slot)
            if not item:
                continue
            raw,e,sectors=item
            if used.intersection(sectors):
                raise ValueError("shared sector")
            used.update(sectors)
        except ValueError as err:
            print("Damaged slot",slot+1,err)
            bad.append(slot+1)
            e=bytes(55)
            out[3072+12*slot:3084+12*slot]=bytes(12)
        out[128*slot:128*slot+128]=e+bytes(73)
    return out,bad

if __name__=="__main__":
    if len(sys.argv) not in (2,3):
        sys.exit("rescue45.py input.sav [new-file.sav]")
    out,bad=rescue(Path(sys.argv[1]).read_bytes())
    print("Damaged slots:",len(bad))
    if len(sys.argv)==3:
        with open(sys.argv[2],"xb") as f:
            f.write(out)
    elif bad:
        sys.exit(1)
