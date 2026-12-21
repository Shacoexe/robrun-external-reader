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

// Attach in lettura. PROCESS_VM_READ può essere negato da EAC: in quel caso
// si ritenta con sola QUERY_LIMITED_INFORMATION (le letture falliranno
// singolarmente, il trace lo dirà).
inline HANDLE OpenTarget(DWORD pid) {
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ,
                           FALSE, pid);
    if (!h) {
        h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    }
    return h;
}

// ---------------------------------------------------------------------------
// Read wrappers
// ---------------------------------------------------------------------------
inline bool ReadMem(HANDLE h, uintptr_t addr, void* buf, size_t size) {
    if (!h || !buf || size == 0 || addr < 0x10000) return false;
    SIZE_T got = 0;
    if (!ReadProcessMemory(h, reinterpret_cast<LPCVOID>(addr), buf, size, &got)) {
        return false;
    }
    return got == size;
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

// Base runtime di GameAssembly.dll nel target: EnumProcessModulesEx cerca
// il modulo per nome; fallback al preferred base di STRUCTS.h.
inline uintptr_t FindGameAssemblyBase(HANDLE h, uintptr_t fallback = GAMEASSEMBLY_BASE) {
    HMODULE mods[2048];
    DWORD needed = 0;
    if (EnumProcessModulesEx(h, mods, sizeof(mods), &needed,
                             LIST_MODULES_ALL)) {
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
    return fallback; // preferred base (dumped PE, ImageBase 0x180000000)
}

} // namespace mem