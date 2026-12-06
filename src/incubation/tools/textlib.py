"""Incubation の文書ファイル（TXT 以下の .lcl/.txt）の読み書きと、訳す文の切り出し。

ファイル: 先頭 1 バイトが 0xFE なら全バイトを反転して保存（先頭は反転すると 0x01 の印）。
GUI の .lcl: %:NNN,"文";;  （区切りは , : ; のどれか。同じ番号が二度出ると一度目は欄の長さの埋め草）
説明の .txt: {:ラベル} から {*} まで。ブリーフィングの絵の行は DESC1 {:ラベル}文| の文だけ訳す。
"""
import os, re

GAME = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
ENG = os.path.join(GAME, 'DATA', 'TXT', 'English')


def read_game(path):
    d = open(path, 'rb').read()
    enc = len(d) > 0 and d[0] == 0xFE
    if enc:
        d = bytes(255 - b for b in d)
    return d.decode('cp932', 'surrogateescape'), enc


def encode_game(text, enc):
    # 色の印 {§1} の § は 1 バイトの 0xA7（cp932 の全角 § にしない）
    text = text.replace('{§', '{\udca7')
    b = text.encode('cp932', 'surrogateescape')
    if enc:
        b = bytes(255 - x for x in b)
    return b


def latin(text):
    """英語の原文は Latin-1（ä など）。cp932 で読んで化けた所を Latin-1 として読み直す"""
    return text.encode('cp932', 'surrogateescape').decode('latin1')


LCL_RE = re.compile(r'%:(\d+)([,:;])"([^"]*)"')
FILLER_RE = re.compile(r'^[\s\-\.0-9#]*$|^0123456789')


def lcl_items(text):
    """(位置, 番号, 何度目, 文) を返す"""
    seen = {}
    out = []
    for m in LCL_RE.finditer(text):
        num = m.group(1)
        k = seen.get(num, 0)
        seen[num] = k + 1
        out.append((m.start(3), m.end(3), num, k, m.group(3)))
    return out


LABEL_RE = re.compile(r'\{:([^}]+)\}')


def txt_items(text):
    """説明文の (開始, 終わり, ラベル, 文)。ラベルの直後から {*} または | の手前まで"""
    out = []
    for m in LABEL_RE.finditer(text):
        lab = m.group(1)
        s = m.end()
        # 行の頭の語（PIC/X/Y/DESC1）を見る
        ls = text.rfind('\n', 0, m.start()) + 1
        head = text[ls:m.start()].split('|')[-1].strip()
        if head in ('PIC', 'X', 'Y'):
            continue
        if head == 'DESC1':
            e = text.find('|', s)
        else:
            e = text.find('{*}', s)
        if e < 0:
            continue
        # 次のラベルが先に来るならそこまで（念のため）
        n = LABEL_RE.search(text, s)
        if n and n.start() < e:
            e = n.start()
        # {*} の閉じ忘れで後ろの注釈（* で始まる行）まで入った時はそこで切る
        c = re.search(r'\r?\n\*', text[s:e])
        if c:
            e = s + c.start()
        out.append((s, e, lab, text[s:e]))
    return out


def walk_eng():
    for root, ds, fs in os.walk(ENG):
        for f in sorted(fs):
            p = os.path.join(root, f)
            yield os.path.relpath(p, ENG).replace('\\', '/'), p


def has_words(s):
    return re.search(r'[A-Za-z]{2}', s) is not None


def segments():
    """訳す文の一覧 [(鍵, 英文, 種類)]"""
    out = []
    for rel, p in walk_eng():
        text, enc = read_game(p)
        if rel.lower().endswith('.lcl'):
            for s, e, num, k, val in lcl_items(text):
                if not has_words(val) or FILLER_RE.match(val):
                    continue
                kind = 'gui'
                if rel.lower().endswith('txtmod_a.lcl') and re.match(r'^[0-9]', val) and 160 <= int(num) <= 330:
                    if val[0] in '24':
                        continue        # 制作者の名前はそのまま
                    kind = 'credit'
                if rel.lower().endswith('txtmod_h.lcl') and 230 <= int(num) <= 251:
                    kind = 'scroll'         # 終幕の流れる文（行ごと）
                out.append(('%s#%s#%d' % (rel, num, k), latin(val), kind))
        else:
            for s, e, lab, val in txt_items(text):
                if not has_words(val):
                    continue
                out.append(('%s#%s' % (rel, lab), latin(val), 'desc' if 'DESC1' in text[text.rfind('\n', 0, s):s] else 'text'))
    return out


def apply(rel, text, tr):
    """英文のファイル text に訳 tr（鍵→訳）を当てた文を返す"""
    pieces = []
    last = 0
    if rel.lower().endswith('.lcl'):
        items = [(s, e, '%s#%s#%d' % (rel, num, k)) for s, e, num, k, val in lcl_items(text)]
    else:
        items = [(s, e, '%s#%s' % (rel, lab)) for s, e, lab, val in txt_items(text)]
    for s, e, key in items:
        if key in tr:
            pieces.append(text[last:s])
            pieces.append(tr[key])
            last = e
    pieces.append(text[last:])
    return ''.join(pieces)


# DATA\Info.lcl（言語によらない）: 装備・武器・兵の名前。名前は 28 バイトまで
INFO = os.path.join(GAME, 'DATA', 'Info.lcl')
INFO_RE = re.compile(r'^(SetEquipInfo|SetWeaponInfo|SetUnitInfo)\s*\(\s*(\d+)\s*,\s*"([^"]*)"', re.M)
INFO_KIND = {'SetEquipInfo': 'Equip', 'SetWeaponInfo': 'Weapon', 'SetUnitInfo': 'Unit'}
INFO_MAX = 28


def info_items(text):
    return [(m.start(3), m.end(3), 'Info.lcl#%s#%s' % (INFO_KIND[m.group(1)], m.group(2)), m.group(3))
            for m in INFO_RE.finditer(text)]


def info_segments():
    text, enc = read_game(INFO)
    return [(k, latin(v), 'name') for s, e, k, v in info_items(text) if has_words(v)]


def info_apply(tr):
    text, enc = read_game(INFO)
    pieces = []
    last = 0
    for s, e, k, v in info_items(text):
        if k in tr:
            pieces.append(text[last:s])
            pieces.append(tr[k])
            last = e
    pieces.append(text[last:])
    return encode_game(''.join(pieces), enc)
