#include "adapter.h"
#include "indication.h"
#include "nan_wire.h"
#include <stdlib.h>
#include <string.h>

static uint32_t
read32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void
write32(uint8_t *p,
        uint32_t n)
{
    p[0] = (uint8_t)n;
    p[1] = (uint8_t)(n >> 8);
    p[2] = (uint8_t)(n >> 16);
    p[3] = (uint8_t)(n >> 24);
}

DWORD
RecoveredNanVersionQuery_100046f0(HANDLE adapter)
{
    RecoveredAdapter *item = NULL;
    L2_NOTIFICATION_DATA notification;
    uint8_t packet[31] = {0};
    DWORD status = RecoveredAcquireAdapter(adapter, &item);
    if (status)
    {
        return status;
    }
    write32(packet, 27);
    write32(packet + 4, 0x037f0300);
    write32(packet + 12, 11);
    packet[16] = 0x30;
    packet[17] = 6;
    packet[18] = 11;
    packet[24] = packet[25] = packet[26] = 1;
    memset(&notification, 0, sizeof(notification));
    notification.NotificationSource = 0x40;
    notification.NotificationCode = 3;
    notification.InterfaceGuid = item->id;
    notification.dwDataSize = sizeof(packet);
    notification.pData = packet;
    RecoveredFrameworkApis->Dot11ExtSendNotification(item->service, &notification);
    return ERROR_SUCCESS;
}

/*++

Routine Description:

    Translate recognized NAN responses or events and deliver a framework notification; release
    temporary buffers and the adapter reference.

Arguments:

    adapter, type, input_size and input are supplied by the framework.

Return Value:

    A Windows error code.

--*/

DWORD WINAPI
RecoveredReceiveIndication_10007b60(HANDLE adapter,
                                    DOT11EXT_IHV_INDICATION_TYPE type,
                                    ULONG input_size,
                                    LPVOID input)
{
    RecoveredAdapter *item = NULL;
    DWORD status;
    uint8_t *translated = NULL, *packet = NULL;
    size_t translated_size = 0;
    uint8_t *source = (uint8_t *)input;
    EnterCriticalSection(&RecoveredServiceLock);
    status = RecoveredAcquireAdapter(adapter, &item);
    if (!status)
    {
        if (type == IndicationTypeNicSpecificNotification)
        {
            if (RecoveredFrameworkApis && RecoveredFrameworkApis->Dot11ExtSendNotification)
            {
                if (!source || input_size < 18)
                {
                    status = ERROR_INVALID_DATA;
                }
                else if (read32(source + 4) == 0x037f0300)
                {
                    uint16_t selector =
                        (uint16_t)(((uint16_t)source[16] | ((uint16_t)source[17] << 8)) >> 4);
                    if (NanIsResponse_10006b64(selector))
                    {
                        translated = (uint8_t *)calloc(1, 200);
                        if (!translated)
                        {
                            status = ERROR_OUTOFMEMORY;
                        }
                        else if (!NanTranslateFixedResponse(selector, source + 16, input_size - 16,
                                                            translated, 200))
                        {
                            status = ERROR_INVALID_DATA;
                        }
                        else
                        {
                            translated_size = 200;
                        }
                    }
                    else
                    {
                        size_t event_size = NanEventSize(selector);
                        if (event_size)
                        {
                            translated = (uint8_t *)calloc(1, event_size);
                            if (!translated)
                            {
                                status = ERROR_OUTOFMEMORY;
                            }
                            else if (!NanTranslateEvent(selector, source + 16, input_size - 16,
                                                        input_size, translated, event_size,
                                                        &translated_size))
                            {
                                status = ERROR_INVALID_DATA;
                            }
                        }
                    }
                    if (!status && translated_size <= 0x2800 &&
                        (translated || translated_size == 0))
                    {
                        L2_NOTIFICATION_DATA notification;
                        packet = (uint8_t *)calloc(1, translated_size + 20);
                        if (!packet)
                        {
                            status = ERROR_OUTOFMEMORY;
                        }
                        else
                        {
                            write32(packet, (uint32_t)translated_size + 16);
                            write32(packet + 4, 0x037f0300);
                            write32(packet + 8, read32(source + 8));
                            write32(packet + 12, (uint32_t)translated_size);
                            if (translated_size)
                            {
                                memcpy(packet + 16, translated, translated_size);
                            }
                            memset(&notification, 0, sizeof(notification));
                            notification.NotificationSource = 0x40;
                            notification.NotificationCode = 3;
                            notification.InterfaceGuid = item->id;
                            notification.dwDataSize = (DWORD)translated_size + 20;
                            notification.pData = packet;
                            status = RecoveredFrameworkApis->Dot11ExtSendNotification(
                                item->service, &notification);
                        }
                    }
                    else if (!status)
                    {
                        status = ERROR_INVALID_DATA;
                    }
                }
            }
        }
        else if ((unsigned)type > IndicationTypeLinkQuality)
        {
            status = ERROR_INVALID_PARAMETER;
        }
    }
    free(packet);
    free(translated);
    if (item)
    {
        RecoveredReleaseAdapter(adapter);
    }
    LeaveCriticalSection(&RecoveredServiceLock);
    return status;
}
