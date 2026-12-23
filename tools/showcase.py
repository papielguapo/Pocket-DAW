"""Original Pocket DAW arrangements. Seed from banks38 blank45 only."""
from pathlib import Path
from struct import pack
from rescue45 import song, rescue
from convert38 import compress, checksum

def build(seed):
    base=song(seed,0)[0]
    assert not any(base[:64]) and not any(song(seed,i) for i in range(1,20))
    out=bytearray(131072)
    out[2816:2824]=b"PD38V101"
    sector=0
    tracks=[
        ("LIME GLASS",146,[13,21,18,20],[0,7,10,14,12,7,3,10],[0,3,5,7,9,10,13,15],[0,6,9,14],[8]),
        ("NIGHT BUS",112,[16,19,14,21],[12,7,3,5,10,7,15,12],[0,2,6,8,11,12,14,15],[0,3,7,10,12],[4,12]),
        ("ION TRAIL",162,[15,13,22,20],[0,12,7,15,5,17,12,10],[0,1,4,6,8,11,12,14],[0,4,8,12],[4,12,15])]
    for slot,(name,bpm,roots,mel,times,kicks,snares) in enumerate(tracks):
        raw=base.copy()
        title=name.encode().ljust(12,b"\0")
        raw[5458:5470]=title
        raw[5470]=bpm
        order=[0,1,2,3,4,5,6,7,4,5,2,7,1,2,6,3]
        raw[5152]=16
        raw[5153:5169]=bytes(order)
        raw[5120:5152]=bytes(16*a+b for a,b in zip(order[::2],order[1::2]))*4
        for j in range(8):
            pos=j*640
            root=roots[j%4]
            def note(t,x,pitch,d):
                raw[pos+16*t+x]=pitch
                raw[pos+64+16*t+x]=d
            for k,x in enumerate((0,4,8,12)):
                note(0,x,root+12+[0,7,3,10][(k+slot)%4],3)
            if j:
                for k,x in enumerate(times):
                    note(1,x,root+24+mel[(k+j)%8],1)
            if j!=3:
                for k,x in enumerate(kicks):
                    note(2,x,root+(12 if j>=4 and k==2 else 0),min(3,(kicks+[16])[k+1]-x))
            for lane,hits in [(4,kicks),(7,snares),(6,range(0,16,1 if j==7 else 2)),(8,[3,11])]:
                if (not j and lane!=6) or (lane==8 and j<4) or (j==3 and lane==4):
                    continue
                addr=pos+128+2*lane
                raw[addr:addr+2]=pack("<H",sum(1<<x for x in hits))
        buf=compress(raw)
        n=(len(buf)+255)//256
        assert n<=46 and sector+n<=240
        e=bytearray([184,0,n])+bytearray(range(sector,sector+n))+bytearray(46-n)
        e.extend(pack("<HH",len(buf),checksum(raw,0xa521)))
        e.extend(pack("<H",checksum(e[1:],0x9357)))
        out[128*slot:128*slot+55]=e
        out[3072+12*slot:3084+12*slot]=title
        out[57344+sector*256:57344+sector*256+len(buf)]=buf
        sector+=n
        assert sector<=30 and song(out,slot)[0]==raw
    broken=out.copy()
    broken[57345]^=1
    fixed,bad=rescue(broken)
    assert bad==[1] and not song(fixed,0) and all(song(fixed,i)==song(out,i) for i in (1,2))
    print("PASS isolated corruption test and three original songs")
    return out

if __name__=="__main__":
    Path("build/Pocket-DAW.sav").write_bytes(build(Path("build/blank45.sav").read_bytes()))
