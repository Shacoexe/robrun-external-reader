import sys

P = r"C:\Users\norum\robrun\NIGHT_REPORT.md"

OLD = "- Import GameAssembly.dll headless (`bg_d038f38c`): java.exe PID 3256, ~2.1 GB RSS, import.log 21.465 byte — **ancora in esecuzione a fine notte** (non-blocking, loggato).\n"

NEW = (
    "- Import GameAssembly.dll headless (`bg_d038f38c`): **FAILED exit 1** — "
    "`java.lang.OutOfMemoryError: Java heap space`. Catene stack: "
    "`StackVariableAnalyzer.analyzeLocation` -> `NewFunctionStackAnalysisCmd.createStackPointerVariables`"
    " -> `SymbolicPropogator.flowConstants` -> `DbCache.getCachedInstance`; e "
    "`StringsAnalyzer.added` -> `NGramUtils.startNewSession` -> `ModelLogProbabilities.<init>`"
    " (NGramUtils.java:546) -> `ERROR Abort due to Headless analyzer error: Java heap space`"
    " (HeadlessAnalyzer.analyzeProgram:1065).\n"
    "- **Causa + fix heap**: heap JVM di default ~2GB contro 133MB di GameAssembly => OOM in analysis. "
    "Fix: `VMARGS=-Xms2G` + `VMARGS=-Xmx12G` in append a "
    "`tools\\ghidra\\ghidra_12.2_PUBLIC\\support\\launch.properties` (righe 207/208; RAM totale 31.1GB, "
    "`-Xmx` assente nel file originale). Re-import `-overwrite` rilanciato in background "
    "(`bg_b3a7b07b`, pid 11376).\n"
    "- => T1 resta ✅ **lato install** (Ghidra + headless funzionanti); l'analysis del database serve "
    "solo ai cross-check opzionali (T4 xref `0x412FD80`, T5 VectorInputModel), entrambi gia chiusi "
    "via capstone.\n"
)

with open(P, "r", encoding="utf-8", newline="") as f:
    s = f.read()

n = s.count(OLD)
if n != 1:
    if "bg_b3a7b07b" in s:
        print("già patchato (marker bg_b3a7b07b presente)")
        sys.exit(0)
    print("ANCHOR FAIL: count=%d" % n)
    sys.exit(1)

s = s.replace(OLD, NEW)

with open(P, "w", encoding="utf-8", newline="") as f:
    f.write(s)

print("REPORT PATCHED")