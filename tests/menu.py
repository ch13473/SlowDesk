"""Inspect only the test instance, without global mouse or keyboard input."""
from desktop import *
import tempfile,zipfile
user.GetMenuStringW.argtypes=[H,c.c_uint,w.LPWSTR,c.c_int,c.c_uint]
user.GetSubMenu.restype=H
user.GetMenuItemCount.argtypes=[H]
def labels(menu):
    result=[]
    for i in range(user.GetMenuItemCount(H(menu))):
        text=c.create_unicode_buffer(200)
        user.GetMenuStringW(menu,i,text,200,0x400)
        if text.value:result.append(text.value)
        sub=user.GetSubMenu(H(menu),i)
        if sub:result.extend(labels(sub))
    return result
def get_popup(pid):
    windows=[]
    @c.WINFUNCTYPE(w.BOOL,H,w.LPARAM)
    def visit(hwnd,arg):
        owner=w.DWORD();user.GetWindowThreadProcessId(H(hwnd),c.byref(owner))
        if pid!=owner.value:return True
        name=c.create_unicode_buffer(80)
        user.GetClassNameW(H(hwnd),name,80)
        if name.value=='#32768' and user.IsWindowVisible(H(hwnd)):windows.append(hwnd)
        return True
    user.EnumWindows(visit,0)
    return windows
def control():return user.FindWindowW('SlowDesk.Controller',None)
assert not control()
with tempfile.TemporaryDirectory(dir=out) as tmp:
    with zipfile.ZipFile(root/'dist/SlowDesk-1.0.0-rc2.zip') as z:z.extractall(tmp)
    proc=subprocess.Popen([Path(tmp)/'SlowDesk.exe'])
    ctrl=None
    try:
        wait_for(lambda:control() and user.FindWindowW('SlowDesk.Scene',None))
        hwnd=control()
        owner=w.DWORD();user.GetWindowThreadProcessId(H(hwnd),c.byref(owner))
        assert owner.value==proc.pid
        ctrl=hwnd
        wait_for(lambda:user.IsWindowVisible(H(user.FindWindowW('SlowDesk.Scene',None))))
        user.SendMessageW(ctrl,0,0,0)
        time.sleep(.35)
        user.PostMessageW(H(ctrl),0x8000+12,1,0x205)
        wait_for(lambda:get_popup(proc.pid),6)
        popup=get_popup(proc.pid)[0]
        menu=user.SendMessageW(popup,0x01e1,0,0)
        items=labels(menu)
        print('\n'.join(items))
        for text in ['只留桌宠','桌宠与小物件','只看风景','保持隐藏','小白羊  ·  云朵','自习与放松','添加本地 WAV  ·  本次列表 0/8','环境与音乐','树下呼吸  ·  3 分钟','更换风景  ·  苹果树下','选择伙伴  ·  麦芽','陪伙伴玩','追毛线球','种草莓     90 秒','轻风','大小','位置与显示器','帧率','渲染与素材','重新加载素材','菜园与收获篮','茶桌与咖啡','陪读与记录','池畔小憩与提醒','天气与昼夜','退出 SlowDesk']:
            assert text in items
        def close_menu():
            user.PostMessageW(H(ctrl),0x1f,0,0)
            wait_for(lambda:not get_popup(proc.pid))
        close_menu()
        hit=user.FindWindowW('SlowDesk.Pet',None)
        user.GetWindowThreadProcessId(H(hit),c.byref(owner))
        assert owner.value==proc.pid
        user.SendMessageW(ctrl,0x8000+12,1,0x202)
        wait_for(lambda:user.IsWindowVisible(H(hit)))
        _,_,width,height=rect(hit)
        def tap(x,y):
            point=round(x*width/480)|(round(y*height/360)<<16)
            user.SendMessageW(hit,0x201,1,point)
            user.SendMessageW(hit,0x202,0,point)
        point=round(192*width/480)|(round(206*height/360)<<16)
        user.PostMessageW(H(hit),0x205,0,point)
        wait_for(lambda:get_popup(proc.pid),6)
        popup=get_popup(proc.pid)[0]
        choices=labels(user.SendMessageW(popup,0x01e1,0,0))
        assert '追毛线球' in choices and '伸个懒腰' in choices and '亲手喂食  ·  拖动或轻点零食' in choices and '铺垫小睡' in choices and '选择伙伴  ·  麦芽' not in choices
        close_menu()
        print('PASS companion right-click menu')
        for x,y,label in [(104,276,'种番茄'),(113,211,'清茶'),(406,280,'饮水'),(245,66,'预览夜晚')]:
            tap(x,y)
            wait_for(lambda:get_popup(proc.pid),6)
            popup=get_popup(proc.pid)[0]
            options=labels(user.SendMessageW(popup,0x01e1,0,0))
            assert any(label in entry for entry in options),options
            close_menu()
        tap(354,206)
        data=Path(tmp)/'SlowDeskData/garden.dat'
        wait_for(data.is_file)
        # A nested Win32 menu loop used to drop the entire interval after five seconds.
        user.PostMessageW(H(ctrl),0x8000+12,1,0x205)
        wait_for(lambda:get_popup(proc.pid),6)
        time.sleep(6.4)
        close_menu()
        tap(354,206)
        recorded=int(data.read_text().splitlines()[7].split()[1])
        print('reading after 6.4 s menu',recorded)
        assert 5<=recorded<=8
        print('PASS production tray, crop, drink, pond, sky popup and reading through 6.4 s menu loop')
    finally:
        if ctrl:
            user.PostMessageW(H(ctrl),0x1f,0,0)
            user.PostMessageW(H(ctrl),16,0,0)
        try:proc.wait(4)
        except subprocess.TimeoutExpired:proc.terminate();proc.wait(3)
        assert proc.returncode==0
