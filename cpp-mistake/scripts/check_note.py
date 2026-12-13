#!/usr/bin/env python3
"""檢查筆記：原文引用逐字對得上 book-txt、相對連結指到 README 規劃的檔名或實際檔案、圖檔存在。
用法：python3 -I scripts/check_note.py notes/ch02/*.md
需要先跑 scripts/epub2txt.py 產生 book-txt/。"""
import pathlib, re, sys

root = pathlib.Path(__file__).resolve().parent.parent
planned = set(re.findall(r'\]\((notes/[^)]+\.md)\)', (root / 'README.md').read_text(encoding='utf-8')))
book = {}
for f in (root / 'book-txt').glob('*.txt'):
    book[f.stem] = re.sub(r'\s+', ' ', f.read_text(encoding='utf-8'))
allbook = ' '.join(book.values())

def norm(s):
    return re.sub(r'\s+', ' ', s).strip()

bad = 0
for arg in sys.argv[1:]:
    p = pathlib.Path(arg).resolve()
    md = p.read_text(encoding='utf-8')
    errs = []
    for q in re.findall(r'^> "(.+?)" — ', md, re.M):
        for part in q.split('…'):
            part = norm(part)
            if part and part not in allbook:
                errs.append(f'引文對不到：{part[:70]}')
    # 先拿掉 ``` 區塊和 `行內程式碼`，免得 lambda 的 [](int x) 被當成連結
    prose = re.sub(r'`[^`\n]*`', '', re.sub(r'```.*?```', '', md, flags=re.S))
    for link in re.findall(r'\]\(([^)#]+)\)', prose):
        if link.startswith('http'):
            continue
        tgt = (p.parent / link).resolve()
        rel = tgt.relative_to(root).as_posix() if str(tgt).startswith(str(root)) else str(tgt)
        if not tgt.exists() and rel not in planned:
            errs.append(f'連結不存在也不在 README 規劃：{link}')
    for sec in ['## 1.', '## 4.', '## 6.']:
        if sec not in md:
            errs.append(f'缺段落 {sec}')
    if not re.search(r'!\[[^\]]*\]\([^)]+\.png\)', md):
        errs.append('沒有 PNG 圖')
    print(('OK  ' if not errs else 'FAIL') + ' ' + p.relative_to(root).as_posix())
    for e in errs:
        print('     - ' + e)
    bad += bool(errs)
sys.exit(1 if bad else 0)
