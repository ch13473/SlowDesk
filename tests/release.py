"""Launch only the unpacked shipping executable. Never send commands to other instances."""
from desktop import *
import tempfile,zipfile
package=root/'dist/SlowDesk-1.0.0-rc2.zip'
def control():return user.FindWindowW('SlowDesk.Controller',None)
def canvas():return user.FindWindowW('SlowDesk.Scene',None)
def visible(hwnd):return bool(hwnd and user.IsWindowVisible(H(hwnd)))
def pet():return visible(user.FindWindowW('SlowDesk.Pet',None))
def own(hwnd,proc):
    pid=w.DWORD()
    if hwnd:user.GetWindowThreadProcessId(H(hwnd),c.byref(pid))
    return pid.value==proc.pid
assert not control() and not canvas(),'SlowDesk already running'
with tempfile.TemporaryDirectory(dir=out,prefix='便携版 测试 ') as d:
    path=Path(d)
    with zipfile.ZipFile(package) as z:
        assert sorted(z.namelist())==sorted(['SlowDesk.exe','使用说明.txt','素材来源.txt','SHA256SUMS.txt'])
        for line in z.read('SHA256SUMS.txt').decode('utf-8-sig').splitlines():
            sha,filename=line.split('  ')
            assert hashlib.sha256(z.read(filename)).hexdigest()==sha
        z.extractall(d)
    exe=path/'SlowDesk.exe'
    data=path/'SlowDeskData'
    assert exe.read_bytes()==(root/'build/v08/SlowDesk.exe').read_bytes()
    for index in range(3):
        proc=subprocess.Popen([exe,'--gpu','--probe'] if index==0 else [exe],cwd=root)
        try:
            wait_for(lambda:own(control(),proc) and visible(canvas()))
            hwnd=control()
            assert not user.FindWindowW('SlowDesk.Stage3.Probe',None)
            assert not user.GetWindowLongW(H(canvas()),-20)&0x00200000
            assert not user.SendMessageW(hwnd,msg,0,0)
            assert (data/'running.flag').exists()
            wait_for(lambda:pet()==(index==1))
            assert not user.SendMessageW(hwnd,msg,10,1) and pet()==(index==1)
            if index<2:
                user.SendMessageW(hwnd,0x8000+12,1,0x202)
                wait_for(lambda:pet()==(index==0))
                wait_for(lambda:(data/'settings.dat').exists())
            subprocess.run([exe],check=True,timeout=8,cwd=d)
            assert control()==hwnd and own(hwnd,proc)
            if index==0:
                proc.terminate();proc.wait(4)
                assert (data/'running.flag').exists()
            print('startup',index,'default A, production test channel closed, unique instance, state ok')
        finally:
            if own(control(),proc):user.PostMessageW(H(control()),16,0,0)
            try:proc.wait(5)
            except subprocess.TimeoutExpired:proc.terminate();proc.wait(3)
            if index:assert proc.returncode==0 and not (data/'running.flag').exists()
        assert not control() and not canvas()
    assert b'restart after interruption' in (data/'events.log').read_bytes()
    assert (data/'settings.bak').is_file()
    # Let Windows release image mappings before the temporary directory is collected.
    time.sleep(1.2)
    print('PASS: ZIP, hashes, clean exit, forced stop and recovery, settings persistence')
