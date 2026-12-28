#!/usr/bin/env python3
"""Make temporary test tones only; none are shipped in the MPC plugin."""
import argparse, math, pathlib, struct, wave
parser=argparse.ArgumentParser();parser.add_argument("out",type=pathlib.Path);args=parser.parse_args()
args.out.mkdir(parents=True,exist_ok=True)
for n,freq in [(1,330),(2,550)]:
    p=args.out/f"{n}.wav"
    with wave.open(str(p),"wb") as w:
        w.setnchannels(2);w.setsampwidth(2);w.setframerate(44100)
        count=44100*3
        buf=bytearray()
        for i in range(count):
            x=int(8000*math.sin(2*math.pi*freq*i/44100))
            buf+=struct.pack("<hh",x,x)
        w.writeframes(buf)
print("Created 3-second synthetic fixture waves:",args.out)
