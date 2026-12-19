from pathlib import Path as P
import struct,sys,math
from pack_kit import convert,NAMES
import re
symbols=P("build/pocket-daw.noi").read_text()
assert int(re.search(r"DEF _timer_tick (0x[0-9A-Fa-f]+)",symbols)[1],16)<0x4000
rom=P("build/pocket-daw.gb")
data=bytearray(rom.read_bytes())
assert len(data)==65536 and data[32768:49152].count(255)+data[32768:49152].count(0)==16384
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
        def tone(t):
            return 8+round(6*math.sin(2*math.pi*(523 if t<.125 else 784)*t)*math.exp(-6*(t if t<.125 else t-.125)))
        raw=bytes(tone(i/rate)*16+tone((i+1)/rate) for i in range(0,rate//2,2))
    raw=raw[:cap]
    struct.pack_into('<HHH',bank,8+6*(7*d+i),pos,len(raw),cap)
    bank[pos:pos+len(raw)]=raw
    pos+=cap
assert pos<=16384
data[32768:49152]=bank
data[334:336]=bytes(2)
data[334:336]=(sum(data)&65535).to_bytes(2,'big')
rom.write_bytes(data)
