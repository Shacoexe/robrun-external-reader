# T6 build fix #4: C2664 GetModuleFileNameExW — firma reale:
# DWORD GetModuleFileNameExW(HMODULE hProcess, HMODULE hModule, LPWSTR, DWORD)
# => arg2 = h (process handle), arg3 = mods[i] (module). Erano invertiti.
import io

P = r"C:\Users\norum\robrun\external_reader\Memory.h"

with io.open(P, "r", encoding="utf-8") as f:
    t = f.read()

old = "GetModuleFileNameExW(mods[i], h, path, MAX_PATH)"
new = "GetModuleFileNameExW(h, mods[i], path, MAX_PATH)"

n = t.count(old)
print("anchor count:", n)
if n != 1:
    raise SystemExit("attesa 1 occorrenza dell'anchor")

t = t.replace(old, new)

with io.open(P, "w", encoding="utf-8", newline="\n") as f:
    f.write(t)
print("WRITTEN (1/1)")