#include "setup_services.h"
#include <winsvc.h>
#include <stdio.h>
static const struct { const wchar_t *name; DWORD start; } dependencies[]={
 {L"Dnscache",SERVICE_AUTO_START},{L"iphlpsvc",SERVICE_AUTO_START},
 {L"netprofm",SERVICE_DEMAND_START},{L"WinHttpAutoProxySvc",SERVICE_DEMAND_START}
};
static BOOL service_state(SC_HANDLE svc,DWORD *state){SERVICE_STATUS_PROCESS p;DWORD n;if(!QueryServiceStatusEx(svc,SC_STATUS_PROCESS_INFO,(BYTE*)&p,sizeof(p),&n))return FALSE;*state=p.dwCurrentState;return TRUE;}
static BOOL wait_for(SC_HANDLE svc,DWORD expected,DWORD ms){ULONGLONG end=GetTickCount64()+ms;DWORD state;do{if(!service_state(svc,&state))return FALSE;if(state==expected)return TRUE;if(state==SERVICE_STOPPED&&expected==SERVICE_RUNNING){SetLastError(ERROR_SERVICE_NOT_ACTIVE);return FALSE;}Sleep(200);}while(GetTickCount64()<end);SetLastError(ERROR_TIMEOUT);return FALSE;}
static BOOL dependency(SC_HANDLE scm,int i,BOOL repair){
 const wchar_t *name=dependencies[i].name;DWORD err=0,needed=0,state=0,start=0;BOOL ok=FALSE;const wchar_t *step=L"OpenService";
 SC_HANDLE svc=OpenServiceW(scm,name,SERVICE_QUERY_CONFIG|SERVICE_QUERY_STATUS);
 QUERY_SERVICE_CONFIGW *cfg=NULL;if(!svc)goto fail;
 step=L"QueryServiceConfig";QueryServiceConfigW(svc,NULL,0,&needed);if(!needed||needed>65536)goto fail;
 cfg=HeapAlloc(GetProcessHeap(),0,needed);if(!cfg){SetLastError(ERROR_OUTOFMEMORY);goto fail;}
 if(!QueryServiceConfigW(svc,cfg,needed,&needed))goto fail;start=cfg->dwStartType;
 step=L"QueryServiceStatus";if(!service_state(svc,&state))goto fail;
 wprintf(L"Dependency %ls: start=%lu state=%lu\n",name,(unsigned long)start,(unsigned long)state);
 if(repair&&(start==SERVICE_DISABLED||state!=SERVICE_RUNNING)){
  CloseServiceHandle(svc);svc=OpenServiceW(scm,name,SERVICE_QUERY_STATUS|SERVICE_QUERY_CONFIG|(start==SERVICE_DISABLED?SERVICE_CHANGE_CONFIG:0)|(state!=SERVICE_RUNNING?SERVICE_START:0));if(!svc){step=L"OpenService for repair";goto fail;}
 }
 if(start==SERVICE_DISABLED){
  if(!repair){SetLastError(ERROR_SERVICE_DISABLED);step=L"Disabled";goto fail;}
  step=L"ChangeServiceConfig";if(!ChangeServiceConfigW(svc,SERVICE_NO_CHANGE,dependencies[i].start,SERVICE_NO_CHANGE,NULL,NULL,NULL,NULL,NULL,NULL,NULL))goto fail;
  wprintf(L"Dependency %ls: restored start=%lu\n",name,(unsigned long)dependencies[i].start);
 }
 if(state!=SERVICE_RUNNING){
  if(!repair){step=L"Not running";SetLastError(ERROR_SERVICE_NOT_ACTIVE);goto fail;}
  if(state==SERVICE_STOP_PENDING){step=L"Wait stopped";if(!wait_for(svc,SERVICE_STOPPED,10000))goto fail;state=SERVICE_STOPPED;}
  if(state==SERVICE_STOPPED){step=L"StartService";if(!StartServiceW(svc,0,NULL)&&GetLastError()!=ERROR_SERVICE_ALREADY_RUNNING)goto fail;}
  step=L"Wait running";if(!wait_for(svc,SERVICE_RUNNING,20000))goto fail;
 }
 wprintf(L"Dependency %ls: ready\n",name);ok=TRUE;goto done;
 fail:err=GetLastError();fwprintf(stderr,L"Dependency %ls: %ls failed (Windows %lu)\n",name,step,(unsigned long)err);
 done:if(cfg)HeapFree(GetProcessHeap(),0,cfg);if(svc)CloseServiceHandle(svc);return ok;
}
int setup_vpn_dependencies(BOOL repair){SC_HANDLE scm=OpenSCManagerW(NULL,NULL,SC_MANAGER_CONNECT);if(!scm){fwprintf(stderr,L"OpenSCManager failed (Windows %lu)\n",(unsigned long)GetLastError());return 12;}BOOL ok=TRUE;for(int i=0;i<(int)(sizeof(dependencies)/sizeof(dependencies[0]));i++)if(!dependency(scm,i,repair))ok=FALSE;CloseServiceHandle(scm);return ok?0:12;}
