# T6: trova il blocco METHODS reale di Dictionary<TKey,TValue> (dump.cs riga 732679+),
# saltando l'appendice GenericInstMethod. Stampa: fine classe, e le righe dei metodi
# non-generic (get_Count, get_Item, ecc.) con la riga RVA immediatamente precedente.
import re

PATH = r"C:\Users\norum\robrun\dump\dump.cs"
START = 732679  # 1-based: declaration di Dictionary<TKey,TValue>

DECL = re.compile(r"^(public|internal|private|sealed|abstract|static|namespace)\b")
GETTERS = re.compile(r"(get_Count|get_Item|get_Keys|get_Values|Count \{ get|IsReadOnly|SyncRoot)")

class_end = None
with open(PATH, encoding="utf-8", errors="replace") as f:
    prev = ""
    for i, line in enumerate(f, 1):
        if i < START:
            prev = line
            continue
        if i == START:
            continue
        stripped = line.rstrip("\n")
        if i > START + 1 and DECL.match(stripped):
            class_end = i
            break
        # riga di方法: indentazione singola tab + non附录
        if stripped.startswith("\t") and not stripped.startswith("\t|") and not stripped.startswith("\t//\t"):
            if GETTERS.search(stripped) or ("RVA:" in prev and not prev.lstrip().startswith("|")):
                if "RVA:" in stripped or GETTERS.search(stripped):
                    print(f"{i}: {stripped.rstrip()[:170]}")
                    if "RVA:" in prev and not prev.lstrip().startswith("|"):
                        print(f"  ^ {i-1}: {prev.rstrip()[:170]}")
        prev = stripped

print(f"-- fine classe: {class_end}")