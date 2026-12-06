/* Administrative setup helper. Only fixed, local install paths and fixed rules. */
#define COBJMACROS
#include "common.h"
#include <shlobj.h>
#include <aclapi.h>
#include <sddl.h>
#include <iphlpapi.h>
#include <winsvc.h>
#include "firewall.h"
#include "setup_services.h"
#include "setup_task.h"
static wchar_t root[MAX_PATH], path[MAX_PATH];
static BOOL secure_path(const wchar_t *p,BOOL dir,BOOL create){
 DWORD a=GetFileAttributesW(p);PSECURITY_DESCRIPTOR sd=NULL;PACL acl=NULL;PSID owner=NULL;BOOL present=FALSE,def=FALSE,ok=FALSE;
 if(a==INVALID_FILE_ATTRIBUTES&&!create)return GetLastError()==ERROR_FILE_NOT_FOUND||GetLastError()==ERROR_PATH_NOT_FOUND;
 if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(dir?L"O:BAD:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;FRFX;;;BU)":L"O:BAD:P(A;;FA;;;SY)(A;;FA;;;BA)(A;;FRFX;;;BU)",SDDL_REVISION_1,&sd,NULL))return FALSE;
 if(a==INVALID_FILE_ATTRIBUTES){SECURITY_ATTRIBUTES sa={sizeof(sa),sd,FALSE};if(!dir||!CreateDirectoryW(p,&sa))goto end;a=GetFileAttributesW(p);}
 if(a==INVALID_FILE_ATTRIBUTES||(a&FILE_ATTRIBUTE_REPARSE_POINT)||!!(a&FILE_ATTRIBUTE_DIRECTORY)!=!!dir)goto end;
 if(!GetSecurityDescriptorDacl(sd,&present,&acl,&def)||!present||!GetSecurityDescriptorOwner(sd,&owner,&def))goto end;
 DWORD aclerr=SetNamedSecurityInfoW((wchar_t*)p,SE_FILE_OBJECT,OWNER_SECURITY_INFORMATION|DACL_SECURITY_INFORMATION|PROTECTED_DACL_SECURITY_INFORMATION,owner,NULL,acl,NULL);ok=aclerr==ERROR_SUCCESS;if(!ok)fwprintf(stderr,L"SetNamedSecurityInfo failed: %ls (Windows %lu)\n",p,(unsigned long)aclerr);
 end:LocalFree(sd);return ok;
}
static BOOL sub(const wchar_t *name,BOOL dir,BOOL create){return swprintf_s(path,MAX_PATH,L"%ls\\%ls",root,name)>0&&secure_path(path,dir,create);}
static BOOL protect_files(const wchar_t *role){
 if(!secure_path(root,TRUE,TRUE)){fwprintf(stderr,L"Cannot protect installation root: %ls\n",root);return FALSE;}if(!sub(L"scripts",TRUE,TRUE)){fwprintf(stderr,L"Cannot protect scripts directory.\n");return FALSE;}
 if(!wcscmp(role,L"Agent")&&!sub(L"Apps",TRUE,TRUE)){fwprintf(stderr,L"Cannot protect Apps directory.\n");return FALSE;}
 const wchar_t *files[]={L"PhamHung-Agent.exe",L"PhamHung-Master.exe",L"PhamHung-SetupConfig.exe",L"PhamHung-GameUpdate.exe",L"HUONG-DAN-V4.5.md",L"HUONG-DAN-V3.1.md",L"HUONG-DAN-V3.2.md",L"HUONG-DAN-V3.3.md",L"HUONG-DAN-V3.4.md",L"HUONG-DAN-V3.5.md",L"scripts\\Install-Agent.ps1",L"scripts\\Uninstall-Agent.ps1",L"scripts\\Allow-Master-Firewall.ps1",L"scripts\\Prepare-Apps.ps1",L"unins000.exe",L"unins000.dat"};
 for(int i=0;i<(int)(sizeof(files)/sizeof(files[0]));i++)if(!sub(files[i],FALSE,FALSE)){fwprintf(stderr,L"Cannot protect %ls.\n",files[i]);return FALSE;}
 return TRUE;
}
static int firewall(BOOL remove){
 if(swprintf_s(path,MAX_PATH,L"%ls\\PhamHung-Master.exe",root)<0)return 20;
 FirewallReport r;int rc=firewall_configure(path,remove,&r);
 if(!remove)fwprintf(stderr,L"LAN=%d hr=0x%08lX VPN=%d present=%d hr=0x%08lX Public=%d BlockProfiles=0x%08lX\n",r.lan_ok,(unsigned long)r.lan_hr,r.vpn_ok,r.vpn_present,(unsigned long)r.vpn_hr,r.public_active,(unsigned long)r.block_profiles);
 return rc;
}
/* A stalled RPC/COM/ACL operation must not leave Setup waiting forever.
   This watchdog only terminates this one short-lived administrative helper. */
static DWORD WINAPI setup_deadline(LPVOID arg){
 DWORD ms=(DWORD)(ULONG_PTR)arg;Sleep(ms);TerminateProcess(GetCurrentProcess(),124);return 124;
}
static int vpn_ipv4(void){
 ULONG size=16384;IP_ADAPTER_ADDRESSES *a=NULL;DWORD rc=ERROR_BUFFER_OVERFLOW;int result=13;
 for(int attempt=0;attempt<3&&rc==ERROR_BUFFER_OVERFLOW;attempt++){
  if(size>4*1024*1024)break;
  a=HeapAlloc(GetProcessHeap(),0,size);if(!a)break;
  rc=GetAdaptersAddresses(AF_INET,GAA_FLAG_SKIP_ANYCAST|GAA_FLAG_SKIP_MULTICAST|GAA_FLAG_SKIP_DNS_SERVER,NULL,a,&size);
  if(rc==ERROR_BUFFER_OVERFLOW){HeapFree(GetProcessHeap(),0,a);a=NULL;}
 }
 if(a&&rc==NO_ERROR)for(IP_ADAPTER_ADDRESSES *p=a;p;p=p->Next){
  if(p->OperStatus!=IfOperStatusUp)continue;
  BOOL ts=FALSE;const wchar_t *names[]={p->FriendlyName,p->Description};
  for(int j=0;j<2&&!ts;j++)if(names[j])for(const wchar_t *q=names[j];*q;q++)if(!_wcsnicmp(q,L"Tailscale",9)){ts=TRUE;break;}
  if(!ts)continue;
  for(IP_ADAPTER_UNICAST_ADDRESS *u=p->FirstUnicastAddress;u;u=u->Next){
   if(!u->Address.lpSockaddr||u->Address.lpSockaddr->sa_family!=AF_INET||u->Address.iSockaddrLength<sizeof(SOCKADDR_IN))continue;
   uint32_t ip=ntohl(((SOCKADDR_IN*)u->Address.lpSockaddr)->sin_addr.s_addr);
   if((ip&0xffc00000u)==0x64400000u){result=0;break;}
  }
 }
 if(a)HeapFree(GetProcessHeap(),0,a);return result;
}
static int vpn_start_mode(const wchar_t *mode){
 DWORD start=!wcscmp(mode,L"auto")?SERVICE_AUTO_START:!wcscmp(mode,L"demand")?SERVICE_DEMAND_START:!wcscmp(mode,L"disabled")?SERVICE_DISABLED:MAXDWORD;
 if(start==MAXDWORD)return 99;
 SC_HANDLE manager=OpenSCManagerW(NULL,NULL,SC_MANAGER_CONNECT);if(!manager)return 14;
 SC_HANDLE svc=OpenServiceW(manager,L"Tailscale",SERVICE_CHANGE_CONFIG);BOOL ok=svc&&ChangeServiceConfigW(svc,SERVICE_NO_CHANGE,start,SERVICE_NO_CHANGE,NULL,NULL,NULL,NULL,NULL,NULL,NULL);
 if(svc)CloseServiceHandle(svc);CloseServiceHandle(manager);return ok?0:14;
}
int wmain(int argc,wchar_t **argv){
 DWORD limit=(argc==2&&!wcscmp(argv[1],L"vpn-repair"))?180000:90000;
 HANDLE guard=CreateThread(NULL,0,setup_deadline,(LPVOID)(ULONG_PTR)limit,0,NULL);if(!guard)return 125;CloseHandle(guard);
 if(argc==2&&!wcscmp(argv[1],L"vpn-ip"))return vpn_ipv4();
 if(argc==3&&!wcscmp(argv[1],L"vpn-start"))return vpn_start_mode(argv[2]);
 wchar_t pf[MAX_PATH];if(FAILED(SHGetFolderPathW(NULL,CSIDL_PROGRAM_FILES,NULL,SHGFP_TYPE_CURRENT,pf))||swprintf_s(root,MAX_PATH,L"%ls\\PhamHung Link",pf)<0)return 10;if(argc==3&&!wcscmp(argv[1],L"protect")&&(!wcscmp(argv[2],L"Master")||!wcscmp(argv[2],L"Agent")))return protect_files(argv[2])?0:11;if(argc==2&&!wcscmp(argv[1],L"vpn-check"))return setup_vpn_dependencies(FALSE);if(argc==2&&!wcscmp(argv[1],L"vpn-repair"))return setup_vpn_dependencies(TRUE);if(argc==2&&!wcscmp(argv[1],L"agent-task"))return setup_agent_task(root,FALSE);if(argc==2&&!wcscmp(argv[1],L"agent-task-start"))return setup_agent_task(root,TRUE);if(argc==2&&!wcscmp(argv[1],L"firewall"))return firewall(FALSE);if(argc==2&&!wcscmp(argv[1],L"remove-firewall"))return firewall(TRUE);return 99;}
