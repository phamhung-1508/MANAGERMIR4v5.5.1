#include "vpn.h"
#include <winsvc.h>
static SC_HANDLE manager, service;
static HANDLE lease;
static BOOL owned;
static BOOL state(DWORD *out) {
    SERVICE_STATUS_PROCESS s; DWORD n;
    if (!QueryServiceStatusEx(service, SC_STATUS_PROCESS_INFO, (BYTE *)&s, sizeof(s), &n)) return FALSE;
    *out=s.dwCurrentState; return TRUE;
}
static BOOL wait_state(DWORD target, DWORD timeout) {
    ULONGLONG end=GetTickCount64()+timeout; DWORD s;
    do { if (!state(&s)) return FALSE; if (s==target) return TRUE; Sleep(200); } while (GetTickCount64()<end);
    SetLastError(ERROR_TIMEOUT); return FALSE;
}
static BOOL manual_start(void) {
    DWORD n=0; BOOL ok=FALSE; QUERY_SERVICE_CONFIGW *cfg;
    QueryServiceConfigW(service,NULL,0,&n);
    if(!n || n>65536) return FALSE;
    cfg=HeapAlloc(GetProcessHeap(),0,n);
    if(!cfg) return FALSE;
    ok=QueryServiceConfigW(service,cfg,n,&n);
    if(ok && cfg->dwStartType!=SERVICE_DEMAND_START){ok=FALSE;SetLastError(ERROR_INVALID_PARAMETER);}
    HeapFree(GetProcessHeap(),0,cfg);
    return ok;
}
static void release_handles(void) {
    if(service) CloseServiceHandle(service);
    if(manager) CloseServiceHandle(manager);
    if(lease) CloseHandle(lease);
    service=NULL; manager=NULL; lease=NULL; owned=FALSE;
}
static BOOL dedicated(const wchar_t *role) {
    wchar_t saved[32]={0}; DWORD n=sizeof(saved);
    return RegGetValueW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\PhamHungLink\\VPN",L"DedicatedRole",RRF_RT_REG_SZ,NULL,saved,&n)==ERROR_SUCCESS && !wcscmp(saved,role);
}
BOOL vpn_open(const wchar_t *role,wchar_t *error,size_t cap) {
    DWORD s,err; const wchar_t *step=L"OpenService";
    if(error&&cap)error[0]=0;
    if (!dedicated(role)) return TRUE;
    lease=CreateMutexW(NULL,FALSE,L"Global\\PhamHungLinkDedicatedVPN");
    if(!lease || GetLastError()==ERROR_ALREADY_EXISTS) { release_handles(); return TRUE; }
    manager=OpenSCManagerW(NULL,NULL,SC_MANAGER_CONNECT);
    if(manager) service=OpenServiceW(manager,L"Tailscale",SERVICE_QUERY_STATUS|SERVICE_QUERY_CONFIG|SERVICE_START|SERVICE_STOP);
    if(!service) goto fail;
    step=L"Kiểm tra chế độ Manual"; if(!manual_start()) goto fail; /* An admin changed policy: leave the service alone. */
    step=L"QueryServiceStatus"; if(!state(&s)) goto fail;
    if(s==SERVICE_STOP_PENDING && !wait_state(SERVICE_STOPPED,10000)) goto fail;
    if(!state(&s)) goto fail;
    step=L"StartService"; if(s==SERVICE_STOPPED && !StartServiceW(service,0,NULL) && GetLastError()!=ERROR_SERVICE_ALREADY_RUNNING) goto fail;
    step=L"Chờ SERVICE_RUNNING"; if(!wait_state(SERVICE_RUNNING,15000)) goto fail;
    owned=TRUE;
    return TRUE;
fail:
    err=GetLastError(); release_handles();
    if(error&&cap)swprintf_s(error,cap,L"VPN riêng chưa sẵn sàng: %ls (Windows %lu). Vẫn tự thử kết nối LAN/VPN.",step,err);
    return FALSE;
}
void vpn_close(void) {
    if(owned && service && manual_start()) {
        DWORD s; SERVICE_STATUS status;
        BOOL ok=state(&s);
        if(ok && s!=SERVICE_STOPPED && s!=SERVICE_STOP_PENDING) {
            ok=ControlService(service,SERVICE_CONTROL_STOP,&status) || GetLastError()==ERROR_SERVICE_NOT_ACTIVE;
        }
        if(ok) ok=wait_state(SERVICE_STOPPED,15000);
        if(!ok) MessageBoxW(NULL,L"Không dừng được dịch vụ Tailscale. Kiểm tra Services (services.msc). Không cưỡng bức kết thúc tiến trình.",APP_TITLE,MB_OK|MB_ICONWARNING);
    }
    release_handles();
}
