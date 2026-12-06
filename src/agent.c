#include "common.h"
#include "vpn.h"
#include "vpn_recovery.h"
#include "vpn_key_ui.h"
#include "reconnect.h"
#include "app_launch_policy.h"
#include "app_identity.h"
#include "app_crash_policy.h"
#include <tlhelp32.h>
#include <psapi.h>
#include <commdlg.h>
#include <shlobj.h>
#include <aclapi.h>
#include <stddef.h>
#define REG_AGENT L"Software\\PhamHungLink\\Agent"
#define PATH_LEN 1024
#define ID_BROWSE 100
#define ID_STOP 110
#define ID_START 120
#define ID_LINK 130
#define ID_AUTORUN 132
#define ID_UNLINK 133
#define ID_RECOGNIZE 140
#define ID_VPN_RECOVERY 150
#define ID_VPN_CHECK 151
#define ID_CPU_MENU 152
#define WM_REMOTE (WM_APP+1)
#define WM_AGENT_POWER (WM_APP+2)
#define MAX_PROCS 512
#define MAX_CLOSE 512
typedef struct {DWORD version;wchar_t path[3][PATH_LEN],lan[64],vpn[64],name[64];BYTE key[32],device[16];DWORD automatic[2],linked,autorun;} Config;
typedef struct {DWORD pid;int app;DWORD windows;BOOL game,title_only,force_allowed,trim_allowed;FILETIME born;} Proc;
typedef struct {HANDLE handle;ULONGLONG deadline;BOOL force_allowed,forced,title_only;} Closing;
/* Config and wire layout remain compatible with V3.0/3.1. */
typedef struct { Reply reply; DWORD generation; } RemoteMessage;
static Config cfg;static Report snapshot;static ResourceReport resource_snapshot;static uint64_t vram_snapshot,hung_snapshot;static CRITICAL_SECTION lock;static HANDLE stop_event,wake_event,worker;static volatile LONG connected,network_error;static DWORD generation;static HFONT connection_font;static HBRUSH connection_brush[4];static int shown_state=-1,shown_error=-1;static HWND win,banner,labels[3],paths[3],browse[3],recognize[3],ind[3],stop_btn[3],start_btn[3],net_label[4],net_edit[4],link_btn,unlink_btn,cpu_btn,auto_box,info,foot,foot_detail;static DWORD counts[3],pids[3];static int admin_state[3];static ULONGLONG last_launch[3],launch_verify_deadline[2],launch_retry_after[2],launch_backoff_until[2];static unsigned launch_failures[2],launch_attempts[2];static HANDLE launched[3],launch_job[3];static DWORD auto_game=1;static BOOL choosing;static Proc procs[MAX_PROCS];static int proc_count;static Closing closing[MAX_CLOSE];static int close_count;static BOOL close_pending,close_failed;static ULONGLONG close_deadline;static uint64_t pending_ack;static unsigned absence_streak[3];static int presence[3];static uint64_t last_ack;static DWORD last_result;static BOOL power_pending;static UINT power_flags;static wchar_t local_note[320]=L"Sẵn sàng";static const wchar_t *names[]={L"Liên kết XT",L"Liên kết TINKER",L"Liên kết Mir4global"};
static void note(const wchar_t *s);static DWORD reported_pid(int j);
static volatile LONG game_hold;
static HANDLE vpn_worker,vpn_check_event;
static volatile LONG vpn_status=VR_IDLE;
static HWND vpn_box,vpn_check_btn,vpn_line;
static wchar_t vpn_local_ip[64];
static void vpn_publish(int status,const wchar_t *ip){
 EnterCriticalSection(&lock);wcscpy_s(vpn_local_ip,64,ip);InterlockedExchange(&vpn_status,status);LeaveCriticalSection(&lock);
}
static DWORD WINAPI vpn_monitor(void *unused){
 (void)unused;VpnPolicy policy={0};int previous=-1;BOOL manual=FALSE;HANDLE waits[]={stop_event,vpn_check_event};
 while(WaitForSingleObject(stop_event,0)==WAIT_TIMEOUT){
  wchar_t target[64],ip[64]=L"";BOOL active;DWORD gen;
  EnterCriticalSection(&lock);active=cfg.linked&&*cfg.vpn;wcscpy_s(target,64,cfg.vpn);gen=generation;LeaveCriticalSection(&lock);
  int status=active||manual?vpn_recovery_probe(stop_event,ip):VR_IDLE;
  if(WaitForSingleObject(stop_event,0)!=WAIT_TIMEOUT)break;
  BOOL current;EnterCriticalSection(&lock);current=gen==generation;LeaveCriticalSection(&lock);
  if(!current){policy.streak=0;manual=FALSE;continue;}
  if(status!=previous){vpn_recovery_log(status,VA_NONE,TRUE);previous=status;}
  int action=vpn_action(&policy,status,active&&vpn_recovery_enabled(),InterlockedCompareExchange(&connected,0,0)==LINK_VPN,GetTickCount64());
  if(action!=VA_NONE){
   vpn_attempt(&policy,status,GetTickCount64());vpn_publish(VR_REPAIRING,L"");
   BOOL ok=vpn_recovery_apply(action,stop_event);vpn_recovery_log(status,action,ok);
   if(WaitForSingleObject(stop_event,0)!=WAIT_TIMEOUT)break;
   status=vpn_recovery_probe(stop_event,ip);if(status==VR_RUNNING){SetEvent(wake_event);}else if(!ok&&status==VR_UNKNOWN)status=VR_FAILED;
  }
  /* The original network worker still owns HMAC/route selection. A manual
     TCP probe is read-only and never drives the authenticated status. */
  if(manual&&status==VR_RUNNING&&*target){struct in_addr a;if(InetPtonW(AF_INET,target,&a)==1&&(ntohl(a.s_addr)&0xffc00000u)==0x64400000u){SOCKET test=connect_ip(target);if(test!=INVALID_SOCKET){closesocket(test);status=VR_TCP_OK;}else status=VR_TCP_FAIL;vpn_recovery_log(status,VA_NONE,status==VR_TCP_OK);}}
  vpn_publish(status,ip);manual=FALSE;
  DWORD wait=WaitForMultipleObjects(2,waits,FALSE,15000);if(wait==WAIT_OBJECT_0||wait==WAIT_FAILED)break;manual=wait==WAIT_OBJECT_0+1;
 }return 0;
}

static int token_admin_state(HANDLE p){HANDLE t=NULL;TOKEN_ELEVATION e={0};DWORD n=0;int state=-1;if(OpenProcessToken(p,TOKEN_QUERY,&t)){if(GetTokenInformation(t,TokenElevation,&e,sizeof(e),&n))state=e.TokenIsElevated?1:0;CloseHandle(t);}return state;}
static BOOL current_process_admin(void){return token_admin_state(GetCurrentProcess())==1;}
static void terminate_tracked_launch(int j){if(j<0||j>1)return;if(launch_job[j])TerminateJobObject(launch_job[j],1);else if(launched[j])TerminateProcess(launched[j],1);}
static void launch_verify_clear(int j,BOOL success){if(j<0||j>1)return;launch_verify_deadline[j]=0;launch_retry_after[j]=0;launch_attempts[j]=0;if(success){launch_failures[j]=0;launch_backoff_until[j]=0;}}
static void launch_verify_fail(int j,const wchar_t *reason){wchar_t text[320];if(j<0||j>1)return;launch_failures[j]++;if(launch_attempts[j]<app_launch_retry_budget(launch_failures[j]-1u)){launch_attempts[j]++;launch_retry_after[j]=GetTickCount64()+3000;launch_verify_deadline[j]=0;last_launch[j]=GetTickCount64()-12000;swprintf_s(text,320,L"%ls chưa chạy quyền Administrator. Đang phục hồi tự động (lần %u).",names[j],launch_attempts[j]);note(text);return;}launch_backoff_until[j]=GetTickCount64()+app_launch_cooldown_ms(launch_failures[j]);launch_verify_deadline[j]=0;launch_retry_after[j]=0;launch_attempts[j]=0;swprintf_s(text,320,L"%ls mở không đúng quyền Administrator (%ls). Tạm chờ %u giây rồi thử lại.",names[j],reason,app_launch_cooldown_ms(launch_failures[j])/1000u);note(text);}
static void launch_verify_tick(void){ULONGLONG now=GetTickCount64();for(int j=0;j<2;j++){if(launch_retry_after[j]&&now>=launch_retry_after[j])launch_retry_after[j]=0;if(!launch_verify_deadline[j])continue;if(reported_pid(j)&&admin_state[j]==1){launch_verify_clear(j,TRUE);continue;}if(reported_pid(j)&&admin_state[j]==0){terminate_tracked_launch(j);launch_verify_fail(j,L"đã xác minh");continue;}if(now>=launch_verify_deadline[j]){terminate_tracked_launch(j);launch_verify_fail(j,L"không xác minh kịp");}}}
static void vpn_update_ui(void){
 wchar_t ip[64],line[256];int status;EnterCriticalSection(&lock);wcscpy_s(ip,64,vpn_local_ip);status=(int)InterlockedCompareExchange(&vpn_status,0,0);LeaveCriticalSection(&lock);
 swprintf_s(line,256,L"VPN: %ls%ls%ls",vpn_recovery_text(status),*ip?L" | ":L"",ip);SetWindowTextW(vpn_line,line);
}
static BOOL save_config(void){return save_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"Config",(const BYTE*)&cfg,sizeof(cfg));}
static void wake_network(void){
 EnterCriticalSection(&lock);generation++;InterlockedExchange(&connected,LINK_NONE);InterlockedExchange(&network_error,NET_TRY);LeaveCriticalSection(&lock);
 if(wake_event)SetEvent(wake_event);
}
static BOOL publish_config(Config *next){BOOL ok,changed=FALSE;EnterCriticalSection(&lock);Config prev=cfg;cfg=*next;ok=save_config();if(!ok)cfg=prev;else if(prev.linked!=cfg.linked||wcscmp(prev.lan,cfg.lan)||wcscmp(prev.vpn,cfg.vpn)||wcscmp(prev.name,cfg.name)||memcmp(prev.key,cfg.key,32)){generation++;InterlockedExchange(&connected,LINK_NONE);InterlockedExchange(&network_error,NET_TRY);changed=TRUE;}LeaveCriticalSection(&lock);if(changed&&wake_event)SetEvent(wake_event);SecureZeroMemory(&prev,sizeof(prev));return ok;}
typedef struct {wchar_t value[4][65];} UiDraft;
static UiDraft previous_draft;
static void restore_draft(void){if(load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"Draft31",(BYTE*)&previous_draft,sizeof(previous_draft))){for(int i=0;i<4;i++){previous_draft.value[i][i==3?64:63]=0;SetWindowTextW(net_edit[i],previous_draft.value[i]);}}else for(int i=0;i<4;i++)GetWindowTextW(net_edit[i],previous_draft.value[i],65);}
static void save_draft(void){UiDraft d={0};for(int i=0;i<4;i++)GetWindowTextW(net_edit[i],d.value[i],65);if(memcmp(&d,&previous_draft,sizeof(d))&&save_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"Draft31",(BYTE*)&d,sizeof(d)))previous_draft=d;SecureZeroMemory(&d,sizeof(d));}
static void note(const wchar_t *s){wcsncpy_s(local_note,320,s,_TRUNCATE);SetWindowTextW(info,local_note);}
static DWORD automatic_for(int j){return j==2?auto_game:cfg.automatic[j];}
static BOOL set_game_auto(DWORD value){if(!save_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"AutoGame35",(const BYTE*)&value,sizeof(value)))return FALSE;auto_game=value;return TRUE;}
static void sync_buttons(void){for(int j=0;j<3;j++){EnableWindow(stop_btn[j],automatic_for(j)!=0&&!power_pending);EnableWindow(start_btn[j],automatic_for(j)==0&&!power_pending&&!InterlockedCompareExchange(&game_hold,0,0));}SendMessageW(auto_box,BM_SETCHECK,cfg.autorun?BST_CHECKED:BST_UNCHECKED,0);}
static BOOL final_path(const wchar_t *path,wchar_t *out,DWORD cap){HANDLE f=CreateFileW(path,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);if(f==INVALID_HANDLE_VALUE)return FALSE;DWORD n=GetFinalPathNameByHandleW(f,out,cap,FILE_NAME_NORMALIZED);CloseHandle(f);return n>0&&n<cap;}
static BOOL query_image(HANDLE p,wchar_t *out){DWORD n=PATH_LEN;return QueryFullProcessImageNameW(p,0,out,&n);}
static BOOL eq_path(const wchar_t *a,const wchar_t *b){return *a&&*b&&!_wcsicmp(a,b);}
static BOOL same_image(const wchar_t *a,const wchar_t *b){
 if(eq_path(a,b))return TRUE;
 wchar_t x[PATH_LEN],y[PATH_LEN];return *a&&*b&&final_path(a,x,PATH_LEN)&&final_path(b,y,PATH_LEN)&&eq_path(x,y);
}
static const wchar_t *image_base(const wchar_t *path){const wchar_t *p=wcsrchr(path,L'\\');return p?p+1:path;}
static BOOL same_session(DWORD pid){DWORD a,b;return ProcessIdToSessionId(GetCurrentProcessId(),&a)&&ProcessIdToSessionId(pid,&b)&&a==b;}
static DWORD reported_pid(int j){return pids[j];}
static DWORD reported_windows(int j){return counts[j];}
static void scan(void);
/* Require SYSTEM or Administrators ownership and no write ACE for other identities. */
static BOOL protected_acl(wchar_t *path){
 PSECURITY_DESCRIPTOR sd=NULL;PSID owner=NULL;PACL dacl=NULL;BYTE admin[SECURITY_MAX_SID_SIZE],system[SECURITY_MAX_SID_SIZE];DWORD as=sizeof(admin),ss=sizeof(system);BOOL ok=FALSE;
 if(!CreateWellKnownSid(WinBuiltinAdministratorsSid,NULL,admin,&as)||!CreateWellKnownSid(WinLocalSystemSid,NULL,system,&ss))return FALSE;
 if(GetNamedSecurityInfoW(path,SE_FILE_OBJECT,OWNER_SECURITY_INFORMATION|DACL_SECURITY_INFORMATION,&owner,NULL,&dacl,NULL,&sd)!=ERROR_SUCCESS)goto done;
 if(!owner||!dacl||(!EqualSid(owner,admin)&&!EqualSid(owner,system)))goto done;
 for(DWORD i=0;i<dacl->AceCount;i++){void *raw=NULL;if(!GetAce(dacl,i,&raw))goto done;ACE_HEADER *head=raw;if(head->AceType==ACCESS_DENIED_ACE_TYPE)continue;if(head->AceType!=ACCESS_ALLOWED_ACE_TYPE)goto done;ACCESS_ALLOWED_ACE *ace=raw;PSID sid=&ace->SidStart;DWORD write=FILE_WRITE_DATA|FILE_APPEND_DATA|FILE_WRITE_EA|FILE_WRITE_ATTRIBUTES|FILE_DELETE_CHILD|DELETE|WRITE_DAC|WRITE_OWNER|GENERIC_WRITE|GENERIC_ALL;
  if((ace->Mask&write)&&!EqualSid(sid,admin)&&!EqualSid(sid,system))goto done;
 }ok=TRUE;
 done:if(sd)LocalFree(sd);return ok;
}
#include "app_security.h"
/* Keep the process handle and (when supported) an unrestricted job for its descendants.
   No kill-on-close, no forced termination on normal Agent exit. */
static void job_name(int j,wchar_t name[96]){
 static const wchar_t hex[]=L"0123456789ABCDEF";wchar_t id[33];
 for(int k=0;k<16;k++){id[2*k]=hex[cfg.device[k]>>4];id[2*k+1]=hex[cfg.device[k]&15];}id[32]=0;
 swprintf_s(name,96,L"Global\\PhamHungLinkApp35-%ls-%d",id,j);
}
static volatile LONG tool_opt;
static BOOL tool_job_games_only(HANDLE job);
static BOOL tracked_active(int j){
 if(launched[j]){
  DWORD state=WaitForSingleObject(launched[j],0);
  if(state!=WAIT_OBJECT_0)return TRUE;
  CloseHandle(launched[j]);launched[j]=NULL;
 }
 if(!launch_job[j]&&*cfg.path[j]){
  wchar_t name[96];job_name(j,name);launch_job[j]=OpenJobObjectW(JOB_OBJECT_QUERY,FALSE,name);
  if(!launch_job[j]&&GetLastError()!=ERROR_FILE_NOT_FOUND)return TRUE;
 }
 if(launch_job[j]){
  JOBOBJECT_BASIC_ACCOUNTING_INFORMATION info={0};
  if(!QueryInformationJobObject(launch_job[j],JobObjectBasicAccountingInformation,&info,sizeof(info),NULL))return TRUE;
  if(info.ActiveProcesses&&!((j==0||(j==1&&InterlockedCompareExchange(&tool_opt,0,0)))&&!xt_job_blocks(j,InterlockedCompareExchange(&tool_opt,0,0),tool_job_games_only(launch_job[j]))))return TRUE;
  CloseHandle(launch_job[j]);launch_job[j]=NULL;
 }
 return FALSE;
}
/* All operations consume the same process identity rules. A fresh scan is used
   under the launch mutex as well, including processes found after Agent restart. */
#include "app_profile.h"
#include "app_scan.h"
/* Opt-in TOOL MIR only: do not count a job containing exclusively verified
   game processes as a running XT/TINKER launcher. Never terminate the job. */
static BOOL tool_job_games_only(HANDLE job){
 const DWORD cap=(DWORD)(offsetof(JOBOBJECT_BASIC_PROCESS_ID_LIST,ProcessIdList)+MAX_PROCS*sizeof(ULONG_PTR));
 JOBOBJECT_BASIC_PROCESS_ID_LIST *ids=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,cap);if(!ids)return FALSE;
 BOOL ok=QueryInformationJobObject(job,JobObjectBasicProcessIdList,ids,cap,NULL)&&ids->NumberOfAssignedProcesses==ids->NumberOfProcessIdsInList&&ids->NumberOfProcessIdsInList>0&&ids->NumberOfProcessIdsInList<=MAX_PROCS;
 for(DWORD i=0;ok&&i<ids->NumberOfProcessIdsInList;i++){if(ids->ProcessIdList[i]>MAXDWORD){ok=FALSE;break;}DWORD pid=(DWORD)ids->ProcessIdList[i];HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);if(!h){ok=FALSE;break;}wchar_t path[PATH_LEN],actual[PATH_LEN],normalized[PATH_LEN],root[PATH_LEN];
  BOOL game=WaitForSingleObject(h,0)==WAIT_TIMEOUT&&same_session(pid)&&same_user(h)&&query_image(h,path)&&final_path(path,actual,PATH_LEN)&&(app_game_force_image(image_base(path))||same_image(path,cfg.path[2])||(profile_valid(2)&&eq_path(actual,profile[2].image)));
  for(int j=0;game&&j<2;j++)if(app_location(cfg.path[j],normalized,root)&&(app_in_package(path,root)||eq_path(path,root)))game=FALSE;
  CloseHandle(h);if(!game)ok=FALSE;
 }
 HeapFree(GetProcessHeap(),0,ids);return ok;
}
#include "app_crash_recovery.h"
static int app_presence(int j){scan();return presence[j];}
static BOOL launch_app(int j){
 /* Serialize this application's own launches across Agent sessions; never wait on UI. */
 HANDLE guard=CreateMutexW(NULL,FALSE,L"Global\\PhamHungLinkLaunch35");if(!guard)return FALSE;
 DWORD wait=WaitForSingleObject(guard,0);if(wait!=WAIT_OBJECT_0&&wait!=WAIT_ABANDONED){CloseHandle(guard);return FALSE;}
 BOOL ok=FALSE;
 BOOL tracked=tracked_active(j);int enabled=automatic_for(j)!=0,configured=*cfg.path[j]!=0,blocked=power_pending||close_pending||close_count||choosing||(j==1&&crash_launch_blocked());
 int presence=enabled&&configured&&!blocked&&!tracked?app_presence(j):APP_UNKNOWN;ULONGLONG now=GetTickCount64();
 if(j<2&&launch_backoff_until[j]&&now<launch_backoff_until[j])goto done;
 if(j<2&&launch_retry_after[j]&&now<launch_retry_after[j])goto done;
 if(!app_may_launch(enabled,configured,blocked,tracked,presence,GetTickCount64()-last_launch[j]))goto done;
 last_launch[j]=GetTickCount64();
 if(j<2&&!current_process_admin()){note(L"Agent không có quyền Administrator; không thể ép XT/TINKER chạy Admin.");goto done;}
 if(!approved(cfg.path[j])){note(L"EXE chưa được bảo vệ. Bấm Chọn EXE để thiết lập quyền trong Apps.");goto done;}
 /* Recheck immediately after potentially slow ACL validation. */
 if(app_presence(j)!=APP_ABSENT||!profile_permits(j)||(j==1&&crash_launch_blocked()))goto done;
 wchar_t cmd[PATH_LEN+4],dir[PATH_LEN];wcscpy_s(dir,PATH_LEN,cfg.path[j]);wchar_t *b=wcsrchr(dir,L'\\');if(!b)goto done;*b=0;
 swprintf_s(cmd,PATH_LEN+4,L"\"%ls\"",cfg.path[j]);STARTUPINFOW si={0};PROCESS_INFORMATION pi={0};si.cb=sizeof(si);
 AppProfile old_profile=profile[j];learn_reset(j);if(!profile_begin(j)){note(L"Không lưu được trạng thái mở thử; không khởi chạy EXE.");goto done;}
 if(!CreateProcessW(cfg.path[j],cmd,NULL,NULL,FALSE,CREATE_SUSPENDED,NULL,dir,&si,&pi)){DWORD error=GetLastError();profile_store(j,&old_profile);wchar_t e[160];swprintf_s(e,160,L"Không mở được %ls (lỗi %lu)",names[j],error);note(e);goto done;}
 if(j<2&&token_admin_state(pi.hProcess)!=1){TerminateProcess(pi.hProcess,1);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);launch_verify_fail(j,L"tiến trình vừa tạo");goto done;}
 launched[j]=pi.hProcess;wchar_t name[96];job_name(j,name);HANDLE job=CreateJobObjectW(NULL,name);
 if(job){if(AssignProcessToJobObject(job,pi.hProcess))launch_job[j]=job;else CloseHandle(job);}
 if(ResumeThread(pi.hThread)==(DWORD)-1){TerminateProcess(pi.hProcess,1);note(L"Không tiếp tục được tiến trình vừa tạo.");}
 else{ok=TRUE;if(j<2){launch_verify_deadline[j]=GetTickCount64()+10000;launch_retry_after[j]=0;}}
 CloseHandle(pi.hThread);
 /* Observe a verified identity immediately, not only at the next UI timer. */
 if(ok)scan();
 done:ReleaseMutex(guard);CloseHandle(guard);return ok;
}

static int connection_state(void){LONG c=InterlockedCompareExchange(&connected,0,0);return link_view(cfg.linked,c);}
static void update_ui(void){for(int j=0;j<3;j++){wchar_t b[160];const wchar_t *state=j==0&&xt_uncertain&&!xt_visible?L"● XT CHƯA XÁC MINH":j==0&&xt_members&&!xt_visible?L"● XT CHẠY NGẦM":reported_pid(j)?(j<2?(admin_state[j]==1?L"● ONLINE | ADMIN":admin_state[j]==0?L"● ONLINE | NON-ADMIN":L"● ONLINE"):L"● ONLINE"):presence[j]==APP_UNKNOWN&&(*cfg.path[j]||j==2)?L"● CHƯA XÁC ĐỊNH":L"● OFFLINE";swprintf_s(b,160,L"%ls | %u cửa sổ | PID %u",state,reported_windows(j),reported_pid(j));SetWindowTextW(ind[j],b);InvalidateRect(ind[j],NULL,TRUE);}sync_buttons();
 int state=connection_state(),err=(int)InterlockedCompareExchange(&network_error,0,0);
 BOOL view_changed=state!=shown_state;if(view_changed){shown_state=state;static const wchar_t *text[]={L"● CHƯA LIÊN KẾT",L"● ĐÃ XÁC THỰC QUA LAN",L"● ĐÃ XÁC THỰC QUA VPN",L"● ĐANG KẾT NỐI LẠI"};SetWindowTextW(foot,text[state]);InvalidateRect(foot,NULL,TRUE);}
 if(view_changed||err!=shown_error){const wchar_t *detail=state==0?L"Nhập IP, tên và khóa riêng để liên kết.":state==1||state==2?L"Đã xác thực máy chính • Tự kết nối lại khi mất mạng.":err==NET_TCP?L"Không mở được TCP 47321. Kiểm tra IP, Master và Firewall.":err==NET_HANDSHAKE?L"Máy chính chưa phản hồi giao thức. Đang thử lại.":err==NET_AUTH?L"Không xác thực được phản hồi. Kiểm tra tên và khóa riêng.":L"Đang thử LAN / VPN theo cấu hình đã lưu.";SetWindowTextW(foot_detail,detail);}
 shown_state=state;shown_error=err;vpn_update_ui();
}
#include "app_control.h"
#include "xt_recovery.h"
#include "app_resources.h"
#include "tool_sync_agent.h"
#include "game_update_agent.h"
#define PH_RS_AGENT_IMPLEMENTATION
#include "render_scale.h"
#undef PH_RS_AGENT_IMPLEMENTATION
#define PH_WATCHDOG56_AGENT
#include "vram_recovery.h"
#undef PH_WATCHDOG56_AGENT
static void update_snapshot(void){ResourceReport sample=resource_sample();if(cpu_btn){const wchar_t *label=sample.cpu_mode?L"Tối ưu CPU (Below Normal) - ON":L"Tối ưu CPU (Below Normal)";wchar_t old[80];GetWindowTextW(cpu_btn,old,80);if(wcscmp(old,label))SetWindowTextW(cpu_btn,label);}EnterCriticalSection(&lock);resource_snapshot=sample;vram_snapshot=vram_count();hung_snapshot=wd_count();resource_snapshot.cpu_mode=gu_pack(sample.cpu_mode,gu_status());snapshot.magic=MAGIC;memcpy(snapshot.device,cfg.device,16);wcscpy_s(snapshot.name,64,cfg.name);snapshot.uptime=GetTickCount64();for(int j=0;j<3;j++){snapshot.windows[j]=reported_windows(j);snapshot.pids[j]=reported_pid(j);}memcpy(snapshot.automatic,cfg.automatic,sizeof(cfg.automatic));snapshot.ack=last_ack;snapshot.result=last_result;LeaveCriticalSection(&lock);}
static BOOL enable_shutdown(void){HANDLE t=NULL;TOKEN_PRIVILEGES tp={0};if(!OpenProcessToken(GetCurrentProcess(),TOKEN_ADJUST_PRIVILEGES|TOKEN_QUERY,&t))return FALSE;BOOL ok=LookupPrivilegeValueW(NULL,SE_SHUTDOWN_NAME,&tp.Privileges[0].Luid);if(ok){tp.PrivilegeCount=1;tp.Privileges[0].Attributes=SE_PRIVILEGE_ENABLED;SetLastError(ERROR_SUCCESS);ok=AdjustTokenPrivileges(t,FALSE,&tp,0,NULL,NULL)&&GetLastError()==ERROR_SUCCESS;}CloseHandle(t);return ok;}
static BOOL perform(DWORD cmd){if(rs_is_command(cmd))return rs_remote(cmd);if(cmd==CMD_GAME_STOP)return gu_stop();if(gu_busy(gu_status())||game_helper)return FALSE;if(cmd==CMD_GAME_UPDATE)return gu_begin();BOOL resume=gu_held()&&cmd>=CMD_START_X&&cmd<=CMD_START_ALL;if(resume&&(game_helper||gu_other_helper()))return FALSE;Config n=cfg;switch(cmd){case CMD_PAUSE_X:n.automatic[0]=0;break;case CMD_PAUSE_T:n.automatic[1]=0;break;case CMD_PAUSE_ALL:case CMD_CLOSE_ALL:case CMD_UPDATE:n.automatic[0]=n.automatic[1]=0;break;case CMD_START_X:n.automatic[0]=1;break;case CMD_START_T:n.automatic[1]=1;break;case CMD_START_ALL:n.automatic[0]=n.automatic[1]=1;break;case CMD_TRIM:case CMD_RAM_CPU:case CMD_CPU_RESTORE:return FALSE;case CMD_CPU_OPTIMIZE:return priority_command(TRUE);case CMD_REBOOT:case CMD_SHUTDOWN:if(power_pending||!enable_shutdown())return FALSE;power_flags=cmd==CMD_REBOOT?EWX_REBOOT:EWX_POWEROFF;power_pending=TRUE;SetTimer(win,2,6000,NULL);note(L"Đã nhận lệnh nguồn; Windows sẽ xử lý sau vài giây.");sync_buttons();return TRUE;default:return FALSE;}if((cmd==CMD_CLOSE_ALL||cmd==CMD_UPDATE)&&!set_game_auto(0)){note(L"Không lưu được trạng thái tự động Mir4; lệnh bị từ chối.");return FALSE;}if(!publish_config(&n)){note(L"Không lưu được trạng thái; lệnh bị từ chối.");return FALSE;}if(resume&&!gu_release()){gu_pause();note(L"UPDATE GAME: không lưu được trạng thái tiếp tục; giữ dừng.");return FALSE;}if(cmd>=CMD_START_X&&cmd<=CMD_START_ALL){last_launch[0]=last_launch[1]=0;if(cmd==CMD_START_X||cmd==CMD_START_ALL){xt_recovery.watching=0;xt_recovery.attempted=0;}if(cmd==CMD_START_T||cmd==CMD_START_ALL)crash_resume();}sync_buttons();if(cmd==CMD_CLOSE_ALL||cmd==CMD_UPDATE)return close_apps();note(L"Đã cập nhật chế độ tự động. Nếu chưa xác định được EXE thật, bấm Nhận diện.");return TRUE;}
/* A successful HMAC exchange, not merely an open socket, drives the green/blue status.
   Associate every result with the applied configuration generation. */
static BOOL exchange(const wchar_t *ip,const Config *c,Report *r,ResourceReport *resources,uint64_t closed,uint64_t hung,DWORD gen,LONG *error){
 SOCKET sock=connect_ip(ip);*error=NET_TCP;if(sock==INVALID_SOCKET)return FALSE;
 Challenge ch={0};Reply rp={0};BOOL ok=FALSE;*error=NET_HANDSHAKE;
 if(!io_all(sock,&ch,sizeof(ch),FALSE)||ch.magic!=MAGIC)goto done;
 BOOL extended=resource_challenge(ch.nonce),game_cap=extended&&gu_challenge(ch.nonce),tool_cap=extended&&!gu_held()&&tool_challenge(ch.nonce)&&InterlockedCompareExchange(&tool_opt,0,0)&&!InterlockedCompareExchange(&tool_blocked,0,0);BOOL vram_cap=extended&&vram_challenge(ch.nonce);BOOL hung_cap=vram_cap&&wd_challenge(ch.nonce);r->magic=hung_cap?(tool_cap?MAGIC_HUNG_TOOL:MAGIC_HUNG_RESOURCE):vram_cap?(tool_cap?MAGIC_VRAM_TOOL:MAGIC_VRAM_RESOURCE):tool_cap?MAGIC_TOOL_SYNC:extended?MAGIC_RESOURCE:MAGIC;memcpy(r->server,ch.nonce,32);
 if(!random_bytes(r->client,32))goto done;rs_mark_client(r->client);
 if(!sign_data(c->key,r,(ULONG)offsetof(Report,tag),r->tag)||!io_all(sock,r,sizeof(*r),TRUE))goto done;
 if(extended){ResourceReport ext=*resources;if(!game_cap)ext.cpu_mode&=1u;else if(!gu_v2_challenge(ch.nonce))ext.cpu_mode=gu_legacy(ext.cpu_mode);memcpy(ext.report_tag,r->tag,32);if(!sign_data(c->key,&ext,(ULONG)offsetof(ResourceReport,tag),ext.tag)||!io_all(sock,&ext,sizeof(ext),TRUE))goto done;}
 if(vram_cap){VramReport vr={0};memcpy(vr.report_tag,r->tag,32);vr.closed=closed;if(!sign_data(c->key,&vr,(ULONG)offsetof(VramReport,tag),vr.tag)||!io_all(sock,&vr,sizeof(vr),TRUE))goto done;}
 if(hung_cap){HungReport hr={0};memcpy(hr.report_tag,r->tag,32);hr.closed=hung;if(!sign_data(c->key,&hr,(ULONG)offsetof(HungReport,tag),hr.tag)||!io_all(sock,&hr,sizeof(hr),TRUE))goto done;}
 if(!io_all(sock,&rp,sizeof(rp),FALSE))goto done;
 *error=NET_AUTH;
 if(rp.magic!=MAGIC||memcmp(rp.server,ch.nonce,32)||memcmp(rp.client,r->client,32)||rp.command>CMD_MAX||(rp.command==CMD_GAME_UPDATE&&!game_cap)||(rp.command==CMD_GAME_STOP&&(!game_cap||!gu_v2_challenge(ch.nonce)))||(rp.command==CMD_TOOL_SYNC&&!tool_cap)||(!extended&&resource_command(rp.command))||((rp.command==0)!=(rp.id==0))||!check_tag(c->key,&rp,(ULONG)offsetof(Reply,tag),rp.tag))goto done;
 ok=TRUE;*error=NET_TRY;
 if(rp.command==CMD_TOOL_SYNC){tool_agent_transfer(sock,c,&rp,gen);goto done;}
 if(rp.id){RemoteMessage *m=HeapAlloc(GetProcessHeap(),0,sizeof(*m));if(m){m->reply=rp;m->generation=gen;if(!PostMessageW(win,WM_REMOTE,0,(LPARAM)m))HeapFree(GetProcessHeap(),0,m);}}
 done:closesocket(sock);return ok;
}
static DWORD WINAPI network(void *unused){
 (void)unused;HANDLE waits[]={stop_event,wake_event};
 while(WaitForSingleObject(stop_event,0)==WAIT_TIMEOUT){
  Config c;Report r;ResourceReport resources;uint64_t closed,hung;DWORD gen;EnterCriticalSection(&lock);c=cfg;r=snapshot;resources=resource_snapshot;closed=vram_snapshot;hung=hung_snapshot;gen=generation;LeaveCriticalSection(&lock);
  /* Never sign a stale snapshot name after the UI changes pairing. */
  wcscpy_s(r.name,NAME_LEN,c.name);memcpy(r.device,c.device,16);
  LONG lan_error=NET_TRY,vpn_error=NET_TRY;BOOL lan_ok=FALSE,vpn_ok=FALSE;
  if(c.linked){
   if(*c.lan)lan_ok=exchange(c.lan,&c,&r,&resources,closed,hung,gen,&lan_error);
   if(!lan_ok&&WaitForSingleObject(stop_event,0)==WAIT_TIMEOUT&&*c.vpn)vpn_ok=exchange(c.vpn,&c,&r,&resources,closed,hung,gen,&vpn_error);
  }
  LONG state=link_route(c.linked,lan_ok,vpn_ok),err=link_error(state,lan_error,vpn_error);
  EnterCriticalSection(&lock);if(link_current(gen,generation)){InterlockedExchange(&connected,state);InterlockedExchange(&network_error,err);}LeaveCriticalSection(&lock);
  SecureZeroMemory(&c,sizeof(c));
  DWORD wait=WaitForMultipleObjects(2,waits,FALSE,2500);if(wait==WAIT_OBJECT_0||wait==WAIT_FAILED)break;
 }return 0;
}
#include "app_picker.h"
static void select_file(int j){
 wchar_t path[PATH_LEN]=L"",pf[MAX_PATH],initial[PATH_LEN];OPENFILENAMEW of={0};of.lStructSize=sizeof(of);of.hwndOwner=win;of.lpstrFile=path;of.nMaxFile=PATH_LEN;of.lpstrFilter=L"Chương trình (*.exe)\0*.exe\0\0";of.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_NODEREFERENCELINKS;
 if(SUCCEEDED(SHGetFolderPathW(NULL,CSIDL_PROGRAM_FILES,NULL,SHGFP_TYPE_CURRENT,pf))&&swprintf_s(initial,PATH_LEN,L"%ls\\PhamHung Link\\Apps",pf)>0)of.lpstrInitialDir=initial;
 choosing=TRUE;
 if(!GetOpenFileNameW(&of))goto done;
 if(!_wcsicmp(image_base(path),L"PhamHung-Agent.exe")||!_wcsicmp(image_base(path),L"PhamHung-Master.exe")||!_wcsicmp(image_base(path),L"PhamHung-SetupConfig.exe")||!_wcsicmp(image_base(path),L"PhamHung-GameUpdate.exe")){message(win,L"Không chọn chương trình PhamHung Link làm ứng dụng tự mở.");goto done;}
 for(int i=0;i<3;i++)if(i!=j&&same_image(cfg.path[i],path)){message(win,L"Không chọn cùng một EXE cho hai liên kết.");goto done;}
 scan();if(!same_image(cfg.path[j],path)&&(tracked_active(j)||presence[j]==APP_PRESENT)){message(win,L"Hãy dừng tự động và đóng phiên đang được theo dõi trước khi đổi EXE.");goto done;}
 if(!approve_selection(win,path))goto done;
 BOOL changed=!same_image(cfg.path[j],path);
 Config n=cfg;wcscpy_s(n.path[j],PATH_LEN,path);
 if(!publish_config(&n)){message(win,L"Không lưu được cấu hình.");goto done;}
 if(changed){ZeroMemory(&profile[j],sizeof(profile[j]));learn_reset(j);AppProfile fresh=profile_base(j);if(!profile_store(j,&fresh))note(L"Không lưu được hồ sơ mới; cần nhận diện thủ công.");}
 SetWindowTextW(paths[j],path);last_launch[j]=GetTickCount64();absence_streak[j]=0;scan();update_ui();update_snapshot();
 if(!profile_permits(j)&&presence[j]!=APP_PRESENT){note(L"Đã liên kết. Bấm Nhận diện để chọn ứng dụng đang chạy hoặc xác nhận mở thử.");}else note(L"Đã liên kết EXE. Chỉ tự mở khi đã xác minh không có tiến trình đang chạy.");
 done:choosing=FALSE;
}
static void link_now(void){Config n=cfg;wchar_t key[65];GetWindowTextW(net_edit[0],n.lan,64);GetWindowTextW(net_edit[1],n.vpn,64);GetWindowTextW(net_edit[2],n.name,64);GetWindowTextW(net_edit[3],key,65);if((!*n.lan&&!*n.vpn)||(*n.lan&&!valid_ip(n.lan))||(*n.vpn&&!valid_ip(n.vpn))||!valid_name(n.name)||!key_parse(key,n.key)){message(win,L"Nhập tên chính xác, ít nhất một IP IPv4 và khóa riêng 64 ký tự từ máy chính.");return;}n.linked=1;if(!publish_config(&n)){message(win,L"Không lưu được cấu hình.");return;}save_draft();note(L"Đã lưu cấu hình liên kết.");update_snapshot();wake_network();update_ui();}
static BOOL task_toggle(BOOL enable){wchar_t sys[MAX_PATH],exe[MAX_PATH+32],cmd[256];if(!GetSystemDirectoryW(sys,MAX_PATH))return FALSE;swprintf_s(exe,MAX_PATH+32,L"%ls\\schtasks.exe",sys);swprintf_s(cmd,256,L"schtasks.exe /Change /TN \"PhamHungLink-Agent\" /%ls",enable?L"ENABLE":L"DISABLE");STARTUPINFOW si={0};PROCESS_INFORMATION pi={0};si.cb=sizeof(si);if(!CreateProcessW(exe,cmd,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&si,&pi))return FALSE;DWORD ec=1;if(WaitForSingleObject(pi.hProcess,5000)==WAIT_OBJECT_0)GetExitCodeProcess(pi.hProcess,&ec);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return ec==0;}
static void layout(int w,int h){(void)h;place(banner,12,10,w-24,66);for(int j=0;j<3;j++){int y=82+j*72;place(labels[j],12,y,155,24);place(paths[j],164,y,w-390,26);place(browse[j],w-218,y,94,26);place(recognize[j],w-118,y,106,26);place(ind[j],12,y+32,w-330,24);if(j<3){place(stop_btn[j],w-310,y+30,144,28);place(start_btn[j],w-158,y+30,146,28);}}place(game_label,12,294,155,24);place(game_path_edit,164,293,w-296,26);place(game_browse,w-124,293,112,26);int y=322;for(int j=0;j<4;j++){place(net_label[j],12,y+j*31,165,24);place(net_edit[j],178,y+j*31,w-190,26);}int bw=(w-36)/2;place(link_btn,12,449,bw,32);place(unlink_btn,24+bw,449,bw,32);place(cpu_btn,12,486,w-192,32);place(vpn_check_btn,w-172,486,160,32);place(auto_box,12,523,w-235,26);place(vpn_box,w-217,523,205,26);vk_layout(w,552);place(info,12,604,w-24,25);place(foot,12,631,w-24,38);place(foot_detail,12,671,w-24,22);place(vpn_line,12,695,w-24,22);}
/* V5.5.1: style the actual native menu bar; popup handles and command IDs
   remain unchanged. Native Windows handles mouse, keyboard and submenu routing. */
#define PH_MENU_TOOL ((ULONG_PTR)0x50485551u)
#define PH_MENU_FPS  ((ULONG_PTR)0x50485552u)
static const wchar_t *menu_heading(ULONG_PTR tag){
 return tag==PH_MENU_TOOL?L"TOOL MIR":tag==PH_MENU_FPS?L"FPS / ĐỒ HỌA MIR4":NULL;
}
static void style_menu_bar(HMENU bar){
 const ULONG_PTR tags[]={PH_MENU_TOOL,PH_MENU_FPS};
 for(UINT i=0;i<2;i++){
  MENUITEMINFOW mi={0};mi.cbSize=sizeof(mi);mi.fMask=MIIM_FTYPE|MIIM_DATA|MIIM_SUBMENU;
  if(!GetMenuItemInfoW(bar,i,TRUE,&mi)||!mi.hSubMenu)continue;
  mi.fMask=MIIM_FTYPE|MIIM_DATA;mi.fType|=MFT_OWNERDRAW;mi.dwItemData=tags[i];
  SetMenuItemInfoW(bar,i,TRUE,&mi);
 }
}
static HFONT heading_font(void){
 NONCLIENTMETRICSW nm={0};nm.cbSize=sizeof(nm);
 if(!SystemParametersInfoW(SPI_GETNONCLIENTMETRICS,sizeof(nm),&nm,0))return NULL;
 nm.lfMenuFont.lfWeight=FW_BOLD;
 return CreateFontIndirectW(&nm.lfMenuFont);
}
static BOOL measure_heading(HWND h,MEASUREITEMSTRUCT *m){
 if(!m||m->CtlType!=ODT_MENU)return FALSE;
 const wchar_t *label=menu_heading(m->itemData);if(!label)return FALSE;
 HDC dc=GetDC(h);SIZE sz={0};HFONT font=heading_font();
 if(dc){HGDIOBJ old=SelectObject(dc,font?(HGDIOBJ)font:GetStockObject(DEFAULT_GUI_FONT));
  if(!GetTextExtentPoint32W(dc,label,(int)wcslen(label),&sz)){sz.cx=(LONG)wcslen(label)*12;sz.cy=18;}
  if(old&&old!=HGDI_ERROR)SelectObject(dc,old);ReleaseDC(h,dc);
 }else{sz.cx=(LONG)wcslen(label)*12;sz.cy=18;}
 if(font)DeleteObject(font);
 m->itemWidth=(UINT)(sz.cx+24);m->itemHeight=(UINT)(sz.cy+6);return TRUE;
}
static BOOL draw_heading(const DRAWITEMSTRUCT *d){
 if(!d||d->CtlType!=ODT_MENU)return FALSE;
 const wchar_t *label=menu_heading(d->itemData);if(!label)return FALSE;
 HIGHCONTRASTW hc={0};hc.cbSize=sizeof(hc);
 BOOL high=SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0)&&(hc.dwFlags&HCF_HIGHCONTRASTON);
 BOOL selected=(d->itemState&(ODS_SELECTED|ODS_HOTLIGHT))!=0;
 BOOL disabled=(d->itemState&(ODS_DISABLED|ODS_GRAYED))!=0;
 BOOL tool=d->itemData==PH_MENU_TOOL;
 COLORREF bg=high?GetSysColor(selected?COLOR_HIGHLIGHT:COLOR_MENU):selected?(tool?RGB(0,87,152):RGB(0,108,65)):(tool?RGB(225,242,255):RGB(229,244,234));
 COLORREF fg=disabled?GetSysColor(COLOR_GRAYTEXT):high?GetSysColor(selected?COLOR_HIGHLIGHTTEXT:COLOR_MENUTEXT):selected?RGB(255,255,255):(tool?RGB(0,72,128):RGB(0,100,50));
 int saved=SaveDC(d->hDC);HBRUSH brush=CreateSolidBrush(bg);
 FillRect(d->hDC,&d->rcItem,brush?brush:GetSysColorBrush(COLOR_MENU));if(brush)DeleteObject(brush);
 HFONT font=heading_font();HGDIOBJ old=SelectObject(d->hDC,font?(HGDIOBJ)font:GetStockObject(DEFAULT_GUI_FONT));
 COLORREF old_fg=SetTextColor(d->hDC,fg);int old_mode=SetBkMode(d->hDC,TRANSPARENT);
 RECT rect=d->rcItem;DrawTextW(d->hDC,label,-1,&rect,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
 if(d->itemState&ODS_FOCUS)DrawFocusRect(d->hDC,&d->rcItem);
 if(old&&old!=HGDI_ERROR)SelectObject(d->hDC,old);
 SetTextColor(d->hDC,old_fg);SetBkMode(d->hDC,old_mode);
 if(saved)RestoreDC(d->hDC,saved);if(font)DeleteObject(font);return TRUE;
}
static LRESULT CALLBACK wnd(HWND h,UINT msg,WPARAM wp,LPARAM lp){switch(msg){case WM_MEASUREITEM:if(measure_heading(h,(MEASUREITEMSTRUCT*)lp))return TRUE;break;case WM_DRAWITEM:if(draw_heading((const DRAWITEMSTRUCT*)lp))return TRUE;break;case WM_CREATE:win=h;{HMENU bar=CreateMenu();tool_agent_menu=CreatePopupMenu();if(bar&&tool_agent_menu){AppendMenuW(tool_agent_menu,MF_STRING|(tool_opt?MF_CHECKED:0),TOOL_OPT_ID,L"Cho phép UPDATE TOOL MIR từ Master");AppendMenuW(bar,MF_POPUP,(UINT_PTR)tool_agent_menu,L"TOOL MIR");rs_add_menu(bar);{HMENU wd_menu=CreatePopupMenu();if(wd_menu){AppendMenuW(wd_menu,MF_STRING|(wd_enabled?MF_CHECKED:0),WD_MENU_ID,L"Tự động tắt MIR4 bị treo (10s / 60s / 180s)");AppendMenuW(bar,MF_POPUP,(UINT_PTR)wd_menu,L"WATCHDOG");}}style_menu_bar(bar);SetMenu(h,bar);}else{if(bar)DestroyMenu(bar);if(tool_agent_menu)DestroyMenu(tool_agent_menu);tool_agent_menu=NULL;}}banner=ctl(h,L"STATIC",BANNER,0,0);game_label=ctl(h,L"STATIC",L"Launcher MIR4",0,0);game_path_edit=ctl(h,L"EDIT",game_launcher,ES_READONLY|ES_AUTOHSCROLL,0);game_browse=ctl(h,L"BUTTON",L"Chọn Launcher",WS_TABSTOP,ID_GAME_LAUNCHER);for(int j=0;j<3;j++){labels[j]=ctl(h,L"STATIC",names[j],0,0);paths[j]=ctl(h,L"EDIT",cfg.path[j],ES_READONLY|ES_AUTOHSCROLL,0);browse[j]=ctl(h,L"BUTTON",L"Chọn EXE",WS_TABSTOP,ID_BROWSE+j);recognize[j]=ctl(h,L"BUTTON",L"Nhận diện",WS_TABSTOP,ID_RECOGNIZE+j);ind[j]=ctl(h,L"STATIC",L"● OFFLINE",0,0);if(j<3){stop_btn[j]=ctl(h,L"BUTTON",L"Dừng tự động",WS_TABSTOP,ID_STOP+j);start_btn[j]=ctl(h,L"BUTTON",L"Tiếp tục tự động",WS_TABSTOP,ID_START+j);}}const wchar_t *nl[]={L"IP máy chính (LAN)",L"IP máy chính (VPN)",L"Tên máy con",L"Khóa riêng máy con"};wchar_t key[65]=L"";BYTE zero_key[32]={0};if(memcmp(cfg.key,zero_key,32))key_hex(cfg.key,key);const wchar_t *nv[]={cfg.lan,cfg.vpn,cfg.name,key};for(int j=0;j<4;j++){net_label[j]=ctl(h,L"STATIC",nl[j],0,0);net_edit[j]=ctl(h,L"EDIT",nv[j],ES_AUTOHSCROLL|WS_TABSTOP|(j==3?ES_PASSWORD:0),0);SendMessageW(net_edit[j],EM_SETLIMITTEXT,j==3?64:63,0);}restore_draft();SecureZeroMemory(key,sizeof(key));link_btn=ctl(h,L"BUTTON",L"Liên kết LAN / VPN",WS_TABSTOP,ID_LINK);unlink_btn=ctl(h,L"BUTTON",L"Ngắt liên kết",WS_TABSTOP,ID_UNLINK);cpu_btn=ctl(h,L"BUTTON",L"Tối ưu CPU (Below Normal)",WS_TABSTOP,ID_CPU_MENU);auto_box=ctl(h,L"BUTTON",L"Chạy cùng Windows (Administrator đã cấp quyền)",BS_AUTOCHECKBOX|WS_TABSTOP,ID_AUTORUN);info=ctl(h,L"STATIC",local_note,0,0);foot=ctl(h,L"STATIC",L"",SS_CENTER|SS_CENTERIMAGE,0);foot_detail=ctl(h,L"STATIC",L"",SS_CENTER,0);vpn_check_btn=ctl(h,L"BUTTON",L"Kiểm tra VPN",WS_TABSTOP,ID_VPN_CHECK);vpn_box=ctl(h,L"BUTTON",L"Tự phục hồi VPN",BS_AUTOCHECKBOX|WS_TABSTOP,ID_VPN_RECOVERY);SendMessageW(vpn_box,BM_SETCHECK,vpn_recovery_enabled()?BST_CHECKED:BST_UNCHECKED,0);vpn_line=ctl(h,L"STATIC",L"VPN: Đang kiểm tra",SS_CENTER,0);vk_create(h);
 connection_font=CreateFontW(-22,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Segoe UI");if(connection_font)SendMessageW(foot,WM_SETFONT,(WPARAM)connection_font,TRUE);
 connection_brush[0]=CreateSolidBrush(RGB(237,240,244));connection_brush[1]=CreateSolidBrush(RGB(218,244,229));connection_brush[2]=CreateSolidBrush(RGB(219,235,255));connection_brush[3]=CreateSolidBrush(RGB(255,238,211));scan();for(int j=0;j<3;j++)last_launch[j]=GetTickCount64();update_ui();update_snapshot();SetTimer(h,1,2000,NULL);return 0;
 case WM_SIZE:layout(LOWORD(lp),HIWORD(lp));return 0;case WM_GETMINMAXINFO:((MINMAXINFO*)lp)->ptMinTrackSize=(POINT){740,760};return 0;case WM_CTLCOLORSTATIC:if((HWND)lp==foot){int st=shown_state>=0?shown_state:connection_state();static const COLORREF fg[]={RGB(64,73,87),RGB(0,100,48),RGB(13,73,151),RGB(138,70,0)};static const COLORREF bg[]={RGB(237,240,244),RGB(218,244,229),RGB(219,235,255),RGB(255,238,211)};SetTextColor((HDC)wp,fg[st]);SetBkColor((HDC)wp,bg[st]);SetBkMode((HDC)wp,OPAQUE);return (LRESULT)(connection_brush[st]?connection_brush[st]:GetSysColorBrush(COLOR_BTNFACE));}for(int j=0;j<3;j++)if((HWND)lp==ind[j]){SetTextColor((HDC)wp,reported_pid(j)?(j<2&&admin_state[j]==0?RGB(185,25,25):RGB(0,125,55)):presence[j]==APP_UNKNOWN&&(*cfg.path[j]||j==2)?RGB(165,90,0):RGB(185,25,25));SetBkMode((HDC)wp,TRANSPARENT);return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);}break;
 case WM_TIMER:if(vk_poll()&&vpn_check_event)SetEvent(vpn_check_event);if(wp==2){KillTimer(h,2);power_pending=FALSE;sync_buttons();if(!ExitWindowsEx(power_flags,SHTDN_REASON_MAJOR_APPLICATION|SHTDN_REASON_FLAG_PLANNED))note(L"Windows từ chối lệnh nguồn.");return 0;}if(choosing){wd_gate();return 0;}tool_tick();finish_close();scan();launch_verify_tick();gu_tick();if(!gu_held()&&tool_allow_auto(1))crash_tick();vram_tick();wd_tick();if(!gu_held()&&!power_pending&&!close_pending&&!close_count)priority_tick();xt_recovery_tick(gu_auto_allowed(gu_held(),gu_status())&&!power_pending&&!close_pending&&!close_count&&!choosing&&tool_get_phase()==TP_IDLE&&tool_allow_auto(0)&&automatic_for(0));for(int j=0;j<3;j++)absence_streak[j]=app_absence_next(absence_streak[j],presence[j]);if(gu_auto_allowed(gu_held(),gu_status())&&!power_pending&&!close_pending&&!close_count&&!choosing)for(int j=0;j<3;j++){BOOL tracked=tracked_active(j);if(tool_allow_auto(j)&&automatic_for(j)&&*cfg.path[j]&&absence_streak[j]>=2&&!tracked&&GetTickCount64()-last_launch[j]>=15000)launch_app(j);}update_ui();update_snapshot();save_draft();return 0;
 case WM_COMMAND:{int id=LOWORD(wp);if(id==WD_MENU_ID){if(!wd_worker){note(L"WATCHDOG: luồng chưa hoạt động.");return 0;}wd_toggle();update_snapshot();return 0;}if(id==ID_VPN_KEY_EDIT)return 0;if(id==ID_VPN_KEY_APPLY){if(gu_busy(gu_status())||game_helper||tool_get_phase()!=TP_IDLE||power_pending)note(L"Đang xử lý lệnh, chưa áp dụng KEY VPN.");else if(HIWORD(wp)==BN_CLICKED)vk_apply(h,stop_event);return 0;}if(gu_busy(gu_status())||game_helper){note(L"UPDATE GAME: đang chạy, chờ hoàn tất hoặc dừng từ Master.");return 0;}if(id==ID_GAME_LAUNCHER){if(!close_pending&&!power_pending&&tool_get_phase()==TP_IDLE)gu_choose();update_snapshot();return 0;}if(gu_held()&&((id>=ID_START&&id<ID_START+3)||id==ID_CPU_MENU)){note(L"UPDATE GAME: chờ lệnh bắt đầu tự động từ Master.");return 0;}if(tool_get_phase()!=TP_IDLE){note(L"TOOL MIR: đang cập nhật, vui lòng chờ.");return 0;}if(tool_blocked&&id!=ID_VPN_CHECK&&id!=ID_VPN_RECOVERY){note(L"TOOL MIR: cần phục hồi thủ công trước khi đổi cấu hình.");return 0;}if(rs_menu_command(id)){update_snapshot();return 0;}if(id==TOOL_OPT_ID){tool_toggle();return 0;}if(id==ID_CPU_MENU){if(!close_pending&&!power_pending&&!choosing){perform(CMD_CPU_OPTIMIZE);update_snapshot();}return 0;}if(id==ID_VPN_RECOVERY){BOOL enable=SendMessageW(vpn_box,BM_GETCHECK,0,0)==BST_CHECKED;if(enable&&MessageBoxW(h,L"Cho phép Agent tự khởi động lại Tailscale khi VPN bị lỗi và bật Unattended? Việc này có thể ngắt RDP/SSH qua Tailscale. Không bật nếu VPN đang dùng cho công việc khác.",APP_TITLE,MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)enable=FALSE;if(!vpn_recovery_enable(enable))message(h,L"Không lưu được tùy chọn VPN.");SendMessageW(vpn_box,BM_SETCHECK,vpn_recovery_enabled()?BST_CHECKED:BST_UNCHECKED,0);if(vpn_check_event)SetEvent(vpn_check_event);return 0;}if(id==ID_VPN_CHECK){if(vpn_check_event){SetEvent(vpn_check_event);SetWindowTextW(vpn_line,L"VPN: Đã yêu cầu kiểm tra...");}return 0;}if(close_pending&&((id>=ID_BROWSE&&id<ID_BROWSE+3)||(id>=ID_RECOGNIZE&&id<ID_RECOGNIZE+3)||(id>=ID_START&&id<ID_START+3))){note(L"Đang đóng ứng dụng, vui lòng chờ kết quả.");return 0;}if(id>=ID_RECOGNIZE&&id<ID_RECOGNIZE+3)recognize_app(id-ID_RECOGNIZE);else if(id>=ID_BROWSE&&id<ID_BROWSE+3)select_file(id-ID_BROWSE);else if(id==ID_STOP+2||id==ID_START+2){if(!set_game_auto(id==ID_START+2?1:0))note(L"Không lưu được chế độ tự động Mir4.");else{if(auto_game)last_launch[2]=0;note(auto_game?L"Đã tiếp tục tự động Mir4.":L"Đã dừng tự động Mir4.");}sync_buttons();}else if(id>=ID_STOP&&id<ID_STOP+2)perform(CMD_PAUSE_X+id-ID_STOP);else if(id>=ID_START&&id<ID_START+2)perform(CMD_START_X+id-ID_START);else if(id==ID_LINK)link_now();else if(id==ID_UNLINK){Config n=cfg;n.linked=0;if(publish_config(&n)){wake_network();note(L"Đã ngắt liên kết; chế độ tự động cục bộ giữ nguyên.");}else note(L"Không lưu được cấu hình.");update_ui();}else if(id==ID_AUTORUN){BOOL en=SendMessageW(auto_box,BM_GETCHECK,0,0)==BST_CHECKED;if(task_toggle(en)){Config n=cfg;n.autorun=en;if(!publish_config(&n))note(L"Task đã đổi nhưng không lưu được trạng thái.");}else message(h,L"Không đổi được Task Scheduler. Hãy chạy lại bộ cài Agent với quyền Administrator.");sync_buttons();}update_snapshot();return 0;}
 case WM_REMOTE:{RemoteMessage *m=(RemoteMessage*)lp;if(m){Reply *r=&m->reply;if(link_current(m->generation,generation)&&cfg.linked&&r->id!=last_ack&&r->id!=pending_ack&&check_tag(cfg.key,r,(ULONG)offsetof(Reply,tag),r->tag)){BOOL ok=FALSE;if((!close_pending||r->command==CMD_GAME_STOP)&&!choosing&&tool_get_phase()==TP_IDLE&&!tool_blocked)ok=perform(r->command);if(ok&&close_pending&&(r->command==CMD_CLOSE_ALL||r->command==CMD_UPDATE))pending_ack=r->id;else{last_result=ok?ACK_OK:ACK_FAIL;last_ack=r->id;}update_snapshot();}HeapFree(GetProcessHeap(),0,m);}return 0;}
 case WM_CLOSE:if(gu_busy(gu_status())||game_helper){note(L"UPDATE GAME: đang chạy, chưa thể đóng Agent.");return 0;}if(tool_get_phase()!=TP_IDLE){note(L"TOOL MIR: đang cập nhật, chưa thể đóng Agent.");return 0;}vram_save_count(TRUE);save_draft();save_window(h,HKEY_LOCAL_MACHINE,REG_AGENT);DestroyWindow(h);return 0;case WM_DESTROY:KillTimer(h,1);KillTimer(h,2);SetEvent(stop_event);PostQuitMessage(0);return 0;}return DefWindowProcW(h,msg,wp,lp);}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE prev,PWSTR args,int show){(void)prev;(void)args;HANDLE mutex=CreateMutexW(NULL,TRUE,L"Local\\PhamHungLinkAgent");if(!mutex||GetLastError()==ERROR_ALREADY_EXISTS){if(mutex)CloseHandle(mutex);return 0;}WSADATA ws;if(WSAStartup(MAKEWORD(2,2),&ws))return 1;InitializeCriticalSection(&lock);stop_event=CreateEventW(NULL,TRUE,FALSE,NULL);wake_event=CreateEventW(NULL,FALSE,FALSE,NULL);vpn_check_event=CreateEventW(NULL,FALSE,FALSE,NULL);if(!stop_event||!wake_event||!vpn_check_event)return 1;if(!load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"Config",(BYTE*)&cfg,sizeof(cfg))||cfg.version!=1){if(secret_exists(HKEY_LOCAL_MACHINE,REG_AGENT,L"Config")){message(NULL,L"Không đọc được cấu hình cũ. Hãy mở bằng tài khoản Windows đã cài đặt; không ghi đè dữ liệu.");return 1;}ZeroMemory(&cfg,sizeof(cfg));cfg.version=1;cfg.autorun=1;cfg.automatic[0]=cfg.automatic[1]=1;DWORD n=64;if(!GetComputerNameW(cfg.name,&n))wcscpy_s(cfg.name,64,L"PC");if(!random_bytes(cfg.device,16)||!save_config()){message(NULL,L"Không lưu được cấu hình. Cần chạy Administrator và cài đúng tài khoản.");return 1;}}if(secret_exists(HKEY_LOCAL_MACHINE,REG_AGENT,L"AutoGame35")&&(!load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"AutoGame35",(BYTE*)&auto_game,sizeof(auto_game))||auto_game>1))auto_game=0;profile_load();priority_load();tool_boot();gu_boot();vram_boot();rs_boot();wd_boot();WNDCLASSW wc={0};wc.lpfnWndProc=wnd;wc.hInstance=inst;wc.lpszClassName=L"PhamHungAgent";wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101));wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);if(!RegisterClassW(&wc))return 1;HWND h=CreateWindowW(wc.lpszClassName,L"PhamHung Link V5.5.1 - MÁY CON",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,820,780,NULL,NULL,inst,NULL);if(!h)return 1;ShowWindow(h,show);restore_window(h,HKEY_LOCAL_MACHINE,REG_AGENT);UpdateWindow(h);wchar_t vpn_error[320]=L"";if(!vpn_open(L"Agent",vpn_error,320))note(vpn_error);worker=CreateThread(NULL,0,network,NULL,0,NULL);if(!worker)note(L"Không tạo được luồng kết nối.");wd_worker=CreateThread(NULL,0,wd_loop,NULL,0,NULL);if(!wd_worker){wd_enabled=FALSE;CheckMenuItem(GetMenu(h),WD_MENU_ID,MF_BYCOMMAND|MF_UNCHECKED);note(L"WATCHDOG: không tạo được luồng.");}vpn_worker=CreateThread(NULL,0,vpn_monitor,NULL,0,NULL);if(!vpn_worker)note(L"Không tạo được luồng kiểm tra VPN.");MSG m;while(GetMessageW(&m,NULL,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}SetEvent(stop_event);if(worker){WaitForSingleObject(worker,INFINITE);CloseHandle(worker);}if(vpn_worker){WaitForSingleObject(vpn_worker,INFINITE);CloseHandle(vpn_worker);}wd_shutdown();CloseHandle(vpn_check_event);vk_shutdown();vpn_close();while(PeekMessageW(&m,NULL,WM_REMOTE,WM_REMOTE,PM_REMOVE))HeapFree(GetProcessHeap(),0,(void*)m.lParam);for(int i=0;i<close_count;i++)CloseHandle(closing[i].handle);for(int j=0;j<3;j++){if(launched[j])CloseHandle(launched[j]);if(launch_job[j])CloseHandle(launch_job[j]);}CloseHandle(stop_event);CloseHandle(wake_event);if(connection_font)DeleteObject(connection_font);for(int j=0;j<4;j++)if(connection_brush[j])DeleteObject(connection_brush[j]);DeleteCriticalSection(&lock);SecureZeroMemory(&previous_draft,sizeof(previous_draft));SecureZeroMemory(cfg.key,32);WSACleanup();CloseHandle(mutex);return 0;}
