"""External sampler. Counts CPU by process time, working set in decimal MB and PDH per-PID GPU activity."""
from desktop import *
import csv,datetime,statistics
class Memory(c.Structure):
    _fields_=[('cb',w.DWORD),('faults',w.DWORD)]+[(s,c.c_size_t) for s in ['peak','ws','a','b','c','d','pf','ppf','private','pws']]+[('shared',c.c_ulonglong)]
class Value(c.Structure):
    _fields_=[('status',w.DWORD),('value',c.c_double)]
class Item(c.Structure):
    _fields_=[('name',w.LPWSTR),('data',Value)]
class GPU:
    def __init__(self):
        self.api=c.windll.pdh
        self.h=H()
        if self.api.PdhOpenQueryW(None,0,c.byref(self.h)):raise RuntimeError('PDH open')
        self.counters={}
        for key,path in [('eng',r'\GPU Engine(*)\Utilization Percentage'),('vram',r'\GPU Process Memory(*)\Dedicated Usage'),('share',r'\GPU Process Memory(*)\Shared Usage')]:
            counter=H()
            if not self.api.PdhAddEnglishCounterW(self.h,path,0,c.byref(counter)):self.counters[key]=counter
        self.api.PdhCollectQueryData(self.h)
    def read(self,pid,dwm):
        self.api.PdhCollectQueryData(self.h)
        r={}
        for key,handle in self.counters.items():
            size=w.DWORD();n=w.DWORD()
            self.api.PdhGetFormattedCounterArrayW(handle,0x200|0x8000,c.byref(size),c.byref(n),None)
            if not size.value:continue
            buf=c.create_string_buffer(size.value)
            if self.api.PdhGetFormattedCounterArrayW(handle,0x200|0x8000,c.byref(size),c.byref(n),buf):continue
            items=c.cast(buf,c.POINTER(Item))
            vals=[(items[i].name,items[i].data.value) for i in range(n.value) if items[i].data.status in (0,1)]
            for prefix,ident in [('',pid),('dwm_',dwm)]:
                matches=[v for name,v in vals if name.startswith('pid_%d_'%ident)]
                if matches:r[prefix+key]=round(max(matches) if key=='eng' else sum(matches)/1e6,5)
        return r
    def close(self):self.api.PdhCloseQuery(self.h)
def metrics(h):
    t=[c.c_ulonglong() for _ in range(4)]
    if not k.GetProcessTimes(h,*[c.byref(v) for v in t]):raise OSError('GetProcessTimes')
    mem=Memory();mem.cb=c.sizeof(mem)
    if not c.windll.psapi.GetProcessMemoryInfo(h,c.byref(mem),mem.cb):raise OSError('GetProcessMemoryInfo')
    handles=w.DWORD();k.GetProcessHandleCount(h,c.byref(handles))
    return ((t[2].value+t[3].value)*1e-7,mem.ws/1e6,mem.private/1e6,mem.pws/1e6,handles.value,user.GetGuiResources(h,0))
def dwm_pid():
    sid=w.DWORD()
    k.ProcessIdToSessionId(os.getpid(),c.byref(sid))
    rows=csv.reader(subprocess.check_output(['tasklist','/fi','imagename eq dwm.exe','/fo','csv','/nh'],creationflags=0x8000000).decode('mbcs',errors='replace').splitlines())
    return next((int(r[1]) for r in rows if len(r)>3 and r[3]==str(sid.value)),0)
def cycle_count(handle):
    if not handle:return 0
    ticks=c.c_ulonglong()
    if not k.QueryProcessCycleTime(handle,c.byref(ticks)):raise OSError("QueryProcessCycleTime")
    return ticks.value
fields='run route mode second time interval frames fps cpu ws private pws handles gdi wakes worst_ms eng vram share dwm_eng dwm_vram dwm_share visible policy errors cycles'.split()
def sample(p,q,route,mode,secs,warm,run,f,dwm):
    pid=p.pid if p else 0
    h=H(int(p._handle)) if p else None
    g=GPU()
    def read():return metrics(h) if h else [0]*6
    def fetch(i):return q(i) if p else 0
    print('BEGIN',run,route,mode,secs,warm,datetime.datetime.now(),flush=True)
    if mode=='interactive':q(10,1)
    elif mode=='paused':q(10,2)
    elif mode=='hidden':q(10,3)
    elif mode=='static':q(11,2123)
    time.sleep(warm)
    g.read(pid,dwm)
    if p:q(15)
    last_cycles=cycle_count(h)
    prev=read()[0];frames=fetch(1);wakes=fetch(8)
    initial=last=time.perf_counter()
    results=[]
    try:
        for i in range(1,secs+1):
            time.sleep(max(0,initial+i-time.perf_counter()))
            fr=fetch(1);w=fetch(8)
            cpu,ws,priv,pws,handles,gdi=read()
            now=time.perf_counter();dt=now-last
            values=[run,route,mode,i,datetime.datetime.now().isoformat(timespec='milliseconds'),round(dt,5),fr-frames,round((fr-frames)/dt,3),round(100*(cpu-prev)/dt/os.cpu_count(),5),ws,priv,pws,handles,gdi,w-wakes,fetch(7)]
            row=dict(zip(fields,values))
            current=cycle_count(h);row["cycles"]=current-last_cycles;last_cycles=current
            row.update(g.read(pid,dwm))
            row.update(visible=fetch(5),policy=fetch(4),errors=fetch(3))
            if p and (p.poll()!=None or fetch(2)!=(route=='B') or row['errors']):raise RuntimeError('route lost')
            frames=fr;wakes=w;prev=cpu;last=now
            results.append(row)
            csv.DictWriter(f,fieldnames=fields).writerow(row);f.flush()
            if i%60==0:print(i,row,flush=True)
    finally:g.close()
    print('END',run,route,mode,{key:round(statistics.mean(x[key] for x in results if key in x),4) for key in ['cpu','fps','ws','private','pws','eng','vram','dwm_eng','visible'] if any(key in x for x in results)},flush=True)
if __name__=='__main__':
    name=sys.argv[1];dwm=dwm_pid()
    print('DWM',dwm,'threads',os.cpu_count())
    with (out/(name+'.csv')).open('x',newline='') as f:
        csv.DictWriter(f,fieldnames=fields).writeheader()
        for i,param in enumerate(sys.argv[2:]):
            route,mode,seconds,warm=param.split(':')
            args=route,mode,int(seconds),int(warm),i+1,f,dwm
            if route=='none':sample(None,None,*args)
            else:
                with launch(route) as (p,q,_):sample(p,q,*args)
