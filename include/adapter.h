#pragma once
#include "recovered.h"

typedef struct RecoveredAdapter
{
    LIST_ENTRY link;
    LONG references;
    LONG state;
    GUID id;
    DOT11_CURRENT_OPERATION_MODE mode;
    WCHAR *description;
    HANDLE service;
    DWORD(WINAPI *stop)(struct RecoveredAdapter *,
                        PDOT11_MAC_ADDRESS,
                        DOT11_ASSOC_STATUS);
    HANDLE connection;
    void *association_data;
} RecoveredAdapter;

DWORD
RecoveredAcquireAdapter(HANDLE handle,
                        RecoveredAdapter **adapter);
void
RecoveredReleaseAdapter(HANDLE handle);
