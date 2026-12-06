"""訳の束を作る・集める。
batch.py make   : translation/src.tsv から translation/batches/in_NN.tsv を作る（同じ英文は最初の一つだけ）
batch.py merge  : translation/batches/out_NN.tsv を確かめて translation/ja.tsv にまとめる
"""
import os, re, sys, glob, collections

HERE = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
TR = os.path.join(HERE, 'translation')
BD = os.path.join(TR, 'batches')


def load_src():
    out = []
    for line in open(os.path.join(TR, 'src.tsv'), encoding='utf-8'):
        k, kind, en = line.rstrip('\n').split('\t', 2)
        out.append((k, kind, en))
    return out


def group(k):
    f = k.split('#')[0]
    m = re.match(r'Briefing/_C_(\d+)', f)
    if m:
        n = int(m.group(1))
        if n < 112: return 1
        if n < 124: return 2
        if n < 140: return 3
        if n < 150: return 4
        if n < 160: return 5
        if n < 170: return 6
        return 7
    if f.startswith('Briefing/'): return 8
    if f in ('GUI/Txtmod_a.lcl', 'GUI/Txtmod_h.lcl'): return 9
    if f.startswith('GUI/'): return 10
    if f.startswith('Info/'): return 11
    return 0


def make():
    os.makedirs(BD, exist_ok=True)
    seen = {}
    dup = {}
    bat = collections.defaultdict(list)
    for k, kind, en in load_src():
        if kind in ('name', 'scroll'):
            continue
        if en in seen:
            dup[k] = seen[en]
            continue
        seen[en] = k
        bat[group(k)].append((k, kind, en))
    for g, items in sorted(bat.items()):
        with open(os.path.join(BD, 'in_%02d.tsv' % g), 'w', encoding='utf-8', newline='\n') as f:
            for k, kind, en in items:
                f.write('%s\t%s\t%s\n' % (k, kind, en))
        print(g, len(items), sum(len(e.split()) for _, _, e in items))
    with open(os.path.join(BD, 'dup.tsv'), 'w', encoding='utf-8', newline='\n') as f:
        for k, v in dup.items():
            f.write('%s\t%s\n' % (k, v))
    print('dup', len(dup))


TAGS = ['{§1}', '{§0}', '{#1}', '{#0}', '@', '{*}']


def check(k, kind, en, ja):
    errs = []
    for t in TAGS:
        if en.count(t) != ja.count(t):
            errs.append('印 %s の数 %d→%d' % (t, en.count(t), ja.count(t)))
    # 印の並び
    seq = lambda s: re.findall(r'\{§[01]\}|\{#[01]\}', s)
    if not errs and seq(en) != seq(ja):
        errs.append('印の順が違う')
    try:
        ja.replace('\\n', '').encode('cp932')
    except UnicodeEncodeError as e:
        errs.append('SJIS にない字 %r' % ja[e.start:e.end])
    if re.search('[｡-ﾟ]', ja):
        errs.append('半角カナ')
    if '\t' in ja:
        errs.append('タブ')
    if kind == 'credit' and en[:1].isdigit() and ja[:1] != en[:1]:
        errs.append('頭の数字')
    if kind == 'desc':
        w = len(ja.encode('cp932', 'replace'))
        if w > 40:
            errs.append('絵の説明が長い %d バイト' % w)
        if '|' in ja or '{' in ja:
            errs.append('絵の説明に | か {')
    if re.search(r'[A-Za-z]{4,}', re.sub(r'\{[^}]*\}', '', ja)) and not re.search(r'DirectX|3Dfx|CD-ROM|ESC|PBM|Windows|Extreme|Charisma|Blue Byte|Incubation|Battle Isle', ja):
        errs.append('英語が残っている?')
    return errs


def merge():
    src = {k: (kind, en) for k, kind, en in load_src()}
    tr = {}
    bad = []
    for p in sorted(glob.glob(os.path.join(BD, 'out_*.tsv'))):
        for line in open(p, encoding='utf-8'):
            line = line.rstrip('\n').rstrip('\r')
            if not line or '\t' not in line:
                continue
            k, ja = line.split('\t', 1)
            if k not in src:
                bad.append((k, '知らない鍵'))
                continue
            kind, en = src[k]
            e = check(k, kind, en, ja)
            if e:
                bad.append((k, '; '.join(e)))
            tr[k] = ja
    dup = {}
    dp = os.path.join(BD, 'dup.tsv')
    if os.path.exists(dp):
        for line in open(dp, encoding='utf-8'):
            k, v = line.rstrip('\n').split('\t')
            dup[k] = v
    for k, v in dup.items():
        if v in tr:
            tr[k] = tr[v]
    missing = [k for k, (kind, en) in src.items() if kind not in ('name', 'scroll') and k not in tr]
    with open(os.path.join(TR, 'ja.tsv'), 'w', encoding='utf-8', newline='\n') as f:
        for k in src:
            if k in tr:
                f.write('%s\t%s\n' % (k, tr[k]))
    with open(os.path.join(TR, 'problems.tsv'), 'w', encoding='utf-8', newline='\n') as f:
        for k, e in bad:
            f.write('%s\t%s\n' % (k, e))
        for k in missing:
            f.write('%s\t訳がない\n' % k)
    print('訳', len(tr), '問題', len(bad), '抜け', len(missing))


def check_one(n):
    """一つの束の訳を確かめる（訳した人が自分で使う）"""
    src = {}
    for line in open(os.path.join(BD, 'in_%s.tsv' % n), encoding='utf-8'):
        k, kind, en = line.rstrip('\n').split('\t', 2)
        src[k] = (kind, en)
    got = {}
    p = os.path.join(BD, 'out_%s.tsv' % n)
    for i, line in enumerate(open(p, encoding='utf-8'), 1):
        line = line.rstrip('\n').rstrip('\r')
        if not line:
            continue
        if '\t' not in line:
            print('行 %d: タブがない' % i)
            continue
        k, ja = line.split('\t', 1)
        if k not in src:
            print('行 %d: 知らない鍵 %s' % (i, k))
            continue
        got[k] = ja
        e = check(k, *src[k], ja)
        if e:
            print('%s: %s' % (k, '; '.join(e)))
    for k in src:
        if k not in got:
            print('%s: 訳がない' % k)
    print('済み %d / %d' % (len(got), len(src)))


if __name__ == '__main__':
    if sys.argv[1] == 'check':
        check_one(sys.argv[2])
    else:
        {'make': make, 'merge': merge}[sys.argv[1]]()
