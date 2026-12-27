"""One feeding with the regular desktop, audio engine and a silent endpoint."""
from modes import *
from play import tap

if __name__=='__main__':
    os.environ['SLOWDESK_TEST_ENDPOINT']='1'
    with (out/'snack.csv').open('w',newline='') as f:
        csv.DictWriter(f,fieldnames=fields).writeheader()
        with launch('A') as (p,q,ctrl):
            apply(q,1,412,404,435,1211,1201,4003)
            wait_for(lambda:q(64)==1)
            q(10,1309)
            wait_for(lambda:q(50)==9)
            time.sleep(.5)
            left,top,_,_=rect(q(13))
            x,y=q(77),q(78)
            assert at(left+x,top+y)==q(13)
            done=False
            def check(index):
                global done
                if not done and index==1 and q(26)>3000:
                    tap(q,x,y)
                    done=True
                return q(index)
            sample(p,check,'A','snack',8,0,5,f,dwm_pid())
            assert done and q(80)>0 and q(50)==0 and q(64)==1
            print('PASS single snack completed, sound active, interaction ready')
