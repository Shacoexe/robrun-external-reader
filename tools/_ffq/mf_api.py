import re, urllib.request, urllib.parse, json

UA = "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:133.0) Gecko/20100101 Firefox/133.0"

def get(url, ref=None):
    req = urllib.request.Request(url, headers={"User-Agent": UA, "Referer": ref or "https://www.mediafire.com/"})
    return urllib.request.urlopen(req, timeout=60).read().decode("utf-8", "replace")

js = get("https://static.mediafire.com/js/master_20261217231154.js")
open(r"C:\Users\norum\robrun\tools\_ffq\mf_master.js", "w", encoding="utf-8").write(js)
print("master.js len:", len(js))

for pat in (r'["\']/?home/folder[^"\']*["\']', r'["\'][^"\']*folder/list[^"\']*["\']', r'folder_key', r'\bdc\b\s*[:=]'):
    hits = re.findall(pat, js)
    print("PAT", pat, "->", len(hits))
    for x in hits[:12]:
        print("   ", x if isinstance(x, str) else x)

# context around folder/list or home/folder
for m in re.finditer(r'(home/folder|\bdc=)', js):
    a = max(0, m.start() - 250)
    print("CTX:", js[a:m.end() + 250].replace("\n", " "))
    print("----")