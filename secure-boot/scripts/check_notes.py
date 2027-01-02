#!/usr/bin/env python3
"""檢查筆記：(1) 英文引用是否逐字出現在書裡、頁碼對不對；(2) 相對連結和圖檔存不存在。

用法：python3 scripts/check_notes.py <書的 PDF>      （需要 pdftotext）
引用格式：> "原文" — p.N
頁碼以書上印的為準：先讀每頁頁尾的數字，讀不到就用前一頁加 1。
"""
import glob, os, re, subprocess, sys, unicodedata

OFFSET = range(16, 21)          # PDF 頁 − 印刷頁 的合理範圍
HEADER = True                # 每頁第一行是不是章名（要略過）
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')


def norm(s):
    return re.sub(r'[^a-z0-9]', '', unicodedata.normalize('NFKC', s).lower())


def load(pdf):
    raw = subprocess.run(['pdftotext', '-layout', pdf, '-'], stdout=subprocess.PIPE,
                         stderr=subprocess.DEVNULL, check=True).stdout.decode('utf-8', 'replace')
    buf, pos, last = '', [], 0
    for i, text in enumerate(raw.split('\f'), 1):
        lines = text.split('\n')
        full = [l for l in lines if l.strip()]
        nums = [int(l) for l in full[-2:] + full[:1] if re.fullmatch(r'\s*\d{1,3}\s*', l)]
        nums = [n for n in nums if i - n in OFFSET]
        last = nums[0] if nums else (last + 1 if last else 0)
        body = [l for l in lines if not re.fullmatch(r'\s*\d{1,3}\s*', l)
                and not (HEADER and full and l is full[0])]
        pos.append((len(buf), last))
        buf += norm('\n'.join(body))
    return buf, pos


def page(pos, x):
    return [p for a, p in pos if a <= x][-1]


def main():
    buf, pos = load(sys.argv[1])
    ok = bad = links = 0
    files = sorted(glob.glob(ROOT + '/notes/**/*.md', recursive=True)) + [ROOT + '/README.md']
    for f in files:
        t = open(f, encoding='utf-8').read()
        name = os.path.relpath(f, ROOT)
        for q, p in re.findall(r'^> ?"(.+)" — p\.([\d–-]+)', t, re.M):
            n = [int(x) for x in re.findall(r'\d+', p)]
            for part in filter(lambda x: len(x) > 8, map(norm, re.split(r'\.\.\.|…', q))):
                real = [page(pos, m.start()) for m in re.finditer(part, buf)]
                if any(n[0] <= r <= n[-1] for r in real):
                    ok += 1
                else:
                    bad += 1
                    print('引用有問題', name, 'p.' + p, '書上在', real or '找不到', q[:70])
        for l in re.findall(r'\]\(([^)#\s]+)', re.sub(r'```.*?```', '', t, flags=re.S)):
            if l.startswith('http'):
                continue
            links += 1
            if not os.path.exists(os.path.join(os.path.dirname(f), l)):
                bad += 1
                print('連結不存在', name, l)
    print(f'{len(files)} 個檔，引用 OK {ok}，連結 {links}，問題 {bad}')
    sys.exit(bool(bad))


main()
