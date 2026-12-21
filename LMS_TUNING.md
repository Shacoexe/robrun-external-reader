# LMS_TUNING.md — Tuning server LM Studio per doppio client (toolbox + Qwen Code)

> Sessione 21/12/2026 (~17:55). Modello: `qwen4-35b-a3b-uncensored` (Qwen4-35B-A3B MoE, IQ4_XS, AtomicChat GGUF).
> Runtime: `llama.cpp-win-x86_64-nvidia-cuda13-avx2` **2.89.0** (da `.internal\backend-preferences-v2.json`).
> Review previsto: toolbox chat.

---

## Hardware reale (verificato, non stimato)

| Componente | Valore |
|---|---|
| CPU | AMD Ryzen 7 7800X3D — 8 core / 16 thread (single-CCD X3D) |
| RAM | 33.442.414.592 B ≈ **31.1 GiB** |
| GPU | RTX 5070 — **12.227 MiB** totali; **10.442 MiB (85%)** già in uso col modello caricato |
| Disco | 204 GB liberi |
| Modello su disco | **36.33 GB** (2 shard GGUF IQ4_XS + mmproj F16) |

⚠️ Fatto portante: il modello (36.33 GB) è **più grande della RAM** → mmap + offload parziale MoE è obbligatorio, non una scelta.

---

## Dove vive la config (scoperta chiave)

- **Config di load engine-level per-modello**:
  `C:\Users\norum\.lmstudio\.internal\user-concrete-model-default-config\AtomicChat\Qwen4-35B-A3B-Uncensored-GGUF\Qwen4-35B-A3B-Uncensored-AD-IQ4_XS-00001-of-00002.gguf.json`
  (unico file sotto AtomicChat; è la config che LM Studio usa al load — GUI e JIT reload)
- `C:\Users\norum\.lmstudio\settings.json` — solo impostazioni globali app (JIT TTL 3600s, guardrails "high", `defaultContextLength {type:max, value:8192}` — non per-modello)
- `.internal\http-server-config.json` — server, niente offload prefs
- ⚠️ **LM Studio desktop app RUNNING** (6 processi) → la GUI può riscrivere il JSON per-modello; dopo edit manuale serve restart/riload per effetto certo

---

## Before → After

| Parametro | Key | Before | After | Motivazione |
|---|---|---|---|---|
| **Context length** | `llm.load.contextLength` | 131072 | **65536** | **Unica modifica obbligatoria.** KV a ctx 128k è la voce che preme su VRAM/RAM; 64k è سقف operativo reale dei due client (Qwen Code context 65536 in settings). Metà KV = margine per fragmentatione |
| KV cache K | `llama.kCacheQuantizationType` | q8_0 | q8_0 ✓ | Già configurato. q8_0 ≈ metà memoria vs f16, perdita qualità trascurabile |
| KV cache V | `llama.vCacheQuantizationType` | q8_0 | q8_0 ✓ | Già configurato |
| Flash Attention | `llama.flashAttention` (+ forma stringa) | on | on ✓ | Già attivo (forma bool E stringa); richiesto dalla quant KV in alcuni path |
| GPU offload ratio | `llama.acceleration.offloadRatio` | 1 | 1 ✓ | Split MoE: non-esperti su GPU. Empirico: 85% VRAM con ctx 128k; ctx halving libera KV → stesso split regge |
| Expert layers CPU ratio | `numCpuExpertLayersRatio` | 0.8537 | 0.8537 ✓ | ~85% degli esperti MoE su CPU: è il motivo per cui 36 GB vivono in 12 GB VRAM + RAM. Tuning già empírico (funziona a ~39 t/s) |
| CPU thread pool | `llama.cpuThreadPoolSize` | 8 | 8 ✓ | 7800X3D = 8 core **fisici**, single-CCD → 8 evita contendere SMT (16 logici). Corretto per experts su CPU |
| Sessioni parallele | `numParallelSessions` | 1 | 1 ✓ | **Slot unico condiviso**: 2 istanze = 2×36 GB > 31 GiB RAM → impossibile. Toolbox e CLI si accodano (by design) |
| mmap | `loadMode` / `llama.tryMmap` | mmap / true | ✓ | Modello > RAM: mmap + page cache è l'unico modo; `keepModelInMemory:false` + `tryDirectIO:false` coerenti (page cache condivisa > blob in RAM) |
| evalBatchSize | `llama.evalBatchSize` | assente | assente | Key esiste nel bundle (default **512**, int ≥ 1, machineDependent) ma non è nel config attivo → default runtime. Non esposta da `lms load`; 512 è valore standard llama.cpp, nessun guadagno da toccarlo senza benchmark |

**Diff totale sul file JSON: 1 valore** (`contextLength` 131072 → 65536). Tutto il resto era già ot­timizzato — il brief assumeva defaults peggiori della realtà.

---

## Deviazioni brief vs realtà (da segnalare al toolbox)

1. **Modello ~20 GB (brief) → 36.33 GB reale** (> RAM → mmap/offload obbligatori)
2. **Ctx 241152 (brief) → 131072 caricato** → target 65536 applicato
3. **KV q8_0 / flash attention / mmap / parallel 1 già configurati** → niente da fare, solo verificare
4. `lms load --gpu` accetta un **ratio** (off|max|0–1), non un numero di layer
5. **`lms load -c 65536 --estimate-only` → "Estimated GPU 36.92 GiB — will fail guardrails"**: l'estimator **ignora** `offloadRatio:1` + `numCpuExpertLayersRatio:0.854` (assume full-GPU placement). Verdetto guardrail inaffidabile per MoE split → validare **empiricamente** con nvidia-smi (85% used, modello caricato e funzionante)
6. `evalBatchSize`: presente nel bundle ma non in config né in CLI → default llama.cpp (512)

---

## Procedura apply (ordinata — restart ULTIMO)

1. ✅ Edit JSON: `contextLength` 131072 → 65536 (file qui sopra, **non in git** — fuori dal repo)
2. ✅ LMS_TUNING.md + NIGHT_LOG + commit T-LMS
3. ✅ **Riload** via `lms unload qwen4-35b-a3b-uncensored` + micro completion come trigger JIT (`unloadPreviousJITModelOnLoad: true`) — nessun `lms server restart` → il backend dell'agente si riprende da solo
4. ✅ Smoke test: `lms ps` → loaded_context_length = 65536 + micro chat completion con timing
5. ✅ Verifica VRAM: nvidia-smi → 9.365 MiB = **76,6%** di 12227 MiB (< 85% atteso)

## Smoke test — ESITI (21/12/2026 ~18:00)

Procedura usata: `lms unload` → micro completion POST `/v1/chat/completions` ("Rispondi solo: PONG", max_tokens 8) come trigger del JIT reload.

| Metrica | Prima (ctx 131072) | Dopo (ctx 65536) |
|---|---|---|
| `loaded_context_length` (`lms ps`) | 131072 | **65536** ✅ |
| VRAM nvidia-smi | 10.663 MiB (87%) | **9.365 MiB (76,6%)** → **−1,3 GiB liberi** |
| Parallel / slot | 1 | 1 ✅ |
| Micro completion | — | **HTTP 200 in 47,2 s totali** (load mmap 36,33 GB + prompt 28 tok + 8 tok completion; finish_reason=length su reasoning token = atteso) |

- ✅ Edit JSON **sopravvissuto** al reload (la GUI non lo ha riscritto)
- ✅ TTL 1h attivo (jitModelTTL 3600s) — reload JIT automatico dopo inattività
- Nota: gli 8 token sono finiti tutti in `reasoning_content` (il modello ragiona prima di rispondere) → test futuri con max_tokens ≥ 32 se serve vedere `content`