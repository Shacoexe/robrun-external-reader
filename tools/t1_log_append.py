import sys

P = r"C:\Users\norum\robrun\NIGHT_LOG.md"
MARK = "## [~06:20] T1 \u2014 follow-up"

ENTRY = MARK + """ OOM import headless + heap fix + re-import \u2014 FATTO

- Azione: notifica background tardiva da `bg_d038f38c` \u2192 l'import headless di GameAssembly.dll era **FAILED exit 1** con `java.lang.OutOfMemoryError: Java heap space`, non "ancora in esecuzione" come scritto nel report. Diagnosi stack: OOM in `StackVariableAnalyzer.analyzeLocation` \u2192 `NewFunctionStackAnalysisCmd.createStackPointerVariables` \u2192 `SymbolicPropogator.flowConstants` \u2192 `DbCache.getCachedInstance`; e in `StringsAnalyzer.added` \u2192 `NGramUtils.startNewSession` \u2192 `ModelLogProbabilities.<init>` (NGramUtils.java:546) \u2192 `Abort due to Headless analyzer error` (HeadlessAnalyzer.analyzeProgram:1065).
- Causa: heap JVM di default (~2GB) contro GameAssembly.dll 133MB \u2192 OOM durante l'analysis.
- Fix: append `VMARGS=-Xms2G` + `VMARGS=-Xmx12G` a `tools\\ghidra\\ghidra_12.2_PUBLIC\\support\\launch.properties` (righe 207/208; RAM totale 31.14 GB; `-Xmx` assente nel file originale).
- Re-import: `analyzeHeadless.bat ... -import GameAssembly.dll -overwrite` in background (`bg_b3a7b07b`, pid 11376). Non-blocking: l'analysis serve solo ai cross-check opzionali (T4 xref `0x412FD80`, T5 VectorInputModel), entrambi gia chiusi via capstone.
- Esito: T1 resta \u2705 **lato install** (Ghidra + headless funzionanti); bullet T1 del report corretto; COMMIT CHAIN riallineato.
- File toccati: `NIGHT_REPORT.md`, `NIGHT_LOG.md`, `tools\\ghidra\\ghidra_12.2_PUBLIC\\support\\launch.properties`, `tools\\t1_fix_report.py`, `tools\\t1_fix_chain.py`, `tools\\t1_log_append.py`
- Commit: %s
""" % (sys.argv[1] if len(sys.argv) > 1 else "{commit}")

with open(P, "r", encoding="utf-8", newline="") as f:
    s = f.read()

if MARK in s:
    print("gia presente")
    sys.exit(1)

if not s.endswith("\n"):
    s += "\n"
s += "\n" + ENTRY

with open(P, "w", encoding="utf-8", newline="") as f:
    f.write(s)

print("LOG APPENDED")