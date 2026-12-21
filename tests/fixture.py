"""Rebuild the two-second local D320 playback fixture with FFmpeg + libx264/libopus."""
from pathlib import Path
import subprocess,struct,re
def encode(source,*args):
    return subprocess.check_output(['ffmpeg','-v','error','-f','lavfi','-i',source,'-t','2',*args,'pipe:1'])
video=encode("color=c=0x10253c:s=1920x1080:r=60,drawgrid=w=120:h=120:t=2:c=0x295678,drawbox=x=0:y=100:w=iw:h=40:c=0x21c8a6:t=fill,drawbox=x=0:y=940:w=iw:h=40:c=0x21c8a6:t=fill,format=yuv420p[bg];color=c=0xf9b73e:s=120x120:r=60[box];[bg][box]overlay=x='(W-w)*t/2':y=480",
    '-c:v','libx264','-preset','veryfast','-tune','zerolatency','-threads','1','-x264-params','aud=1:repeat-headers=1:keyint=30:scenecut=0','-f','h264')
audio=encode("aevalsrc=0.04*sin(2*PI*440*t)*lt(t\\,1)|0.04*sin(2*PI*660*t)*gte(t\\,1):s=48000",
    '-c:a','libopus','-frame_duration','20','-b:a','96k','-f','opus')
records=[]
def add(t,k,i,b,key=False):
    records.append((t,k,struct.pack('>4sBBBBIQI',b'DSAV',1,k,key,0,i,t,len(b))+b))
v=re.split(b'(?=\x00\x00\x00\x01\x09)',video)[1:]
assert len(v)==120
for i,b in enumerate(v):
    add(i*1000000//60,1,i,b,bool(re.search(b'\x00\x00\x01\x65',b)))
a=[];part=b''
while audio:
    assert audio[:4]==b'OggS'
    end=27+audio[26]
    sizes=audio[27:end]
    audio=audio[end:]
    for n in sizes:
        part+=audio[:n];audio=audio[n:]
        if n<255:
            if not part.startswith(b'Opus'):a.append(part)
            part=b''
assert len(a)>=100
for i,b in enumerate(a[:100]):add(i*20000,2,i,b)
Path(__file__).with_name('demo.dsav').write_bytes(b''.join(r[2] for r in sorted(records)))
