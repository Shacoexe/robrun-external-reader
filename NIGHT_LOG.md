# NIGHT LOG — 20/12/2026

## [~20:30] T1 — Install Ghidra (silent) — INIZIO
- Azione: check prerequisiti → java 26 OK, winget v1.30.320 OK, Ghidra assente. winget search "ghidra" → non presente nel cache CDN. Fallback: zip ufficiale GitHub release Ghidra_12.2_build (570MB), download bg in tools\.
- Esito: (in corso)
- File toccati: tools\ghidra_release.json, tools\ghidra_12.2.zip

## [~23:01] T1 — download Ghidra 12.2 completato
- Azione: curl bg → ghidra_12.2.zip 569.712.708 byte (== size release JSON, exit 0). Extract bg avviata in tools\ghidra\ (tar -xf).
- Esito: PARTALE (extract in corso)
- File toccati: tools\ghidra_12.2.zip, tools\ghidra\

## [~23:05] T2 — static slot GameModels (capstone, senza Ghidra) — FATTO
- Azione: disasm 0x40BDFD0 (get_References) + 0x40BDF90 (get_ComputedReferences) con tools\disasm_anchors.py
- Esito: FATTO — entrambi i getter condividono LO STESSO static slot RVA **0x74B1DE8** (.data). Chain runtime: `slot=[base+0x74B1DE8]` → `refs=[slot+0xB8]` → References=refs[0x0], ComputedReferences=refs[0x8]. Lazy-init: flag byte 0x78E02B7/0x78E02B9, fn condivisa RVA 0x63CC30.
- File toccati: dump\STRUCTS.h (costanti + sezione GameModelsStatics + catena bootstrap), tools\out_gm.txt
- Commit: (vedi successivo)

## [~23:20] T3 — offset _value BasePrimitiveData<T> (capstone, senza Ghidra) — FATTO
- Azione: RVA get_Value/set_Value via node streaming su dump.cs → get_Value 0x709140, set_Value 0x251C3B0 → disasm capstone (tools\disasm_anchors.py, out tools\out_getvalue.txt)
- Esito: FATTO — **_value @ 0x18 CONFIRMED** (get_Value = `mov eax,[rcx+0x18]; ret`; set_Value = `mov [rcx+0x18],edx` + delegate Changed via [rcx+0x20]). Layout finale: klass 0x0, monitor 0x8, _serializer 0x10, _value 0x18, _changed 0x20. Ctor 0x7088B0 coerente (store +0x10 = _serializer, tail-jmp ctor base).
- File toccati: dump\STRUCTS.h (sezione BasePrimitiveData + catena bootstrap), tools\out_getvalue.txt
- Commit: 561c52f

## [~23:35] T1 — extract + analyzeHeadless verificato — FATTO
- Azione: tar -xf ghidra_12.2.zip in tools\ghidra\ → exit 0 (bg_618587ef). Verifica `support\analyzeHeadless.bat -version` → banner "Headless Analyzer Usage", JVM OK. Housekeeping git: .gitignore (tools/ghidra/, zip, ghidra_proj/) + git rm --cached albero Ghidra (era finito in 561c52f).
- Esito: FATTO — Ghidra 12.2 PUBLIC installato in `tools\ghidra\ghidra_12.2_PUBLIC\`, headless funzionante.
- Import GameAssembly.dll (133MB) lanciato in bg (analyzeHeadless -import, project robrun, -overwrite) → sblocco T4/T5 xref. Esito import: (in corso)
- File toccati: .gitignore, NIGHT_LOG.md
- Commit: 3802ac1