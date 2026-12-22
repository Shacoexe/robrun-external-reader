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
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS 1 // fopen/setvbuf/getenv: SDLCheck C4996 (T9)
#endif
#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <cstdint>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

#include "STRUCTS.h"  // GAMEASSEMBLY_BASE

// psapi: EnumProcesses / EnumProcessModulesEx / GetModuleFileNameExW
#pragma comment(lib, "psapi.lib")

namespace mem {

// ---------------------------------------------------------------------------
// T9(4): log UTF-8 scritto dal codice — stdout invariato, stesso testo anche
// su file (niente redirect/Tee PowerShell: live_test2.txt era UTF-16 LE e
// rompeva grep). File unbuffered: il reader non esce mai da solo (tick loop),
// con buffering standard si perderebbe tutto allo kill.
// ---------------------------------------------------------------------------
inline FILE* g_log = nullptr;
inline uintptr_t g_envBase = 0; // ROBRUN_BASE (T9(3)), 0 = non impostata
inline std::optional<uintptr_t> g_smiBase; // T11: base via SystemModuleInformationEx → suffisso (smi)

inline void Logf(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    std::vprintf(fmt, ap);
    va_end(ap);
    if (!g_log) return;
    char buf[4096];
    va_list ap2;
    va_start(ap2, fmt);
    const int n = std::vsnprintf(buf, sizeof(buf), fmt, ap2);
    va_end(ap2);
    if (n > 0) {
        size_t len = static_cast<size_t>(n);
        if (len >= sizeof(buf)) len = sizeof(buf) - 1;
        std::fwrite(buf, 1, len, g_log);
    }
}

inline void LogInit() {
    g_log = std::fopen("live_test5.txt", "wb"); // T11: file self-write (live_test4 = T10)
    if (!g_log)
        Logf("[log] WARNING: fopen live_test5.txt KO (err=%lu) — log solo stdout\n",
             static_cast<unsigned long>(GetLastError()));
    else
        std::setvbuf(g_log, nullptr, _IONBF, 0);
}

// ---------------------------------------------------------------------------
// T12: driver L2 (ROBRUN_DRIVER=1) — letture via \\.\ROBRUN
// (MmCopyVirtualMemory kernel-side: sopravvive al filtro NtReadVirtualMemory
// per-pid di EAC — verdetto T10). Struct specolari ESATTI di robrun_driver.cpp
// (stesso ordine, allineamento default, x64 MSVC entrambi i lati).
// ---------------------------------------------------------------------------
#ifndef IOCTL_ROBRUN_READ
#define IOCTL_ROBRUN_READ CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0821, METHOD_BUFFERED, FILE_ANY_ACCESS)
#endif
#ifndef IOCTL_ROBRUN_BASE
#define IOCTL_ROBRUN_BASE CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0822, METHOD_BUFFERED, FILE_ANY_ACCESS)
#endif

struct DrvReadReq {
    uint32_t Pid;
    uint32_t Reserved;
    uintptr_t Addr;
    uintptr_t OutBuf;
    size_t Size;
};
struct DrvReadOut {
    int32_t Status;
    size_t Got;
};
struct DrvBaseReq {
    uint32_t Pid;
    uint32_t Reserved;
};
struct DrvBaseOut {
    uintptr_t Base;
};

inline bool g_drvEnabled = false;
inline HANDLE g_drvH = INVALID_HANDLE_VALUE;
inline std::optional<uintptr_t> g_drvBase;

inline bool DrvInit() {
    if (!std::getenv("ROBRUN_DRIVER"))
        return false;
    g_drvH = CreateFileW(L"\\\\.\\ROBRUN", 0,
                         FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                         OPEN_EXISTING, 0, nullptr);
    if (g_drvH == INVALID_HANDLE_VALUE) {
        Logf("[drv] WARNING: ROBRUN_DRIVER=1 ma \\\\.\\ROBRUN non apribile "
             "(err=%lu) — fallback RPM\n",
             static_cast<unsigned long>(GetLastError()));
        return false;
    }
    g_drvEnabled = true;
    Logf("[drv] \\\\.\\ROBRUN aperto — letture via driver L2 "
         "(MmCopyVirtualMemory)\n");
    return true;
}

inline bool DrvRead(HANDLE h, uintptr_t addr, void* buf, size_t size) {
    DrvReadReq req{};
    req.Pid = GetProcessId(h);
    req.Addr = addr;
    req.OutBuf = reinterpret_cast<uintptr_t>(buf);
    req.Size = size;
    DrvReadOut out{};
    DWORD ret = 0;
    if (!DeviceIoControl(g_drvH, IOCTL_ROBRUN_READ, &req, sizeof(req),
                         &out, sizeof(out), &ret, nullptr) ||
        ret < sizeof(out)) {
        Logf("[drv] READ addr=0x%llX size=%zu KO (winerr=%lu)\n",
             (unsigned long long)addr, size,
             static_cast<unsigned long>(GetLastError()));
        return false;
    }
    if (out.Status != 0 || out.Got != size) {
        Logf("[drv] READ addr=0x%llX size=%zu → NTSTATUS=0x%llX got=%llu\n",
             (unsigned long long)addr, size,
             (unsigned long long)(uint32_t)out.Status,
             (unsigned long long)out.Got);
        return false;
    }
    return true;
}

inline std::optional<uintptr_t> DrvBase(DWORD pid) {
    DrvBaseReq req{};
    req.Pid = pid;
    DrvBaseOut out{};
    DWORD ret = 0;
    if (!DeviceIoControl(g_drvH, IOCTL_ROBRUN_BASE, &req, sizeof(req),
                         &out, sizeof(out), &ret, nullptr) ||
        ret < sizeof(out)) {
        Logf("[drv] BASE pid=%lu KO (winerr=%lu)\n",
             static_cast<unsigned long>(pid),
             static_cast<unsigned long>(GetLastError()));
        return std::nullopt;
    }
    if (out.Base) {
        g_drvBase = out.Base;
        Logf("[drv] GameAssembly.dll base=0x%llX (driver Ldr walk)\n",
             (unsigned long long)out.Base);
        return out.Base;
    }
    Logf("[drv] driver: GameAssembly.dll non trovato per PID=%lu "
         "(gioco in menu?)\n",
         static_cast<unsigned long>(pid));
    return std::nullopt;
}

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
            Logf("[open] PID=%lu → VINCE %s\n",
                 static_cast<unsigned long>(pid), lv.name);
            return h;
        }
        Logf("[open] PID=%lu → %s KO (err=%lu)\n",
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
            Logf("[rpm] FAIL addr=0x%llX size=%zu err=%lu query_err=%lu — indirizzo illeggibile (non mappato?)\n",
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
        Logf("[rpm] PARTIAL addr=0x%llX want=%zu got=%llu (%s)\n",
             (unsigned long long)addr, size,
             (unsigned long long)got, kind);
    } else {
        Logf("[rpm] FAIL addr=0x%llX size=%zu err=%lu [%s]\n",
             (unsigned long long)addr, size,
             (unsigned long long)err, kind);
    }
}

inline bool ReadMem(HANDLE h, uintptr_t addr, void* buf, size_t size) {
    if (!h || !buf || size == 0 || addr < 0x10000) return false;
    if (g_drvEnabled) return DrvRead(h, addr, buf, size); // T12: driver L2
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

// ---------------------------------------------------------------------------
// T9(1): probe VirtualQueryEx su indirizzi noti della catena GameModels.
// Serve solo QUERY_INFORMATION (già vinto con L1): distingue
//   MEM_FREE          → base sbagliata (ipotesi a): base-discovery il problema
//   MEM_COMMIT/PRIVATE→ pagina viva ma rpm err=5 → EAC nega VM_READ al
//                       handle (ipotesi b): la guerra è l'handle
// ---------------------------------------------------------------------------
inline void VqProbe(HANDLE h, uintptr_t addr, const char* what) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQueryEx(h, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) == 0) {
        Logf("[vq] %-28s 0x%llX → VQ-FAIL err=%lu\n", what,
             (unsigned long long)addr,
             static_cast<unsigned long>(GetLastError()));
        return;
    }
    const char* st = "OTHER";
    switch (mbi.State) {
    case MEM_COMMIT:   st = "MEM_COMMIT"; break;
    case MEM_FREE:     st = "MEM_FREE"; break;
    case MEM_RESERVE:  st = "MEM_RESERVE"; break;
    case MEM_MAPPED:   st = "MEM_MAPPED"; break;
    default:           st = "MEM_OTHER"; break;
    }
    Logf("[vq] %-28s 0x%llX → State=%s Protect=0x%lX AllocBase=0x%llX RegionSize=0x%llX\n",
         what, (unsigned long long)addr, st,
         static_cast<unsigned long>(mbi.Protect),
         (unsigned long long)(uintptr_t)mbi.AllocationBase,
         (unsigned long long)(uintptr_t)mbi.RegionSize);
    if (mbi.State == MEM_FREE)
        Logf("[vq]   ↑ MEM_FREE → base sbagliata (ipotesi a): "
             "base-discovery è il problema\n");
    else
        Logf("[vq]   ↑ pagina %s (non free) → se rpm dà err=5: EAC nega "
             "VM_READ all'handle (ipotesi b)\n", st);
}

inline void VqProbeChain(HANDLE h) {
    const uintptr_t base = GAMEASSEMBLY_BASE;
    VqProbe(h, base + RVA_GameModels_InitFlag_Refs,  "InitFlag_Refs");
    VqProbe(h, base + RVA_GameModels_InitFlag_CRefs, "InitFlag_CRefs");
    VqProbe(h, base + RVA_GameModels_StaticSlot,     "GameModels slot");
}

// ---------------------------------------------------------------------------
// T9(2): NtQueryInformationProcess(ProcessBasicInformation) — risolta via
// GetProcAddress su ntdll (niente import statico). Se PBI fallisce → EAC
// copre anche ProcessBasicInformation. Se PebBaseAddress OK ma la sua pagina
// è MEM_FREE → pointer spoofo/stale.
// ---------------------------------------------------------------------------
inline std::optional<uintptr_t> PbiProbe(HANDLE h) {
    using NtQIP_t = LONG (NTAPI*)(HANDLE, PROCESS_INFORMATION_CLASS,
                                  PVOID, ULONG, PULONG);
    HMODULE ntdll = GetModuleHandleA("ntdll");
    if (!ntdll) ntdll = LoadLibraryA("ntdll");
    auto pNqip = ntdll
        ? reinterpret_cast<NtQIP_t>(
              reinterpret_cast<void*>(GetProcAddress(ntdll, "NtQueryInformationProcess")))
        : nullptr;
    if (!pNqip) {
        Logf("[pbi] WARNING: NtQueryInformationProcess non risolta "
             "(GetModuleHandleA ntdll=%p, GetProcAddress err=%lu)\n",
             (void*)ntdll, static_cast<unsigned long>(GetLastError()));
        return std::nullopt;
    }
    struct PBI {
        PVOID Reserved1;
        PVOID PebBaseAddress;
        ULONG_PTR Reserved2[2];
        ULONG_PTR UniqueProcessId;
        PVOID Reserved3;
    } pbi{};
    ULONG retLen = 0;
    const LONG st = pNqip(h, static_cast<PROCESS_INFORMATION_CLASS>(0), // ProcessBasicInformation
                          &pbi, sizeof(pbi), &retLen);
    Logf("[pbi] NtQueryInformationProcess → NTstatus=0x%llX PebBaseAddress=0x%llX PID=%llu\n",
         (unsigned long long)(unsigned long)st,
         (unsigned long long)(uintptr_t)pbi.PebBaseAddress,
         (unsigned long long)(uintptr_t)pbi.UniqueProcessId);
    if (st == 0 && pbi.PebBaseAddress) {
        const uintptr_t peb = reinterpret_cast<uintptr_t>(pbi.PebBaseAddress);
        VqProbe(h, peb, "PEB base");
        return peb; // T10: la PEB base viva per read probe + Ldr walk
    }
    return std::nullopt;
}

// ---------------------------------------------------------------------------
// T10(1): PEB read probe — RPM size=8 su PebBase+0x10 (ImageBaseAddress).
// Il read #1 È IL TEST VM_READ: VirtualQueryEx NON lo dimostra (richiede
// solo QUERY_INFORMATION); qui serve un RPM effettivo su pagina committata.
//   ok    → "VM_READ FUNZIONA (ipotesi b uccisa)" → si autorizza il Ldr walk
//   err=5 → "EAC nega VM_READ all'handle — L2 driver, STOP qui, niente walk"
// ---------------------------------------------------------------------------
inline std::optional<uintptr_t> PebImageBaseProbe(HANDLE h, uintptr_t peb) {
    uintptr_t imageBase = 0;
    SIZE_T got = 0;
    const uintptr_t addr = peb + 0x10; // PEB.ImageBaseAddress (x64)
    if (ReadProcessMemory(h, reinterpret_cast<LPCVOID>(addr),
                          &imageBase, sizeof(imageBase), &got)
        && got == sizeof(imageBase)) {
        Logf("[peb] RPM PebBase+0x10 (ImageBaseAddress) → OK valore=0x%llX\n",
             (unsigned long long)imageBase);
        Logf("[peb]   ↑ VM_READ FUNZIONA (ipotesi b uccisa) → autorizzato Ldr walk\n");
        // Sanity: base exe plausibile (allineata 0x1000, range user-mode alto)
        if (imageBase >= 0x10000 && (imageBase & 0xFFF) == 0)
            Logf("[peb]   sanity: 0x%llX plausibile come base ROB RUN.exe "
                 "(allineata 0x1000) — read valido end-to-end\n",
                 (unsigned long long)imageBase);
        else
            Logf("[peb]   sanity: 0x%llX ATIPICO (non allineato/range basso) "
                 "— non bloccante\n", (unsigned long long)imageBase);
        return imageBase;
    }
    const DWORD err = GetLastError();
    if (err == ERROR_NOACCESS || err == 5 || err == 87) {
        Logf("[peb] RPM PebBase+0x10 (0x%llX) → err=%lu DENIED\n",
             (unsigned long long)addr, static_cast<unsigned long>(err));
        Logf("[peb]   ↑ EAC nega VM_READ all'handle — L2 driver, "
             "STOP qui, niente walk\n");
    } else {
        Logf("[peb] RPM PebBase+0x10 (0x%llX) → FAIL err=%lu — "
             "STOP walk (esito non classificato)\n",
             (unsigned long long)addr, static_cast<unsigned long>(err));
    }
    return std::nullopt;
}

// ---------------------------------------------------------------------------
// T10(3): Ldr walk — base GameAssembly.dll via PEB → Ldr → InLoadOrderModuleList.
// Offset x64 (standard, verificati sul brief T10 rev.2):
//   PEB+0x18  = Ldr (PEB_LDR_DATA*)
//   Ldr+0x10  = InLoadOrderModuleList (LIST_ENTRY head); +0x0/+0x8 = Reserved
//               → NON traversarli. InMemoryOrder = Ldr+0x18 (alternativa).
//   LIST_ENTRY dentro LDR_DATA_TABLE_ENTRY: InLoadOrderLinks @ +0x0 →
//   entry = Flink direttamente (il "−0x10" del brief valeva per
//   InMemoryOrderLinks @ +0x10; qui la lista è InLoadOrder, links a offset 0).
//   DllBase @ entry+0x30; FullDllName UNICODE_STRING @ entry+0x48
//   (Length ushort @ +0x48, MaximumLength ushort @ +0x4A, Buffer ptr @ +0x50).
// Cap 64 nodi; hop RPM KO → log (hop + indirizzo + win32 err) + STOP (no loop).
// ---------------------------------------------------------------------------
struct LdrUniStr {
    uint16_t length;
    uint16_t maximumLength;
    uintptr_t buffer;
};

inline std::optional<uintptr_t> LdrWalkGameAssembly(HANDLE h, uintptr_t peb) {
    // Lista head = LIST_ENTRY a Ldr+0x10; il suo campo Flink è a quell'indirizzo.
    const uintptr_t headAddr = peb + 0x18 + 0x10; // PEB.Ldr → InLoadOrderModuleList
    const auto headFlink = mem::ReadPtr(h, headAddr);
    if (!headFlink) {
        Logf("[ldr] hop KO: head Flink @ 0x%llX (PEB+0x18+0x10) — stop walk\n",
             (unsigned long long)headAddr);
        return std::nullopt;
    }
    uintptr_t node = *headFlink;
    int i = 0;
    for (; node && node != headAddr && i < 64; ++i) {
        const uintptr_t entry = node; // InLoadOrderLinks @ +0x0 del table entry
        const auto dllBase = mem::ReadPtr(h, entry + 0x30);
        if (!dllBase) {
            Logf("[ldr] hop KO #%d: DllBase @ 0x%llX — stop walk\n", i,
                 (unsigned long long)(entry + 0x30));
            return std::nullopt;
        }
        const auto us = mem::ReadVal<LdrUniStr>(h, entry + 0x48);
        if (!us) {
            Logf("[ldr] hop KO #%d: FullDllName UNICODE_STRING @ 0x%llX — stop walk\n",
                 i, (unsigned long long)(entry + 0x48));
            return std::nullopt;
        }
        if (us->buffer && us->length > 0 && us->length <= 520) {
            std::wstring name;
            name.resize(static_cast<size_t>(us->length) / 2);
            SIZE_T got = 0;
            if (ReadProcessMemory(h, reinterpret_cast<LPCVOID>(us->buffer),
                                  name.data(), us->length, &got)
                && got == us->length) {
                while (!name.empty() && name.back() == L'\0') name.pop_back();
                if (_wcsicmp(name.c_str(), L"GameAssembly.dll") == 0) {
                    Logf("[ldr] #%d match GameAssembly.dll → base=0x%llX\n", i,
                         (unsigned long long)*dllBase);
                    return *dllBase;
                }
            } else {
                Logf("[ldr] #%d nome illeggibile (buffer=0x%llX len=%u) — nodo saltato\n",
                     i, (unsigned long long)us->buffer,
                     static_cast<unsigned>(us->length));
            }
        }
        const auto flink = mem::ReadPtr(h, node);
        if (!flink) {
            Logf("[ldr] hop KO #%d: Flink @ 0x%llX — stop walk\n", i,
                 (unsigned long long)node);
            return std::nullopt;
        }
        node = *flink;
    }
    Logf("[ldr] GameAssembly non nella lista Ldr (%d nodi traversati)\n", i);
    return std::nullopt;
}

// ---------------------------------------------------------------------------
// T11: NtQuerySystemInformation(SystemModuleInformationEx, classe 12) —
// elenca i moduli di TUTTI i processi dai dati kernel (PsLoadedModuleList):
//   - niente RPM sul target         → il filtro VM_READ di EAC è irrilevante
//   - niente ACL sull'handle pid    → basta il direito di query SystemInformation
//   - niente enumerazione moduli nel target (toolhelp32/psapi possono morire)
// Se EAC copre solo la superficie RPM/enumerazione-moduli, qui la base
// GameAssembly.dll si risolve in user-mode.
//
// Perché classe 12 (CORREZIONE T11, 21→22/12): la classe 11
// (SystemModuleInformation → SYSTEM_MODULE) NON contiene il PID → classe 12
// SystemModuleInformationEx (Win 8.1+, SYSTEM_MODULE_INFORMATION_EX).
//
// Layout (correzione T11; l'SDK 10.0.26100.0 locale non espone STRUCT
// SYSTEM_MODULE* né in `um` né in `km` → parse manuale con offset espliciti,
// nessun struct ANYSIZE_ARRAY: gli elementi partono a 4+0x22C*i e possono
// essere unaligned → letture via memcpy):
//   header: ULONG Count @ 0x0, array moduli @ +0x4
//   elemento (stride 0x22C = 0x2C + 256 wchar):
//     Base@0x0  Size@0x8  Flags@0x10  Index@0x14  NameOffset@0x18
//     Unknown@0x1C  ProcessId@0x20  CheckSum@0x24  TimeDateStamp@0x28
//     ModuleName[256] wchar @0x2C (full path, es. \Device\...\GameAssembly.dll)
//   → filtro: ProcessId == pid del target, ModuleName basename case-insensitive
// ---------------------------------------------------------------------------
inline std::optional<uintptr_t> SmiProbeGameAssembly(HANDLE h) {
    constexpr ULONG kClassSmiEx = 12; // SystemModuleInformationEx
    constexpr size_t kHdrSize = 0x4;  // ULONG Count @ 0x0, array @ +0x4
    constexpr size_t kStride = 0x22C; // 0x2C + 256 * sizeof(wchar_t)
    constexpr size_t kOffBase = 0x0;
    constexpr size_t kOffPid = 0x20;
    constexpr size_t kOffName = 0x2C;
    constexpr size_t kCapMax = 16u << 20;

    const DWORD pid = GetProcessId(h);
    using NtQSI_t = LONG(NTAPI*)(ULONG, PVOID, ULONG, PULONG);
    HMODULE ntdll = GetModuleHandleA("ntdll");
    if (!ntdll) ntdll = LoadLibraryA("ntdll");
    auto pNqsi = ntdll
                     ? reinterpret_cast<NtQSI_t>(reinterpret_cast<void*>(
                           GetProcAddress(ntdll, "NtQuerySystemInformation")))
                     : nullptr;
    if (!pNqsi) {
        Logf("[smi] WARNING: NtQuerySystemInformation non risolta "
             "(ntdll=%p, err=%lu) — probe smi saltato\n",
             (void*)ntdll, static_cast<unsigned long>(GetLastError()));
        return std::nullopt;
    }

    // Buffer 1 MB, raddoppio su STATUS_INFO_LENGTH_MISMATCH (0xC0000004) fino a 16 MB.
    size_t cap = 1u << 20;
    LONG st = 0;
    ULONG retLen = 0;
    std::vector<uint8_t> buf;
    for (;;) {
        buf.assign(cap, 0);
        st = pNqsi(kClassSmiEx, buf.data(), static_cast<ULONG>(buf.size()), &retLen);
        if (st == 0 ||
            st != static_cast<LONG>(0xC0000004L) /*STATUS_INFO_LENGTH_MISMATCH*/ ||
            cap >= kCapMax)
            break;
        cap *= 2;
    }
    if (st != 0) {
        Logf("[smi] NtQuerySystemInformation(12) → NTstatus=0x%llX — "
             "EAC copre anche SystemModuleInformation\n",
             (unsigned long long)(unsigned long)st);
        return std::nullopt;
    }

    ULONG count = 0;
    std::memcpy(&count, buf.data(), sizeof(count));
    if (count == 0 || count > (1u << 20) ||
        buf.size() < kHdrSize + static_cast<size_t>(count) * kStride) {
        Logf("[smi] header implausibile: Count=%lu (buffer=%zu B) — "
             "layout offset da verificare\n",
             static_cast<unsigned long>(count), buf.size());
        return std::nullopt;
    }

    for (ULONG i = 0; i < count; ++i) {
        const uint8_t* e = buf.data() + kHdrSize + static_cast<size_t>(i) * kStride;
        ULONG epid = 0;
        std::memcpy(&epid, e + kOffPid, sizeof(epid));
        if (epid != pid) continue;
        const wchar_t* nm = reinterpret_cast<const wchar_t*>(e + kOffName);
        const wchar_t* base = std::wcsrchr(nm, L'\\'); // ModuleName = full path
        base = base ? base + 1 : nm;
        if (_wcsicmp(base, L"GameAssembly.dll") == 0) {
            uintptr_t b = 0;
            std::memcpy(&b, e + kOffBase, sizeof(b));
            Logf("[smi] GameAssembly.dll base=0x%llX (PID=%lu, %lu moduli totali)\n",
                 (unsigned long long)b, static_cast<unsigned long>(pid),
                 static_cast<unsigned long>(count));
            g_smiBase = b;
            return b;
        }
    }
    Logf("[smi] GameAssembly.dll assente per PID=%lu tra %lu moduli "
         "(gioco in menu / modulo non ancora caricato?)\n",
         static_cast<unsigned long>(pid), static_cast<unsigned long>(count));
    return std::nullopt;
}

// Base runtime di GameAssembly.dll nel target.
//
// T8(b): ordine di risoluzione
//   0. T11 SmiProbe — NtQuerySystemInformation(12): né RPM né ACL sul target,
//      sopravvive dove toolhelp32/psapi muoiono (ipotesi: EAC filtra RPM+enum).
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
    // ---- -1. T12 driver: Ldr walk kernel-side (se ROBRUN_DRIVER=1) ----
    if (g_drvEnabled) {
        const DWORD dpid = GetProcessId(h);
        if (dpid) {
            if (const auto db = DrvBase(dpid)) return *db;
        }
    }

    // ---- 0. T11 smi: SystemModuleInformationEx (niente RPM, niente ACL) ----
    if (const auto smi = SmiProbeGameAssembly(h)) return *smi;

    // ---- 1. toolhelp32 (primario: non richiede PROCESS_QUERY_INFORMATION) ----
    const DWORD pid = GetProcessId(h);
    if (pid != 0) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        if (snap == INVALID_HANDLE_VALUE) {
            Logf("[mod] WARNING: CreateToolhelp32Snapshot fallito (err=%lu) — provo EnumProcessModulesEx\n",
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
                        Logf("[mod] toolhelp32: GameAssembly.dll base=0x%llX (%lu moduli)\n",
                             (unsigned long long)(uintptr_t)me.modBaseAddr,
                             static_cast<unsigned long>(modCount));
                        found = true;
                        break;
                    }
                } while (Module32NextW(snap, &me));
            } else {
                Logf("[mod] WARNING: Module32FirstW fallito (err=%lu) — provo EnumProcessModulesEx\n",
                     static_cast<unsigned long>(GetLastError()));
            }
            CloseHandle(snap);
            if (found) return reinterpret_cast<uintptr_t>(me.modBaseAddr);
        }
    } else {
        Logf("[mod] WARNING: GetProcessId(handle) = 0 (pid sconosciuto) — skip toolhelp32\n");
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
        Logf("[mod] WARNING: EnumProcessModulesEx fallito (err=%lu) — "
             "modulo non enumerable (EAC?)\n", GetLastError());
    } else {
        Logf("[mod] WARNING: GameAssembly.dll non fra i moduli enumerati "
             "(%lu moduli)\n", static_cast<unsigned long>(needed / sizeof(HMODULE)));
    }
    // ---- 3. T9(3): env ROBRUN_BASE (hex) al posto del preferred base ----
    if (g_envBase) {
        Logf("[mod] env ROBRUN_BASE=0x%llX usata al posto del preferred base\n",
             (unsigned long long)g_envBase);
        return g_envBase;
    }
    Logf("[mod] WARNING: fallback preferred base 0x%llX — sotto ASLR è "
         "quasi certamente SBAGLIATA: catena GameModels destinata a "
         "morire\n", (unsigned long long)fallback);
    return fallback; // preferred base (dumped PE, ImageBase 0x180000000)
}

} // namespace mem