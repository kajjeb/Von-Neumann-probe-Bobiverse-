# Makes data/sounds/arrival_bob.wav: a brass-like fanfare, "A Bob is born!", chimes and a cheering crowd.
# Use: python3 tools/make-born-sound.py voice.wav data/sounds/arrival_bob.wav   (needs ffmpeg)
#   voice.wav = piper -m en_US-ljspeech-high.onnx -f voice.wav  with the text "A Bob is born!"
# Everything but the voice is made from maths here; the voice is Piper en_US-ljspeech-high (public domain).
import math, os, random, struct, subprocess, sys, tempfile, wave
R = 16000
random.seed(7)
voice_in, out = sys.argv[1], sys.argv[2]
v16 = os.path.join(tempfile.mkdtemp(), "voice16.wav")
subprocess.run(["ffmpeg","-y","-loglevel","error","-i",voice_in,"-af",
    "asetrate=22050*1.12,aresample=16000,atempo=0.95,acompressor=threshold=0.1:ratio=4:makeup=2,aecho=0.8:0.6:70|140:0.35|0.2,loudnorm=I=-12:TP=-1",
    "-ac","1","-ar",str(R),"-sample_fmt","s16",v16], check=True)
with wave.open(v16) as w:
    n = w.getnframes(); voice = [s/32768 for s in struct.unpack("<%dh"%n, w.readframes(n))]
mix = [0.0]*int(R*4.2)
def add(start, data, gain=1.0):
    i0 = int(start*R)
    for i, v in enumerate(data):
        if i0+i < len(mix): mix[i0+i] += v*gain
def brass(f, dur):
    out = []
    for i in range(int(dur*R)):
        t = i/R
        env = min(1, t/0.012) * min(1, (dur-t)/0.06) * (0.75 + 0.25*math.exp(-t*8))
        vib = 0.004*math.sin(2*math.pi*5.5*t) if t > 0.15 else 0
        ph = 2*math.pi*f*(t + vib/(2*math.pi*5.5))
        out.append(env*sum(math.sin(k*ph)/k**0.9 for k in range(1, 7) if k*f < 7000)/2.2)
    return out
def bell(f, dur=0.7):
    return [math.exp(-i/R*6)*(math.sin(2*math.pi*f*i/R)+0.4*math.sin(2*math.pi*f*2.76*i/R))/1.4 for i in range(int(dur*R))]
C5,E5,G5,C6,E6,G6,C7 = 523.25,659.25,783.99,1046.5,1318.5,1567.98,2093.0
# ta-ta-ta-TAAA
for t,f,d in [(0,G5,.11),(.13,G5,.11),(.26,G5,.11),(.39,C6,.55)]:
    add(t, brass(f,d), .30); add(t, brass(f*0.7937 if f==C6 else C5,d), .18)
add(.39, brass(C5,.55), .16)
add(1.0, voice, .85)
end = 1.0 + len(voice)/R
# sparkle up, then a final chord
for k,f in enumerate([C6,E6,G6,C7,G6,C7]): add(end-0.15+k*0.07, bell(f), .22)
for f in (C5,E5,G5,C6): add(end+0.25, brass(f,.8), .14)
# cheering crowd: band-limited noise with claps and whoops
def crowd(dur):
    lo = hi = 0.0; out = []
    for i in range(int(dur*R)):
        t = i/R; x = random.uniform(-1,1)
        lo += 0.45*(x-lo); hi += 0.07*(lo-hi)
        swell = min(1, t/0.5) * min(1, (dur-t)/0.9)
        out.append((lo-hi)*swell*(0.8+0.2*math.sin(2*math.pi*3.1*t)))
    for _ in range(int(dur*22)):   # claps
        s = random.randrange(0, len(out)-200); g = random.uniform(.2,.7)*min(1, (len(out)-s)/R)
        for i in range(160): out[s+i] += g*random.uniform(-1,1)*math.exp(-i/30)
    for t0,f0 in [(0.3,520),(0.7,680),(1.1,590),(1.5,760)]:   # whoops
        ph = 0.0
        for i in range(int(.45*R)):
            u = i/(.45*R); ph += 2*math.pi*f0*(1+0.7*math.sin(math.pi*u*0.8))/R
            j = int(t0*R)+i
            if j < len(out): out[j] += 0.16*math.sin(math.pi*u)**2*(math.sin(ph)+0.3*math.sin(2*ph))
    return out
add(end-0.1, crowd(len(mix)/R - end + 0.1), .55)
peak = max(abs(v) for v in mix)
with wave.open(out,"wb") as w:
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(R)
    w.writeframes(b"".join(struct.pack("<h", int(v/peak*0.95*32767)) for v in mix))
print("voice", len(voice)/R, "total", len(mix)/R)
