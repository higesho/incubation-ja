# Incubation の窓を「起動したプロセス番号」で特定して撮影・操作する（前面の窓は見ない）
import ctypes, ctypes.wintypes as W, json, os, subprocess, sys, time
from PIL import Image

GAME = r'L:\Games\GOG\TocaRaceDriver3\Battle Isle Incubation'
STATE = os.path.join(os.path.dirname(__file__), '..', 'test', 'win.json')
SHOTS = os.path.join(os.path.dirname(__file__), '..', 'shots')
u = ctypes.windll.user32
g = ctypes.windll.gdi32
u.SetProcessDPIAware()

def save_state(d):
    os.makedirs(os.path.dirname(STATE), exist_ok=True)
    json.dump(d, open(STATE, 'w'))
def load_state():
    return json.load(open(STATE))

def windows_of(pid, visible=True):
    res = []
    @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def cb(h, l):
        p = W.DWORD()
        u.GetWindowThreadProcessId(h, ctypes.byref(p))
        if p.value == pid and (u.IsWindowVisible(h) or not visible):
            t = ctypes.create_unicode_buffer(256); u.GetWindowTextW(h, t, 256)
            c = ctypes.create_unicode_buffer(256); u.GetClassNameW(h, c, 256)
            r = W.RECT(); u.GetClientRect(h, ctypes.byref(r))
            res.append((h, t.value, c.value, r.right, r.bottom))
        return True
    u.EnumWindows(cb, 0)
    return res

def hwnd():
    st = load_state()
    ws = windows_of(st['pid'])
    ws = [w for w in ws if w[3] > 200]
    if not ws:
        raise SystemExit('window not found for pid %d' % st['pid'])
    return ws[0][0]

def shot(name='shot', scale=1.0):
    h = hwnd()
    r = W.RECT(); u.GetClientRect(h, ctypes.byref(r))
    w, hh = r.right, r.bottom
    hdc = u.GetDC(h)
    mdc = g.CreateCompatibleDC(hdc)
    bmp = g.CreateCompatibleBitmap(hdc, w, hh)
    g.SelectObject(mdc, bmp)
    u.PrintWindow(h, mdc, 3)  # PW_CLIENTONLY | PW_RENDERFULLCONTENT
    class BMI(ctypes.Structure):
        _fields_ = [('biSize', W.DWORD), ('biWidth', W.LONG), ('biHeight', W.LONG), ('biPlanes', W.WORD),
                    ('biBitCount', W.WORD), ('biCompression', W.DWORD), ('biSizeImage', W.DWORD),
                    ('biXPelsPerMeter', W.LONG), ('biYPelsPerMeter', W.LONG), ('biClrUsed', W.DWORD),
                    ('biClrImportant', W.DWORD)]
    bmi = BMI(); bmi.biSize = ctypes.sizeof(BMI); bmi.biWidth = w; bmi.biHeight = -hh
    bmi.biPlanes = 1; bmi.biBitCount = 32
    buf = ctypes.create_string_buffer(w * hh * 4)
    g.GetDIBits(mdc, bmp, 0, hh, buf, ctypes.byref(bmi), 0)
    g.DeleteObject(bmp); g.DeleteDC(mdc); u.ReleaseDC(h, hdc)
    img = Image.frombuffer('RGB', (w, hh), buf, 'raw', 'BGRX', 0, 1)
    if scale != 1.0:
        img = img.resize((int(w * scale), int(hh * scale)))
    os.makedirs(SHOTS, exist_ok=True)
    p = os.path.join(SHOTS, name + '.png')
    img.save(p)
    print(p, w, hh)

VK = {'enter': 0x0D, 'esc': 0x1B, 'space': 0x20, 'up': 0x26, 'down': 0x28, 'left': 0x25, 'right': 0x27,
      'tab': 0x09, 'back': 0x08, 'f1': 0x70, 'f2': 0x71, 'f3': 0x72, 'f4': 0x73, 'f5': 0x74, 'f10': 0x79}
def key(k, hold=0.05):
    h = hwnd()
    vk = VK.get(k.lower()) or ord(k.upper())
    sc = u.MapVirtualKeyW(vk, 0)
    u.PostMessageW(h, 0x100, vk, 1 | (sc << 16))
    time.sleep(hold)
    u.PostMessageW(h, 0x101, vk, 1 | (sc << 16) | (3 << 30))

import mmap
_shm = None
def set_mouse(x, y):
    # 試験版 DLL が GetCursorPos の代わりに読む位置（Local\IncJP_Test）
    global _shm
    import struct
    if _shm is None:
        _shm = mmap.mmap(-1, 12, tagname='Local\IncJP_Test')
    _shm.seek(0); _shm.write(struct.pack('<iii', 0x4A434E49, int(x), int(y)))
    time.sleep(0.15)

def click(x, y, right=False):
    h = hwnd()
    set_mouse(x, y)
    lp = (int(y) << 16) | (int(x) & 0xFFFF)
    u.PostMessageW(h, 0x200, 0, lp)
    time.sleep(0.05)
    d, up_, mk = (0x204, 0x205, 2) if right else (0x201, 0x202, 1)
    u.PostMessageW(h, d, mk, lp); time.sleep(0.08); u.PostMessageW(h, up_, 0, lp)

def move(x, y):
    set_mouse(x, y)
    u.PostMessageW(hwnd(), 0x200, 0, (int(y) << 16) | (int(x) & 0xFFFF))

def start(args):
    env = dict(os.environ)
    if os.environ.get('INC_COMPAT') is not None: env['__COMPAT_LAYER'] = os.environ['INC_COMPAT']
    exe = os.environ.get('INC_EXE', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'test', 'run', 'Incubation.exe'))
    p = subprocess.Popen([exe] + args, cwd=GAME, env=env)
    save_state({'pid': p.pid})
    print('pid', p.pid)

if __name__ == '__main__':
    c = sys.argv[1]
    if c == 'start': start(sys.argv[2:] or ['-english', '-directx'])
    elif c == 'list':
        for w in windows_of(load_state()['pid'], visible=False): print(w)
    elif c == 'shot': shot(sys.argv[2] if len(sys.argv) > 2 else 'shot', float(sys.argv[3]) if len(sys.argv) > 3 else 1.0)
    elif c == 'key':
        for k in sys.argv[2:]:
            key(k); time.sleep(0.3)
    elif c == 'click': click(int(sys.argv[2]), int(sys.argv[3]))
    elif c == 'rclick': click(int(sys.argv[2]), int(sys.argv[3]), True)
    elif c == 'move': move(int(sys.argv[2]), int(sys.argv[3]))
    elif c == 'kill':
        os.system('taskkill /F /PID %d' % load_state()['pid'])
