// ============================================================================
//  ROB RUN — Memory.h  (T6 external reader, scaffale Fase A)
//  ReadProcessMemory wrapper + discovery PID per nome processo.
//  ⚠ REGOLA T6: NIENTE CreateProcess — il processo viene trovato via
//    EnumProcesses; l'attach (OpenProcess) avviene solo su "ROB RUN.exe"
//    già in esecuzione (test live = domani, smurf, utente presente).
//  ⚠ EAC-EOS: da user-mode ReadProcessMemory su processo protetto può essere
//    bloccato; se le letture falliscono servirà driver read (Fase A/L2).
//    Per ora: wrapper RPM puliti + trace errori.
// ============================================================================
#pragma once
#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "STRUCTS.h"  // GAMEASSEMBLY_BASE

// psapi: EnumProcesses / EnumProcessModulesEx / GetModuleFileNameExW
#pragma comment(lib, "psapi.lib")

namespace mem {

// ---------------------------------------------------------------------------
// PID discovery — EnumProcesses + QueryFullProcessImageName (NO CreateProcess)
// ---------------------------------------------------------------------------
inline std::vector<DWORD> EnumPids() {
    std::vector<DWORD> pids;
    DWORD needed = 0;
    std::vector<DWORD> buf(1024);
    if (!EnumProcesses(buf.data(),
                       static_cast<DWORD>(buf.size() * sizeof(DWORD)), &needed)) {
        return pids;
    }
    const DWORD count = needed / sizeof(DWORD);
    if (count > buf.size()) buf.resize(count);
    pids.assign(buf.data(), buf.data() + count);
    return pids;
}

// Restituisce il PID del primo processo il cui nome base matcha exeName
// (case-insensitive, es. L"ROB RUN.exe").
inline std::optional<DWORD> FindPidByName(const wchar_t* exeName) {
    for (DWORD pid : EnumPids()) {
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!h) continue;
        wchar_t path[MAX_PATH]{};
        DWORD len = MAX_PATH;
        if (QueryFullProcessImageNameW(h, 0, path, &len)) {
            const wchar_t* base = std::wcsrchr(path, L'\\');
            base = base ? base + 1 : path;
            if (_wcsicmp(base, exeName) == 0) {
                CloseHandle(h);
                return pid;
            }
        }
        CloseHandle(h);
    }
    return std::nullopt;
}

// Attach in lettura — T8(a): catena di fallback, LEVEL VINCENTE stampato.
//   L1: QUERY_INFORMATION | VM_READ      (miglior caso: query piena + lettura)
//   L2: QUERY_LIMITED_INFORMATION | VM_READ
//   L3: QUERY_LIMITED_INFORMATION        (RPM fallirà singolarmente)
// Live test 21/12: EnumProcessModulesEx err=5 → se EAC nega QUERY_INFORMATION
// la L1 muore subito; quale livello vince va SEMPRE in stdout (diagnosi).
inline HANDLE OpenTarget(DWORD pid) {
    struct Level { DWORD access; const char* name; };
    const Level levels[] = {
        { PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
          "L1 QUERY_INFORMATION|VM_READ" },
        { PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ,
          "L2 LIMITED|VM_READ" },
        { PROCESS_QUERY_LIMITED_INFORMATION,
          "L3 LIMITED" },
    };
    for (const Level& lv : levels) {
        HANDLE h = OpenProcess(lv.access, FALSE, pid);
        if (h) {
            std::printf("[open] PID=%lu → VINCE %s\n",
                        static_cast<unsigned long>(pid), lv.name);
            return h;
        }
        std::printf("[open] PID=%lu → %s KO (err=%lu)\n",
                    static_cast<unsigned long>(pid), lv.name,
                    static_cast<unsigned long>(GetLastError()));
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// Read wrappers
//
// T7(c): ogni hop fallito ora TRACCIATO — GetLastError() + probe VirtualQueryEx
// per classificare: [BAD-ADDR] pagina mai committata (indirizzo sbagliato),
// [PROT/GRANTED] committata ma RPM negato (EAC-EOS → piano driver L2),
// [PARTIAL] RPM OK ma copie incomplete (pagina alta/parzialmente valid).
// Un hop che fallisce silenziosamente brucia una sessione smurf.
// ---------------------------------------------------------------------------
inline void TraceRpmFailure(HANDLE h, uintptr_t addr, size_t size,
                            DWORD err, SIZE_T got) {
    MEMORY_BASIC_INFORMATION mbi{};
    const char* kind = "??";
    if (VirtualQueryEx(h, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi))
            == 0) {
        const DWORD qerr = GetLastError();
        if (qerr == ERROR_PARTIAL_COPY) {
            kind = "PARTIAL-QUERY";
        } else {
            std::printf("[rpm] FAIL addr=0x%llX size=%zu err=%lu query_err=%lu — indirizzo illeggibile (non mappato?)\n",
                        (unsigned long long)addr, size,
                        static_cast<unsigned long>(err),
                        static_cast<unsigned long>(qerr));
            return;
        }
    }
    switch (mbi.State) {
    case MEM_FREE:   kind = "BAD-ADDR (MEM_FREE)"; break;
    case MEM_RESERVE: kind = "BAD-ADDR (MEM_RESERVE)"; break;
    case MEM_COMMIT:
        kind = (err == ERROR_PARTIAL_COPY)
                     ? "PARTIAL-COPY (MEM_COMMIT)"
                     : (err == ERROR_NOACCESS || err == 5 || err == 87)
                           ? "DENIED (MEM_COMMIT, RPM negato — EAC?)"
                           : "RPM-FAIL (MEM_COMMIT)";
        break;
    default: kind = "MEM-OTHER"; break;
    }
    if (err == ERROR_PARTIAL_COPY) {
        std::printf("[rpm] PARTIAL addr=0x%llX want=%zu got=%llu (%s)\n",
                    (unsigned long long)addr, size,
                    static_cast<unsigned long long>(got), kind);
    } else {
        std::printf("[rpm] FAIL addr=0x%llX size=%zu err=%lu [%s]\n",
                    (unsigned long long)addr, size,
                    static_cast<unsigned long>(err), kind);
    }
}

inline bool ReadMem(HANDLE h, uintptr_t addr, void* buf, size_t size) {
    if (!h || !buf || size == 0 || addr < 0x10000) return false;
    SIZE_T got = 0;
    if (!ReadProcessMemory(h, reinterpret_cast<LPCVOID>(addr), buf, size, &got)) {
        TraceRpmFailure(h, addr, size, GetLastError(), got);
        return false;
    }
    if (got < size) {
        TraceRpmFailure(h, addr, size, ERROR_PARTIAL_COPY, got);
        return false;
    }
    return true;
}

template <typename T>
inline std::optional<T> ReadVal(HANDLE h, uintptr_t addr) {
    T v{};
    if (!ReadMem(h, addr, &v, sizeof(T))) return std::nullopt;
    return v;
}

inline std::optional<uintptr_t> ReadPtr(HANDLE h, uintptr_t addr) {
    return ReadVal<uintptr_t>(h, addr);
}

// Byte flag (es. lazy-init GameModels @ 0x78E02B7)
inline std::optional<uint8_t> ReadByte(HANDLE h, uintptr_t addr) {
    return ReadVal<uint8_t>(h, addr);
}

// Base runtime di GameAssembly.dll nel target.
//
// T8(b): ordine di risoluzione
//   1. CreateToolhelp32Snapshot(SNAPMODULE|SNAPMODULE32) — NON dipende dalle
//      ACL del process handle: usa la PEB via kernel, quindi sopravvive dove
//      EnumProcessModulesEx muore con err=5 (live test 21/12 16:38).
//   2. EnumProcessModulesEx (psapi) — se toolhelp32 non trova il modulo.
//   3. preferred base di STRUCTS.h — fallback.
//
// T7(d): con ASLR il preferred base è quasi certamente SBAGLIATO → se si
// ricade nel fallback (entrambi i path falliti, o modulo non trovato)
// si stampa WARNING esplicito invece di morire silenziosamente.
inline uintptr_t FindGameAssemblyBase(HANDLE h, uintptr_t fallback = GAMEASSEMBLY_BASE) {
    // ---- 1. toolhelp32 (primario: non richiede PROCESS_QUERY_INFORMATION) ----
    const DWORD pid = GetProcessId(h);
    if (pid != 0) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        if (snap == INVALID_HANDLE_VALUE) {
            std::printf("[mod] WARNING: CreateToolhelp32Snapshot fallito (err=%lu) — provo EnumProcessModulesEx\n",
                        static_cast<unsigned long>(GetLastError()));
        } else {
            MODULEENTRY32W me{};
            me.dwSize = sizeof(me);
            bool found = false;
            DWORD modCount = 0;
            if (Module32FirstW(snap, &me)) {
                do {
                    ++modCount;
                    // szModule è già il nome base; il confronto è per nome.
                    if (_wcsicmp(me.szModule, L"GameAssembly.dll") == 0 ||
                        _wcsicmp(me.szExePath, L"GameAssembly.dll") == 0) {
                        std::printf("[mod] toolhelp32: GameAssembly.dll base=0x%llX (%lu moduli)\n",
                                    (unsigned long long)(uintptr_t)me.modBaseAddr,
                                    static_cast<unsigned long>(modCount));
                        found = true;
                        break;
                    }
                } while (Module32NextW(snap, &me));
            } else {
                std::printf("[mod] WARNING: Module32FirstW fallito (err=%lu) — provo EnumProcessModulesEx\n",
                            static_cast<unsigned long>(GetLastError()));
            }
            CloseHandle(snap);
            if (found) return reinterpret_cast<uintptr_t>(me.modBaseAddr);
        }
    } else {
        std::printf("[mod] WARNING: GetProcessId(handle) = 0 (pid sconosciuto) — skip toolhelp32\n");
    }

    // ---- 2. EnumProcessModulesEx (secondario: richiede ACL sul process) ----
    HMODULE mods[2048];
    DWORD needed = 0;
    bool enumOk = EnumProcessModulesEx(h, mods, sizeof(mods), &needed,
                                       LIST_MODULES_ALL);
    if (enumOk) {
        const DWORD count = needed / sizeof(HMODULE);
        for (DWORD i = 0; i < count; ++i) {
            wchar_t path[MAX_PATH]{};
            // Nome modulo via GetModuleFileNameEx (psapi):
            if (GetModuleFileNameExW(h, mods[i], path, MAX_PATH)) {
                const wchar_t* base = std::wcsrchr(path, L'\\');
                base = base ? base + 1 : path;
                if (_wcsicmp(base, L"GameAssembly.dll") == 0) {
                    return reinterpret_cast<uintptr_t>(mods[i]);
                }
            }
        }
    }
    if (!enumOk) {
        std::printf("[mod] WARNING: EnumProcessModulesEx fallito (err=%lu) — "
                    "modulo non enumerable (EAC?)\n", GetLastError());
    } else {
        std::printf("[mod] WARNING: GameAssembly.dll non fra i moduli enumerati "
                    "(%lu moduli)\n", static_cast<unsigned long>(needed / sizeof(HMODULE)));
    }
    std::printf("[mod] WARNING: fallback preferred base 0x%llX — sotto ASLR è "
                "quasi certamente SBAGLIATA: catena GameModels destinata a "
                "morire\n", (unsigned long long)fallback);
    return fallback; // preferred base (dumped PE, ImageBase 0x180000000)
}

} // namespace mem