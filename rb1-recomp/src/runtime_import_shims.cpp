// MinGW compatibility shims for ReXGlue Xbox import thunks.
// Generated from the imports emitted for the RB1 image.
struct PPCContext;
using rb1_uint8 = unsigned char;

extern "C" void __C_specific_handler(PPCContext&, rb1_uint8*);
extern "C" void __imp____C_specific_handler(PPCContext& ctx, rb1_uint8* base) { __C_specific_handler(ctx, base); }

extern "C" void _snprintf(PPCContext&, rb1_uint8*);
extern "C" void __imp___snprintf(PPCContext& ctx, rb1_uint8* base) { _snprintf(ctx, base); }

extern "C" void _vsnprintf(PPCContext&, rb1_uint8*);
extern "C" void __imp___vsnprintf(PPCContext& ctx, rb1_uint8* base) { _vsnprintf(ctx, base); }

extern "C" void DbgPrint(PPCContext&, rb1_uint8*);
extern "C" void __imp__DbgPrint(PPCContext& ctx, rb1_uint8* base) { DbgPrint(ctx, base); }

extern "C" void ExAllocatePoolTypeWithTag(PPCContext&, rb1_uint8*);
extern "C" void __imp__ExAllocatePoolTypeWithTag(PPCContext& ctx, rb1_uint8* base) { ExAllocatePoolTypeWithTag(ctx, base); }

extern "C" void ExCreateThread(PPCContext&, rb1_uint8*);
extern "C" void __imp__ExCreateThread(PPCContext& ctx, rb1_uint8* base) { ExCreateThread(ctx, base); }

extern "C" void ExFreePool(PPCContext&, rb1_uint8*);
extern "C" void __imp__ExFreePool(PPCContext& ctx, rb1_uint8* base) { ExFreePool(ctx, base); }

extern "C" void ExGetXConfigSetting(PPCContext&, rb1_uint8*);
extern "C" void __imp__ExGetXConfigSetting(PPCContext& ctx, rb1_uint8* base) { ExGetXConfigSetting(ctx, base); }

extern "C" void ExRegisterTitleTerminateNotification(PPCContext&, rb1_uint8*);
extern "C" void __imp__ExRegisterTitleTerminateNotification(PPCContext& ctx, rb1_uint8* base) { ExRegisterTitleTerminateNotification(ctx, base); }

extern "C" void ExTerminateThread(PPCContext&, rb1_uint8*);
extern "C" void __imp__ExTerminateThread(PPCContext& ctx, rb1_uint8* base) { ExTerminateThread(ctx, base); }

extern "C" void HalReturnToFirmware(PPCContext&, rb1_uint8*);
extern "C" void __imp__HalReturnToFirmware(PPCContext& ctx, rb1_uint8* base) { HalReturnToFirmware(ctx, base); }

extern "C" void IoCheckShareAccess(PPCContext&, rb1_uint8*);
extern "C" void __imp__IoCheckShareAccess(PPCContext& ctx, rb1_uint8* base) { IoCheckShareAccess(ctx, base); }

extern "C" void IoCompleteRequest(PPCContext&, rb1_uint8*);
extern "C" void __imp__IoCompleteRequest(PPCContext& ctx, rb1_uint8* base) { IoCompleteRequest(ctx, base); }

extern "C" void IoCreateDevice(PPCContext&, rb1_uint8*);
extern "C" void __imp__IoCreateDevice(PPCContext& ctx, rb1_uint8* base) { IoCreateDevice(ctx, base); }

extern "C" void IoDeleteDevice(PPCContext&, rb1_uint8*);
extern "C" void __imp__IoDeleteDevice(PPCContext& ctx, rb1_uint8* base) { IoDeleteDevice(ctx, base); }

extern "C" void IoDismountVolume(PPCContext&, rb1_uint8*);
extern "C" void __imp__IoDismountVolume(PPCContext& ctx, rb1_uint8* base) { IoDismountVolume(ctx, base); }

extern "C" void IoDismountVolumeByFileHandle(PPCContext&, rb1_uint8*);
extern "C" void __imp__IoDismountVolumeByFileHandle(PPCContext& ctx, rb1_uint8* base) { IoDismountVolumeByFileHandle(ctx, base); }

extern "C" void IoInvalidDeviceRequest(PPCContext&, rb1_uint8*);
extern "C" void __imp__IoInvalidDeviceRequest(PPCContext& ctx, rb1_uint8* base) { IoInvalidDeviceRequest(ctx, base); }

extern "C" void IoRemoveShareAccess(PPCContext&, rb1_uint8*);
extern "C" void __imp__IoRemoveShareAccess(PPCContext& ctx, rb1_uint8* base) { IoRemoveShareAccess(ctx, base); }

extern "C" void IoSetShareAccess(PPCContext&, rb1_uint8*);
extern "C" void __imp__IoSetShareAccess(PPCContext& ctx, rb1_uint8* base) { IoSetShareAccess(ctx, base); }

extern "C" void KeAcquireSpinLockAtRaisedIrql(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeAcquireSpinLockAtRaisedIrql(PPCContext& ctx, rb1_uint8* base) { KeAcquireSpinLockAtRaisedIrql(ctx, base); }

extern "C" void KeBugCheck(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeBugCheck(PPCContext& ctx, rb1_uint8* base) { KeBugCheck(ctx, base); }

extern "C" void KeBugCheckEx(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeBugCheckEx(PPCContext& ctx, rb1_uint8* base) { KeBugCheckEx(ctx, base); }

extern "C" void KeDelayExecutionThread(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeDelayExecutionThread(PPCContext& ctx, rb1_uint8* base) { KeDelayExecutionThread(ctx, base); }

extern "C" void KeEnterCriticalRegion(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeEnterCriticalRegion(PPCContext& ctx, rb1_uint8* base) { KeEnterCriticalRegion(ctx, base); }

extern "C" void KeGetCurrentProcessType(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeGetCurrentProcessType(PPCContext& ctx, rb1_uint8* base) { KeGetCurrentProcessType(ctx, base); }

extern "C" void KeLeaveCriticalRegion(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeLeaveCriticalRegion(PPCContext& ctx, rb1_uint8* base) { KeLeaveCriticalRegion(ctx, base); }

extern "C" void KeLockL2(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeLockL2(PPCContext& ctx, rb1_uint8* base) { KeLockL2(ctx, base); }

extern "C" void KeQueryBasePriorityThread(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeQueryBasePriorityThread(PPCContext& ctx, rb1_uint8* base) { KeQueryBasePriorityThread(ctx, base); }

extern "C" void KeQueryPerformanceFrequency(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeQueryPerformanceFrequency(PPCContext& ctx, rb1_uint8* base) { KeQueryPerformanceFrequency(ctx, base); }

extern "C" void KeQuerySystemTime(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeQuerySystemTime(PPCContext& ctx, rb1_uint8* base) { KeQuerySystemTime(ctx, base); }

extern "C" void KeReleaseSpinLockFromRaisedIrql(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeReleaseSpinLockFromRaisedIrql(PPCContext& ctx, rb1_uint8* base) { KeReleaseSpinLockFromRaisedIrql(ctx, base); }

extern "C" void KeResetEvent(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeResetEvent(PPCContext& ctx, rb1_uint8* base) { KeResetEvent(ctx, base); }

extern "C" void KeSetAffinityThread(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeSetAffinityThread(PPCContext& ctx, rb1_uint8* base) { KeSetAffinityThread(ctx, base); }

extern "C" void KeSetBasePriorityThread(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeSetBasePriorityThread(PPCContext& ctx, rb1_uint8* base) { KeSetBasePriorityThread(ctx, base); }

extern "C" void KeSetEvent(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeSetEvent(PPCContext& ctx, rb1_uint8* base) { KeSetEvent(ctx, base); }

extern "C" void KeTlsAlloc(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeTlsAlloc(PPCContext& ctx, rb1_uint8* base) { KeTlsAlloc(ctx, base); }

extern "C" void KeTlsFree(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeTlsFree(PPCContext& ctx, rb1_uint8* base) { KeTlsFree(ctx, base); }

extern "C" void KeTlsGetValue(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeTlsGetValue(PPCContext& ctx, rb1_uint8* base) { KeTlsGetValue(ctx, base); }

extern "C" void KeTlsSetValue(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeTlsSetValue(PPCContext& ctx, rb1_uint8* base) { KeTlsSetValue(ctx, base); }

extern "C" void KeUnlockL2(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeUnlockL2(PPCContext& ctx, rb1_uint8* base) { KeUnlockL2(ctx, base); }

extern "C" void KeWaitForMultipleObjects(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeWaitForMultipleObjects(PPCContext& ctx, rb1_uint8* base) { KeWaitForMultipleObjects(ctx, base); }

extern "C" void KeWaitForSingleObject(PPCContext&, rb1_uint8*);
extern "C" void __imp__KeWaitForSingleObject(PPCContext& ctx, rb1_uint8* base) { KeWaitForSingleObject(ctx, base); }

extern "C" void KfAcquireSpinLock(PPCContext&, rb1_uint8*);
extern "C" void __imp__KfAcquireSpinLock(PPCContext& ctx, rb1_uint8* base) { KfAcquireSpinLock(ctx, base); }

extern "C" void KfReleaseSpinLock(PPCContext&, rb1_uint8*);
extern "C" void __imp__KfReleaseSpinLock(PPCContext& ctx, rb1_uint8* base) { KfReleaseSpinLock(ctx, base); }

extern "C" void KiApcNormalRoutineNop(PPCContext&, rb1_uint8*);
extern "C" void __imp__KiApcNormalRoutineNop(PPCContext& ctx, rb1_uint8* base) { KiApcNormalRoutineNop(ctx, base); }

extern "C" void MmAllocatePhysicalMemoryEx(PPCContext&, rb1_uint8*);
extern "C" void __imp__MmAllocatePhysicalMemoryEx(PPCContext& ctx, rb1_uint8* base) { MmAllocatePhysicalMemoryEx(ctx, base); }

extern "C" void MmFreePhysicalMemory(PPCContext&, rb1_uint8*);
extern "C" void __imp__MmFreePhysicalMemory(PPCContext& ctx, rb1_uint8* base) { MmFreePhysicalMemory(ctx, base); }

extern "C" void MmGetPhysicalAddress(PPCContext&, rb1_uint8*);
extern "C" void __imp__MmGetPhysicalAddress(PPCContext& ctx, rb1_uint8* base) { MmGetPhysicalAddress(ctx, base); }

extern "C" void MmMapIoSpace(PPCContext&, rb1_uint8*);
extern "C" void __imp__MmMapIoSpace(PPCContext& ctx, rb1_uint8* base) { MmMapIoSpace(ctx, base); }

extern "C" void MmQueryAddressProtect(PPCContext&, rb1_uint8*);
extern "C" void __imp__MmQueryAddressProtect(PPCContext& ctx, rb1_uint8* base) { MmQueryAddressProtect(ctx, base); }

extern "C" void MmQueryStatistics(PPCContext&, rb1_uint8*);
extern "C" void __imp__MmQueryStatistics(PPCContext& ctx, rb1_uint8* base) { MmQueryStatistics(ctx, base); }

extern "C" void MmSetAddressProtect(PPCContext&, rb1_uint8*);
extern "C" void __imp__MmSetAddressProtect(PPCContext& ctx, rb1_uint8* base) { MmSetAddressProtect(ctx, base); }

extern "C" void NetDll___WSAFDIsSet(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll___WSAFDIsSet(PPCContext& ctx, rb1_uint8* base) { NetDll___WSAFDIsSet(ctx, base); }

extern "C" void NetDll_bind(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_bind(PPCContext& ctx, rb1_uint8* base) { NetDll_bind(ctx, base); }

extern "C" void NetDll_closesocket(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_closesocket(PPCContext& ctx, rb1_uint8* base) { NetDll_closesocket(ctx, base); }

extern "C" void NetDll_ioctlsocket(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_ioctlsocket(PPCContext& ctx, rb1_uint8* base) { NetDll_ioctlsocket(ctx, base); }

extern "C" void NetDll_recvfrom(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_recvfrom(PPCContext& ctx, rb1_uint8* base) { NetDll_recvfrom(ctx, base); }

extern "C" void NetDll_select(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_select(PPCContext& ctx, rb1_uint8* base) { NetDll_select(ctx, base); }

extern "C" void NetDll_sendto(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_sendto(PPCContext& ctx, rb1_uint8* base) { NetDll_sendto(ctx, base); }

extern "C" void NetDll_setsockopt(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_setsockopt(PPCContext& ctx, rb1_uint8* base) { NetDll_setsockopt(ctx, base); }

extern "C" void NetDll_socket(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_socket(PPCContext& ctx, rb1_uint8* base) { NetDll_socket(ctx, base); }

extern "C" void NetDll_WSACleanup(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_WSACleanup(PPCContext& ctx, rb1_uint8* base) { NetDll_WSACleanup(ctx, base); }

extern "C" void NetDll_WSAGetLastError(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_WSAGetLastError(PPCContext& ctx, rb1_uint8* base) { NetDll_WSAGetLastError(ctx, base); }

extern "C" void NetDll_WSAGetOverlappedResult(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_WSAGetOverlappedResult(PPCContext& ctx, rb1_uint8* base) { NetDll_WSAGetOverlappedResult(ctx, base); }

extern "C" void NetDll_WSARecvFrom(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_WSARecvFrom(PPCContext& ctx, rb1_uint8* base) { NetDll_WSARecvFrom(ctx, base); }

extern "C" void NetDll_WSASendTo(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_WSASendTo(PPCContext& ctx, rb1_uint8* base) { NetDll_WSASendTo(ctx, base); }

extern "C" void NetDll_WSAStartup(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_WSAStartup(PPCContext& ctx, rb1_uint8* base) { NetDll_WSAStartup(ctx, base); }

extern "C" void NetDll_XNetCleanup(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetCleanup(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetCleanup(ctx, base); }

extern "C" void NetDll_XNetConnect(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetConnect(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetConnect(ctx, base); }

extern "C" void NetDll_XNetGetConnectStatus(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetGetConnectStatus(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetGetConnectStatus(ctx, base); }

extern "C" void NetDll_XNetGetEthernetLinkStatus(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetGetEthernetLinkStatus(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetGetEthernetLinkStatus(ctx, base); }

extern "C" void NetDll_XNetGetOpt(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetGetOpt(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetGetOpt(ctx, base); }

extern "C" void NetDll_XNetGetTitleXnAddr(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetGetTitleXnAddr(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetGetTitleXnAddr(ctx, base); }

extern "C" void NetDll_XNetInAddrToXnAddr(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetInAddrToXnAddr(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetInAddrToXnAddr(ctx, base); }

extern "C" void NetDll_XNetQosListen(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetQosListen(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetQosListen(ctx, base); }

extern "C" void NetDll_XNetQosLookup(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetQosLookup(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetQosLookup(ctx, base); }

extern "C" void NetDll_XNetQosRelease(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetQosRelease(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetQosRelease(ctx, base); }

extern "C" void NetDll_XNetQosServiceLookup(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetQosServiceLookup(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetQosServiceLookup(ctx, base); }

extern "C" void NetDll_XNetRandom(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetRandom(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetRandom(ctx, base); }

extern "C" void NetDll_XNetRegisterKey(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetRegisterKey(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetRegisterKey(ctx, base); }

extern "C" void NetDll_XNetReplaceKey(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetReplaceKey(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetReplaceKey(ctx, base); }

extern "C" void NetDll_XNetStartup(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetStartup(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetStartup(ctx, base); }

extern "C" void NetDll_XNetUnregisterInAddr(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetUnregisterInAddr(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetUnregisterInAddr(ctx, base); }

extern "C" void NetDll_XNetXnAddrToInAddr(PPCContext&, rb1_uint8*);
extern "C" void __imp__NetDll_XNetXnAddrToInAddr(PPCContext& ctx, rb1_uint8* base) { NetDll_XNetXnAddrToInAddr(ctx, base); }

extern "C" void NtAllocateVirtualMemory(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtAllocateVirtualMemory(PPCContext& ctx, rb1_uint8* base) { NtAllocateVirtualMemory(ctx, base); }

extern "C" void NtCancelTimer(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtCancelTimer(PPCContext& ctx, rb1_uint8* base) { NtCancelTimer(ctx, base); }

extern "C" void NtClearEvent(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtClearEvent(PPCContext& ctx, rb1_uint8* base) { NtClearEvent(ctx, base); }

extern "C" void NtClose(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtClose(PPCContext& ctx, rb1_uint8* base) { NtClose(ctx, base); }

extern "C" void NtCreateEvent(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtCreateEvent(PPCContext& ctx, rb1_uint8* base) { NtCreateEvent(ctx, base); }

extern "C" void NtCreateFile(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtCreateFile(PPCContext& ctx, rb1_uint8* base) { NtCreateFile(ctx, base); }

extern "C" void NtCreateSemaphore(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtCreateSemaphore(PPCContext& ctx, rb1_uint8* base) { NtCreateSemaphore(ctx, base); }

extern "C" void NtCreateTimer(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtCreateTimer(PPCContext& ctx, rb1_uint8* base) { NtCreateTimer(ctx, base); }

extern "C" void NtDeviceIoControlFile(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtDeviceIoControlFile(PPCContext& ctx, rb1_uint8* base) { NtDeviceIoControlFile(ctx, base); }

extern "C" void NtDuplicateObject(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtDuplicateObject(PPCContext& ctx, rb1_uint8* base) { NtDuplicateObject(ctx, base); }

extern "C" void NtFlushBuffersFile(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtFlushBuffersFile(PPCContext& ctx, rb1_uint8* base) { NtFlushBuffersFile(ctx, base); }

extern "C" void NtFreeVirtualMemory(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtFreeVirtualMemory(PPCContext& ctx, rb1_uint8* base) { NtFreeVirtualMemory(ctx, base); }

extern "C" void NtOpenFile(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtOpenFile(PPCContext& ctx, rb1_uint8* base) { NtOpenFile(ctx, base); }

extern "C" void NtQueryDirectoryFile(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtQueryDirectoryFile(PPCContext& ctx, rb1_uint8* base) { NtQueryDirectoryFile(ctx, base); }

extern "C" void NtQueryFullAttributesFile(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtQueryFullAttributesFile(PPCContext& ctx, rb1_uint8* base) { NtQueryFullAttributesFile(ctx, base); }

extern "C" void NtQueryInformationFile(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtQueryInformationFile(PPCContext& ctx, rb1_uint8* base) { NtQueryInformationFile(ctx, base); }

extern "C" void NtQueryVirtualMemory(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtQueryVirtualMemory(PPCContext& ctx, rb1_uint8* base) { NtQueryVirtualMemory(ctx, base); }

extern "C" void NtQueryVolumeInformationFile(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtQueryVolumeInformationFile(PPCContext& ctx, rb1_uint8* base) { NtQueryVolumeInformationFile(ctx, base); }

extern "C" void NtReadFile(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtReadFile(PPCContext& ctx, rb1_uint8* base) { NtReadFile(ctx, base); }

extern "C" void NtReadFileScatter(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtReadFileScatter(PPCContext& ctx, rb1_uint8* base) { NtReadFileScatter(ctx, base); }

extern "C" void NtReleaseSemaphore(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtReleaseSemaphore(PPCContext& ctx, rb1_uint8* base) { NtReleaseSemaphore(ctx, base); }

extern "C" void NtResumeThread(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtResumeThread(PPCContext& ctx, rb1_uint8* base) { NtResumeThread(ctx, base); }

extern "C" void NtSetEvent(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtSetEvent(PPCContext& ctx, rb1_uint8* base) { NtSetEvent(ctx, base); }

extern "C" void NtSetInformationFile(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtSetInformationFile(PPCContext& ctx, rb1_uint8* base) { NtSetInformationFile(ctx, base); }

extern "C" void NtSetTimerEx(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtSetTimerEx(PPCContext& ctx, rb1_uint8* base) { NtSetTimerEx(ctx, base); }

extern "C" void NtSuspendThread(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtSuspendThread(PPCContext& ctx, rb1_uint8* base) { NtSuspendThread(ctx, base); }

extern "C" void NtWaitForSingleObjectEx(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtWaitForSingleObjectEx(PPCContext& ctx, rb1_uint8* base) { NtWaitForSingleObjectEx(ctx, base); }

extern "C" void NtWriteFile(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtWriteFile(PPCContext& ctx, rb1_uint8* base) { NtWriteFile(ctx, base); }

extern "C" void NtYieldExecution(PPCContext&, rb1_uint8*);
extern "C" void __imp__NtYieldExecution(PPCContext& ctx, rb1_uint8* base) { NtYieldExecution(ctx, base); }

extern "C" void ObCreateSymbolicLink(PPCContext&, rb1_uint8*);
extern "C" void __imp__ObCreateSymbolicLink(PPCContext& ctx, rb1_uint8* base) { ObCreateSymbolicLink(ctx, base); }

extern "C" void ObDeleteSymbolicLink(PPCContext&, rb1_uint8*);
extern "C" void __imp__ObDeleteSymbolicLink(PPCContext& ctx, rb1_uint8* base) { ObDeleteSymbolicLink(ctx, base); }

extern "C" void ObDereferenceObject(PPCContext&, rb1_uint8*);
extern "C" void __imp__ObDereferenceObject(PPCContext& ctx, rb1_uint8* base) { ObDereferenceObject(ctx, base); }

extern "C" void ObIsTitleObject(PPCContext&, rb1_uint8*);
extern "C" void __imp__ObIsTitleObject(PPCContext& ctx, rb1_uint8* base) { ObIsTitleObject(ctx, base); }

extern "C" void ObReferenceObject(PPCContext&, rb1_uint8*);
extern "C" void __imp__ObReferenceObject(PPCContext& ctx, rb1_uint8* base) { ObReferenceObject(ctx, base); }

extern "C" void ObReferenceObjectByHandle(PPCContext&, rb1_uint8*);
extern "C" void __imp__ObReferenceObjectByHandle(PPCContext& ctx, rb1_uint8* base) { ObReferenceObjectByHandle(ctx, base); }

extern "C" void RtlCompareMemoryUlong(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlCompareMemoryUlong(PPCContext& ctx, rb1_uint8* base) { RtlCompareMemoryUlong(ctx, base); }

extern "C" void RtlCompareStringN(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlCompareStringN(PPCContext& ctx, rb1_uint8* base) { RtlCompareStringN(ctx, base); }

extern "C" void RtlEnterCriticalSection(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlEnterCriticalSection(PPCContext& ctx, rb1_uint8* base) { RtlEnterCriticalSection(ctx, base); }

extern "C" void RtlFillMemoryUlong(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlFillMemoryUlong(PPCContext& ctx, rb1_uint8* base) { RtlFillMemoryUlong(ctx, base); }

extern "C" void RtlImageXexHeaderField(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlImageXexHeaderField(PPCContext& ctx, rb1_uint8* base) { RtlImageXexHeaderField(ctx, base); }

extern "C" void RtlInitAnsiString(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlInitAnsiString(PPCContext& ctx, rb1_uint8* base) { RtlInitAnsiString(ctx, base); }

extern "C" void RtlInitializeCriticalSection(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlInitializeCriticalSection(PPCContext& ctx, rb1_uint8* base) { RtlInitializeCriticalSection(ctx, base); }

extern "C" void RtlInitializeCriticalSectionAndSpinCount(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlInitializeCriticalSectionAndSpinCount(PPCContext& ctx, rb1_uint8* base) { RtlInitializeCriticalSectionAndSpinCount(ctx, base); }

extern "C" void RtlLeaveCriticalSection(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlLeaveCriticalSection(PPCContext& ctx, rb1_uint8* base) { RtlLeaveCriticalSection(ctx, base); }

extern "C" void RtlMultiByteToUnicodeN(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlMultiByteToUnicodeN(PPCContext& ctx, rb1_uint8* base) { RtlMultiByteToUnicodeN(ctx, base); }

extern "C" void RtlNtStatusToDosError(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlNtStatusToDosError(PPCContext& ctx, rb1_uint8* base) { RtlNtStatusToDosError(ctx, base); }

extern "C" void RtlRaiseException(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlRaiseException(PPCContext& ctx, rb1_uint8* base) { RtlRaiseException(ctx, base); }

extern "C" void RtlTimeFieldsToTime(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlTimeFieldsToTime(PPCContext& ctx, rb1_uint8* base) { RtlTimeFieldsToTime(ctx, base); }

extern "C" void RtlTimeToTimeFields(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlTimeToTimeFields(PPCContext& ctx, rb1_uint8* base) { RtlTimeToTimeFields(ctx, base); }

extern "C" void RtlTryEnterCriticalSection(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlTryEnterCriticalSection(PPCContext& ctx, rb1_uint8* base) { RtlTryEnterCriticalSection(ctx, base); }

extern "C" void RtlUnicodeToMultiByteN(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlUnicodeToMultiByteN(PPCContext& ctx, rb1_uint8* base) { RtlUnicodeToMultiByteN(ctx, base); }

extern "C" void RtlUnwind(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlUnwind(PPCContext& ctx, rb1_uint8* base) { RtlUnwind(ctx, base); }

extern "C" void RtlUpcaseUnicodeChar(PPCContext&, rb1_uint8*);
extern "C" void __imp__RtlUpcaseUnicodeChar(PPCContext& ctx, rb1_uint8* base) { RtlUpcaseUnicodeChar(ctx, base); }

extern "C" void sprintf(PPCContext&, rb1_uint8*);
extern "C" void __imp__sprintf(PPCContext& ctx, rb1_uint8* base) { sprintf(ctx, base); }

extern "C" void StfsControlDevice(PPCContext&, rb1_uint8*);
extern "C" void __imp__StfsControlDevice(PPCContext& ctx, rb1_uint8* base) { StfsControlDevice(ctx, base); }

extern "C" void StfsCreateDevice(PPCContext&, rb1_uint8*);
extern "C" void __imp__StfsCreateDevice(PPCContext& ctx, rb1_uint8* base) { StfsCreateDevice(ctx, base); }

extern "C" void VdCallGraphicsNotificationRoutines(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdCallGraphicsNotificationRoutines(PPCContext& ctx, rb1_uint8* base) { VdCallGraphicsNotificationRoutines(ctx, base); }

extern "C" void VdEnableDisableClockGating(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdEnableDisableClockGating(PPCContext& ctx, rb1_uint8* base) { VdEnableDisableClockGating(ctx, base); }

extern "C" void VdEnableRingBufferRPtrWriteBack(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdEnableRingBufferRPtrWriteBack(PPCContext& ctx, rb1_uint8* base) { VdEnableRingBufferRPtrWriteBack(ctx, base); }

extern "C" void VdGetCurrentDisplayGamma(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdGetCurrentDisplayGamma(PPCContext& ctx, rb1_uint8* base) { VdGetCurrentDisplayGamma(ctx, base); }

extern "C" void VdGetCurrentDisplayInformation(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdGetCurrentDisplayInformation(PPCContext& ctx, rb1_uint8* base) { VdGetCurrentDisplayInformation(ctx, base); }

extern "C" void VdGetSystemCommandBuffer(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdGetSystemCommandBuffer(PPCContext& ctx, rb1_uint8* base) { VdGetSystemCommandBuffer(ctx, base); }

extern "C" void VdInitializeEngines(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdInitializeEngines(PPCContext& ctx, rb1_uint8* base) { VdInitializeEngines(ctx, base); }

extern "C" void VdInitializeRingBuffer(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdInitializeRingBuffer(PPCContext& ctx, rb1_uint8* base) { VdInitializeRingBuffer(ctx, base); }

extern "C" void VdInitializeScalerCommandBuffer(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdInitializeScalerCommandBuffer(PPCContext& ctx, rb1_uint8* base) { VdInitializeScalerCommandBuffer(ctx, base); }

extern "C" void VdIsHSIOTrainingSucceeded(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdIsHSIOTrainingSucceeded(PPCContext& ctx, rb1_uint8* base) { VdIsHSIOTrainingSucceeded(ctx, base); }

extern "C" void VdPersistDisplay(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdPersistDisplay(PPCContext& ctx, rb1_uint8* base) { VdPersistDisplay(ctx, base); }

extern "C" void VdQueryVideoFlags(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdQueryVideoFlags(PPCContext& ctx, rb1_uint8* base) { VdQueryVideoFlags(ctx, base); }

extern "C" void VdQueryVideoMode(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdQueryVideoMode(PPCContext& ctx, rb1_uint8* base) { VdQueryVideoMode(ctx, base); }

extern "C" void VdRetrainEDRAM(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdRetrainEDRAM(PPCContext& ctx, rb1_uint8* base) { VdRetrainEDRAM(ctx, base); }

extern "C" void VdRetrainEDRAMWorker(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdRetrainEDRAMWorker(PPCContext& ctx, rb1_uint8* base) { VdRetrainEDRAMWorker(ctx, base); }

extern "C" void VdSetDisplayMode(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdSetDisplayMode(PPCContext& ctx, rb1_uint8* base) { VdSetDisplayMode(ctx, base); }

extern "C" void VdSetGraphicsInterruptCallback(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdSetGraphicsInterruptCallback(PPCContext& ctx, rb1_uint8* base) { VdSetGraphicsInterruptCallback(ctx, base); }

extern "C" void VdSetSystemCommandBufferGpuIdentifierAddress(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdSetSystemCommandBufferGpuIdentifierAddress(PPCContext& ctx, rb1_uint8* base) { VdSetSystemCommandBufferGpuIdentifierAddress(ctx, base); }

extern "C" void VdShutdownEngines(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdShutdownEngines(PPCContext& ctx, rb1_uint8* base) { VdShutdownEngines(ctx, base); }

extern "C" void VdSwap(PPCContext&, rb1_uint8*);
extern "C" void __imp__VdSwap(PPCContext& ctx, rb1_uint8* base) { VdSwap(ctx, base); }

extern "C" void XamAlloc(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamAlloc(PPCContext& ctx, rb1_uint8* base) { XamAlloc(ctx, base); }

extern "C" void XamContentClose(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamContentClose(PPCContext& ctx, rb1_uint8* base) { XamContentClose(ctx, base); }

extern "C" void XamContentCreateEnumerator(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamContentCreateEnumerator(PPCContext& ctx, rb1_uint8* base) { XamContentCreateEnumerator(ctx, base); }

extern "C" void XamContentCreateEx(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamContentCreateEx(PPCContext& ctx, rb1_uint8* base) { XamContentCreateEx(ctx, base); }

extern "C" void XamContentGetDeviceData(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamContentGetDeviceData(PPCContext& ctx, rb1_uint8* base) { XamContentGetDeviceData(ctx, base); }

extern "C" void XamContentGetLicenseMask(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamContentGetLicenseMask(PPCContext& ctx, rb1_uint8* base) { XamContentGetLicenseMask(ctx, base); }

extern "C" void XamContentSetThumbnail(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamContentSetThumbnail(PPCContext& ctx, rb1_uint8* base) { XamContentSetThumbnail(ctx, base); }

extern "C" void XamEnumerate(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamEnumerate(PPCContext& ctx, rb1_uint8* base) { XamEnumerate(ctx, base); }

extern "C" void XamFree(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamFree(PPCContext& ctx, rb1_uint8* base) { XamFree(ctx, base); }

extern "C" void XamGetExecutionId(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamGetExecutionId(PPCContext& ctx, rb1_uint8* base) { XamGetExecutionId(ctx, base); }

extern "C" void XamGetSystemVersion(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamGetSystemVersion(PPCContext& ctx, rb1_uint8* base) { XamGetSystemVersion(ctx, base); }

extern "C" void XamInputGetCapabilities(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamInputGetCapabilities(PPCContext& ctx, rb1_uint8* base) { XamInputGetCapabilities(ctx, base); }

extern "C" void XamInputGetState(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamInputGetState(PPCContext& ctx, rb1_uint8* base) { XamInputGetState(ctx, base); }

extern "C" void XamInputSetState(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamInputSetState(PPCContext& ctx, rb1_uint8* base) { XamInputSetState(ctx, base); }

extern "C" void XamLoaderTerminateTitle(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamLoaderTerminateTitle(PPCContext& ctx, rb1_uint8* base) { XamLoaderTerminateTitle(ctx, base); }

extern "C" void XamNotifyCreateListener(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamNotifyCreateListener(PPCContext& ctx, rb1_uint8* base) { XamNotifyCreateListener(ctx, base); }

extern "C" void XamSessionCreateHandle(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamSessionCreateHandle(PPCContext& ctx, rb1_uint8* base) { XamSessionCreateHandle(ctx, base); }

extern "C" void XamSessionRefObjByHandle(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamSessionRefObjByHandle(PPCContext& ctx, rb1_uint8* base) { XamSessionRefObjByHandle(ctx, base); }

extern "C" void XamShowDeviceSelectorUI(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamShowDeviceSelectorUI(PPCContext& ctx, rb1_uint8* base) { XamShowDeviceSelectorUI(ctx, base); }

extern "C" void XamShowGameInviteUI(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamShowGameInviteUI(PPCContext& ctx, rb1_uint8* base) { XamShowGameInviteUI(ctx, base); }

extern "C" void XamShowGamerCardUIForXUID(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamShowGamerCardUIForXUID(PPCContext& ctx, rb1_uint8* base) { XamShowGamerCardUIForXUID(ctx, base); }

extern "C" void XamShowMessageBoxUIEx(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamShowMessageBoxUIEx(PPCContext& ctx, rb1_uint8* base) { XamShowMessageBoxUIEx(ctx, base); }

extern "C" void XamShowSigninUI(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamShowSigninUI(PPCContext& ctx, rb1_uint8* base) { XamShowSigninUI(ctx, base); }

extern "C" void XamTaskCloseHandle(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamTaskCloseHandle(PPCContext& ctx, rb1_uint8* base) { XamTaskCloseHandle(ctx, base); }

extern "C" void XamTaskSchedule(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamTaskSchedule(PPCContext& ctx, rb1_uint8* base) { XamTaskSchedule(ctx, base); }

extern "C" void XamTaskShouldExit(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamTaskShouldExit(PPCContext& ctx, rb1_uint8* base) { XamTaskShouldExit(ctx, base); }

extern "C" void XamUserAreUsersFriends(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamUserAreUsersFriends(PPCContext& ctx, rb1_uint8* base) { XamUserAreUsersFriends(ctx, base); }

extern "C" void XamUserCheckPrivilege(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamUserCheckPrivilege(PPCContext& ctx, rb1_uint8* base) { XamUserCheckPrivilege(ctx, base); }

extern "C" void XamUserCreateAchievementEnumerator(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamUserCreateAchievementEnumerator(PPCContext& ctx, rb1_uint8* base) { XamUserCreateAchievementEnumerator(ctx, base); }

extern "C" void XamUserCreateStatsEnumerator(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamUserCreateStatsEnumerator(PPCContext& ctx, rb1_uint8* base) { XamUserCreateStatsEnumerator(ctx, base); }

extern "C" void XamUserGetName(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamUserGetName(PPCContext& ctx, rb1_uint8* base) { XamUserGetName(ctx, base); }

extern "C" void XamUserGetSigninInfo(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamUserGetSigninInfo(PPCContext& ctx, rb1_uint8* base) { XamUserGetSigninInfo(ctx, base); }

extern "C" void XamUserGetSigninState(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamUserGetSigninState(PPCContext& ctx, rb1_uint8* base) { XamUserGetSigninState(ctx, base); }

extern "C" void XamUserGetXUID(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamUserGetXUID(PPCContext& ctx, rb1_uint8* base) { XamUserGetXUID(ctx, base); }

extern "C" void XamUserReadProfileSettings(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamUserReadProfileSettings(PPCContext& ctx, rb1_uint8* base) { XamUserReadProfileSettings(ctx, base); }

extern "C" void XamVoiceClose(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamVoiceClose(PPCContext& ctx, rb1_uint8* base) { XamVoiceClose(ctx, base); }

extern "C" void XamVoiceCreate(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamVoiceCreate(PPCContext& ctx, rb1_uint8* base) { XamVoiceCreate(ctx, base); }

extern "C" void XamVoiceHeadsetPresent(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamVoiceHeadsetPresent(PPCContext& ctx, rb1_uint8* base) { XamVoiceHeadsetPresent(ctx, base); }

extern "C" void XamVoiceSubmitPacket(PPCContext&, rb1_uint8*);
extern "C" void __imp__XamVoiceSubmitPacket(PPCContext& ctx, rb1_uint8* base) { XamVoiceSubmitPacket(ctx, base); }

extern "C" void XAudioGetSpeakerConfig(PPCContext&, rb1_uint8*);
extern "C" void __imp__XAudioGetSpeakerConfig(PPCContext& ctx, rb1_uint8* base) { XAudioGetSpeakerConfig(ctx, base); }

extern "C" void XAudioGetVoiceCategoryVolume(PPCContext&, rb1_uint8*);
extern "C" void __imp__XAudioGetVoiceCategoryVolume(PPCContext& ctx, rb1_uint8* base) { XAudioGetVoiceCategoryVolume(ctx, base); }

extern "C" void XAudioRegisterRenderDriverClient(PPCContext&, rb1_uint8*);
extern "C" void __imp__XAudioRegisterRenderDriverClient(PPCContext& ctx, rb1_uint8* base) { XAudioRegisterRenderDriverClient(ctx, base); }

extern "C" void XAudioSubmitRenderDriverFrame(PPCContext&, rb1_uint8*);
extern "C" void __imp__XAudioSubmitRenderDriverFrame(PPCContext& ctx, rb1_uint8* base) { XAudioSubmitRenderDriverFrame(ctx, base); }

extern "C" void XAudioUnregisterRenderDriverClient(PPCContext&, rb1_uint8*);
extern "C" void __imp__XAudioUnregisterRenderDriverClient(PPCContext& ctx, rb1_uint8* base) { XAudioUnregisterRenderDriverClient(ctx, base); }

extern "C" void XeCryptSha(PPCContext&, rb1_uint8*);
extern "C" void __imp__XeCryptSha(PPCContext& ctx, rb1_uint8* base) { XeCryptSha(ctx, base); }

extern "C" void XeKeysConsolePrivateKeySign(PPCContext&, rb1_uint8*);
extern "C" void __imp__XeKeysConsolePrivateKeySign(PPCContext& ctx, rb1_uint8* base) { XeKeysConsolePrivateKeySign(ctx, base); }

extern "C" void XeKeysConsoleSignatureVerification(PPCContext&, rb1_uint8*);
extern "C" void __imp__XeKeysConsoleSignatureVerification(PPCContext& ctx, rb1_uint8* base) { XeKeysConsoleSignatureVerification(ctx, base); }

extern "C" void XexCheckExecutablePrivilege(PPCContext&, rb1_uint8*);
extern "C" void __imp__XexCheckExecutablePrivilege(PPCContext& ctx, rb1_uint8* base) { XexCheckExecutablePrivilege(ctx, base); }

extern "C" void XexGetModuleHandle(PPCContext&, rb1_uint8*);
extern "C" void __imp__XexGetModuleHandle(PPCContext& ctx, rb1_uint8* base) { XexGetModuleHandle(ctx, base); }

extern "C" void XexGetProcedureAddress(PPCContext&, rb1_uint8*);
extern "C" void __imp__XexGetProcedureAddress(PPCContext& ctx, rb1_uint8* base) { XexGetProcedureAddress(ctx, base); }

extern "C" void XexLoadImage(PPCContext&, rb1_uint8*);
extern "C" void __imp__XexLoadImage(PPCContext& ctx, rb1_uint8* base) { XexLoadImage(ctx, base); }

extern "C" void XexLoadImageHeaders(PPCContext&, rb1_uint8*);
extern "C" void __imp__XexLoadImageHeaders(PPCContext& ctx, rb1_uint8* base) { XexLoadImageHeaders(ctx, base); }

extern "C" void XexUnloadImage(PPCContext&, rb1_uint8*);
extern "C" void __imp__XexUnloadImage(PPCContext& ctx, rb1_uint8* base) { XexUnloadImage(ctx, base); }

extern "C" void XGetAVPack(PPCContext&, rb1_uint8*);
extern "C" void __imp__XGetAVPack(PPCContext& ctx, rb1_uint8* base) { XGetAVPack(ctx, base); }

extern "C" void XGetGameRegion(PPCContext&, rb1_uint8*);
extern "C" void __imp__XGetGameRegion(PPCContext& ctx, rb1_uint8* base) { XGetGameRegion(ctx, base); }

extern "C" void XGetLanguage(PPCContext&, rb1_uint8*);
extern "C" void __imp__XGetLanguage(PPCContext& ctx, rb1_uint8* base) { XGetLanguage(ctx, base); }

extern "C" void XGetVideoMode(PPCContext&, rb1_uint8*);
extern "C" void __imp__XGetVideoMode(PPCContext& ctx, rb1_uint8* base) { XGetVideoMode(ctx, base); }

extern "C" void XMACreateContext(PPCContext&, rb1_uint8*);
extern "C" void __imp__XMACreateContext(PPCContext& ctx, rb1_uint8* base) { XMACreateContext(ctx, base); }

extern "C" void XMAReleaseContext(PPCContext&, rb1_uint8*);
extern "C" void __imp__XMAReleaseContext(PPCContext& ctx, rb1_uint8* base) { XMAReleaseContext(ctx, base); }

extern "C" void XMsgCancelIORequest(PPCContext&, rb1_uint8*);
extern "C" void __imp__XMsgCancelIORequest(PPCContext& ctx, rb1_uint8* base) { XMsgCancelIORequest(ctx, base); }

extern "C" void XMsgInProcessCall(PPCContext&, rb1_uint8*);
extern "C" void __imp__XMsgInProcessCall(PPCContext& ctx, rb1_uint8* base) { XMsgInProcessCall(ctx, base); }

extern "C" void XMsgStartIORequest(PPCContext&, rb1_uint8*);
extern "C" void __imp__XMsgStartIORequest(PPCContext& ctx, rb1_uint8* base) { XMsgStartIORequest(ctx, base); }

extern "C" void XNotifyGetNext(PPCContext&, rb1_uint8*);
extern "C" void __imp__XNotifyGetNext(PPCContext& ctx, rb1_uint8* base) { XNotifyGetNext(ctx, base); }

extern "C" void XNotifyPositionUI(PPCContext&, rb1_uint8*);
extern "C" void __imp__XNotifyPositionUI(PPCContext& ctx, rb1_uint8* base) { XNotifyPositionUI(ctx, base); }

