#!/usr/bin/env python3
"""把 EPUB 每章轉成純文字（book-txt/NN.txt），方便 grep 原文、對出處。
用法：python3 -I scripts/epub2txt.py <book.epub> <outdir>
book-txt/ 不進 git（版權）。"""
import html, re, sys, zipfile, pathlib

epub, out = sys.argv[1], pathlib.Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
with zipfile.ZipFile(epub) as z:
    for name in z.namelist():
        m = re.match(r'OEBPS/Text/(\d\d)\.xhtml$', name)
        if not m:
            continue
        t = z.read(name).decode('utf-8')
        # 段落、標題、程式碼行各自換行
        t = re.sub(r'</(p|h\d|pre|li|div)>', '\n', t)
        t = re.sub(r'<br\s*/?>', '\n', t)
        t = html.unescape(re.sub(r'<[^>]+>', '', t))
        t = re.sub(r'\n{3,}', '\n\n', t)
        (out / f'{m.group(1)}.txt').write_text(t, encoding='utf-8')
        print(out / f'{m.group(1)}.txt')
