from pathlib import Path as P
from math import sin,pi,exp,tanh
import random,struct
labels=[
"CHIP SUB|DMG BUZZ|TRI SUB|PULSE 12|SQUARE|GB GRIT|SINE SUB|SAW SUB|FM BASS|SUB DROP",
"RIM 8|SNAP|TIGHT|WIDE|NOISE SD|BLOCK|BRIGHT|LO FI|HOLLOW|DRILL SD",
"TICK|TIN|OPEN HAT|METAL|DUST|HISS|SHORT|DIGI HAT|BELL HAT|CRISP",
"CLAP 8|DOUBLE|GANG|DRY CLAP|FLAM|ROOM|FINGER|POP|RATTLE|SLAP",
"KICK GB|KICK LOW|KICK 8|DRILL K|DEMBOW K|RIMSHOT|COWBELL|CONGA|WOOD|TOM",
"CRASH 8|RIDE|SPLASH|ZAP|LASER|AIR|BEEP|CHIME|DOWN FX|COIN"]
caps=[2272,544,288,448,640,1056]
def make(k,j,r,n):
 rng=random.Random(137*k+j);out=[];last=0
 for i in range(n*2):
    t=i/r;u=i/(n*2);noise=rng.uniform(-1,1);hi=(noise-last)*.5;last=noise
    if k==0:
        ph=32.70319566*t+(1+j*.12)*(1-exp(-t*110))
        x=int((ph%1)*32)/32;s=sin(2*pi*x);tri=1-4*abs(x-.5)
        v=[.72*s+.18*sin(4*pi*x)+.13*(1 if x<.5 else -1),.7*s+.3*sin(6*pi*x),tri,.6*s+.4*(1 if x<.125 else -.14),1 if x<.5 else -1,tanh(3*s),s,.4*s+.6*(2*x-1),sin(2*pi*x+1.6*sin(4*pi*x)*exp(-6*t)),sin(2*pi*(ph+2*(1-exp(-8*t))))][j]
        v*=min(1,t*1200)*exp(-(1.8+j*.14)*t)
    elif k==1:v=(.7*noise+.55*sin(2*pi*(155+21*j)*t)*exp(-13*t))*exp(-(16+j%3*13)*t)
    elif k==2:v=(hi+.23*sin(2*pi*(502+j*111)*t))*exp(-[93,62,18,31,40,28,130,86,33,70][j]*t)
    elif k==3:v=noise*sum(exp(-(45+j*5)*(t-a)) for a in [0,.006+j*.0015,.019+j*.002] if t>=a)+.15*hi*exp(-12*t)
    elif k==4:
        v=tanh(1.7*sin(2*pi*((45+4*j)*t+(1+j*.3)*(1-exp(-60*t)))))*exp(-(13+j)*t) if j<5 else (sin(2*pi*(185+65*j)*t)+.4*sin(2*pi*315*t))*exp(-(j-3)*6*t)
    else:v=(noise+hi)*.5*exp(-(6+3*j)*t) if j<3 or j==5 else sin(2*pi*((220+j*45)*t+(.1+j*.05)*sin(2*pi*6*t)+(20-j)*t*t*10))*exp(-7*t)
    out.append(max(0,min(15,round(8+7*v*min(1,(1-u)*30)))))
 return bytes((a<<4)|b for a,b in zip(out[::2],out[1::2]))
def add(data):
 for page in range(5):
    bank=bytearray([136])*16384;bank[:8]=b'PDKIT050';bank[128:384]=data[32896:33152];pos=544
    for d,r in enumerate([4096,2048]):
        for i in range(12):
            n=caps[i%6]>>d
            raw=make(i%6,page*2+i//6,r,n)
            struct.pack_into('<HHH',bank,384+6*(i+12*d),pos,n,n)
            bank[pos:pos+n]=raw;pos+=n
    assert pos<=16384
    data[(3+page)*16384:(4+page)*16384]=bank
if __name__=='__main__':
 P('src/kits.h').write_text('static const char *variants[6][10]={\n'+',\n'.join('{"'+row.replace('|','","')+'"}' for row in labels)+'};\n')
