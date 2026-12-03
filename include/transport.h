#pragma once
#include <windows.h>
#include <wlanapi.h>
#include <stddef.h>
#include <stdint.h>

extern GUID RecoveredInterfaceGuid;
DWORD
RecoveredOpenWlan_10006ebc(HANDLE *handle);
DWORD
RecoveredSendNanMessage(const uint8_t *message,
                        size_t length);
int
RecoveredPackControlMessage(const uint8_t *message,
                            size_t length,
                            uint8_t *output,
                            size_t capacity);
int
RecoveredSelectInterface(const WLAN_INTERFACE_INFO_LIST *interfaces,
                         GUID *guid);
