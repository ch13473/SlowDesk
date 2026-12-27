"""A few direct user journeys. Synthetic messages only to our private hit window."""
from modes import *
from play import tap
def interact():
    back=background(6)
    try:
        with launch('A') as (_,q,ctrl):
            apply(q,1,431,1211,1201)
            hit=q(13)
            def send(m,x,y):
                user.SendMessageW(hit,m,int(m==0x201),x|(y<<16))
            wait_for(lambda:rect(q(12))[2:]==(360,200))
            x0,y0,_,_=rect(hit)
            assert at(x0+130,y0+114)==hit and at(x0+280,y0+150)==back
            before=user.GetForegroundWindow()
            for x in (110,126,143,155,133,117,107,123,139,155):
                send(0x200,x,112);time.sleep(.04)
            assert q(74)>0 and q(6)==1
            time.sleep(1.55)
            for index in (0,2):
                apply(q,410+index)
                send(0x201,130,115)
                for x in (123,120,120,120,120,120,120,120):
                    send(0x200,x,115);time.sleep(.055)
                assert q(70)>92 and q(73)>10,(q(70),q(73))
                send(0x202,130,115)
                wait_for(lambda:not q(28) and not q(70))
                assert rect(hit)[0]<x0
                apply(q,6);wait_for(lambda:rect(hit)[0]==x0)
            assert before==user.GetForegroundWindow() and not q(3)
            print('PASS gentle stroke, no activation, pickup, swing and release on Malt and Cloud')
            apply(q,410,432)
            wait_for(lambda:at(x0+238,y0+150)==hit)
            tap(q,238,150)
            wait_for(lambda:q(71)==100)
            assert not q(41) and q(60)==-1
            apply(q,2001)
            time.sleep(1.7);then=q(72)
            tap(q,238,150);wait_for(lambda:q(72)>then)
            page=q(72)
            tap(q,238,150);assert q(72)==page
            apply(q,2020);time.sleep(1.65)
            tap(q,238,150);assert q(72)==page and q(65)
            apply(q,2020,2022)
            wait_for(lambda:q(68) and not q(71))
            assert at(x0+238,y0+150)==back
            apply(q,2021,1452);wait_for(lambda:q(75)>35)
            print('PASS preview book without timer, page debounce, pause, close, rest pass-through and stretch')
    finally:user.DestroyWindow(H(back))
if __name__=='__main__':interact()
