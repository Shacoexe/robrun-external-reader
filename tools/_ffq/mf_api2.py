import re

js = open(r"C:\Users\norum\robrun\tools\_ffq\mf_master.js", encoding="utf-8", errors="replace").read()

# contexts around folder_key
seen = set()
for m in re.finditer(r'folder_key', js):
    a = max(0, m.start() - 300)
    ctx = js[a:m.end() + 300].replace("\n", " ")
    key = ctx[250:400]
    if key in seen:
        continue
    seen.add(key)
    print("CTX:", ctx)
    print("======")