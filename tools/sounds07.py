"""Build-time only. Use verified originals in .local/audio06. Playback needs neither FFmpeg nor network."""
from pathlib import Path
from array import array
from math import sqrt,sin,cos,pi,tanh
import subprocess,hashlib,os
src=Path('.local/audio06')
dest=Path('resources/field')
dest.mkdir(exist_ok=True)
tracks=[
('rain','Rain_(1).ogg',2,29,2,95,9100,.070,'31efcbe952a3989a9276774e2d7be61a2dc98fdd785a94d1435fc19cda9a84d1'),
('forest','Birdsong_mild_sunny_day.ogg',1,31,2,365,9500,.044,'287b4dc9713a024dc3535ec168a3fd87ddd25b481c881d0343fbdf4f24dd7c5d'),
('brook','Flowing-water-100019.ogg',1,16,1.4,115,7700,.055,'6cab6c85a0b9159aa9e98f30bef16e5f8976a3154d8cec4e00925aac21289f0b'),
('shore','Waves.ogg',1,32,2.3,64,8600,.072,'8015cbcf2e8016ccdcaab103342cc53c105f2592e29c0fa754285c9b54bfaaba'),
('purr',"Whiskers'_purr.ogg",.05,8.5,1.35,40,1800,.065,'cd4bd1d17f838bc54cc19aa6d3cc2e7dfcd2d2648ff6e468a0a6665db5e66d6e'),
('page','Turning_a_page.ogg',1.49,1.47,0,220,7700,.048,'e153d4e3ef5ce26eb0448f9333a37c8605269ed0488956a20cc66b13fc39b29f'),
('pour','Boiling_water_being_poured_into_a_mug_for_tea.ogg',1.13,3.25,0,185,9500,.078,'5580d3f8f6bde68b5215a99c7a8180536eb89be3a47b49e21da73e4e17e0906f')]
for n,(key,f,start,duration,fade,low,high,level,sha) in enumerate(tracks):
    assert hashlib.sha256((src/f).read_bytes()).hexdigest()==sha
    data=subprocess.check_output([os.environ['FFMPEG'],'-v','error','-i',src/f,'-ss',str(start),'-t',str(duration),
        '-ac','1','-ar','24000','-af',f'highpass=f={low},lowpass=f={high}','-f','s16le','-'])
    a=array('h',data)
    assert abs(len(a)-24000*duration)<2500,(f,len(a))
    if key=='purr':
        # Gently reduce close-mic peaks using a centered 160 ms envelope.
        energy=[0]
        for v in a:energy.append(energy[-1]+v*v)
        floor=energy[-1]/len(a)*.33
        for i,v in enumerate(a):
            lo=max(0,i-1920);hi=min(len(a),i+1920)
            a[i]=round(v*(floor/(floor+(energy[hi]-energy[lo])/(hi-lo)))**.39)
    scale=level/sqrt(sum(x*x for x in a)/len(a))
    # Equal power overlap. Leave a single continuous loop with no runtime resampler.
    k=int(24000*fade)
    result=array('h')
    for i in range(k,len(a)):
        x=a[i]
        if k and i>=len(a)-k:
            j=i-len(a)+k
            x=x*cos(pi*.5*j/k)+a[j]*sin(pi*.5*j/k)
        if not k:x*=min(1,i/940,(len(a)-1-i)/3600)
        result.append(round(9400*tanh(x*scale*32768/9400)))
    assert abs(result[-1]-result[0])<5000
    (dest/(key+'.pcm')).write_bytes(result.tobytes())
    print(key,len(result)/24000,'seconds',max(map(abs,result)),'peak',abs(result[-1]-result[0]),'seam')
