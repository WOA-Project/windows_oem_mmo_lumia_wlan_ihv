#include "adapter.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

/*++

Routine Description:

    Find an adapter and take a reference while holding the service lock.

Arguments:

    handle identifies the adapter; adapter receives the referenced record.

Return Value:

    A Windows error code.

--*/

DWORD
RecoveredAcquireAdapter(HANDLE handle,
                        RecoveredAdapter **adapter)
{
    LIST_ENTRY *entry;
    DWORD status = ERROR_NOT_FOUND;
    EnterCriticalSection(&RecoveredServiceLock);
    for (entry = RecoveredAdapterList.Flink; entry != &RecoveredAdapterList; entry = entry->Flink)
    {
        RecoveredAdapter *item = CONTAINING_RECORD(entry, RecoveredAdapter, link);
        if (item->state == 0 || item->state > 6)
        {
            status = ERROR_INVALID_STATE;
            break;
        }
        if (handle == item)
        {
            ++item->references;
            *adapter = item;
            status = ERROR_SUCCESS;
            break;
        }
    }
    LeaveCriticalSection(&RecoveredServiceLock);
    return status;
}

/*++

Routine Description:

    Apply the recovered reference decrements and free an eligible adapter. The unusual reference
    behavior is retained rather than redesigned.

Arguments:

    handle identifies the adapter.

Return Value:

    None.

--*/

void
RecoveredReleaseAdapter(HANDLE handle)
{
    RecoveredAdapter *item = NULL;
    EnterCriticalSection(&RecoveredServiceLock);
    if (RecoveredAcquireAdapter(handle, &item) == ERROR_SUCCESS)
    {
        --item->references;
        if (item->references != 0 && --item->references == 0)
        {
            item->link.Blink->Flink = item->link.Flink;
            item->link.Flink->Blink = item->link.Blink;
            free(item->description);
            memset(item, 0, sizeof(*item));
            free(item);
        }
    }
    LeaveCriticalSection(&RecoveredServiceLock);
}

static DWORD
create_adapter(HANDLE service,
               PDOT11_ADAPTER details,
               RecoveredAdapter **result)
{
    RecoveredAdapter *item = NULL;
    DWORD status = ERROR_SUCCESS;
    EnterCriticalSection(&RecoveredServiceLock);
    if (!RecoveredServiceRunning)
    {
        status = ERROR_INVALID_STATE;
    }
    else
    {
        item = (RecoveredAdapter *)calloc(1, sizeof(*item));
        if (!item)
        {
            status = ERROR_OUTOFMEMORY;
        }
        else
        {
            item->link.Flink = &RecoveredAdapterList;
            item->link.Blink = RecoveredAdapterList.Blink;
            RecoveredAdapterList.Blink->Flink = &item->link;
            RecoveredAdapterList.Blink = &item->link;
            item->references = 1;
            item->state = 1;
            item->service = service;
            item->id = details->gAdapterId;
            item->mode = details->Dot11CurrentOpMode;
            item->description = (WCHAR *)calloc(wcslen(details->pszDescription) + 1, sizeof(WCHAR));
            if (!item->description)
            {
                status = ERROR_OUTOFMEMORY;
            }
            else
            {
                *result = item;
                item = NULL;
            }
        }
    }
    if (item)
    {
        RecoveredReleaseAdapter(item);
    }
    LeaveCriticalSection(&RecoveredServiceLock);
    return status;
}

DWORD WINAPI
RecoveredInitAdapter_10007e34(PDOT11_ADAPTER details,
                              HANDLE service,
                              PHANDLE result)
{
    RecoveredAdapter *item = NULL;
    USHORT ether_type = 0x8899;
    DWORD status;
    if (!details || !service || !result)
    {
        return ERROR_INVALID_PARAMETER;
    }
    EnterCriticalSection(&RecoveredServiceLock);
    status = create_adapter(service, details, &item);
    if (!status)
    {
        status = RecoveredFrameworkApis->Dot11ExtSetEtherTypeHandling(service, 16, 0, NULL, 1,
                                                                      &ether_type);
        if (!status)
        {
            *result = item;
            item = NULL;
        }
    }
    if (item)
    {
        RecoveredReleaseAdapter(item);
    }
    LeaveCriticalSection(&RecoveredServiceLock);
    return status;
}

void WINAPI
RecoveredDeinitAdapter_10007e0c(HANDLE adapter)
{
    RecoveredReleaseAdapter(adapter);
}

DWORD WINAPI
RecoveredReceivePacket_10007578(HANDLE adapter,
                                DWORD size,
                                LPVOID buffer)
{
    RecoveredAdapter *item = NULL;
    DWORD status;
    UNREFERENCED_PARAMETER(size);
    UNREFERENCED_PARAMETER(buffer);
    EnterCriticalSection(&RecoveredServiceLock);
    status = RecoveredAcquireAdapter(adapter, &item);
    LeaveCriticalSection(&RecoveredServiceLock);
    if (item)
    {
        RecoveredReleaseAdapter(adapter);
    }
    return status;
}

DWORD WINAPI
RecoveredAdapterReset_10007740(HANDLE adapter)
{
    RecoveredAdapter *item = NULL;
    DWORD status;
    EnterCriticalSection(&RecoveredServiceLock);
    status = RecoveredAcquireAdapter(adapter, &item);
    if (!status)
    {
        while (item->references != 2)
        {
            if (item->state == 2)
            {
                item->state = 3;
            }
            LeaveCriticalSection(&RecoveredServiceLock);
            Sleep(100);
            EnterCriticalSection(&RecoveredServiceLock);
        }
        item->state = 1;
        item->connection = NULL;
        item->association_data = NULL;
        item->stop = NULL;
    }
    LeaveCriticalSection(&RecoveredServiceLock);
    if (item)
    {
        RecoveredReleaseAdapter(adapter);
    }
    return status;
}

DWORD WINAPI
RecoveredPostAssociate_10007838(HANDLE adapter,
                                HANDLE session,
                                PDOT11_PORT_STATE port,
                                ULONG length,
                                PDOT11_ASSOCIATION_COMPLETION_PARAMETERS params)
{
    RecoveredAdapter *item = NULL;
    DWORD status;
    UNREFERENCED_PARAMETER(session);
    UNREFERENCED_PARAMETER(port);
    UNREFERENCED_PARAMETER(length);
    UNREFERENCED_PARAMETER(params);
    EnterCriticalSection(&RecoveredServiceLock);
    status = RecoveredAcquireAdapter(adapter, &item);
    if (!status)
    {
        if (item->state == 3)
        {
            item->state = 4;
        }
        else
        {
            status = ERROR_INVALID_STATE;
        }
    }
    if (item)
    {
        RecoveredReleaseAdapter(adapter);
    }
    LeaveCriticalSection(&RecoveredServiceLock);
    return status;
}

DWORD WINAPI
RecoveredStopPostAssociate_10007644(HANDLE adapter,
                                    PDOT11_MAC_ADDRESS peer,
                                    DOT11_ASSOC_STATUS assoc_status)
{
    RecoveredAdapter *item = NULL;
    DWORD status;
    EnterCriticalSection(&RecoveredServiceLock);
    status = RecoveredAcquireAdapter(adapter, &item);
    if (!status)
    {
        while (item->references != 2)
        {
            LeaveCriticalSection(&RecoveredServiceLock);
            Sleep(100);
            EnterCriticalSection(&RecoveredServiceLock);
        }
        if (item->state != 1)
        {
            if (item->stop)
            {
                status = item->stop(item, peer, assoc_status);
            }
            if (!status)
            {
                item->state = 3;
            }
        }
    }
    LeaveCriticalSection(&RecoveredServiceLock);
    if (item)
    {
        RecoveredReleaseAdapter(adapter);
    }
    return status;
}

typedef struct RecoveredWork
{
    LPTHREAD_START_ROUTINE callback;
    LPVOID argument;
    HANDLE adapter;
} RecoveredWork;

/*++

Routine Description:

    Run the queued callback, decrement the worker count and release its adapter reference.

Arguments:

    argument points to the allocated work record.

Return Value:

    The callback status, or zero when absent.

--*/

static DWORD WINAPI
worker_thread(LPVOID argument)
{
    RecoveredWork *work = (RecoveredWork *)argument;
    LPTHREAD_START_ROUTINE callback = work->callback;
    LPVOID context = work->argument;
    HANDLE adapter = work->adapter;
    DWORD status = 0;
    free(work);
    if (callback)
    {
        status = callback(context);
    }
    EnterCriticalSection(&RecoveredServiceLock);
    --RecoveredWorkerCount;
    RecoveredReleaseAdapter(adapter);
    LeaveCriticalSection(&RecoveredServiceLock);
    return status;
}

/*++

Routine Description:

    Acquire an adapter reference and transfer the work record to a newly created worker.

Arguments:

    adapter, callback and context describe the work.

Return Value:

    A Windows error code.

--*/

static DWORD
start_worker(HANDLE adapter,
             LPTHREAD_START_ROUTINE callback,
             LPVOID context)
{
    RecoveredAdapter *reference = NULL;
    RecoveredWork *work = NULL;
    HANDLE thread = NULL;
    DWORD status = ERROR_SUCCESS;
    EnterCriticalSection(&RecoveredServiceLock);
    if (!RecoveredServiceRunning || RecoveredWorkerCount > 99)
    {
        status = ERROR_INVALID_STATE;
    }
    else
    {
        status = RecoveredAcquireAdapter(adapter, &reference);
        if (!status)
        {
            work = (RecoveredWork *)calloc(1, sizeof(*work));
            if (!work)
            {
                status = ERROR_OUTOFMEMORY;
            }
            else
            {
                work->callback = callback;
                work->argument = context;
                work->adapter = adapter;
                thread = CreateThread(NULL, 0, worker_thread, work, 0, NULL);
                if (!thread)
                {
                    status = GetLastError();
                }
                if (!status)
                {
                    ++RecoveredWorkerCount;
                    work = NULL;
                    reference = NULL;
                    CloseHandle(thread);
                }
            }
        }
    }
    free(work);
    if (reference)
    {
        RecoveredReleaseAdapter(adapter);
    }
    LeaveCriticalSection(&RecoveredServiceLock);
    return status;
}

/*++

Routine Description:

    Perform the recovered pre-association completion sequence, including its documented error
    behavior.

Arguments:

    adapter identifies the adapter.

Return Value:

    The completion status.

--*/

static DWORD WINAPI
pre_association_worker(LPVOID adapter)
{
    RecoveredAdapter *item = NULL;
    DWORD status;
    EnterCriticalSection(&RecoveredServiceLock);
    status = RecoveredAcquireAdapter(adapter, &item);
    if (!status)
    {
        status = ERROR_INVALID_PARAMETER;
    }
    LeaveCriticalSection(&RecoveredServiceLock);
    if (item)
    {
        RecoveredReleaseAdapter(item);
        RecoveredFrameworkApis->Dot11ExtPreAssociateCompletion(item->service, item->connection,
                                                               0x10001, status);
    }
    return status;
}

/*++

Routine Description:

    Record association state and start the recovered asynchronous pre-association worker.

Arguments:

    adapter and connection identify the association; profile, BSS and reason arguments follow
    the callback contract.

Return Value:

    A Windows error code.

--*/

DWORD WINAPI
RecoveredPreAssociate_100078e0(HANDLE adapter,
                               HANDLE connection,
                               PDOT11EXT_IHV_PROFILE_PARAMS params,
                               PDOT11EXT_IHV_CONNECTIVITY_PROFILE connectivity,
                               PDOT11EXT_IHV_SECURITY_PROFILE security,
                               PDOT11_BSS_LIST bss,
                               PDWORD reason)
{
    RecoveredAdapter *item = NULL;
    DWORD status;
    UNREFERENCED_PARAMETER(params);
    UNREFERENCED_PARAMETER(connectivity);
    UNREFERENCED_PARAMETER(security);
    UNREFERENCED_PARAMETER(bss);
    *reason = 0x10001;
    EnterCriticalSection(&RecoveredServiceLock);
    status = RecoveredAcquireAdapter(adapter, &item);
    if (!status)
    {
        if (item->state != 1 || item->connection)
        {
            status = ERROR_INVALID_STATE;
        }
        else
        {
            item->state = 2;
            item->connection = connection;
            item->association_data = NULL;
            status = start_worker(adapter, pre_association_worker, adapter);
            if (!status)
            {
                *reason = 0;
            }
        }
    }
    if (status)
    {
        RecoveredAdapterReset_10007740(adapter);
    }
    if (item)
    {
        RecoveredReleaseAdapter(adapter);
    }
    LeaveCriticalSection(&RecoveredServiceLock);
    return status;
}
