#!/usr/bin/env python3
"""Original, deterministic, freely replaceable MASHINA SEQUENCER starter sounds.
No external audio, dependencies or application-flash audio arrays."""
import base64, json, math, random, struct, sys, zlib
from pathlib import Path
TAU=math.tau
SEED=0x4D535131
START=0x71000
END=0x93000
ITEMS=[
 ("DEEP KICK",16000,.42),("PUNCH KICK",16000,.27),
 ("SNARE",22050,.25),("E-SNARE",22050,.24),("CLAP",22050,.22),
 ("RIMSHOT",22050,.11),("CLOSED HAT",22050,.09),("OPEN HAT",22050,.55),
 ("LOW TOM",16000,.33),("HIGH TOM",16000,.27),("CRASH",22050,1.25),
 ("RIDE",22050,.95),("SHAKER",22050,.20),("COWBELL",16000,.24),
 ("INDUSTRIAL",22050,.36),("PERC FX",22050,.48)]
def synth(i,rate,dur):
    rng=random.Random(SEED+i)
    lp=lp2=phase=0.; out=[]
    for k in range(round(rate*dur)):
        t=k/rate; n=rng.uniform(-1,1); lp+=.18*(n-lp); lp2+=.045*(n-lp2)
        hp=n-lp; band=lp-lp2
        E=lambda tau:math.exp(-t/tau)
        S=lambda f:math.sin(TAU*f*t)
        if i<2 or i in (8,9):
            f0,drop,decay=[(47,135,.11),(62,170,.065),(92,105,.085),(143,125,.07)][i if i<2 else i-6]
            phase+=TAU*(f0+drop*E(.018))/rate
            v=.88*math.sin(phase)*E(decay)+.14*hp*E(.009)+.13*math.sin(2*phase)*E(.035)
        elif i in (2,3):
            v=(.65*hp+.24*band)*E(.058 if i==2 else .04)+(.34*S(175)+.17*S(327))*E(.035)+.1*n*E(.008)
            if i==3:v=math.tanh(v*2)+.13*S(690)*E(.045)
        elif i==4:
            env=sum(math.exp(-(t-z)/.007) for z in (0,.012,.024,.036) if t>=z)
            v=(.65*hp+.35*band)*(.65*env+.30*E(.061))
        elif i==5:v=(.55*S(780)+.3*S(1630)+.2*hp)*E(.016)
        elif i in (6,7,10,11):
            metal=sum(S(f) for f in (1733,2477,3191,4529,5711,6977))/6
            tau={6:.022,7:.145,10:.36,11:.27}[i]
            v=(.65*hp+.35*metal)*E(tau)
            if i==11:v+=.24*(S(2311)+.4*S(3629))*E(.18)
            if i==10:v+=.18*band*E(.25)
        elif i==12:v=hp*E(.065)*(.55+.45*S(39))
        elif i==13:v=(.55*S(540)+.45*S(845))*E(.065)+.13*hp*E(.012)
        elif i==14:v=math.tanh((.52*S(94)+.45*S(307)+.7*band)*3)*E(.095)+.13*hp*E(.03)
        else:
            phase+=TAU*(170+2100*E(.055))/rate
            v=(.52*math.sin(phase+2*S(73))+.25*hp)*E(.115)
        # Short attack, DC removal and a final 8ms fade avoid clicks.
        out.append(v*min(1,(k+1)/max(1,rate*.0006)))
    mean=sum(out)/len(out)
    out=[(v-mean)*min(1,(len(out)-1-k)/max(1,rate*.008)) for k,v in enumerate(out)]
    peak=max(abs(v) for v in out)
    gain=[118,115,108,108,104,102,86,90,110,110,100,96,90,100,110,105][i]/peak
    return bytes(round(max(-127,min(127,v*gain)))&255 for v in out)
def make():
    h=bytearray(512); payload=bytearray(); slots=[]
    for i,(name,rate,dur) in enumerate(ITEMS):
        pcm=synth(i,rate,dur)
        struct.pack_into("<III16s",h,20+i*28,len(payload),len(pcm),rate,name.encode())
        payload.extend(pcm)
        slots.append(dict(name=name,rate=rate,pcm=base64.b64encode(pcm).decode()))
    assert len(payload)<=END-START-512
    # Sequence 0 is reserved for the freshly packaged factory collection.
    struct.pack_into("<4sIIII",h,0,b"SMP3",3,0,len(payload),zlib.crc32(payload))
    struct.pack_into("<I",h,508,zlib.crc32(h[:508]))
    return bytes(h+payload),dict(format="mashina-drums-samples",version=1,slots=slots)
def main():
    out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
    data,collection=make()
    (out/"starter-samples.bin").write_bytes(data)
    (out/"starter-samples.json").write_text(json.dumps(collection,separators=(",",":"))+"\n")
    print("STARTER: 16 sounds,",len(data)-512,"audio bytes,",round(sum(n for _,_,n in ITEMS),2),"seconds")
if __name__=="__main__":main()
