import re, json, urllib.request

h = open(r"C:\Users\norum\robrun\tools\_ffq\mf_folder.html", encoding="utf-8", errors="replace").read()
srcs = re.findall(r'<script[^>]+src="([^"]+)"', h)
print("EXTERNAL SCRIPTS:")
for s in srcs:
    print(" ", s)

# look for folder-related inline data
for m in re.finditer(r'qjjiyniqmrt9p', h):
    a = max(0, m.start() - 200)
    print("CTX:", h[a:m.end() + 200].replace("\n", " ")[:420])
    print("---")