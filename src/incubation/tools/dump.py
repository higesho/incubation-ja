"""訳す文を translation/src.tsv（鍵<TAB>種類<TAB>英文）に書き出す。改行は \\n と書く"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import textlib

HERE = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))


def esc(s):
    return s.replace('\r\n', '\n').replace('\n', '\\n')


def main():
    s = textlib.segments() + textlib.info_segments()
    with open(os.path.join(HERE, 'translation', 'src.tsv'), 'w', encoding='utf-8', newline='\n') as f:
        for k, e, t in s:
            f.write('%s\t%s\t%s\n' % (k, t, esc(e)))
    print(len(s))


if __name__ == '__main__':
    main()
