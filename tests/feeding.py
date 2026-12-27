"""Private Win32 messages only. Real hit-test, no desktop input injection."""
from modes import *
from play import tap

def offer(q):
    q(10,1309)
    wait_for(lambda:q(50)==9)
    point=round(q(77)*1.25),round(q(78)*1.25)
    left,top,_,_=rect(q(13))
    wait_for(lambda:at(left+point[0],top+point[1])==q(13))
    return point

def check(route):
    with launch(route) as (_,q,ctrl):
        apply(q,1,431,435,1211,1201)
        hit=q(13)
        def send(m,x,y):
            user.SendMessageW(hit,m,int(m!=0x202),x|(y<<16))
        def inside(pt):
            x,y,_,_=rect(hit)
            return at(x+pt[0],y+pt[1])==hit
        wait_for(lambda:rect(hit)[2:]==(360,200))
        place=rect(hit)
        before=user.GetForegroundWindow()
        point=offer(q)
        wait_for(lambda:inside(point))
        send(0x201,*point);send(0x200,245,105);send(0x202,245,105)
        assert q(50)==9 and not q(79) and q(80)<0
        send(0x201,*point);send(0x1f,0,0)
        assert q(50)==9 and not q(79)
        send(0x201,*point);send(0x200,111,116)
        wait_for(lambda:q(81)>50)
        send(0x202,116,123)
        wait_for(lambda:q(50)==2 and q(80)>0)
        assert not q(79) and not inside(point)
        contact=q(80)
        time.sleep(.27)
        assert q(80)==contact and rect(hit)==place
        assert user.GetForegroundWindow()==before and not q(3)
        print('PASS',route,'miss, capture cancellation, approach, bite once, pass-through, focus and desktop position')
        apply(q,412);tap(q,*offer(q));wait_for(lambda:q(80)>contact)
        point=offer(q)
        send(0x201,*point);apply(q,413)
        assert not q(79) and not q(50)
        point=offer(q);send(0x201,*point);apply(q,1)
        assert not q(79) and not q(50)
        apply(q,1,411,1302)
        assert q(50)==2
        print('PASS',route,'click to offer, switch pet, turn off interaction, quick share')
if __name__=='__main__':
    back=background(6)
    try:
        check('A')
        check('B')
    finally:user.DestroyWindow(H(back))
