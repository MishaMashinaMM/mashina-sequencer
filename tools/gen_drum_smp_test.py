#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Temporary DRUM-SMP test defaults from pinned CC0 Octal WAVs."""
import hashlib
import pathlib
import struct
import sys
import urllib.request
import wave
import io
import zlib
import numpy as np

REV = "22d222ce36e290ba3792c776811aa9c69dcc8776"
ITEMS = [
    ("TIGHT KICK", "samples/kicks/tight-01.wav", "9fa3acb65ab08347ab3e51075a6f1542f2ea4428", 22050),
    ("SNAP SNARE", "samples/snares/snap-01.wav", "ac3d910b360e7622b1b13e096ca50f8ef0a53a84", 22050),
    ("CLOSED HAT", "samples/hats/closed-01.wav", "c669b01363c5b21d5868bf158b2951757cd0b49e", 22050),
    ("METAL RIDE", "samples/cymbals/ride-01.wav", "703a17dd1cf145da36cd600d03d16a08a2877e41", 16000),
]
def convert(raw, rate):
    with wave.open(io.BytesIO(raw), "rb") as wav:
        assert wav.getsampwidth() == 2 and wav.getcomptype() == "NONE"
        fs = wav.getframerate()
        x = np.frombuffer(wav.readframes(wav.getnframes()), dtype="<i2").reshape(-1,wav.getnchannels()).mean(axis=1)
    t = np.arange(round(len(x)*rate/fs), dtype=np.float64)*fs/rate
    indices = np.floor(t).astype(int)[:,None]+np.arange(-31,33)
    delta = t[:,None]-indices
    cutoff = min(1.0,rate/fs)*0.94
    weights = cutoff*np.sinc(delta*cutoff)*(0.5+0.5*np.cos(np.pi*delta/33))
    weights *= (indices>=0)&(indices<len(x))
    y = (x[np.clip(indices,0,len(x)-1)]*weights).sum(axis=1)
    n = min(len(y),max(1,round(rate*0.003)))
    y[-n:] *= np.linspace(1,0,n)
    peak = max(1,float(np.abs(y).max()))
    return np.clip(np.rint(y*110/peak),-128,127).astype(np.int8).tobytes()
out = pathlib.Path(sys.argv[1])
cache = out.parent/"smp-test-wavs"
cache.mkdir(parents=True,exist_ok=True)
h=bytearray(512)
payload=bytearray()
for i,(name,path,sha,rate) in enumerate(ITEMS):
    file=cache/(sha+".wav")
    if not file.exists():
        url=f"https://raw.githubusercontent.com/octalmusic/octal-samples/{REV}/{path}"
        with urllib.request.urlopen(url,timeout=30) as response:
            data=response.read(512000)
        if hashlib.sha1(b"blob "+str(len(data)).encode()+b"\0"+data).hexdigest()!=sha:
            raise SystemExit("Source Git blob hash mismatch: "+path)
        file.write_bytes(data)
    raw=file.read_bytes()
    assert hashlib.sha1(b"blob "+str(len(raw)).encode()+b"\0"+raw).hexdigest()==sha,path
    pcm=convert(raw,rate)
    struct.pack_into("<III16s",h,20+i*28,len(payload),len(pcm),rate,name.encode())
    payload.extend(pcm)
    print(f"DRUM-SMP {name}: {len(pcm)} bytes, {rate} Hz, {len(pcm)/rate:.3f} s")
assert len(payload)<=32256,len(payload)
struct.pack_into("<4sIIII",h,0,b"SMP2",2,0,len(payload),zlib.crc32(payload))
struct.pack_into("<I",h,508,zlib.crc32(h[:508]))
data=h+payload
data.extend(bytes((-len(data))%4096))
with out.open("w") as f:
    f.write("/* CC0-1.0 audio, generated from pinned Octal house-core WAVs. */\n")
    f.write("static const uint8_t ud_smp_test_defaults[]={\n")
    for i in range(0,len(data),24): f.write(",".join(map(str,data[i:i+24]))+",\n")
    f.write("};\n")
print(f"DRUM-SMP test defaults: {len(payload)} audio bytes / {len(data)} app bytes incl. header and alignment")
