"""Record just the controlled window and matte at native scale. No global input."""
from modes import *
from tempfile import TemporaryFile
import wave
import math
def record():
    back=background(6)
    try:
        for name,commands,cue in [
            ('lamb',(430,412,404,435),'leaf'),('dog',(431,411,435),'biscuit'),
            ('malt',(430,410,400,435),'crisp'),('rabbit',(431,413,435),'carrot'),
            ('water',(430,410,402,435),None)]:
            seconds=6
            sounds=[]
            with launch('A') as (_,q,_),TemporaryFile(dir=out) as raw:
                apply(q,1,1211,1201,*commands)
                wait_for(lambda:not q(28))
                time.sleep(.25)
                hw=q(12);hit=q(13)
                x,y,w,h=rect(hw)
                args=['-f','rawvideo','-pix_fmt','bgra','-video_size',f'{w}x{h}']
                ff=[os.environ['FFMPEG'],'-v','error','-y']
                def send(m,u,v):
                    user.SendMessageW(hit,m,int(m==0x201),u|(v<<16))
                def tap(x,y):
                    send(0x201,x,y);send(0x202,x,y)
                start=time.perf_counter()
                for i in range(seconds*30):
                    time.sleep(max(0,start+i/30-time.perf_counter()))
                    if cue:
                        cx=round(q(45)*w/(288 if w==360 else 480))
                        cy=round(q(54)*w/(288 if w==360 else 480))
                        scale=w/(288 if w==360 else 480)
                        if i<24:send(0x200,cx+round(21*math.sin(.27*i)),cy-round(38*scale))
                        if i==26:
                            apply(q,1309)
                            sx,sy=round(q(77)*scale),round(q(78)*scale)
                        if i==45:
                            assert at(x+sx,y+sy)==hit
                            send(0x201,sx,sy)
                        if 45<=i<81:
                            f=.5-.5*math.cos(math.pi*(i-45)/35)
                            send(0x200,round(sx+(cx-14*scale-sx)*f),round(sy+(cy-32*scale-sy)*f-5*math.sin(math.pi*f)))
                        if i==81:send(0x202,round(cx-14*scale),round(cy-32*scale))
                        if q(80)>0 and not sounds:sounds.append((i,cue))
                    else:
                        if i==10:apply(q,1304)
                        if i==53:
                            assert q(52)
                            tap(q(52),q(53))
                            assert q(56)
                            sounds.append((i,'bubble'))
                        if i==96:
                            apply(q,1307);sounds.append((i,'pond'))
                    assert q(5) and not q(3) and q(12)==hw
                    left,top,_,_=rect(hw)
                    for u in range(5,w,36):
                        for v in range(5,h,36):assert at(left+u,top+v) in (back,hit),'obscured'
                    data=capture(hw,back)
                    raw.write(data)
                    if i==(54 if cue else 50):still=data
                elapsed=time.perf_counter()-start
                assert elapsed<seconds+1
                assert sounds and (not cue or 93<=sounds[0][0]<=102),sounds
                print(sounds)
                # Use the offline mixer's cue at the corresponding contact frame.
                track=bytearray(24000*4*seconds)
                for frame,key in sounds:
                    pcm=(out/(key+'.pcm')).read_bytes()
                    startByte=frame*800*4
                    count=min(len(pcm),len(track)-startByte)
                    track[startByte:startByte+count]=pcm[:count]
                with wave.open(str(out/'timeline.wav'),'wb') as sound:
                    sound.setparams((2,2,24000,0,'NONE','not compressed'));sound.writeframes(track)
                print(name,w,h,seconds*30,round(elapsed,2),'seconds',flush=True)
                subprocess.run(ff+args+['-i','-','-frames:v','1',out/(name+'.png')],input=still,check=True)
                raw.seek(0)
                subprocess.run(ff+args+['-framerate','30','-i','-','-i',out/'timeline.wav','-c:a','aac','-b:a','96k','-c:v','libopenh264','-b:v','1950k','-pix_fmt','yuv420p','-movflags','+faststart',out/(name+'.mp4')],stdin=raw,check=True)
    finally:user.DestroyWindow(H(back))
if __name__=='__main__':record()
