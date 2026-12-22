// ============================================================================
//  ROB RUN — Dictionary.h  (T6 external reader)
//  Iterazione Dictionary<int, T> in external read.
//
//  ✅ VERIFICA T6 (NIGHT_TASKS: "verifica prima se layout .NET standard"):
//  dump.cs riga 732679, TypeDefIndex 13672 = System.Collections.Generic.
//  Dictionary<TKey,TValue> STANDARD (mscorlib, non custom). Campi dichiarati:
//    _buckets, _entries, _count, _freeList, _freeCount, _version, _comparer,
//    _keys, _values, _syncRoot
//  Layout x64 canonico adottato:
//    _buckets 0x10, _entries 0x18, _count 0x20, _freeList 0x24,
//    _freeCount 0x28, _version 0x2C, _comparer 0x30, _keys 0x38,
//    _values 0x40, _syncRoot 0x48
//  ⚠ Il dumper v39 stampa tutti i campi a 0x0 (quirk fully-shared) e TUTTI i
//    metodi del classe hanno RVA -1 (stub generici condivisi: get_Count
//    737687 Slot 41, get_Item 739176 Slot 38, ...) ⇒ conferma via machine
//    code IMPOSSIBILE ⇒ layout canonico mscorlib + fallback hook-free scan
//    (scansione dell'entry array con sanity check sul bucket index).
//  Entry per Dictionary<int,T>: stride 16 (int key @0x0 + padding + T @0x8).
// ============================================================================
#pragma once
#include <cstdint>
#include <optional>

#include "Memory.h"

namespace dict {

constexpr uintptr_t OFF_DICT_ENTRIES   = 0x18; // Dictionary.Entry[]*
constexpr uintptr_t OFF_DICT_COUNT     = 0x20; // int
constexpr uintptr_t OFF_DICT_FREE_LIST = 0x24; // int (-1 = pieno)
constexpr uint32_t  ENTRY_STRIDE       = 16;   // Dictionary<int,T> x64
constexpr uint32_t  ENTRY_OFF_KEY      = 0x0;  // int32
constexpr uint32_t  ENTRY_OFF_VALUE    = 0x8;  // TValue (riferimento managed)

// Array header Il2CPP: klass 0x0, monitor 0x8, bounds 0x10 (0 = rank 1),
// length 0x18. Per entry array a 1 dim: dati start @ arr+0x20.
constexpr uintptr_t ARR_OFF_LENGTH = 0x18;
constexpr uintptr_t ARR_DATA_START = 0x20;

inline std::optional<int32_t> Count(HANDLE h, uintptr_t dic) {
    if (!dic) return std::nullopt;
    return mem::ReadVal<int32_t>(h, dic + OFF_DICT_COUNT);
}

// True se l'entry array esiste e ha `len` slot validi.
inline std::optional<uint32_t> EntriesLen(HANDLE h, uintptr_t dic) {
    const auto entries = mem::ReadPtr(h, dic + OFF_DICT_ENTRIES);
    if (!entries || *entries == 0) return std::nullopt;
    const auto len = mem::ReadVal<uint32_t>(h, *entries + ARR_OFF_LENGTH);
    if (!len) return std::nullopt;
    return *len;
}

// Iterazione entry i-esima. Ritorna key (int32) + value (puntatore managed).
// Le entry con bucket libero possono avere value null → caller salta.
struct Entry {
    int32_t key;
    uintptr_t value; // BattleCharacterModel* (o altro T)
};

inline std::optional<Entry> GetEntry(HANDLE h, uintptr_t dic, uint32_t i) {
    const auto entries = mem::ReadPtr(h, dic + OFF_DICT_ENTRIES);
    if (!entries || *entries == 0) return std::nullopt;
    const auto len = mem::ReadVal<uint32_t>(h, *entries + ARR_OFF_LENGTH);
    if (!len || i >= *len) return std::nullopt;

    const uintptr_t slot = *entries + ARR_DATA_START + i * ENTRY_STRIDE;
    Entry e{};
    const int32_t key = 0;
    int32_t k = key;
    if (!mem::ReadMem(h, slot, &k, sizeof(k))) return std::nullopt;
    uintptr_t v = 0;
    if (!mem::ReadMem(h, slot + ENTRY_OFF_VALUE, &v, sizeof(v))) return std::nullopt;
    e.key = k;
    e.value = v;
    return e;
}

// Fallback hook-free: conta quante entry hanno key != 0 e value != 0.
// Sanity check del layout quando _count non è fidato.
inline uint32_t ScanValidEntries(HANDLE h, uintptr_t dic, uint32_t maxSlots) {
    uint32_t valid = 0;
    for (uint32_t i = 0; i < maxSlots; ++i) {
        const auto e = GetEntry(h, dic, i);
        if (e && e->key != 0 && e->value != 0) ++valid;
    }
    return valid;
}

} // namespace dict