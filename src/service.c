#include "recovered.h"
#include <stdlib.h>

DOT11EXT_APIS *RecoveredFrameworkApis;
CRITICAL_SECTION RecoveredServiceLock;
LIST_ENTRY RecoveredAdapterList;
LONG RecoveredServiceRunning;
LONG RecoveredWorkerCount;
DWORD RecoveredLogLevel;
FILE *RecoveredTraceFile;
HANDLE RecoveredWlanHandle;

void
RecoveredResetAdapterList_100020ac(void)
{
    EnterCriticalSection(&RecoveredServiceLock);
    RecoveredAdapterList.Flink = &RecoveredAdapterList;
    RecoveredAdapterList.Blink = &RecoveredAdapterList;
    LeaveCriticalSection(&RecoveredServiceLock);
}

/*++

Routine Description:

    Stop accepting work, wait for workers, reset the adapter list and release the framework API
    copy.

Arguments:

    None.

Return Value:

    None.

--*/

void WINAPI
RecoveredDeinitService_10007f1c(void)
{
    EnterCriticalSection(&RecoveredServiceLock);
    RecoveredServiceRunning = 0;
    LeaveCriticalSection(&RecoveredServiceLock);
    for (;;)
    {
        LONG Workers;
        EnterCriticalSection(&RecoveredServiceLock);
        Workers = RecoveredWorkerCount;
        LeaveCriticalSection(&RecoveredServiceLock);
        if (!Workers)
        {
            break;
        }
        Sleep(100);
    }
    RecoveredResetAdapterList_100020ac();
    free(RecoveredFrameworkApis);
    RecoveredFrameworkApis = NULL;
}

/*++

Routine Description:

    Initialize process state and the trace file on attach; release process resources on detach.

Arguments:

    Instance, Reason and Reserved are supplied by the loader.

Return Value:

    TRUE on normal completion, or the file-open error cast to BOOL.

--*/

BOOL WINAPI
RecoveredDllMain_10008344(HINSTANCE Instance,
                          DWORD Reason,
                          LPVOID Reserved)
{
    HKEY Key;
    DWORD Type, Value, Size = sizeof(Value);
    errno_t Error;

    UNREFERENCED_PARAMETER(Instance);
    UNREFERENCED_PARAMETER(Reserved);
    if (Reason == DLL_PROCESS_ATTACH)
    {
        InitializeCriticalSection(&RecoveredServiceLock);
        RecoveredWorkerCount = 0;
        RecoveredServiceRunning = 1;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\QUALCOMM\\NAN", 0, KEY_READ, &Key) ==
                ERROR_SUCCESS &&
            RegQueryValueExW(Key, L"NanLogEnable", NULL, &Type, (LPBYTE)&Value, &Size) ==
                ERROR_SUCCESS &&
            Value == 1)
        {
            RecoveredLogLevel = 3;
        }
        Error = fopen_s(&RecoveredTraceFile, "IhvNaN.txt", "w+");
        if (Error)
        {
            return (BOOL)Error;
        }
    }
    else if (Reason == DLL_PROCESS_DETACH)
    {
        DeleteCriticalSection(&RecoveredServiceLock);
        if (RecoveredWlanHandle)
        {
            CloseHandle(RecoveredWlanHandle);
            RecoveredWlanHandle = NULL;
        }
        if (RecoveredTraceFile)
        {
            fflush(RecoveredTraceFile);
            fclose(RecoveredTraceFile);
        }
    }
    return TRUE;
}

/*++

Routine Description:

    Copy the framework API table and populate the recovered callback table.

Arguments:

    Version selects the supported API version; Apis and Handlers provide the input and output
    tables; Reserved is unused.

Return Value:

    A Windows error code.

--*/

DWORD WINAPI
RecoveredInitService_10007f7c(DWORD Version,
                              PDOT11EXT_APIS Apis,
                              LPVOID Reserved,
                              PDOT11EXT_IHV_HANDLERS Handlers)
{
    DWORD Status = ERROR_SUCCESS;
    UNREFERENCED_PARAMETER(Reserved);
    if (Version != 0 || !Apis || !Handlers)
    {
        return ERROR_INVALID_PARAMETER;
    }
    EnterCriticalSection(&RecoveredServiceLock);
    RecoveredResetAdapterList_100020ac();
    RecoveredFrameworkApis = (DOT11EXT_APIS *)calloc(1, sizeof(*RecoveredFrameworkApis));
    if (!RecoveredFrameworkApis)
    {
        Status = ERROR_OUTOFMEMORY;
    }
    else
    {
        *RecoveredFrameworkApis = *Apis;
        Handlers->Dot11ExtIhvDeinitService = RecoveredDeinitService_10007f1c;
        Handlers->Dot11ExtIhvInitAdapter = RecoveredInitAdapter_10007e34;
        Handlers->Dot11ExtIhvDeinitAdapter = RecoveredDeinitAdapter_10007e0c;
        Handlers->Dot11ExtIhvPerformPreAssociate = RecoveredPreAssociate_100078e0;
        Handlers->Dot11ExtIhvAdapterReset = RecoveredAdapterReset_10007740;
        Handlers->Dot11ExtIhvPerformPostAssociate = RecoveredPostAssociate_10007838;
        Handlers->Dot11ExtIhvStopPostAssociate = RecoveredStopPostAssociate_10007644;
        Handlers->Dot11ExtIhvValidateProfile = RecoveredValidateProfile_10007ae0;
        Handlers->Dot11ExtIhvPerformCapabilityMatch = RecoveredCapabilityMatch_10007b20;
        Handlers->Dot11ExtIhvCreateDiscoveryProfiles = RecoveredDiscoveryProfiles_10007454;
        Handlers->Dot11ExtIhvProcessSessionChange = RecoveredSessionChange_10007de0;
        Handlers->Dot11ExtIhvReceiveIndication = RecoveredReceiveIndication_10007b60;
        Handlers->Dot11ExtIhvReceivePacket = RecoveredReceivePacket_10007578;
        Handlers->Dot11ExtIhvSendPacketCompletion = RecoveredSendPacketCompletion_100073fc;
        Handlers->Dot11ExtIhvIsUIRequestPending = RecoveredIsUiPending_10007da8;
        Handlers->Dot11ExtIhvProcessUIResponse = RecoveredProcessUiResponse_10007428;
        Handlers->Dot11ExtIhvQueryUIRequest = RecoveredQueryUiRequest_100073d0;
        Handlers->Dot11ExtIhvOnexIndicateResult = RecoveredOnexResult_100073a4;
        Handlers->Dot11ExtIhvControl = RecoveredControl_100071ec;
    }
    LeaveCriticalSection(&RecoveredServiceLock);
    return Status;
}
