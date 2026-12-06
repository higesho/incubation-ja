"""dist/Incubation_JP.zip を作る（先に build.py、dll/build.bat（引数なし）、audio/build.bat を走らせる）"""
import os, zipfile, hashlib
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
os.chdir(ROOT)
README = 'はじめにお読みください.txt'
SUB = '起動しないとき'
FILES = [('dll/out/DPLAYX.dll', 'DPLAYX.dll'),
         ('audio/out/audio.dll', SUB + '/audio.dll'),
         ('audio/out/sound.dll', SUB + '/sound.dll')]
zp = 'dist/Incubation_JP.zip'
dll = open(FILES[0][0], 'rb').read()
if b'IncJP_Test' in dll:
    raise SystemExit('dll/out/DPLAYX.dll が試験版です')
if b'IJP1' not in dll:
    raise SystemExit('dll/out/DPLAYX.dll に訳が入っていません')


def crlf(p):
    return open(p, encoding='utf-8').read().replace('\r\n', '\n').replace('\n', '\r\n').encode('utf-8')


os.makedirs('dist', exist_ok=True)
with zipfile.ZipFile(zp, 'w', zipfile.ZIP_DEFLATED) as z:
    z.writestr(README, crlf('dist_src/はじめにお読みください.txt'))
    for src, dst in FILES:
        z.write(src, dst)
    z.writestr(SUB + '/' + SUB + '.txt', crlf('dist_src/起動しないとき.txt'))
for src, dst in FILES:
    print(dst, os.path.getsize(src), hashlib.md5(open(src, 'rb').read()).hexdigest())
print(zp, os.path.getsize(zp), hashlib.md5(open(zp, 'rb').read()).hexdigest())
