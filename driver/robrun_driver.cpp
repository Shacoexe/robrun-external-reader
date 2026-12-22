// ============================================================================
//  ROB RUN — robrun_driver.cpp  (T12: driver L2 read, KDUMM-style minimo)
//
//  Because T10 verdict: EAC filtra NtReadVirtualMemory per-pid (handle L1
//  vince, PBI OK, PEB committata, RPM su pagina COMMITTED → err=5).
//  Tutte le letture del target devono passare kernel-side via
//  MmCopyVirtualMemory — che non transita dagli obcallback della superficie
//  RPM user-mode.
//
//  IOCTL (METHOD_BUFFERED, FILE_DEVICE_UNKNOWN):
//    IOCTL_ROBRUN_READ  { pid, addr, outBuf(user VA), size }  → { NTSTATUS, got }
//                       chunking a confini di pagina (4KB) interno
//    IOCTL_ROBRUN_BASE  { pid }                               → { base }
//                       Ldr walk kernel-side (InLoadOrderModuleList) per
//                       GameAssembly.dll — non dipende dalle ACL EAC
//
//  MmCopyVirtualMemory —-semantica reale (deviazione documentata dal brief
//  T12, che aveva Source=PsGetCurrentProcess):
//    SourceProcess = EPROCESS target (da PsLookupProcessByProcessId)
//    SourceAddress = VA nel target
//    TargetProcess = PsGetCurrentProcess() = processo UTENTE che emette
//                    l'IOCTL (il dispatch gira sul suo thread)
//    TargetAddress = VA user (outBuf) o scratch kernel
//    PreviousMode  = KernelMode (niente probe: gli indirizzi sono validati
//                    a monte e MmCopyVirtualMemory non tocca il mapped del
//                    chiamante user-mode)
//  Due salti per chunk: target→scratch(kernel), scratch→user(outBuf).
//
//  Reference style: orelia-ioctl (T_cheat_audit) handler mem + device dispatch.
//  Niente paging fisico (niente BYOVD): serve solo MmCopyVirtualMemory.
// ============================================================================
#include <ntddk.h>

// --- costanti/prototype mancanti nel kit km (verificati: assenti da km/*.h;
//     ntifs.h li avrebbe ma collide con wdm.h su PEPROCESS/PETHREAD) ---------
#ifndef PROCESS_QUERY_LIMITED_INFORMATION
#define PROCESS_QUERY_LIMITED_INFORMATION 0x1000
#endif

// KAPC_STATE: definizione completa (kernel la popola; layout 80 B x64,
// speculare a ntifs/ReactOS). KeStackAttachProcess/Detach + PsLookup* sono
// export ntoskrnl dichiarati solo in ntifs.h → prototype manuali.
typedef struct _KAPC_STATE {
    struct _KAPC_STATE* ApcStackList;
    struct _KPROCESS*   ApcStatePointer[2];
    char                Reserved[48];
    struct _KPROCESS*   SavedApcState;
} KAPC_STATE;

extern "C" {
NTSYSAPI VOID KeStackAttachProcess(PRKPROCESS, KAPC_STATE*);
NTSYSAPI VOID KeUnstackDetachProcess(KAPC_STATE*);
NTSYSAPI NTSTATUS PsLookupProcessByProcessId(HANDLE ProcessId, PEPROCESS* Process);
}

extern "C" NTSTATUS NtQueryInformationProcess(HANDLE ProcessHandle,
                                              ULONG ProcessInformationClass,
                                              PVOID ProcessInformation,
                                              ULONG ProcessInformationLength,
                                              PULONG ReturnLength);
#define ZwQueryInformationProcess NtQueryInformationProcess

// MmCopyVirtualMemory — API PRIVATA ntoskrnl (non in nessun header del kit,
// stessa situazione dell'audit StorFilter: lì risolta via
// MmGetSystemRoutineAddress). Risolta a runtime in DriverEntry.
typedef NTSTATUS (*PFN_MM_COPY_VIRTUAL_MEMORY)(
    PEPROCESS SourceProcess,
    PVOID SourceAddress,
    PEPROCESS TargetProcess,
    PVOID TargetAddress,
    SIZE_T BufferSize,
    KPROCESSOR_MODE PreviousMode,
    PSIZE_T ReturnSize);
static PFN_MM_COPY_VIRTUAL_MEMORY g_pMmCopyVM = nullptr;

#define MM_COPY(targetProc, srcAddr, dstProc, dstAddr, len, mode, ret) \
    g_pMmCopyVM((targetProc), (srcAddr), (dstProc), (dstAddr), (len), (mode), (ret))

#define ROBRUN_DEV_NAME L"\\Device\\ROBRUN"
#define ROBRUN_LNK_NAME L"\\GLOBAL??\\ROBRUN"

#define IOCTL_ROBRUN_READ CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0821, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_ROBRUN_BASE CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0822, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define ROBRUN_MAX_SIZE (1u << 20)   // 1 MB per request (chunking interno)
#define ROBRUN_PAGE     0x1000
#define POOL_TAG        'NUOR'       // 'ROBU' little-endian

// ---------------------------------------------------------------------------
// Struct (deve matchare ESATTAMENTE il client — allineamento default, niente
// pragma pack: stesso ordine stesso layout su x64 MSVC entrambi i lati).
// ---------------------------------------------------------------------------
typedef struct _ROBRUN_READ_REQ {
    ULONG     Pid;
    ULONG     Reserved;
    uintptr_t Addr;    // VA nel processo target
    uintptr_t OutBuf;  // VA user nel processo chiamante
    SIZE_T    Size;
} ROBRUN_READ_REQ, *PROBRUN_READ_REQ;

typedef struct _ROBRUN_READ_OUT {
    LONG     Status;   // NTSTATUS
    SIZE_T   Got;      // byte copiati
} ROBRUN_READ_OUT, *PROBRUN_READ_OUT;

typedef struct _ROBRUN_BASE_REQ {
    ULONG Pid;
    ULONG Reserved;
} ROBRUN_BASE_REQ, *PROBRUN_BASE_REQ;

typedef struct _ROBRUN_BASE_OUT {
    uintptr_t Base;    // 0 = non trovato
} ROBRUN_BASE_OUT, *PROBRUN_BASE_OUT;

// ---------------------------------------------------------------------------
// Compare ASCII case-insensitive (kernel-CRT safe, niente dipendenze).
// I nomi modulo sono ASCII: basta il fold A-F.
// ---------------------------------------------------------------------------
static BOOLEAN NameIcmp(const wchar_t* a, const wchar_t* b)
{
    for (; ; a++, b++) {
        wchar_t ca = *a, cb = *b;
        if (ca >= L'A' && ca <= L'Z') ca += 32;
        if (cb >= L'A' && cb <= L'Z') cb += 32;
        if (ca != cb)
            return FALSE;
        if (ca == 0)
            return TRUE;
    }
}

// ---------------------------------------------------------------------------
// IOCTL_ROBRUN_READ — target → scratch(kernel) → caller user buffer, chunk 4KB.
// ---------------------------------------------------------------------------
static NTSTATUS DoRead(PROBRUN_READ_REQ req, PROBRUN_READ_OUT out)
{
    out->Status = STATUS_INVALID_PARAMETER;
    out->Got = 0;

    if (req->Size == 0 || req->Size > ROBRUN_MAX_SIZE ||
        req->Addr < 0x10000 || req->OutBuf < 0x10000)
        return STATUS_INVALID_PARAMETER;

    PEPROCESS target = NULL;
    NTSTATUS st = PsLookupProcessByProcessId(
        (HANDLE)(uintptr_t)req->Pid, &target);
    if (!NT_SUCCESS(st)) {
        out->Status = st;
        return st;
    }

    PUCHAR scratch = (PUCHAR)ExAllocatePool2(POOL_FLAG_NON_PAGED, ROBRUN_PAGE, POOL_TAG);
    if (!scratch) {
        ObDereferenceObject(target);
        out->Status = STATUS_NO_MEMORY;
        return STATUS_NO_MEMORY;
    }

    st = STATUS_SUCCESS;
    SIZE_T off = 0;
    while (off < req->Size) {
        // chunk fino al prossimo confine di pagina (evita cross-page nel salto
        // target→scratch; MmCopyVirtualMemory le gestisce, ma il chunking
        // mantiene la trace per-page coerente con la superficie RPM).
        SIZE_T chunk = ROBRUN_PAGE - ((req->Addr + off) & (ROBRUN_PAGE - 1));
        if (chunk > req->Size - off)
            chunk = req->Size - off;

        SIZE_T got = 0;
        st = MM_COPY(
            target,
            (PVOID)(req->Addr + off),
            PsGetCurrentProcess(),   // processo utente chiamante
            scratch,
            chunk,
            KernelMode,
            &got);
        if (!NT_SUCCESS(st) || got == 0) {
            if (NT_SUCCESS(st))
                st = STATUS_ACCESS_VIOLATION; // copia zero-byte
            break;
        }

        SIZE_T got2 = 0;
        st = MM_COPY(
            PsGetCurrentProcess(),
            scratch,
            PsGetCurrentProcess(),
            (PVOID)(req->OutBuf + off),
            got,
            KernelMode,
            &got2);
        if (!NT_SUCCESS(st) || got2 == 0) {
            if (NT_SUCCESS(st))
                st = STATUS_ACCESS_VIOLATION;
            break;
        }
        off += got2;
    }

    ExFreePoolWithTag(scratch, POOL_TAG);
    ObDereferenceObject(target);

    out->Status = (LONG)st;
    out->Got = off;
    return st;
}

// ---------------------------------------------------------------------------
// IOCTL_ROBRUN_BASE — Ldr walk kernel-side per GameAssembly.dll.
// PEB via ZwQueryInformationProcess(PBI) (niente offset PEPROCESS).
// Walk: PEB+0x18 → Ldr; head = Ldr+0x10 (InLoadOrderModuleList);
// entry = Flink (InLoadOrderLinks @ +0x0); DllBase @ +0x30;
// FullDllName UNICODE_STRING @ +0x48 (Buffer @ +0x50). Stessi offset del
// Ldr walk user-mode T10 — qui con dereferenza diretta (process attached).
// ---------------------------------------------------------------------------
typedef struct _PROCESS_BASIC_INFORMATION_K {
    PVOID   Reserved1;
    PVOID   PebBaseAddress;
    ULONG_PTR Reserved2[2];
    ULONG_PTR UniqueProcessId;
    PVOID   Reserved3;
} PROCESS_BASIC_INFORMATION_K, *PPROCESS_BASIC_INFORMATION_K;

static NTSTATUS DoBase(PROBRUN_BASE_REQ req, PROBRUN_BASE_OUT out)
{
    out->Base = 0;

    PEPROCESS target = NULL;
    NTSTATUS st = PsLookupProcessByProcessId(
        (HANDLE)(uintptr_t)req->Pid, &target);
    if (!NT_SUCCESS(st))
        return st;

    CLIENT_ID cid{};
    cid.UniqueProcess = (HANDLE)(uintptr_t)req->Pid;
    cid.UniqueThread = 0;
    OBJECT_ATTRIBUTES oa{};
    InitializeObjectAttributes(&oa, NULL, 0, NULL, NULL);

    HANDLE hProc = NULL;
    st = ZwOpenProcess(&hProc, PROCESS_QUERY_LIMITED_INFORMATION, &oa, &cid);
    if (NT_SUCCESS(st)) {
        PROCESS_BASIC_INFORMATION_K pbi{};
        ULONG retLen = 0;
        st = ZwQueryInformationProcess(
            hProc, 0 /*ProcessBasicInformation*/,
            &pbi, sizeof(pbi), &retLen);
        if (NT_SUCCESS(st) && pbi.PebBaseAddress) {
            const uintptr_t peb = (uintptr_t)pbi.PebBaseAddress;
            KAPC_STATE apc{};
            BOOLEAN attached = FALSE;
            __try {
                KeStackAttachProcess((PRKPROCESS)target, &apc);
                attached = TRUE;

                const uintptr_t ldr  = *(uintptr_t*)(peb + 0x18);
                const uintptr_t head = ldr + 0x10;
                uintptr_t node = *(uintptr_t*)head;
                for (int i = 0; node && node != head && i < 64; ++i) {
                    const uintptr_t dllBase = *(uintptr_t*)(node + 0x30);
                    UNICODE_STRING* us = (UNICODE_STRING*)(node + 0x48);
                    if (us->Buffer && us->Length > 0 && us->Length <= 520) {
                        wchar_t buf[260];
                        SIZE_T n = us->Length < 512 ? us->Length : 512;
                        for (SIZE_T k = 0; k < n / 2; ++k)
                            buf[k] = us->Buffer[k];
                        SIZE_T wl = n / 2;
                        while (wl > 0 && buf[wl - 1] == 0)
                            --wl;
                        buf[wl] = 0;
                        if (NameIcmp(buf, L"GameAssembly.dll")) {
                            out->Base = dllBase;
                            __leave;
                        }
                    }
                    node = *(uintptr_t*)node;
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                // walk interrotto (nodo unlinkato/race): Base resta 0
            }
            if (attached)
                KeUnstackDetachProcess(&apc);
        }
        ZwClose(hProc);
    }

    ObDereferenceObject(target);
    return NT_SUCCESS(st) ? STATUS_SUCCESS : st;
}

// ---------------------------------------------------------------------------
// Dispatch
// ---------------------------------------------------------------------------
static NTSTATUS OnCreate(PDEVICE_OBJECT, PIRP irp)
{
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    irp->IoStatus.Status = STATUS_SUCCESS;
    return STATUS_SUCCESS;
}

static NTSTATUS OnClose(PDEVICE_OBJECT, PIRP irp)
{
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    irp->IoStatus.Status = STATUS_SUCCESS;
    return STATUS_SUCCESS;
}

static NTSTATUS OnDeviceControl(PDEVICE_OBJECT, PIRP irp)
{
    const PIO_STACK_LOCATION io = IoGetCurrentIrpStackLocation(irp);
    PUCHAR buf = (PUCHAR)irp->AssociatedIrp.SystemBuffer;
    NTSTATUS st = STATUS_INVALID_DEVICE_REQUEST;
    ULONG infoLen = 0;

    switch (io->Parameters.DeviceIoControl.IoControlCode) {
    case IOCTL_ROBRUN_READ:
        if (io->Parameters.DeviceIoControl.InputBufferLength >= sizeof(ROBRUN_READ_REQ) &&
            io->Parameters.DeviceIoControl.OutputBufferLength >= sizeof(ROBRUN_READ_OUT)) {
            st = DoRead((PROBRUN_READ_REQ)buf, (PROBRUN_READ_OUT)buf);
            infoLen = sizeof(ROBRUN_READ_OUT);
        } else {
            st = STATUS_INVALID_PARAMETER;
        }
        break;

    case IOCTL_ROBRUN_BASE:
        if (io->Parameters.DeviceIoControl.InputBufferLength >= sizeof(ROBRUN_BASE_REQ) &&
            io->Parameters.DeviceIoControl.OutputBufferLength >= sizeof(ROBRUN_BASE_OUT)) {
            st = DoBase((PROBRUN_BASE_REQ)buf, (PROBRUN_BASE_OUT)buf);
            infoLen = sizeof(ROBRUN_BASE_OUT);
        } else {
            st = STATUS_INVALID_PARAMETER;
        }
        break;

    default:
        break;
    }

    irp->IoStatus.Status = st;
    irp->IoStatus.Information =
        (st == STATUS_SUCCESS && io->Parameters.DeviceIoControl.OutputBufferLength >= infoLen)
            ? infoLen : 0;
    IoCompleteRequest(irp, IO_NO_INCREMENT);
    return st;
}

static VOID OnUnload(PDEVICE_OBJECT DevObj)
{
    UNICODE_STRING lnk;
    RtlInitUnicodeString(&lnk, ROBRUN_LNK_NAME);
    IoDeleteSymbolicLink(&lnk);
    IoDeleteDevice(DevObj);
}

extern "C" NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject,
                                PUNICODE_STRING /*RegistryPath*/)
{
    DriverObject->MajorFunction[IRP_MJ_CREATE]         = OnCreate;
    DriverObject->MajorFunction[IRP_MJ_CLOSE]          = OnClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = OnDeviceControl;
    DriverObject->DriverUnload = (PDRIVER_UNLOAD)OnUnload;

    // MmCopyVirtualMemory via nome (API privata, export ntoskrnl)
    UNICODE_STRING usMmCopy;
    RtlInitUnicodeString(&usMmCopy, L"MmCopyVirtualMemory");
    g_pMmCopyVM = reinterpret_cast<PFN_MM_COPY_VIRTUAL_MEMORY>(
        MmGetSystemRoutineAddress(&usMmCopy));
    if (!g_pMmCopyVM)
        return STATUS_FAILED_DRIVER_ENTRY;

    UNICODE_STRING dev, lnk;
    RtlInitUnicodeString(&dev, ROBRUN_DEV_NAME);
    RtlInitUnicodeString(&lnk, ROBRUN_LNK_NAME);

    PDEVICE_OBJECT devObj = NULL;
    NTSTATUS st = IoCreateDevice(DriverObject, 0, &dev,
                                 FILE_DEVICE_UNKNOWN, 0, FALSE, &devObj);
    if (!NT_SUCCESS(st))
        return st;

    st = IoCreateSymbolicLink(&lnk, &dev);
    if (!NT_SUCCESS(st)) {
        IoDeleteDevice(devObj);
        return st;
    }
    return STATUS_SUCCESS;
}
