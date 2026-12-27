"""One short visit per scene on each renderer. No global input, separate saves."""
from modes import apply, launch, metrics, H, time, background, user, wait_for, capture, root, rect
from play import tap
import os, desktop
desktop.out=root/'out/rc4'
desktop.out.mkdir(exist_ok=True,parents=True)
os.environ.setdefault('SLOWDESK_BIN',str(root/'build/rc4'))
def check(route,back):
    with launch(route) as (p,q,_):
        apply(q,1,1201,1211,435)
        for zone,name,pet,delay in [(1,'meadow',1,1.17),(2,'forest',3,2.5),(3,'snow',2,1.12),
                                    (4,'spring',3,2.42),(5,'autumn',1,2.56)]:
            apply(q,400+zone,410+pet)
            wait_for(lambda:q(48)==zone and q(49)==pet)
            assert q(84)<0 and not q(85)
            time.sleep(2.18 if route=='A' else .31)
            rev=q(46);prior=q(86)
            tap(q,107,83)
            if zone==3:
                for expected in [1,2]:
                    assert q(85)==expected
                    time.sleep(.46)
                    tap(q,89,98)
                assert q(85)==3
            assert q(84)>=0
            time.sleep(delay if route=='A' else .5)
            if zone==1:assert q(86)!=prior
            assert q(46)==rev and not q(3)
            if route=='A':desktop.save(capture(q(12),back),name+'.bmp')
            print('PASS',route,name,'working set / private commit MB',metrics(H(int(p._handle)))[1:3],flush=True)
            if route=='A' and zone in (1,3,4):
                apply(q,1308)
                wait_for(lambda:q(50)==8)
                time.sleep(1.12)
                desktop.save(capture(q(12),back),name+'-hello.bmp')
                wait_for(lambda:q(50)==0)
        apply(q,400,410)
        wait_for(lambda:not q(48) and not q(49))
        time.sleep(.24)
        assert q(84)<0
        tap(q,151,111);assert q(82)>0
        apply(q,431)
        wait_for(lambda:q(63)==1 and not q(28))
        time.sleep(.25)
        assert q(84)<0 and not q(3)
        apply(q,3);time.sleep(.3)
        frames=q(1);time.sleep(.55)
        assert frames==q(1) and not q(4)
        print('PASS',route,'restored orchard, compact, hidden',flush=True)
if __name__=='__main__':
    back=background(6)
    try:
        for route in ('A','B'):check(route,back)
    finally:user.DestroyWindow(H(back))
