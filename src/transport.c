#include "recovered.h"
#include "transport.h"
#include <stdlib.h>
#include <string.h>

GUID RecoveredInterfaceGuid;

int
RecoveredSelectInterface(const WLAN_INTERFACE_INFO_LIST *Interfaces,
                         GUID *Guid)
{
    DWORD i;
    if (!Interfaces || !Guid || !Interfaces->dwNumberOfItems)
    {
        return 0;
    }
    if (Interfaces->dwNumberOfItems == 1)
    {
        *Guid = Interfaces->InterfaceInfo[0].InterfaceGuid;
    }
    else
    {
        for (i = 0; i < Interfaces->dwNumberOfItems; ++i)
        {
            char Description[256] = {0};
            size_t Converted;
            wcstombs_s(&Converted, Description, sizeof(Description),
                       Interfaces->InterfaceInfo[i].strInterfaceDescription, 256);
            if (strstr(Description, "Atheros"))
            {
                *Guid = Interfaces->InterfaceInfo[i].InterfaceGuid;
            }
        }
    }
    return 1;
}

/*++

Routine Description:

    Open a WLAN handle and select an interface, releasing temporary resources on failure.

Arguments:

    Result receives the handle on success.

Return Value:

    A Windows error code.

--*/

DWORD
RecoveredOpenWlan_10006ebc(HANDLE *Result)
{
    DWORD Version, Status;
    HANDLE Handle = NULL;
    PWLAN_INTERFACE_INFO_LIST Interfaces = NULL;

    *Result = NULL;
    Status = WlanOpenHandle(2, NULL, &Version, &Handle);
    if (!Status)
    {
        Status = WlanEnumInterfaces(Handle, NULL, &Interfaces);
        if (!Status)
        {
            if (RecoveredSelectInterface(Interfaces, &RecoveredInterfaceGuid))
            {
                *Result = Handle;
                Handle = NULL;
            }
            else
            {
                Status = ERROR_NOT_FOUND;
            }
        }
    }
    if (Interfaces)
    {
        WlanFreeMemory(Interfaces);
    }
    if (Handle)
    {
        WlanCloseHandle(Handle, NULL);
    }
    return Status;
}

/*++

Routine Description:

    Wrap a NAN message in the recovered WLAN control envelope.

Arguments:

    Message and Length specify the payload; Output and Capacity describe the destination.

Return Value:

    Nonzero on success; zero for invalid bounds.

--*/

int
RecoveredPackControlMessage(const uint8_t *Message,
                            size_t Length,
                            uint8_t *Output,
                            size_t Capacity)
{
    if (!Message || !Output || Length > MAXDWORD - 24 || Capacity < 24 || Length > Capacity - 24)
    {
        return 0;
    }
    memset(Output, 0, 24);
    Output[0] = 1;
    Output[4] = 0x0f;
    Output[5] = 0x01;
    Output[6] = 0x01;
    Output[7] = 0xff;
    Output[12] = (uint8_t)Length;
    Output[13] = (uint8_t)(Length >> 8);
    Output[14] = (uint8_t)(Length >> 16);
    Output[15] = (uint8_t)(Length >> 24);
    memcpy(Output + 24, Message, Length);
    return 1;
}

/*++

Routine Description:

    Send a wrapped NAN message through WLAN IHV control and free the packet. The recovered path
    ignores the control call result.

Arguments:

    Message and Length specify the payload.

Return Value:

    A Windows error code for validation, allocation or opening the handle.

--*/

DWORD
RecoveredSendNanMessage(const uint8_t *Message,
                        size_t Length)
{
    uint8_t *Packet;
    DWORD Status, Returned = 0;
    DWORD PacketLength;

    if (!Message || Length > MAXDWORD - 24)
    {
        return ERROR_INVALID_PARAMETER;
    }
    PacketLength = (DWORD)Length + 24;
    Packet = (uint8_t *)malloc(PacketLength);
    if (!Packet)
    {
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    RecoveredPackControlMessage(Message, Length, Packet, PacketLength);
    if (!RecoveredWlanHandle)
    {
        Status = RecoveredOpenWlan_10006ebc(&RecoveredWlanHandle);
        if (Status)
        {
            free(Packet);
            return Status;
        }
    }
    WlanIhvControl(RecoveredWlanHandle, &RecoveredInterfaceGuid, wlan_ihv_control_type_driver,
                   PacketLength, Packet, PacketLength, Packet, &Returned);
    free(Packet);
    return ERROR_SUCCESS;
}
