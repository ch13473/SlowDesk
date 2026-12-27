"""Isolated per-mode sampler and bounded switching soak. Never opens an output device."""
from bench import *
from tempfile import TemporaryDirectory
def apply(q,*cmds):
    for n in cmds:
        q(10,n)
        if 430<=n<=433:wait_for(lambda:not q(28))
def verify():
    with TemporaryDirectory(dir=out) as d:
        with launch('A',d) as (p,q,ctrl):
            assert q(64)==0
            apply(q,431,412,1,1201,1211)
            assert rect(q(12))[2:]==(360,200) and q(63)==1
            x,y,_,_=rect(q(12))
            assert at(x+130,y+130)==q(13) and at(x+270,y+90)!=q(13)
            apply(q,432,410,2001,4011,4003)
            wait_for(lambda:q(64)==1 and q(67))
            assert 2997<=q(60)<=3000
            apply(q,2020);n=q(60);q(62,65);assert q(65) and q(60)==n
            apply(q,2020);q(62,n);wait_for(lambda:q(68))
            assert 598<=q(60)<=600
            q(62,q(60));wait_for(lambda:q(60)==-1)
            apply(q,2011)
            wait_for(lambda:q(66))
            apply(q,434)
            wait_for(lambda:q(64)==2 and not q(5))
            n=q(1);r=q(60);time.sleep(1.7)
            assert q(1)==n and q(60)<r
            apply(q,437)
            wait_for(lambda:q(64)==1)
            for sub in (7,8):
                user.SendMessageW(ctrl,0x02b1,sub,0)
                wait_for(lambda:q(64)==(2 if sub==7 else 1))
                assert q(65)==(sub==7)
            apply(q,13,433,2021,4004)
            wait_for(lambda:q(5) and not q(66))
            x,y,_,_=rect(q(12))
            assert at(x+q(45),y+q(54)-30)!=q(13)
            apply(q,431,412,2000,434)
            time.sleep(.15)
        with launch('A',d) as (_,q,_):
            assert not q(5) and q(49)==2 and q(63)==1 and q(65) and q(64)==0 and q(69)
            apply(q,13,2021)
            wait_for(lambda:q(5))
            print('PASS modes, compact hit, pause, break, hide, opt-in sound, session lock, persisted timer and restore')
    with launch('A') as (_,q,_):
        for id,form in [(1500,1),(1501,2),(1502,0),(2021,0),(1503,0)]:
            apply(q,id);wait_for(lambda:q(63)==form and not q(28))
            assert q(64)==0
            if id==1501:assert q(67) and q(43)
            if id==1502:assert q(66)
            if id==1503:assert q(59)==2
        print('PASS four shortcuts preserve mute')
    with launch('B') as (_,q,_):
        for n in [431,432,433,430]:
            apply(q,n);time.sleep(.12)
            assert q(2)==1 and not q(3) and q(63)==n-430
        print('PASS GPU four display modes')
def measure(seconds):
    dwm=dwm_pid()
    print('threads',os.cpu_count())
    rows=[('solo',[431,435,35]),('play',[431,1,1301]),('island',[]),('study',[432,2001,1202]),
          ('breathe',[2011]),('mixed',[4011,4003]),('audio',[437,4003,434]),('stopped',[434,2])]
    with (out/'modes.csv').open('w',newline='') as f:
        csv.DictWriter(f,fieldnames=fields).writeheader()
        for i,(mode,cmds) in enumerate(rows):
            with launch('A') as (p,q,ctrl):
                apply(q,1211,1201,*cmds)
                if 4003 in cmds:wait_for(lambda:q(64)==1)
                sample(p,q,'A',mode,seconds,1,i+1,f,dwm)
                if 4003 in cmds:assert q(64)==1
def soak(duration):
    with launch('A') as (p,q,ctrl):
        h=H(int(p._handle))
        start=time.perf_counter();i=0;data=[]
        while time.perf_counter()-start<duration:
            for n in range(4):
                apply(q,430+n,410+n,400+(i+n)%6,2000 if n==2 else 2011 if n==3 else 2021,
                      4003 if n%2 else 4004)
                wait_for(lambda:q(64)==(n%2))
                time.sleep(.29)
            apply(q,430,410,400,2021,4004,1201,1211)
            time.sleep(.24)
            i+=1
            assert not q(3) and q(5)
            data.append([i,round(time.perf_counter()-start,2),*metrics(h)[1:]])
        print('switches',i*5,'audio starts',i*2,'first',data[0],'last',data[-1])
        with (out/'stress.csv').open('w',newline='') as f:
            writer=csv.writer(f);writer.writerow('round seconds ws private pws handles gdi'.split());writer.writerows(data)
        assert data[-1][-2]<=data[0][-2]+8 and data[-1][-1]<=data[0][-1]+2
if __name__=='__main__':
    if 'verify' in sys.argv:verify()
    if 'bench' in sys.argv:
        if 'endpoint' in sys.argv:os.environ['SLOWDESK_TEST_ENDPOINT']='1'
        print('WASAPI zero output' if 'endpoint' in sys.argv else 'offline mix')
        measure(15)
    if 'soak' in sys.argv:soak(180)
