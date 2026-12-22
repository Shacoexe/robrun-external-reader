// ============================================================================
//  ROB RUN — main.cpp  (T6 external reader, scaffale Fase A)
//  Loop 1s: entity count + prime 5 entry (Id, hp se risolvibile).
//  ⚠ SOLO COMPILE-TEST stasera (regola T6: non testare col gioco — live
//    domani, smurf, utente presente). Nessuna injection, solo RPM.
//  ⚠ Il holder di WorldModel è nativo (T4): discovery live via scan dei blob
//    References/ComputedReferences (T7 a/b); se fallisce → dump 64 ptr entrambi.
//
//  Uso:  external_reader.exe [pid]
//        (senza arg → FindPidByName "ROB RUN.exe"; NO CreateProcess)
// ============================================================================
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS 1 // getenv (T9)
#endif
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "STRUCTS.h"
#include "Memory.h"
#include "Bootstrap.h"
#include "Dictionary.h"

static void HexDumpChain(HANDLE h, const boot::GameModelsRefs& r) {
    mem::Logf("[gm ] slot=0x%llX refsBlob=0x%llX refs=0x%llX crefs=0x%llX\n",
                (unsigned long long)r.obj, (unsigned long long)r.refsBlob,
                (unsigned long long)r.references,
                (unsigned long long)r.computedRefs);
    // Dump prime 8 parole del blob References: il holder WorldModel va
    // trovato live (pattern TID 3349 o scan) — qui solo ispezione grezza.
    for (int i = 0; i < 8; ++i) {
        const auto p = mem::ReadPtr(h, r.references + i * 8);
        if (p) {
            mem::Logf("[gm ]   refs[%d] = 0x%llX\n", i,
                        (unsigned long long)*p);
        }
    }
}

static void PrintEntities(HANDLE h, uintptr_t dic) {
    const auto len = dict::EntriesLen(h, dic);
    const auto cnt = dict::Count(h, dic);
    mem::Logf("[dic] _count=%s _freeList=%s entries_len=%s\n",
                cnt ? std::to_string(*cnt).c_str() : "??",
                [&] { const auto f = mem::ReadVal<int32_t>(h, dic + dict::OFF_DICT_FREE_LIST);
                     return f ? std::to_string(*f).c_str() : "??"; }(),
                len ? std::to_string(*len).c_str() : "??");

    // Fallback hook-free: valid entry scan (sanity check layout)
    uint32_t printed = 0;
    for (uint32_t i = 0; i < (len ? *len : 0) && printed < 5; ++i) {
        const auto e = dict::GetEntry(h, dic, i);
        if (!e || e->value == 0) continue;
        ++printed;

        const auto id = mem::ReadVal<int32_t>(h, e->value + 0x38); // Id @0x38
        const auto hp = boot::ReadHealth(h, e->value);

        mem::Logf("[ent] slot=%u key=%d id=%s hp=%s\n", i, e->key,
                    id ? std::to_string(*id).c_str() : "??",
                    hp ? std::to_string(*hp).c_str() : "??");
    }
    if (printed == 0) {
        mem::Logf("[ent] (nessuna entry valida — hold o layout da rivedere)\n");
    }
}

int main(int argc, char** argv) {
    mem::LogInit(); // T9(4): log UTF-8 su file + stdout
    std::printf("=== ROB RUN external reader (T6 scaffale) ===\n");

    // --- T9(3): env ROBRUN_BASE (hex) override del preferred base ---
    if (const char* env = std::getenv("ROBRUN_BASE")) {
        mem::g_envBase = static_cast<uintptr_t>(std::strtoull(env, nullptr, 16));
        if (mem::g_envBase)
            mem::Logf("[env] ROBRUN_BASE=0x%llX\n",
                      (unsigned long long)mem::g_envBase);
        else
            mem::Logf("[env] ROBRUN_BASE='%s' parse KO — ignorata\n", env);
    }

    // --- T12: driver L2 selector (ROBRUN_DRIVER=1 → \\.\ROBRUN) ---
    mem::DrvInit();

    // --- PID: arg o discovery per nome (NO CreateProcess) ---
    DWORD pid = 0;
    if (argc > 1) {
        pid = static_cast<DWORD>(std::strtoul(argv[1], nullptr, 10));
    } else {
        const auto found = mem::FindPidByName(L"ROB RUN.exe");
        if (!found) {
            mem::Logf("[-] 'ROB RUN.exe' non trovato fra i processi attivi.\n");
            return 1;
        }
        pid = *found;
    }
    mem::Logf("[pid] target PID=%lu\n", static_cast<unsigned long>(pid));

    HANDLE h = mem::OpenTarget(pid);
    if (!h) {
        mem::Logf("[-] OpenProcess fallito (pid=%lu, err=%lu) — EAC?\n",
                  static_cast<unsigned long>(pid), GetLastError());
        return 1;
    }

    // --- T9(1)+(2): probe [vq] sulla catena GameModels, [pbi] su ntdll ---
    mem::VqProbeChain(h);

    // --- T10: PEB read probe (gate VM_READ) + Ldr walk (base discovery) ---
    // PbiProbe restituisce la PebBaseAddress viva (MAI hardcodata).
    // PebImageBaseProbe = RPM su PebBase+0x10: se passa, VM_READ funziona
    // (ipotesi b uccisa) e si autorizza il walk; se err=5 → L2 driver, STOP.
    uintptr_t ldrBase = 0;
    if (const auto peb = mem::PbiProbe(h)) {
        if (mem::PebImageBaseProbe(h, *peb)) {
            if (const auto b = mem::LdrWalkGameAssembly(h, *peb))
                ldrBase = *b;
        }
        // gate KO → il verdetto è già loggato da PebImageBaseProbe
    } else {
        mem::Logf("[peb] PBI senza PebBaseAddress → skip PEB probe + Ldr walk\n");
    }

    const uintptr_t gaBase = ldrBase ? ldrBase : mem::FindGameAssemblyBase(h);
    mem::Logf("[mod] GameAssembly.dll base=0x%llX%s\n",
              (unsigned long long)gaBase,
              ldrBase ? " (ldr-walk)"
                      : (mem::g_drvBase && gaBase == *mem::g_drvBase)
                            ? " (driver)" // T12: Ldr walk kernel-side
                      : (mem::g_smiBase && gaBase == *mem::g_smiBase)
                            ? " (smi)" // T11: NtQuerySystemInformation(12)
                      : gaBase == GAMEASSEMBLY_BASE
                            ? " (preferred)"
                            : (mem::g_envBase && gaBase == mem::g_envBase)
                                  ? " (env)"
                                  : " (runtime)");

    // --- Loop 1s ---
    while (true) {
        mem::Logf("\n--- tick ---\n");

        const auto gm = boot::ResolveGameModels(h, gaBase);
        if (!gm) {
            mem::Logf("[-] GameModels slot vuoto (0x%llX) — gioco in menu?\n",
                        (unsigned long long)(gaBase + RVA_GameModels_StaticSlot));
        } else {
            HexDumpChain(h, *gm);

            // T7(a): discovery holder WorldModel → entities → prime 5 entry.
            const auto wm = boot::FindWorldModel(h, *gm);
            if (!wm) {
                mem::Logf("[scan] holder WorldModel non trovato "
                            "(dump 64 ptr sopra per analisi offline)\n");
            } else {
                mem::Logf("[scan] holder WorldModel = 0x%llX\n",
                            (unsigned long long)*wm);
                const auto tgt = boot::ResolveWorldEntities(h, *wm);
                if (!tgt) {
                    mem::Logf("[-] ResolveWorldEntities fallita: WM+0x38 → WE, WE+0x18 → dict\n");
                } else {
                    mem::Logf("[we ] worldEntities=0x%llX dict=0x%llX\n",
                                (unsigned long long)tgt->worldEntities,
                                (unsigned long long)tgt->battleCharsDict);
                    PrintEntities(h, tgt->battleCharsDict);
                }
            }
        }

        Sleep(1000);
    }

    CloseHandle(h);
    return 0;
}