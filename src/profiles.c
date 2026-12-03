#include "recovered.h"
#include <string.h>
#include <wchar.h>

static const WCHAR connectivity[] =
    L"<IhvConnectivity xmlns=\"http://www.iwncomm.com/wlan/profile\"><IHVConnectivityParam1>0</IHVConnectivityParam1><IHVConnectivityParam2></IHVConnectivityParam2></IhvConnectivity>";
static const WCHAR *const security[] = {
    L"<IhvSecurity xmlns=\"http://www.wapi-open.com/wlan/profile\"><IHVUsesFullSecurity>FALSE</IHVUsesFullSecurity><IHVAuthentication>IWNAuthV1</IHVAuthentication><IHVEncryption>IWNCipherNone</IHVEncryption><IHVSecurityParam1>0</IHVSecurityParam1><IHVSecurityParam2></IHVSecurityParam2><IHVSecurityParam3></IHVSecurityParam3><IHVSecurityParam4></IHVSecurityParam4></IhvSecurity>",
    L"<IhvSecurity xmlns=\"http://www.wapi-cert.com/wlan/profile\"><IHVUsesFullSecurity>TRUE</IHVUsesFullSecurity><IHVAuthentication>IWNAuthV1</IHVAuthentication><IHVEncryption>WPISMS4</IHVEncryption><IHVSecurityParam1>1</IHVSecurityParam1><IHVSecurityParam2></IHVSecurityParam2><IHVSecurityParam3></IHVSecurityParam3><IHVSecurityParam4></IHVSecurityParam4></IhvSecurity>",
    L"<IhvSecurity xmlns=\"http://www.wapi-psk.com/wlan/profile\"><IHVUsesFullSecurity>TRUE</IHVUsesFullSecurity><IHVAuthentication>IWNAuthV1</IHVAuthentication><IHVEncryption>WPISMS4</IHVEncryption><IHVSecurityParam1>2</IHVSecurityParam1><IHVSecurityParam2></IHVSecurityParam2><IHVSecurityParam3></IHVSecurityParam3><IHVSecurityParam4></IHVSecurityParam4></IhvSecurity>"};

static DWORD
copy_profile_string(const WCHAR *source,
                    LPWSTR *dest)
{
    DWORD bytes = (DWORD)((wcslen(source) + 1) * sizeof(WCHAR));
    DWORD result = RecoveredFrameworkApis->Dot11ExtAllocateBuffer(bytes, (LPVOID *)dest);
    if (!result)
    {
        memcpy(*dest, source, bytes);
    }
    return result;
}

DWORD WINAPI
RecoveredDiscoveryProfiles_10007454(HANDLE adapter,
                                    BOOL insecure,
                                    PDOT11EXT_IHV_PROFILE_PARAMS params,
                                    PDOT11_BSS_LIST bss,
                                    PDOT11EXT_IHV_DISCOVERY_PROFILE_LIST list,
                                    PDWORD reason)
{
    DWORD result, i;
    UNREFERENCED_PARAMETER(adapter);
    UNREFERENCED_PARAMETER(insecure);
    UNREFERENCED_PARAMETER(params);
    UNREFERENCED_PARAMETER(bss);
    *reason = 0x90001;
    result = RecoveredFrameworkApis->Dot11ExtAllocateBuffer(
        3 * sizeof(*list->pIhvDiscoveryProfiles), (LPVOID *)&list->pIhvDiscoveryProfiles);
    if (!result)
    {
        memset(list->pIhvDiscoveryProfiles, 0, 3 * sizeof(*list->pIhvDiscoveryProfiles));
        for (i = 0; i < 3; ++i)
        {
            PDOT11EXT_IHV_DISCOVERY_PROFILE p = &list->pIhvDiscoveryProfiles[i];
            result = copy_profile_string(connectivity,
                                         &p->IhvConnectivityProfile.pszXmlFragmentIhvConnectivity);
            if (!result)
            {
                result = copy_profile_string(security[i],
                                             &p->IhvSecurityProfile.pszXmlFragmentIhvSecurity);
            }
            if (result)
            {
                break;
            }
        }
        if (!result)
        {
            list->dwCount = 3;
            *reason = 0;
        }
    }
    if (result)
    {
        if (list->pIhvDiscoveryProfiles)
        {
            for (i = 0; i < 3; ++i)
            {
                PDOT11EXT_IHV_DISCOVERY_PROFILE p = &list->pIhvDiscoveryProfiles[i];
                if (p->IhvConnectivityProfile.pszXmlFragmentIhvConnectivity)
                {
                    RecoveredFrameworkApis->Dot11ExtFreeBuffer(
                        p->IhvConnectivityProfile.pszXmlFragmentIhvConnectivity);
                }
                if (p->IhvSecurityProfile.pszXmlFragmentIhvSecurity)
                {
                    RecoveredFrameworkApis->Dot11ExtFreeBuffer(
                        p->IhvSecurityProfile.pszXmlFragmentIhvSecurity);
                }
            }
            RecoveredFrameworkApis->Dot11ExtFreeBuffer(list->pIhvDiscoveryProfiles);
        }
        list->dwCount = 0;
    }
    return result;
}
