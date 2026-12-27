"""Black-box Win32 desktop probe. No global input hooks or keystroke injection."""
import ctypes as c,ctypes.wintypes as w,subprocess,time,sys,os,struct,contextlib,json,hashlib
from pathlib import Path
root=Path(__file__).resolve().parents[1]
out=root/'out/v08'
out.mkdir(exist_ok=True,parents=True)
user=c.windll.user32
gdi=c.windll.gdi32
k=c.windll.kernel32
user.SetProcessDpiAwarenessContext(c.c_void_p(-4))
H=c.c_void_p
for fn in (user.CreateWindowExW,user.WindowFromPoint,user.FindWindowW,user.GetDC,user.GetForegroundWindow,gdi.CreateCompatibleDC,gdi.CreateCompatibleBitmap,gdi.SelectObject,user.MonitorFromWindow):
    fn.restype=H
user.SendMessageW.restype=c.c_ssize_t
user.SendMessageW.argtypes=[H,c.c_uint,c.c_size_t,c.c_ssize_t]
msg=0x8000+60
def rect(hwnd):
    r=w.RECT()
    if not user.GetWindowRect(H(hwnd),c.byref(r)):raise RuntimeError('no window')
    return r.left,r.top,r.right-r.left,r.bottom-r.top
def at(x,y):return user.WindowFromPoint(w.POINT(x,y))
class Class(c.Structure):
    _fields_=[('style',w.UINT),('proc',H),('cls',c.c_int),('wnd',c.c_int),('instance',H),('ico',H),('cur',H),('bg',H),('menu',w.LPCWSTR),('name',w.LPCWSTR)]
def register(color):
    wc=Class()
    wc.proc=c.cast(user.DefWindowProcW,H)
    wc.name='SlowDeskTest'+str(color)
    wc.bg=gdi.GetStockObject(0 if color==6 else 4)
    user.RegisterClassW(c.byref(wc))
    return wc.name
def background(color=2):
    W=user.GetSystemMetrics(0);Y=user.GetSystemMetrics(1)
    # A controlled solid window covers only the lab area and never accepts focus.
    bw=min(W,530);bh=min(Y,450)
    win=user.CreateWindowExW(0x08000088,register(color),'SlowDesk test backdrop',0x90000000,W-bw,Y-bh,bw,bh,None,None,None,None)
    assert win
    user.UpdateWindow(H(win))
    return win
def capture(hwnd,back):
    x,y,W,Y=rect(hwnd)
    l,t,bw,bh=rect(back)
    assert l<=x and t<=y and x+W<=l+bw and y+Y<=t+bh,(rect(hwnd),rect(back))
    assert at(x+4,y+4)==back and at(x+W-5,y+Y-5)==back,'backdrop obscured'
    dc=H(user.GetDC(None)); mem=H(gdi.CreateCompatibleDC(dc))
    bitmap=H(gdi.CreateCompatibleBitmap(dc,W,Y));old=H(gdi.SelectObject(mem,bitmap))
    try:
        assert gdi.BitBlt(mem,0,0,W,Y,dc,x,y,0x40cc0020)
        gdi.SelectObject(mem,old)
        data=c.create_string_buffer(W*Y*4)
        header=struct.pack('<IiiHHIIiiII',40,W,-Y,1,32,0,len(data),0,0,0,0)
        desc=c.create_string_buffer(header+bytes(16))
        assert gdi.GetDIBits(mem,bitmap,0,Y,data,desc,0)==Y
        return data.raw
    finally:
        gdi.DeleteObject(bitmap);gdi.DeleteDC(mem);user.ReleaseDC(None,dc)
def save(data,name):
    header=struct.pack('<IiiHHIIiiII',40,480,-360,1,32,0,len(data),0,0,0,0)
    (out/name).write_bytes(struct.pack('<2sIHHI',b'BM',54+len(data),0,0,54)+header+data)
def wait_for(test,timeout=8):
    end=time.perf_counter()+timeout
    while time.perf_counter()<end:
        if test():return
        time.sleep(.04)
    raise TimeoutError(str(test))
@contextlib.contextmanager
def launch(route,base=None):
    import tempfile
    if base is None:
        with tempfile.TemporaryDirectory(dir=out) as folder:
            with launch(route,folder) as process:
                yield process
        return
    folder=Path(os.environ.get('SLOWDESK_BIN',str(root/'build/v08')))
    exe=folder/'SlowDeskProbe.exe'
    assert not user.FindWindowW('SlowDesk.Stage3.Probe',None)
    start=time.perf_counter()
    p=subprocess.Popen([exe]+(['--gpu'] if route=='B' else []),env=dict(os.environ,SLOWDESK_TEST_DATA=str(base)))
    ctrl=None
    try:
        for _ in range(200):
            ctrl=user.FindWindowW('SlowDesk.Stage3.Probe',None)
            if ctrl or p.poll()!=None:break
            time.sleep(.03)
        if not ctrl:raise RuntimeError(('not started',p.poll()))
        def q(i,arg=0):return user.SendMessageW(ctrl,msg,i,arg)
        wait_for(lambda:q(1)>0)
        print('START',route,p.pid,'startup',round(time.perf_counter()-start,3),'gpu',q(2),'errors',q(3),'icon',q(16),'fps',q(4),rect(q(12)),flush=True)
        assert q(2)==(route=='B') and not q(3) and q(16)
        yield p,q,ctrl
    finally:
        if ctrl:user.PostMessageW(H(ctrl),16,0,0)
        try:p.wait(6)
        except subprocess.TimeoutExpired:p.terminate();p.wait(4)
        assert p.returncode==0,p.returncode
def smoke():
    results={}
    for shade in (6,4):
        # SS_WHITERECT, SS_BLACKRECT
        back=background(shade)
        try:
            for route in ('A','B'):
                with launch(route) as (p,q,ctrl):
                    def cmd(n):q(10,n);time.sleep(.19)
                    q(11,2123);time.sleep(.35)
                    hw=q(12);x,y,W,Y=rect(hw)
                    print('points',back,at(x+4,y+4),at(x+207,y+213),flush=True)
                    img=capture(hw,back)
                    name=route+str(shade)
                    save(img,name+'.bmp')
                    center=img[(220*480+210)*4:][:3]
                    print(name,center.hex(),img[:3].hex(),flush=True)
                    assert center!=img[:3] and at(x+207,y+213)==back
                    focus=user.GetForegroundWindow()
                    cmd(1);hit=q(13)
                    assert at(x+207,y+213)==hit and at(x+270,y+200)==back
                    assert user.SendMessageW(hit,0x21,0,0)==3
                    user.SendMessageW(hit,0x201,1,210|(218<<16));user.SendMessageW(hit,0x202,0,210|(218<<16))
                    assert q(6)==1 and user.GetForegroundWindow()==focus
                    q(11,-1);cmd(1);time.sleep(.24)
                    assert q(4)==15
                    cmd(2);n=q(1);time.sleep(.64);assert q(1)==n and q(4)==0
                    cmd(3);assert not q(5) and not user.IsWindowVisible(H(hw))
                    cmd(3);assert q(4)==0
                    cmd(2);assert q(1)>n
                    for scale in [125,150,200,100]:
                        cmd(scale);wait_for(lambda:rect(q(12))[2]==round(4.8*scale))
                    cmd(9);assert q(9)==1 and q(3)==0 and q(2)==(route=='B')
                    cmd(5 if route=='A' else 4);wait_for(lambda:q(2)==(route=='A'))
                    cmd(4 if route=='A' else 5);wait_for(lambda:q(2)==(route=='B'))
                    assert not q(3)
                    results[name]=dict(sha256=hashlib.sha256(img).hexdigest(),interactive=q(6),resets=q(9),fallbacks=q(3),frames=q(1))
                    print('PASS',name,flush=True)
        finally:user.DestroyWindow(H(back))
    (out/'smoke.json').write_text(json.dumps(results,indent=2))
if __name__=='__main__':smoke()
