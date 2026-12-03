#pragma once

#include <windows.h>
#include <wtsapi32.h>
#include <wlanihv.h>
#include <stdio.h>

/* Original image virtual addresses are suffixes, not recovered source names. */
DWORD WINAPI
RecoveredVersion_100080bc(PDOT11_IHV_VERSION_INFO info);
DWORD WINAPI
RecoveredInitService_10007f7c(DWORD version,
                              PDOT11EXT_APIS apis,
                              LPVOID reserved,
                              PDOT11EXT_IHV_HANDLERS handlers);
extern DOT11EXT_APIS *RecoveredFrameworkApis;
extern CRITICAL_SECTION RecoveredServiceLock;
extern LIST_ENTRY RecoveredAdapterList;
extern LONG RecoveredServiceRunning;
extern LONG RecoveredWorkerCount;
extern DWORD RecoveredLogLevel;
extern FILE *RecoveredTraceFile;
extern HANDLE RecoveredWlanHandle;
BOOL WINAPI
RecoveredDllMain_10008344(HINSTANCE instance,
                          DWORD reason,
                          LPVOID reserved);
void
RecoveredResetAdapterList_100020ac(void);

/* Control and receive-indication still depend on unfinished NAN translators. */
void WINAPI
RecoveredDeinitService_10007f1c(void);
DWORD WINAPI RecoveredInitAdapter_10007e34(PDOT11_ADAPTER,
                                           HANDLE,
                                           PHANDLE);
void WINAPI RecoveredDeinitAdapter_10007e0c(HANDLE);
DWORD WINAPI RecoveredPreAssociate_100078e0(HANDLE,
                                            HANDLE,
                                            PDOT11EXT_IHV_PROFILE_PARAMS,
                                            PDOT11EXT_IHV_CONNECTIVITY_PROFILE,
                                            PDOT11EXT_IHV_SECURITY_PROFILE,
                                            PDOT11_BSS_LIST,
                                            PDWORD);
DWORD WINAPI RecoveredAdapterReset_10007740(HANDLE);
DWORD WINAPI RecoveredPostAssociate_10007838(HANDLE,
                                             HANDLE,
                                             PDOT11_PORT_STATE,
                                             ULONG,
                                             PDOT11_ASSOCIATION_COMPLETION_PARAMETERS);
DWORD WINAPI RecoveredStopPostAssociate_10007644(HANDLE,
                                                 PDOT11_MAC_ADDRESS,
                                                 DOT11_ASSOC_STATUS);
DWORD WINAPI RecoveredDiscoveryProfiles_10007454(HANDLE,
                                                 BOOL,
                                                 PDOT11EXT_IHV_PROFILE_PARAMS,
                                                 PDOT11_BSS_LIST,
                                                 PDOT11EXT_IHV_DISCOVERY_PROFILE_LIST,
                                                 PDWORD);
DWORD WINAPI RecoveredReceiveIndication_10007b60(HANDLE,
                                                 DOT11EXT_IHV_INDICATION_TYPE,
                                                 ULONG,
                                                 LPVOID);
DWORD WINAPI RecoveredReceivePacket_10007578(HANDLE,
                                             DWORD,
                                             LPVOID);
DWORD WINAPI RecoveredControl_100071ec(HANDLE,
                                       DWORD,
                                       PBYTE,
                                       DWORD,
                                       PBYTE,
                                       PDWORD);
DWORD WINAPI
RecoveredSessionChange_10007de0(ULONG event_type,
                                PWTSSESSION_NOTIFICATION notification);
DWORD WINAPI
RecoveredIsUiPending_10007da8(GUID request,
                              PBOOL pending);
DWORD WINAPI
RecoveredValidateProfile_10007ae0(HANDLE adapter,
                                  PDOT11EXT_IHV_PROFILE_PARAMS params,
                                  PDOT11EXT_IHV_CONNECTIVITY_PROFILE connectivity,
                                  PDOT11EXT_IHV_SECURITY_PROFILE security,
                                  PDWORD reason);
DWORD WINAPI
RecoveredCapabilityMatch_10007b20(HANDLE adapter,
                                  PDOT11EXT_IHV_PROFILE_PARAMS params,
                                  PDOT11EXT_IHV_CONNECTIVITY_PROFILE connectivity,
                                  PDOT11EXT_IHV_SECURITY_PROFILE security,
                                  PDOT11_BSS_LIST bss,
                                  PDWORD reason);
DWORD WINAPI
RecoveredSendPacketCompletion_100073fc(HANDLE completion);
DWORD WINAPI
RecoveredProcessUiResponse_10007428(GUID request,
                                    DWORD length,
                                    LPVOID response);
DWORD WINAPI
RecoveredQueryUiRequest_100073d0(HANDLE adapter,
                                 DOT11EXT_IHV_CONNECTION_PHASE phase,
                                 PDOT11EXT_IHV_UI_REQUEST *request);
DWORD WINAPI
RecoveredOnexResult_100073a4(HANDLE adapter,
                             DOT11_MSONEX_RESULT result,
                             PDOT11_MSONEX_RESULT_PARAMS params);
