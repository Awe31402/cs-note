#!/usr/bin/env python3
"""從 EPUB 的 toc.ncx 產生 README 目錄（每篇規劃檔名＋未完成方框）。
用法：python3 -I scripts/gen_toc.py <book.epub>  > 輸出貼進 README"""
import html, re, sys, zipfile

def slug(s, n=7):
    w = re.sub(r'[^a-z0-9 ]', '', s.lower().replace('-', ' ')).split()
    return '-'.join(w[:n])

with zipfile.ZipFile(sys.argv[1]) as z:
    ncx = z.read('toc.ncx').decode('utf-8')
titles = [html.unescape(t).strip() for t in re.findall(r'<text>(.*?)</text>', ncx)]
theory = {'7.1', '7.2', '8.1', '10.1', '11.1'}
for t in titles:
    m = re.match(r'(\d+) (.+)', t)
    if m and not re.match(r"\d+\.", t) and int(m.group(1)) <= 12:
        ch = int(m.group(1))
        print(f'\n### 第 {ch} 章：{m.group(2)}\n')
        if ch == 1:
            print(f'- [ ] [Ch1 導論](notes/ch01/1-intro.md)')
        continue
    if t.startswith('Part '):
        print(f'\n## {t}')
        continue
    m = re.match(r'(\d+)\.(\d+) Mistake (\d+): (.+)', t)
    if m:
        ch, n, title = int(m.group(1)), int(m.group(3)), m.group(4)
        print(f'- [ ] [Mistake {n}：{title}](notes/ch{ch:02d}/m{n:03d}-{slug(title)}.md)（§{ch}.{m.group(2)}）')
        continue
    m = re.match(r'(\d+\.\d+) (.+)', t)
    if m and m.group(1) in theory:
        ch = int(m.group(1).split('.')[0])
        print(f'- [ ] [{m.group(1)} {m.group(2)}](notes/ch{ch:02d}/{m.group(1)}-{slug(m.group(2))}.md)（理論篇）')
