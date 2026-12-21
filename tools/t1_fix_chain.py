import sys

P = r"C:\Users\norum\robrun\NIGHT_REPORT.md"

ANCHOR = "ba53e5d T6: log   \u2190 HEAD\n"

with open(P, "r", encoding="utf-8", newline="") as f:
    s = f.read()

if len(sys.argv) > 1 and sys.argv[1]:
    H = sys.argv[1]
    NEW = (
        "ba53e5d T6: log\n"
        "840728d report notte: T1-T6 tutti FATTO\n"
        + H + " T1: fix esito headless (OOM) + heap 12G   \u2190 HEAD\n"
    )
else:
    NEW = (
        "ba53e5d T6: log\n"
        "840728d report notte: T1-T6 tutti FATTO   \u2190 HEAD\n"
    )

n = s.count(ANCHOR)
if n != 1:
    if "\u2190 HEAD" not in s.split("## COMMIT CHAIN")[-1]:
        print("ANCHOR FAIL: count=%d" % n)
        sys.exit(1)
    print("ANCHOR FAIL (marker rimosso?): count=%d" % n)
    sys.exit(1)

s = s.replace(ANCHOR, NEW)

with open(P, "w", encoding="utf-8", newline="") as f:
    f.write(s)

print("CHAIN PATCHED" + (" " + sys.argv[1] if len(sys.argv) > 1 else ""))