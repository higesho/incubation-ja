"""訳を英語の文書ファイルに当てて out/IncJP/ に Shift-JIS で書き出し、DLL に埋め込む束 dll/pack.bin を作る。
訳は translation/ja.tsv（鍵<TAB>訳）。直しは translation/fix.tsv（同じ形、後勝ち）。
訳文の中の改行は \\n と書く（ゲームの文の中の改行）。
"""
import os, sys, struct, shutil, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import textlib

HERE = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
OUT = os.path.join(HERE, 'out', 'IncJP')
TR = os.path.join(HERE, 'translation')


def load_tsv(p):
    d = {}
    if not os.path.exists(p):
        return d
    for line in open(p, encoding='utf-8'):
        line = line.rstrip('\n').rstrip('\r')
        if not line or line.startswith('#') or '\t' not in line:
            continue
        k, v = line.split('\t', 1)
        d[k] = v.replace('\\n', '\r\n')
    return d


def load_tr():
    tr = load_tsv(os.path.join(TR, 'ja.tsv'))
    tr.update(load_tsv(os.path.join(TR, 'names.tsv')))
    tr.update(load_tsv(os.path.join(TR, 'fix_desc.tsv')))
    tr.update(load_tsv(os.path.join(TR, 'fix.tsv')))
    return tr


def check_sjis(s):
    s.encode('cp932')


def build(install_dir=None):
    tr = load_tr()
    if os.path.exists(OUT):
        shutil.rmtree(OUT)
    files = []
    bad = []
    for rel, p in textlib.walk_eng():
        text, enc = textlib.read_game(p)
        new = textlib.apply(rel, text, tr)
        try:
            data = textlib.encode_game(new, enc)
        except UnicodeEncodeError as e:
            bad.append((rel, str(e)))
            continue
        dst = os.path.join(OUT, 'TXT', rel.replace('/', os.sep))
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst, 'wb').write(data)
        files.append(('TXT\\' + rel.replace('/', '\\'), data))
    # 言語によらない DATA\Info.lcl（名前）
    if any(k.startswith('Info.lcl#') for k in tr):
        for k, v in tr.items():
            if k.startswith('Info.lcl#') and len(v.encode('cp932')) > textlib.INFO_MAX:
                bad.append((k, '長すぎる名前 ' + v))
        data = textlib.info_apply(tr)
        open(os.path.join(OUT, 'Info.lcl'), 'wb').write(data)
        files.append(('Info.lcl', data))
    # 作戦ファイルの名前の表（DLL が Missions\ の写しを作るときに使う）
    rows = []
    for k, v in load_tsv(os.path.join(TR, 'levnames.tsv')).items():
        if len(v.encode('cp932')) > 17:
            bad.append((k, '長すぎる名前 ' + v))
        rows.append('%s\t%s\r\n' % (k, v))
    data = ''.join(rows).encode('cp932')
    open(os.path.join(OUT, 'names.txt'), 'wb').write(data)
    files.append(('names.txt', data))
    for b in bad:
        print('SJIS にできない字:', b)
    # 束
    pack = bytearray(b'IJP1' + struct.pack('<I', len(files)))
    for name, data in files:
        nb = name.encode('ascii')
        pack += struct.pack('<H', len(nb)) + nb + struct.pack('<I', len(data)) + data
    open(os.path.join(HERE, 'dll', 'pack.bin'), 'wb').write(pack)
    print('files', len(files), 'pack', len(pack), 'translated', len(tr))


if __name__ == '__main__':
    build()
