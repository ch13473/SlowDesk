"""Exercise v0.3 with real window hits, an isolated clock and a real restart."""
from desktop import *
import tempfile
def tap(q,x,y):
    hwnd=q(13)
    left,top,_,_=rect(hwnd)
    assert at(left+x,top+y)==hwnd,(x,y)
    key=x|(y<<16)
    user.SendMessageW(hwnd,0x201,1,key)
    user.SendMessageW(hwnd,0x202,0,key)
def snapshot(q,back,name):
    time.sleep(.25)
    save(capture(q(12),back),name+'.bmp')
    subprocess.run([os.environ['FFMPEG'],'-v','error','-y','-i',out/(name+'.bmp'),out/(name+'.png')],check=True)
def integration(base):
    back=background(6)
    try:
        with launch('A',base) as (p,q,ctrl):
            q(10,1)
            for spot in [(95,191),(119,273),(163,278),(207,283),(336,227),(410,282),(245,66)]:
                left,top,_,_=rect(q(12))
                assert at(left+spot[0],top+spot[1])==q(13)
            q(10,1000);tap(q,119,273)
            assert 28<=q(31)<=30
            q(10,1003);tap(q,163,278)
            assert 58<=q(31,1)<=60
            q(10,1004)
            q(10,1030)
            assert 178<=q(33)<=180
            snapshot(q,back,'tea')
            q(10,1032)
            tap(q,336,225);assert q(41)
            time.sleep(2.2)
            q(10,2);time.sleep(.2)
            read=q(35)
            assert 1<=read<=4
            q(44,65)
            assert q(35)==read
            q(10,2)
            tap(q,336,225)
            assert not q(41) and q(36)>=read and q(47)==q(36)
            q(10,1060);q(10,1062);q(10,1101);q(10,1051)
            assert q(37)==5 and q(38,1)==1
            q(10,1213);q(10,1202)
            assert q(42)==2 and q(43)
            q(10,1040)
            snapshot(q,back,'night')
            assert q(30)==1 and q(31)==0 and q(31,1)==0
            q(10,5);wait_for(lambda:q(2))
            q(10,1212);q(10,1201);q(10,1041)
            snapshot(q,back,'dusk')
            tap(q,119,273);q(10,1020)
            assert q(32)==1 and not q(30)
            tap(q,163,278)
            assert q(32,1)==1 and not q(30,1)
            q(10,1031);q(44,301)
            assert not q(33) and q(34)==1
            assert not q(3)
            q(10,1040);time.sleep(2.1);assert q(41)
        data=base/'SlowDeskData'
        main=data/'garden.dat';bak=data/'garden.bak'
        assert main.read_bytes()==bak.read_bytes()
        main.write_bytes(b'incomplete')
        with launch('A',base) as (p,q,ctrl):
            assert q(40) and q(32)==q(32,1)==1 and q(34)==1
            assert q(38,1) and q(37)==5 and not q(41) and q(35)>=1
            assert q(30,2)==1 and q(31,2)==-1
            assert main.read_bytes()==bak.read_bytes()
            main.write_bytes(b'SlowDeskGarden 9\nfuture')
            q(10,1050)
            assert q(39) and not q(38,0)
        with launch('A',base) as (p,q,ctrl):
            assert q(39)
            q(10,1000);assert not q(30)
        assert main.read_bytes()==b'SlowDeskGarden 9\nfuture'
        print('PASS crop, harvest replay, reading pause, tea, coffee, logging, light, weather, A/B, mirror, conflict')
    finally:user.DestroyWindow(H(back))
def real_offline(base):
    with launch('A',base) as (p,q,ctrl):
        q(10,1000);q(10,1010);q(10,1030)
        assert 29<=q(31)<=30
    start=time.monotonic()
    time.sleep(32)
    with launch('A',base) as (p,q,ctrl):
        gap=time.monotonic()-start
        assert q(31)==0 and q(30)==1 and 140<=q(33)<=149
        print('Offline seconds',round(gap,2),'remaining tea',q(33))
        q(10,1020);q(10,1020);assert q(32)==1
    with launch('A',base) as (p,q,ctrl):
        assert not q(30) and q(32)==1 and q(34)==0
        print('PASS real restart + harvest idempotence')
if __name__=='__main__':
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        (real_offline if 'offline' in sys.argv else integration)(Path(tmp))
