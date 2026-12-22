"""Generate three original 12-key formant banks at build time.

The oscillator is a periodic glottal source filtered by moving resonances.
Unvoiced consonants use deterministic noise. No recorded speech is needed.
"""
import math
import random

KEYS = ("AH EH EE OH OO UH AY AI OW MM SS SH "
        "BA BE BI BO BU DA DE DI DO DU KA KO "
        "PA PE PI PO PU TA TE TI TO TU MA MO").split()
VOWEL = {"A": (760, 1210, 2480), "E": (540, 1730, 2500),
         "I": (290, 2160, 2850), "O": (490, 890, 2400),
         "U": (330, 750, 2140), "X": (600, 1140, 2320),
         "M": (250, 1050, 2050)}


def unit(key):
    rng = random.Random(KEYS.index(key))
    cons = key[0] if key[0] in "BPKDTM" else ""
    vowel = key[-1] if cons else key[0]
    if key in ("EE", "UH", "OO"):
        vowel = {"EE":"I", "UH":"X", "OO":"U"}[key]
    start = VOWEL.get(vowel, VOWEL["A"])
    finish = VOWEL.get({"AY":"I", "AI":"I", "OW":"U"}.get(key), start)
    if key == "AY":
        start = VOWEL["E"]
    # Oversample both targets so decimation does not fold the upper bands.
    fs = 8192
    phase = 0
    prev = 0
    pcm = []
    for i in range(3072):
        t = i / fs
        age = t - (0.070 if cons == "M" else 0.045 if cons else 0)
        glide = min(1, max(0, (age-.08)*6))
        onset = max(0, 1-max(age,0)/.055)
        phase += (143 + 17*math.sin(9*t) - 30*t) / fs
        noise = rng.uniform(-1, 1)
        if key in ("SS","SH"):
            y = noise - prev*(.85 if key=="SS" else -.1)
        else:
            y = 0.
            for j,(f,g) in enumerate(zip(start, finish)):
                freq = f+(g-f)*glide
                if cons:
                    base = VOWEL["M"][j] if cons=="M" else (330, 880 if cons in "PB" else 1690, 2520)[j]
                    freq += (base-freq)*onset
                h = freq / (143 + 17*math.sin(9*t) - 30*t)
                k = int(h)
                for m in (k,k+1):
                    y += (1-abs(m-h)) * math.sin(2*math.pi*phase*m) * (1.,.68,.22)[j]
            y += .33*math.sin(2*math.pi*phase)
            if age<0 and cons!="M":
                y = .37*math.sin(2*math.pi*phase) if cons in "BD" else 0
            if cons in ("T","K","P","B","D") and -.024<age<.008:
                y += (noise-prev*.4)*(1.2 if cons in "TPK" else .55)*(1-(age+.024)/.032)
        prev = noise
        pcm.append(y*min(1,t/.009,(.375-t)/.088))
    return pcm


def encode(pcm, stride):
    # Windowed sinc, then signed 4-bit quantization around DAC midpoint 8.
    radius=24
    fc=.46/stride
    taps=[(2*fc if k==0 else math.sin(2*math.pi*k*fc)/(math.pi*k)) *
          (.5+.5*math.cos(math.pi*k/radius)) for k in range(-radius,radius+1)]
    data=[0.]*radius+pcm+[0.]*radius
    samples=[sum(v*w for v,w in zip(data[i:i+len(taps)],taps)) for i in range(0,len(pcm),stride)]
    peak=max(map(abs,samples))
    q=[8+round(7*math.tanh(1.55*v/peak)) for v in samples]
    q[0]=q[-1]=8
    return bytes((a<<4)|b for a,b in zip(q[::2],q[1::2]))


def install(data):
    for group in range(3):
        base=(27+group)*16384
        assert len(set(data[base:base+16384]))==1, "Voice bank is occupied"
        data[base:base+8]=b"PDVOICE1"
        data[base+128:base+384]=data[32896:33152]
        for x,key in enumerate(KEYS[group*12:group*12+12]):
            pcm=unit(key)
            pos=base+512+1152*x
            packed=encode(pcm,2)+encode(pcm,4)
            assert len(packed)==1152
            data[pos:pos+1152]=packed
