# T6 build fix #5: warning C4505 su PrintEntities (non referenziata).
# La funzione e il path di stampa entity (count + prime 5 entry) servono per
# il test live di domani => si marca [[maybe_unused]] invece di rimuoverla.
import io

P = r"C:\Users\norum\robrun\external_reader\main.cpp"

with io.open(P, "r", encoding="utf-8") as f:
    t = f.read()

old = "static void PrintEntities(HANDLE h, uintptr_t dic) {"
new = "[[maybe_unused]] static void PrintEntities(HANDLE h, uintptr_t dic) {"

n = t.count(old)
print("anchor count:", n)
if n != 1:
    raise SystemExit("attesa 1 occorrenza dell'anchor")

t = t.replace(old, new)

with io.open(P, "w", encoding="utf-8", newline="\n") as f:
    f.write(t)
print("WRITTEN (1/1)")