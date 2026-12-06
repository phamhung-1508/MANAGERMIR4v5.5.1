#include "vpn_recovery.h"
#include <winsvc.h>
#include <shlobj.h>
#include <sddl.h>
#include "vpn_key_policy.h"
#define REC_REG L"SOFTWARE\\PhamHungLink\\VPN"
#define REC_VALUE L"AgentRecovery38"
static BOOL cancelled(HANDLE stop){return WaitForSingleObject(stop,0)!=WAIT_TIMEOUT;}
BOOL vpn_recovery_enabled(void){DWORD v=0,n=sizeof(v);return RegGetValueW(HKEY_LOCAL_MACHINE,REC_REG,REC_VALUE,RRF_RT_REG_DWORD,NULL,&v,&n)==ERROR_SUCCESS&&v==1;}
BOOL vpn_recovery_enable(BOOL enabled){HKEY h;DWORD v=enabled?1:0;if(RegCreateKeyExW(HKEY_LOCAL_MACHINE,REC_REG,0,NULL,0,KEY_SET_VALUE,NULL,&h,NULL)!=ERROR_SUCCESS)return FALSE;LONG rc=RegSetValueExW(h,REC_VALUE,0,REG_DWORD,(BYTE*)&v,sizeof(v));RegCloseKey(h);return rc==ERROR_SUCCESS;}
/* A dedicated Master on the same PC retains ownership of the service. */
static BOOL allowed(void){wchar_t role[32]={0};DWORD n=sizeof(role);LONG r=RegGetValueW(HKEY_LOCAL_MACHINE,REC_REG,L"DedicatedRole",RRF_RT_REG_SZ,NULL,role,&n);return vpn_recovery_enabled()&&(r==ERROR_FILE_NOT_FOUND||(r==ERROR_SUCCESS&&(!*role||!wcscmp(role,L"Agent"))));}
static BOOL cli_path(wchar_t p[MAX_PATH]){wchar_t pf[MAX_PATH];if(FAILED(SHGetFolderPathW(NULL,CSIDL_PROGRAM_FILES,NULL,SHGFP_TYPE_CURRENT,pf)))return FALSE;return swprintf_s(p,MAX_PATH,L"%ls\\Tailscale\\tailscale.exe",pf)>0&&GetFileAttributesW(p)!=INVALID_FILE_ATTRIBUTES;}
/* Fixed executable/arguments, no shell, no raw Auth Key, bounded stdout and
   execution time. CLI exit code may be nonzero for NeedsLogin; parse the
   explicit JSON state in that case. Never record CLI output or URLs. */
static BOOL cli(const wchar_t *args,HANDLE stop,DWORD timeout,char *out,size_t cap,DWORD *exitcode){
 wchar_t exe[MAX_PATH],cmd[2*MAX_PATH+256];SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};HANDLE rd=NULL,wr=NULL,nul=NULL;PROCESS_INFORMATION pi={0};STARTUPINFOW si={0};BOOL ok=FALSE,overflow=FALSE;size_t used=0;*exitcode=(DWORD)-1;if(cap)out[0]=0;
 if(!cap||cancelled(stop)||!cli_path(exe)||swprintf_s(cmd,(sizeof(cmd)/sizeof(cmd[0])),L"\"%ls\" %ls",exe,args)<0)return FALSE;
 if(!CreatePipe(&rd,&wr,&sa,0)||!SetHandleInformation(rd,HANDLE_FLAG_INHERIT,0))goto done;
 nul=CreateFileW(L"NUL",GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,NULL);if(nul==INVALID_HANDLE_VALUE)goto done;
 si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;si.hStdInput=nul;si.hStdOutput=wr;si.hStdError=nul;
 if(!CreateProcessW(exe,cmd,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi))goto done;
 CloseHandle(wr);wr=NULL;ULONGLONG start=GetTickCount64();
 for(;;){DWORD available=0,n=0;char chunk[2048];
  if(PeekNamedPipe(rd,NULL,0,NULL,&available,NULL)&&available){DWORD want=available>sizeof(chunk)?(DWORD)sizeof(chunk):available;if(ReadFile(rd,chunk,want,&n,NULL)&&n){size_t take=n;if(take>cap-1-used){take=cap-1-used;overflow=TRUE;}if(take)memcpy(out+used,chunk,take);used+=take;out[used]=0;}}
  if(cancelled(stop)||GetTickCount64()-start>=timeout){TerminateProcess(pi.hProcess,1);WaitForSingleObject(pi.hProcess,2000);break;}
  if(WaitForSingleObject(pi.hProcess,0)==WAIT_OBJECT_0){if(!available){ok=GetExitCodeProcess(pi.hProcess,exitcode)&&!overflow;break;}}
  else if(!available)WaitForSingleObject(stop,50);
 }
 done:if(pi.hThread)CloseHandle(pi.hThread);if(pi.hProcess)CloseHandle(pi.hProcess);if(rd)CloseHandle(rd);if(wr)CloseHandle(wr);if(nul&&nul!=INVALID_HANDLE_VALUE)CloseHandle(nul);return ok;
}
static BOOL svc_status(SC_HANDLE svc,DWORD *s){SERVICE_STATUS_PROCESS p;DWORD n;if(!QueryServiceStatusEx(svc,SC_STATUS_PROCESS_INFO,(BYTE*)&p,sizeof(p),&n))return FALSE;*s=p.dwCurrentState;return TRUE;}
static BOOL svc_start_type(SC_HANDLE svc,DWORD *type){DWORD n=0;QueryServiceConfigW(svc,NULL,0,&n);if(!n||n>65536)return FALSE;QUERY_SERVICE_CONFIGW *c=HeapAlloc(GetProcessHeap(),0,n);if(!c)return FALSE;BOOL ok=QueryServiceConfigW(svc,c,n,&n);if(ok)*type=c->dwStartType;HeapFree(GetProcessHeap(),0,c);return ok;}
static BOOL wait_svc(SC_HANDLE svc,DWORD target,DWORD ms){ULONGLONG start=GetTickCount64();DWORD s;do{if(!svc_status(svc,&s))return FALSE;if(s==target)return TRUE;Sleep(200);}while(GetTickCount64()-start<ms);return FALSE;}
static int service_probe(SC_HANDLE scm,const wchar_t *name,int absent,int stopped){SC_HANDLE svc=OpenServiceW(scm,name,SERVICE_QUERY_STATUS|SERVICE_QUERY_CONFIG);if(!svc)return GetLastError()==ERROR_SERVICE_DOES_NOT_EXIST?absent:VR_UNKNOWN;DWORD type=0,s=0;int result=VR_UNKNOWN;if(svc_start_type(svc,&type)&&svc_status(svc,&s))result=type==SERVICE_DISABLED?VR_DISABLED:s==SERVICE_RUNNING?VR_RUNNING:s==SERVICE_STOPPED?stopped:VR_STARTING;CloseServiceHandle(svc);return result;}
int vpn_recovery_probe(HANDLE stop,wchar_t ip[64]){
 wchar_t path[MAX_PATH];ip[0]=0;if(!cli_path(path))return VR_MISSING;
 SC_HANDLE scm=OpenSCManagerW(NULL,NULL,SC_MANAGER_CONNECT);if(!scm)return VR_UNKNOWN;
 int state=service_probe(scm,L"Tailscale",VR_MISSING,VR_SERVICE_STOPPED);
 /* Check IP Helper separately; no automatic change to Windows startup policy. */
 int dep=service_probe(scm,L"iphlpsvc",VR_DEPENDENCY,VR_DEPENDENCY);CloseServiceHandle(scm);
 if(state!=VR_RUNNING)return state;if(dep!=VR_RUNNING)return VR_DEPENDENCY;
 char *json=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,65536);DWORD code;if(!json)return VR_UNKNOWN;
 state=cli(L"status --json --peers=false",stop,5000,json,65536,&code)?vpn_backend(json):VR_UNKNOWN;HeapFree(GetProcessHeap(),0,json);
 if(state!=VR_RUNNING)return state;
 char buf[512];if(!cli(L"ip -4",stop,5000,buf,sizeof(buf),&code)||code!=0)return VR_NOIP;
 char *end=strpbrk(buf,"\r\n");if(end)*end=0;struct in_addr addr;if(InetPtonA(AF_INET,buf,&addr)!=1)return VR_NOIP;
 if((ntohl(addr.s_addr)&0xffc00000u)!=0x64400000u)return VR_NOIP;
 if(!InetNtopW(AF_INET,&addr,ip,64))return VR_NOIP;return VR_RUNNING;
}
BOOL vpn_recovery_apply(int action,HANDLE stop){
 if(action==VA_NONE||cancelled(stop)||!allowed())return FALSE;
 HANDLE mutex=CreateMutexW(NULL,FALSE,L"Global\\PhamHungLinkRecovery38");if(!mutex)return FALSE;DWORD wait=WaitForSingleObject(mutex,0);if(wait!=WAIT_OBJECT_0&&wait!=WAIT_ABANDONED){CloseHandle(mutex);return FALSE;}
 BOOL ok=FALSE;SC_HANDLE scm=NULL,svc=NULL;DWORD type=0,s=0;char buf[8192];DWORD code;
 /* Recheck the live state immediately before doing anything disruptive. */
 wchar_t ip[64];int current=vpn_recovery_probe(stop,ip);
 if(cancelled(stop)||!allowed()||current==VR_RUNNING)goto done;
 if((action==VA_RESTART&&current!=VR_NOSTATE)||(action==VA_START&&current!=VR_SERVICE_STOPPED)||(action==VA_UP&&current!=VR_LOGIN&&current!=VR_STOPPED))goto done;
 if(action==VA_RESTART||action==VA_START){
  scm=OpenSCManagerW(NULL,NULL,SC_MANAGER_CONNECT);if(!scm)goto done;
  svc=OpenServiceW(scm,L"Tailscale",SERVICE_QUERY_STATUS|SERVICE_QUERY_CONFIG|SERVICE_START|(action==VA_RESTART?SERVICE_STOP:0));if(!svc||!svc_start_type(svc,&type)||type==SERVICE_DISABLED||!svc_status(svc,&s))goto done;
  if(cancelled(stop)||!allowed())goto done;
  if(action==VA_RESTART){SERVICE_STATUS status;if(s!=SERVICE_RUNNING||!ControlService(svc,SERVICE_CONTROL_STOP,&status))goto done;
   /* Once stopped by us, finish restoring the service even during exit. */
   if(!wait_svc(svc,SERVICE_STOPPED,15000))goto done;
  }else if(s!=SERVICE_STOPPED)goto done;
  if(!StartServiceW(svc,0,NULL)&&GetLastError()!=ERROR_SERVICE_ALREADY_RUNNING)goto done;
  if(!wait_svc(svc,SERVICE_RUNNING,15000))goto done;
 }
 if(cancelled(stop)||!allowed())goto done;
 /* No reset, force-reauth, auth-key or DNS changes. Bare up preserves existing
    preferences; set unattended separately, only after authorized recovery. */
 ok=cli(L"up --timeout=20s",stop,25000,buf,sizeof(buf),&code)&&code==0;
 if(ok&&!cancelled(stop)&&allowed())ok=cli(L"set --unattended=true",stop,8000,buf,sizeof(buf),&code)&&code==0;
 done:if(svc)CloseServiceHandle(svc);if(scm)CloseServiceHandle(scm);ReleaseMutex(mutex);CloseHandle(mutex);return ok;
}
const wchar_t *vpn_recovery_text(int state){switch(state){case VR_IDLE:return L"Chưa cấu hình VPN";case VR_CHECKING:return L"Đang kiểm tra";case VR_MISSING:return L"Chưa cài Tailscale";case VR_SERVICE_STOPPED:return L"Dịch vụ Tailscale đã dừng";case VR_DISABLED:return L"Tailscale bị Disabled";case VR_DEPENDENCY:return L"IP Helper chưa sẵn sàng";case VR_NOSTATE:return L"NoState - chưa khởi tạo";case VR_STARTING:return L"Đang khởi tạo";case VR_LOGIN:return L"Chưa đăng nhập - mở Tailscale để xác thực";case VR_APPROVAL:return L"Chờ phê duyệt thiết bị";case VR_STOPPED:return L"VPN đã ngắt (Stopped)";case VR_RUNNING:return L"VPN có IP";case VR_NOIP:return L"Chưa có IPv4 VPN";case VR_REPAIRING:return L"Đang khôi phục VPN";case VR_LIMIT:return L"Tạm chờ giới hạn thử lại";case VR_FAILED:return L"Khôi phục chưa thành công";case VR_TCP_OK:return L"VPN tới TCP 47321 OK";case VR_TCP_FAIL:return L"VPN có IP nhưng TCP 47321 chưa thông";default:return L"Không đọc được trạng thái Tailscale";}}
void vpn_recovery_log(int state,int action,BOOL ok){HKEY h;SYSTEMTIME t;wchar_t line[256];GetLocalTime(&t);if(swprintf_s(line,256,L"%04u-%02u-%02u %02u:%02u:%02u | state=%d action=%d result=%d | %ls",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,state,action,ok,vpn_recovery_text(state))<0)return;if(RegCreateKeyExW(HKEY_LOCAL_MACHINE,REC_REG,0,NULL,0,KEY_SET_VALUE,NULL,&h,NULL)==ERROR_SUCCESS){RegSetValueExW(h,action?L"LastRecovery38":L"LastStatus38",0,REG_SZ,(BYTE*)line,(DWORD)((wcslen(line)+1)*sizeof(wchar_t)));RegCloseKey(h);}}

/* Local manual enrollment. Only the secret file path is passed to the official
   CLI. The temporary file has an admin/SYSTEM-only DACL, created exclusively
   under the installer-protected Program Files root, and is removed on exit. */
static BOOL key_file(const wchar_t *key,wchar_t path[MAX_PATH]){
 wchar_t pf[MAX_PATH],root[MAX_PATH],hex[33];BYTE rnd[16];char ascii[VPN_KEY_MAX+1];
 PSECURITY_DESCRIPTOR sd=NULL;HANDLE f=INVALID_HANDLE_VALUE;BOOL ok=FALSE;DWORD written=0;size_t n=wcslen(key);path[0]=0;
 if(n>VPN_KEY_MAX||FAILED(SHGetFolderPathW(NULL,CSIDL_PROGRAM_FILES,NULL,SHGFP_TYPE_CURRENT,pf))||swprintf_s(root,MAX_PATH,L"%ls\\PhamHung Link",pf)<0)goto done;
 DWORD a=GetFileAttributesW(root);if(a==INVALID_FILE_ATTRIBUTES||!(a&FILE_ATTRIBUTE_DIRECTORY)||(a&FILE_ATTRIBUTE_REPARSE_POINT))goto done;
 if(!random_bytes(rnd,sizeof(rnd)))goto done;
 for(unsigned i=0;i<16;i++)swprintf_s(hex+i*2,3,L"%02x",(unsigned)rnd[i]);
 if(swprintf_s(path,MAX_PATH,L"%ls\\vpn-enroll-%ls.tmp",root,hex)<0){path[0]=0;goto done;}
 if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(L"O:BAD:P(A;;FA;;;SY)(A;;FA;;;BA)",SDDL_REVISION_1,&sd,NULL)){path[0]=0;goto done;}
 SECURITY_ATTRIBUTES sa={sizeof(sa),sd,FALSE};
 f=CreateFileW(path,GENERIC_WRITE,0,&sa,CREATE_NEW,FILE_ATTRIBUTE_TEMPORARY|FILE_ATTRIBUTE_NOT_CONTENT_INDEXED,NULL);
 if(f==INVALID_HANDLE_VALUE){path[0]=0;goto done;}
 for(size_t i=0;i<n;i++)ascii[i]=(char)key[i];
 ok=WriteFile(f,ascii,(DWORD)n,&written,NULL)&&written==(DWORD)n;
 done:if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);if(sd)LocalFree(sd);SecureZeroMemory(ascii,sizeof(ascii));return ok;
}
int vpn_key_apply(const wchar_t *key,HANDLE stop,int *state,wchar_t ip[64]){
 int result=VK_REJECTED;SC_HANDLE scm=NULL,svc=NULL;HANDLE mutex=NULL;BOOL held=FALSE;wchar_t path[MAX_PATH]=L"",exe[MAX_PATH],args[MAX_PATH+150];char out[8192];DWORD code=0,s=0,type=0;*state=VR_UNKNOWN;ip[0]=0;
 if(cancelled(stop)){result=VK_CANCELLED;goto done;}
 if(!cli_path(exe)){result=VK_MISSING;goto done;}
 mutex=CreateMutexW(NULL,FALSE,L"Global\\PhamHungLinkRecovery38");if(!mutex){result=VK_BUSY;goto done;}
 DWORD wait=WaitForSingleObject(mutex,0);if(wait!=WAIT_OBJECT_0&&wait!=WAIT_ABANDONED){result=VK_BUSY;goto done;}held=TRUE;
 scm=OpenSCManagerW(NULL,NULL,SC_MANAGER_CONNECT);if(!scm){result=VK_SERVICE;goto done;}
 svc=OpenServiceW(scm,L"Tailscale",SERVICE_QUERY_STATUS|SERVICE_QUERY_CONFIG|SERVICE_START);if(!svc){result=GetLastError()==ERROR_SERVICE_DOES_NOT_EXIST?VK_MISSING:VK_SERVICE;goto done;}
 if(!svc_start_type(svc,&type)||!svc_status(svc,&s)){result=VK_SERVICE;goto done;}
 if(type==SERVICE_DISABLED){result=VK_DISABLED;goto done;}
 if(s==SERVICE_STOPPED&&!StartServiceW(svc,0,NULL)&&GetLastError()!=ERROR_SERVICE_ALREADY_RUNNING){result=VK_SERVICE;goto done;}
 if(s!=SERVICE_RUNNING&&!wait_svc(svc,SERVICE_RUNNING,15000)){result=VK_SERVICE;goto done;}
 if(cancelled(stop)){result=VK_CANCELLED;goto done;}
 *state=vpn_recovery_probe(stop,ip);
 int plan=vpn_key_plan(*state);
 if(plan==VK_PLAN_ALREADY){result=VK_ALREADY;goto done;}
 if(plan==VK_PLAN_APPROVAL){result=VK_APPROVAL;goto done;}
 /* Do not reauthenticate a Running profile with missing IPv4, unknown state,
    or broken dependency. NoState/Starting may be transient, let up time out. */
 if(plan!=VK_PLAN_APPLY){result=VK_NOT_READY;goto done;}
 if(!key_file(key,path)){result=VK_STORAGE;goto done;}
 if(swprintf_s(args,(sizeof(args)/sizeof(args[0])),L"up --unattended --accept-dns=false --timeout=45s --auth-key=\"file:%ls\"",path)<0){result=VK_STORAGE;goto done;}
 BOOL ok=cli(args,stop,55000,out,sizeof(out),&code)&&code==0;
 /* Remove the plaintext before follow-up probes, including error paths. */
 if(!DeleteFileW(path)){result=VK_CLEANUP;goto done;}path[0]=0;
 if(cancelled(stop)){result=VK_CANCELLED;goto done;}
 *state=vpn_recovery_probe(stop,ip);
 if(*state==VR_APPROVAL)result=VK_APPROVAL;
 else if(*state==VR_RUNNING)result=VK_OK;
 else result=ok?VK_NOT_READY:VK_REJECTED;
 done:if(*path&&!DeleteFileW(path)&&GetLastError()!=ERROR_FILE_NOT_FOUND)result=VK_CLEANUP;
 if(svc)CloseServiceHandle(svc);if(scm)CloseServiceHandle(scm);if(held)ReleaseMutex(mutex);if(mutex)CloseHandle(mutex);
 SecureZeroMemory(out,sizeof(out));SecureZeroMemory(args,sizeof(args));return result;
}
