# Utility streaming su dump/dump.cs (74MB) senza readline-close bugs.
# Uso:
#   python tools\dump_find.py ctx <start> <end>            -> stampa righe [start..end]
#   python tools\dump_find.py grep <regex> [max_hits]      -> righe che matchano il regex
#   python tools\dump_find.py grepwin <regex> <win_before> <win_after> [max] -> match + contesto
import re, sys

PATH = r"C:\Users\norum\robrun\dump\dump.cs"

def main():
    mode = sys.argv[1]
    if mode == "ctx":
        start, end = int(sys.argv[2]), int(sys.argv[3])
        with open(PATH, encoding="utf-8", errors="replace") as f:
            for i, line in enumerate(f, 1):
                if start <= i <= end:
                    print(f"{i}: {line.rstrip()}")
                elif i > end:
                    break
    elif mode == "grep":
        pat = re.compile(sys.argv[2])
        max_hits = int(sys.argv[3]) if len(sys.argv) > 3 else 40
        hits = 0
        with open(PATH, encoding="utf-8", errors="replace") as f:
            for i, line in enumerate(f, 1):
                if pat.search(line):
                    hits += 1
                    if hits <= max_hits:
                        print(f"{i}: {line.rstrip()[:160]}")
        print(f"-- total hits: {hits}")
    elif mode == "grepwin":
        pat = re.compile(sys.argv[2])
        before, after = int(sys.argv[3]), int(sys.argv[4])
        max_hits = int(sys.argv[5]) if len(sys.argv) > 5 else 10
        with open(PATH, encoding="utf-8", errors="replace") as f:
            lines = []
            hits = 0
            for i, line in enumerate(f, 1):
                lines.append(f"{i}: {line.rstrip()[:160]}")
                if len(lines) > after + 1:
                    lines.pop(0)
                if pat.search(line):
                    hits += 1
                    if hits <= max_hits:
                        print(f"=== hit {hits} @ riga {i} ===")
                        for l in lines:
                            print(l)
                        print()
                    if hits > max_hits + 50:
                        break
        print(f"-- total hits: {hits}")

if __name__ == "__main__":
    main()