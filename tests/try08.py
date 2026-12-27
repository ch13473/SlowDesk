"""Brief measurements of four ordinary states. No cycles or stress workloads."""
from modes import *
with (out/'sample.csv').open('w',newline='') as f:
    csv.DictWriter(f,fieldnames=fields).writeheader()
    os.environ['SLOWDESK_TEST_ENDPOINT']='1'
    dwm=dwm_pid()
    print('logical CPUs',os.cpu_count(),'A, WASAPI output silenced after mixing')
    for i,(mode,cmds) in enumerate([('solo',[431,435,35]),('garden',[]),('read',[1501,4003]),('hidden_idle',[434])],1):
        with launch('A') as (p,q,ctrl):
            apply(q,1201,1211,*cmds)
            if mode=='read':wait_for(lambda:q(64)==1)
            if mode=='hidden_idle':wait_for(lambda:not q(5))
            sample(p,q,'A',mode,8,2,i,f,dwm)
            if mode=='hidden_idle':assert not q(5) and not q(4)
            if mode=='read':assert q(64)==1
