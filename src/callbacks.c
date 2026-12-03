#include "recovered.h"

DWORD WINAPI
RecoveredVersion_100080bc(PDOT11_IHV_VERSION_INFO info)
{
    if (!info)
    {
        return ERROR_INVALID_PARAMETER;
    }
    info->dwVerMin = 0;
    info->dwVerMax = 0;
    return ERROR_SUCCESS;
}

DWORD WINAPI
RecoveredSessionChange_10007de0(ULONG event_type,
                                PWTSSESSION_NOTIFICATION notification)
{
    UNREFERENCED_PARAMETER(event_type);
    UNREFERENCED_PARAMETER(notification);
    return ERROR_SUCCESS;
}

DWORD WINAPI
RecoveredIsUiPending_10007da8(GUID request,
                              PBOOL pending)
{
    UNREFERENCED_PARAMETER(request);
    *pending = FALSE;
    return ERROR_SUCCESS;
}

DWORD WINAPI
RecoveredValidateProfile_10007ae0(HANDLE adapter,
                                  PDOT11EXT_IHV_PROFILE_PARAMS params,
                                  PDOT11EXT_IHV_CONNECTIVITY_PROFILE connectivity,
                                  PDOT11EXT_IHV_SECURITY_PROFILE security,
                                  PDWORD reason)
{
    UNREFERENCED_PARAMETER(adapter);
    UNREFERENCED_PARAMETER(params);
    UNREFERENCED_PARAMETER(connectivity);
    UNREFERENCED_PARAMETER(security);
    *reason = 0x90002;
    return 0x4e5;
}

DWORD WINAPI
RecoveredCapabilityMatch_10007b20(HANDLE adapter,
                                  PDOT11EXT_IHV_PROFILE_PARAMS params,
                                  PDOT11EXT_IHV_CONNECTIVITY_PROFILE connectivity,
                                  PDOT11EXT_IHV_SECURITY_PROFILE security,
                                  PDOT11_BSS_LIST bss,
                                  PDWORD reason)
{
    UNREFERENCED_PARAMETER(adapter);
    UNREFERENCED_PARAMETER(params);
    UNREFERENCED_PARAMETER(connectivity);
    UNREFERENCED_PARAMETER(security);
    UNREFERENCED_PARAMETER(bss);
    *reason = 0x10001;
    return 0x491;
}

DWORD WINAPI
RecoveredSendPacketCompletion_100073fc(HANDLE completion)
{
    UNREFERENCED_PARAMETER(completion);
    return ERROR_CALL_NOT_IMPLEMENTED;
}

DWORD WINAPI
RecoveredProcessUiResponse_10007428(GUID request,
                                    DWORD length,
                                    LPVOID response)
{
    UNREFERENCED_PARAMETER(request);
    UNREFERENCED_PARAMETER(length);
    UNREFERENCED_PARAMETER(response);
    return ERROR_CALL_NOT_IMPLEMENTED;
}

DWORD WINAPI
RecoveredQueryUiRequest_100073d0(HANDLE adapter,
                                 DOT11EXT_IHV_CONNECTION_PHASE phase,
                                 PDOT11EXT_IHV_UI_REQUEST *request)
{
    UNREFERENCED_PARAMETER(adapter);
    UNREFERENCED_PARAMETER(phase);
    UNREFERENCED_PARAMETER(request);
    return ERROR_CALL_NOT_IMPLEMENTED;
}

DWORD WINAPI
RecoveredOnexResult_100073a4(HANDLE adapter,
                             DOT11_MSONEX_RESULT result,
                             PDOT11_MSONEX_RESULT_PARAMS params)
{
    UNREFERENCED_PARAMETER(adapter);
    UNREFERENCED_PARAMETER(result);
    UNREFERENCED_PARAMETER(params);
    return ERROR_CALL_NOT_IMPLEMENTED;
}
