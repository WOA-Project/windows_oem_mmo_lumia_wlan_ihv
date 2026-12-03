#include "control.h"
#include "nan_wire.h"
#include "transport.h"
#include "indication.h"
#include <stdlib.h>

/*++

Routine Description:

    Select and translate a NAN request, send it, and release the allocated message. Unknown
    selectors retain the recovered success behavior.

Arguments:

    Adapter and input/output buffers follow the IHV control callback contract.

Return Value:

    A Windows error code.

--*/

DWORD WINAPI
RecoveredControl_100071ec(HANDLE Adapter,
                          DWORD InputSize,
                          PBYTE Input,
                          DWORD OutputSize,
                          PBYTE Output,
                          PDWORD BytesReturned)
{
    uint16_t Selector;
    uint8_t *Message = NULL;
    size_t Length = 0, RequestSize, Capacity;
    DWORD Status = ERROR_SUCCESS;

    UNREFERENCED_PARAMETER(OutputSize);
    UNREFERENCED_PARAMETER(Output);
    UNREFERENCED_PARAMETER(BytesReturned);
    if (!Input || InputSize < 24)
    {
        return ERROR_INVALID_DATA;
    }
    Selector = (uint16_t)(((uint16_t)Input[16] | ((uint16_t)Input[17] << 8)) >> 4);
    RequestSize = InputSize - 16;
    switch (Selector)
    {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 99:
        Capacity = RequestSize < 20 ? 20 : RequestSize;
        if (Selector == 0 || Selector == 2 || Selector == 5 || Selector == 8)
        {
            Capacity = 65535;
        }
        if (Selector == 4 && RequestSize >= 25)
        {
            size_t Payload = (size_t)Input[39] + ((size_t)Input[40] << 8);
            size_t Needed = 26 + (Payload ? 4 + Payload : 0);
            if (Capacity < Needed)
            {
                Capacity = Needed;
            }
        }
        Message = (uint8_t *)malloc(Capacity);
        if (!Message)
        {
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        if (!NanBuildRequest(Selector, Input + 16, RequestSize, Message, Capacity, &Length))
        {
            free(Message);
            return ERROR_INVALID_DATA;
        }
        break;
    case 98:
        return RecoveredNanVersionQuery_100046f0(Adapter);
    default:
        return ERROR_SUCCESS;
    }
    if (Message)
    {
        Status = RecoveredSendNanMessage(Message, Length);
    }
    free(Message);
    return Status;
}
