"""Build six soft, short interaction cues from verified public domain recordings."""
from pathlib import Path
from array import array
from math import tanh,sqrt
import os,hashlib,subprocess
src=Path('.local/audio08')
def cut(name,digest,low,high):
    source=src/(name+'.ogg')
    if hashlib.sha256(source.read_bytes()).hexdigest()!=digest: raise ValueError(name)
    samples=array('h',subprocess.check_output([os.environ['FFMPEG'],'-v','error','-i',source,
        '-t','8','-ac','1','-ar','24000','-af',f'highpass=f={low},lowpass=f={high}','-f','s16le','-']))
    def fragment(start,length):
        n=round(24000*length);pos=round(24000*start)
        data=samples[pos:pos+n]
        amp=1/sqrt(sum(x*x for x in data)/n)
        return [x*amp*min(1,i/240,(n-1-i)/(n*.28)) for i,x in enumerate(data)]
    return fragment
def cue(name,parts):
    result=[0.]*max(round(t*24000)+len(a) for t,a,gain in parts)
    for t,a,gain in parts:
        for i,x in enumerate(a,round(t*24000)):result[i]+=gain*x
    pcm=array('h',(round(6400*tanh(v/6400)) for v in result))
    print(name,len(pcm)/24000,max(map(abs,pcm)))
    Path('resources/field',name+'.pcm').write_bytes(pcm.tobytes())
crisp=cut('Crunching_munching_grinding','366bed96ce1e3e06e74187a62833bfe9c352dce8cbf03e832cb5df1deb2344c0',430,6350)
water=cut('Bathtub_water_splashes','471b9c2cc35a183d74af61abc1352c93ecc457450cef1c29aa79669113010f38',180,6400)
pop=cut('Water_bubbles_chortling','6ec962a5a4b089ca505fbf913e90e25f291d15003ef0bbe1596b49adc9efb444',245,7100)
# Mouth closures in the 2.6 s clip occur about 0.42 and 0.93 s after first contact.
cue('crisp',[(0,crisp(.49,.28),1180),(.41,crisp(1.32,.32),930),(.92,crisp(2.22,.32),735)])
cue('pond',[(0,pop(.73,.52),1180),(.18,water(6.70,.47),690),(.54,water(2.28,.44),650)])
cue('bubble',[(0,pop(1.88,.26),1290)])
# Biscuit, leaf and carrot. Different breaks and EQ, same three contact times.
cue('biscuit',[(0,crisp(3.78,.31),1400),(.40,crisp(5.03,.31),1210),(.91,crisp(6.76,.35),895)])
leaf=cut('Crunching_munching_grinding','366bed96ce1e3e06e74187a62833bfe9c352dce8cbf03e832cb5df1deb2344c0',760,4100)
cue('leaf',[(0,leaf(1.81,.29),835),(.42,leaf(4.43,.32),620),(.91,leaf(7.18,.34),480)])
cue('carrot',[(0,crisp(5.87,.35),1210),(.42,crisp(3.13,.30),965),(.92,crisp(.61,.26),850)])
