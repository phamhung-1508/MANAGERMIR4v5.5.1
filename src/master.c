#include "common.h"
#include "vpn.h"
#include "vpn_key_ui.h"
#include "firewall.h"
#include "device_status.h"
#include "master_selection.h"
#include "master_status.h"
#include <windowsx.h>
#include <iphlpapi.h>
#include <stddef.h>
#include <stdlib.h>
_Static_assert(NAME_LEN==PH_ID_NAME_LEN,"identity name size");
#define MAX_DEVICES 256
#define WM_REFRESH (WM_APP+1)
#define ID_LIST 100
#define ID_KEY 101
#define ID_MAKE 102
#define ID_NAME 103
#define ID_FIREWALL 104
#define ID_MENU 200
#define ID_DELETE_OFFLINE 250
#define MASTER_REG L"Software\\PhamHungLink\\Master"
typedef struct {BOOL used,sent,live_seen,resource_peer,tool_peer,game_v2,vram_peer;uint64_t vram_closed,hung_closed;BOOL hung_peer;DWORD game_status; Report r; ResourceReport resource; wchar_t ip[32]; ULONGLONG seen,queued; uint64_t command_id,tool_wait_ack; uint32_t command,tool_scope; wchar_t info[96];} Device;
static Device devices[MAX_DEVICES];static CRITICAL_SECTION lock;static BYTE master_key[32];static HANDLE stop_event,worker,fw_event,fw_worker;static HWND tool_source_label,tool_source_btn;
static HWND win,banner,ips,name_label,name_edit,key_edit,make_btn,help,list,status,fw_status,fw_btn;static volatile LONG server_state;
static FirewallReport firewall_report;static BOOL firewall_checked;static wchar_t vpn_notice[320];
/* Rule repair is independent of socket handling. Retrying late VPN adapters must
   not delay or interrupt the heartbeat server. All access is local/admin only. */
static DWORD WINAPI firewall_loop(void *arg){
 (void)arg;HANDLE waits[]={stop_event,fw_event};wchar_t exe[1024];DWORD len=GetModuleFileNameW(NULL,exe,1024);if(!len||len>=1024)return 1;
 while(WaitForSingleObject(stop_event,0)==WAIT_TIMEOUT){
  FirewallReport r;firewall_configure(exe,FALSE,&r);
  EnterCriticalSection(&lock);firewall_report=r;firewall_checked=TRUE;LeaveCriticalSection(&lock);
  DWORD wait=WaitForMultipleObjects(2,waits,FALSE,r.vpn_ok&&r.lan_ok?60000:15000);if(wait==WAIT_OBJECT_0||wait==WAIT_FAILED)break;
 }return 0;
}
static void show_firewall(void){
 FirewallReport r;BOOL checked;EnterCriticalSection(&lock);r=firewall_report;checked=firewall_checked;LeaveCriticalSection(&lock);
 wchar_t text[320];if(!checked)wcscpy_s(text,320,L"Firewall: đang kiểm tra LAN / VPN...");else swprintf_s(text,320,L"Firewall: LAN %ls | VPN %ls%ls%ls",r.lan_ok?L"OK (Private)":L"Lỗi",r.vpn_ok?L"OK":r.vpn_present?L"Lỗi rule":L"Chờ Tailscale",r.public_active?L" | Có mạng Public":L"",r.block_profiles?L" | Có rule Block":*vpn_notice?L" | VPN riêng chưa sẵn sàng":L"");
 wchar_t old[320];GetWindowTextW(fw_status,old,320);if(wcscmp(old,text))SetWindowTextW(fw_status,text);
}
static void repair_firewall(HWND h){
 FirewallReport r;BOOL checked;EnterCriticalSection(&lock);r=firewall_report;checked=firewall_checked;LeaveCriticalSection(&lock);
 wchar_t text[640];swprintf_s(text,640,L"LAN: %ls (0x%08lX)\nVPN: %ls (0x%08lX)\n%ls\n%ls\n\nChương trình tự kiểm tra lại quy tắc khi VPN sẵn sàng. Không tắt Firewall hoặc bỏ qua chính sách Block.\n\nKiểm tra các card LAN Public và hỏi bạn trước khi đổi sang Private?",checked&&r.lan_ok?L"Đã có rule":L"Chưa sẵn sàng",(unsigned long)r.lan_hr,checked&&r.vpn_ok?L"Đã có rule":L"Chưa sẵn sàng",(unsigned long)r.vpn_hr,r.public_active?L"Windows có hồ sơ mạng Public đang hoạt động.":L"Chưa phát hiện hồ sơ Public.",r.block_profiles?L"Có quy tắc Block dành cho Master; Block có thể ưu tiên hơn Allow.":*vpn_notice?vpn_notice:L"Chưa phát hiện Block TCP riêng cho Master (không loại trừ chính sách khác).");
 if(MessageBoxW(h,text,APP_TITLE,MB_YESNO|MB_ICONINFORMATION|MB_DEFBUTTON2)==IDYES)firewall_offer_private(h);
 if(fw_event)SetEvent(fw_event);
}
/* Keep only identity/IP, not queued commands, secrets, or stale live reports. */
typedef struct {wchar_t name[NAME_LEN],ip[32];BYTE device[16];} SavedDevice;
typedef struct {DWORD version,count;SavedDevice item[MAX_DEVICES];} DeviceCache;
static volatile LONG cache_dirty;
static void load_devices(void){DeviceCache *c=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*c));if(!c)return;if(load_secret(HKEY_CURRENT_USER,MASTER_REG,L"Devices31",(BYTE*)c,sizeof(*c))&&c->version==1&&c->count<=MAX_DEVICES){for(DWORD i=0;i<c->count;i++){SavedDevice *v=&c->item[i];if(v->name[NAME_LEN-1]||v->ip[31]||!valid_name(v->name)||!valid_ip(v->ip))continue;Device *d=&devices[i];d->used=TRUE;wcscpy_s(d->r.name,NAME_LEN,v->name);wcscpy_s(d->ip,32,v->ip);memcpy(d->r.device,v->device,16);wcscpy_s(d->info,96,L"Đã lưu; chờ kết nối lại");}}HeapFree(GetProcessHeap(),0,c);}
static BOOL save_devices(void){if(!InterlockedExchange(&cache_dirty,0))return TRUE;DeviceCache *c=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(*c));if(!c){InterlockedExchange(&cache_dirty,1);return FALSE;}c->version=1;EnterCriticalSection(&lock);for(int i=0;i<MAX_DEVICES;i++)if(devices[i].used){SavedDevice *v=&c->item[c->count++];wcscpy_s(v->name,NAME_LEN,devices[i].r.name);wcscpy_s(v->ip,32,devices[i].ip);memcpy(v->device,devices[i].r.device,16);}LeaveCriticalSection(&lock);BOOL ok=save_secret(HKEY_CURRENT_USER,MASTER_REG,L"Devices31",(BYTE*)c,sizeof(*c));if(!ok)InterlockedExchange(&cache_dirty,1);HeapFree(GetProcessHeap(),0,c);return ok;}
#include "tool_sync_master.h"
#define ID_TOOL_SOURCE 251
#define ID_TOOL_SHOW 252
#define ID_TOOL_XT 253
#define ID_TOOL_TINKER 254
#define ID_TOOL_SOURCE_XT 255
#define ID_TOOL_SOURCE_TINKER 256
static const wchar_t *commands[]={L"",L"Dừng tự động XT",L"Dừng tự động TINKER",L"Dừng tự động cả hai",L"Bắt đầu tự động XT",L"Bắt đầu tự động TINKER",L"Bắt đầu tự động cả hai",L"Đóng XT + TINKER + Mir4G và dừng tự động",L"",L"Dừng chờ UPDATE GAME",L"Reset PC",L"Tắt nguồn PC",L"",L"",L"Tối ưu CPU (Below Normal)",L"",L"",L"UPDATE toàn bộ thư mục Apps",L"UPDATE GAME MIR4",L"DỪNG UPDATE GAME MIR4",L"Áp dụng FPS GAME: 3 FPS",L"Áp dụng FPS GAME: 5 FPS",L"Áp dụng FPS GAME: 8 FPS",L"Áp dụng FPS GAME: 10 FPS",L"Áp dụng FPS GAME: 20 FPS",L"Áp dụng FPS GAME: 30 FPS",L"Áp dụng FPS GAME: 60 FPS",L"Áp dụng FPS GAME: Tắt giới hạn (0 FPS)",L"Khôi phục FPS GAME: 3 FPS",L"Khôi phục FPS GAME: 5 FPS",L"Khôi phục FPS GAME: 8 FPS",L"Khôi phục FPS GAME: 10 FPS",L"Khôi phục FPS GAME: 20 FPS",L"Khôi phục FPS GAME: 30 FPS",L"Khôi phục FPS GAME: 60 FPS",L"Khôi phục FPS GAME: Tắt giới hạn (0 FPS)"};
_Static_assert(sizeof(commands)/sizeof(commands[0])==CMD_MAX+1,"command labels");
static BOOL derive_key(const wchar_t *n,BYTE k[32]){return sign_data(master_key,n,(ULONG)(wcslen(n)*sizeof(wchar_t)),k);}
static void restore_key_fields(void){wchar_t n[NAME_LEN]={0},hex[65];BYTE k[32];if(load_secret(HKEY_CURRENT_USER,MASTER_REG,L"LastName31",(BYTE*)n,sizeof(n))&&!n[NAME_LEN-1]&&valid_name(n)&&derive_key(n,k)){SetWindowTextW(name_edit,n);key_hex(k,hex);SetWindowTextW(key_edit,hex);SecureZeroMemory(k,sizeof(k));SecureZeroMemory(hex,sizeof(hex));}}
typedef struct {int idx;uint64_t id;} ToolProgressContext;
static void master_tool_progress(void *arg,const wchar_t *text){ToolProgressContext *p=arg;EnterCriticalSection(&lock);Device *d=&devices[p->idx];if(d->command_id==p->id&&d->command==CMD_TOOL_SYNC){wcscpy_s(d->info,96,text);d->seen=GetTickCount64();}LeaveCriticalSection(&lock);}
static void handle_peer(SOCKET s,struct sockaddr_in *a){Challenge c={0};Report r={0};ResourceReport ext={0};VramReport vr={0};HungReport hr={0};BOOL hung_peer=FALSE,vram_peer=FALSE,extended=FALSE,tool_peer=FALSE,transfer=FALSE;wchar_t root[TS_PATH]=L"";Reply reply={0};BYTE key[32]={0};int idx=-1,freeidx=-1;BOOL have=FALSE;DWORD scope=TOOL_SCOPE_ALL;
 c.magic=MAGIC;if(!random_bytes(c.nonce,32))goto done;resource_mark_challenge(c.nonce);wd_mark(c.nonce);gu_mark(c.nonce);if(!io_all(s,&c,sizeof(c),TRUE)||!io_all(s,&r,sizeof(r),FALSE))goto done;
 hung_peer=wd_magic(r.magic);vram_peer=vram_report_magic(r.magic);tool_peer=r.magic==MAGIC_TOOL_SYNC||r.magic==MAGIC_VRAM_TOOL||r.magic==MAGIC_HUNG_TOOL;extended=r.magic==MAGIC_RESOURCE||tool_peer||vram_peer;if((r.magic!=MAGIC&&!extended)||memcmp(r.server,c.nonce,32)||r.name[NAME_LEN-1]||!valid_name(r.name)||!derive_key(r.name,key)||!check_tag(key,&r,(ULONG)offsetof(Report,tag),r.tag))goto done;
 for(int j=0;j<2;j++)if(r.automatic[j]>1)goto done;
 if(extended&&(!io_all(s,&ext,sizeof(ext),FALSE)||memcmp(ext.report_tag,r.tag,32)||!check_tag(key,&ext,(ULONG)offsetof(ResourceReport,tag),ext.tag)||!gu_mode_valid(ext.cpu_mode)||!resource_data_valid(ext.cpu,ext.ram,ext.ram_used,ext.ram_total,ext.cpu_mode&1u)))goto done;
 if(vram_peer&&(!vram_challenge(c.nonce)||!io_all(s,&vr,sizeof(vr),FALSE)||memcmp(vr.report_tag,r.tag,32)||!check_tag(key,&vr,(ULONG)offsetof(VramReport,tag),vr.tag)))goto done;
 if(hung_peer&&(!wd_challenge(c.nonce)||!io_all(s,&hr,sizeof(hr),FALSE)||memcmp(hr.report_tag,r.tag,32)||!check_tag(key,&hr,(ULONG)offsetof(HungReport,tag),hr.tag)))goto done;
 reply.magic=MAGIC;memcpy(reply.server,c.nonce,32);memcpy(reply.client,r.client,32);
 EnterCriticalSection(&lock);
 for(int i=0;i<MAX_DEVICES;i++){if(devices[i].used&&!memcmp(devices[i].r.device,r.device,16)&&!wcscmp(devices[i].r.name,r.name)){idx=i;break;}if(!devices[i].used&&freeidx<0)freeidx=i;}
 if(idx<0&&freeidx<0){for(int i=0;i<MAX_DEVICES;i++)if(!devices[i].command_id&&(!devices[i].live_seen||GetTickCount64()-devices[i].seen>86400000ULL)){ZeroMemory(&devices[i],sizeof(devices[i]));freeidx=i;break;}}
 if(idx<0)idx=freeidx;
 if(idx>=0){Device *d=&devices[idx];if(!d->used||!d->live_seen){d->used=TRUE;wcscpy_s(d->info,96,L"Đã xác thực");InterlockedExchange(&cache_dirty,1);}d->live_seen=TRUE;d->r=r;d->resource_peer=extended;d->tool_peer=tool_peer;d->vram_peer=vram_peer;d->vram_closed=vr.closed;d->hung_peer=hung_peer;d->hung_closed=hr.closed;DWORD old_game=d->game_status;d->game_v2=extended&&(ext.cpu_mode&GU_V2_BIT)!=0;d->game_status=extended?gu_state(ext.cpu_mode):GU_UNAVAILABLE;ext.cpu_mode&=1u;d->resource=ext;d->seen=GetTickCount64();wchar_t newip[32]=L"";if(InetNtopW(AF_INET,&a->sin_addr,newip,32)&&wcscmp(d->ip,newip)){wcscpy_s(d->ip,32,newip);InterlockedExchange(&cache_dirty,1);}
 if(d->tool_wait_ack&&r.ack==d->tool_wait_ack){if(!d->command_id)wcscpy_s(d->info,96,r.result==ACK_OK?(d->tool_scope==TOOL_SCOPE_ALL?L"APPS: Agent xác nhận chép xong; AUTO OFF (ACK)":L"TOOL MIR: hoàn tất, SHA-256 khớp (ACK)"):L"TOOL MIR: Agent báo lỗi hoặc hoàn tất một phần (ACK)");d->tool_wait_ack=0;}
 if(d->command_id&&r.ack==d->command_id){wcscpy_s(d->info,96,r.result==ACK_OK?(rs_is_command(d->command)?L"FPS: Đã lưu; không restart (ACK)":d->command==CMD_GAME_UPDATE?L"GAME MIR4: đã nhận lệnh":L"Đã tiếp nhận / thực hiện"):(rs_is_command(d->command)?L"FPS: Agent từ chối / lỗi; xem Agent":L"Máy con báo lỗi"));d->command_id=0;d->command=0;d->sent=FALSE;}
 if(!d->command_id&&(gu_busy(d->game_status)||d->game_status!=old_game)&&d->game_status>=GU_CLOSING){const wchar_t *gs[]={L"",L"",L"GAME MIR4: đang đóng XT/TINKER/Mir4G",L"GAME MIR4: đang cập nhật Launcher/game",L"GAME MIR4: hoàn tất, đã đóng game; chờ lệnh",L"GAME MIR4: lỗi; xem log Agent",L"GAME MIR4: đang giữ dừng; chờ lệnh",L"GAME MIR4: thiếu OCR Windows",L"GAME MIR4: lỗi đóng game/Launcher",L"GAME MIR4: kiểm tra / mở Launcher",L"GAME MIR4: đang UPDATE Launcher",L"GAME MIR4: mở Mir4G[1] / xác nhận tải",L"GAME MIR4: đang tải dữ liệu game",L"GAME MIR4: đang dừng và đóng cửa sổ",L"GAME MIR4: đã dừng, chờ lệnh Master",L"GAME MIR4: gián đoạn / cửa sổ mất; xem log"};wcscpy_s(d->info,96,gs[d->game_status]);}
 if(d->command_id&&d->command!=CMD_TOOL_SYNC&&d->seen-d->queued>20000){wcscpy_s(d->info,96,L"Hết hạn / chưa xác nhận");d->command_id=0;d->command=0;d->sent=FALSE;}
 if(d->command_id&&resource_command(d->command)&&!extended){d->command_id=0;d->command=0;d->sent=FALSE;wcscpy_s(d->info,96,L"Cần Agent V4.1 để tối ưu CPU");}
 if(d->command_id&&rs_is_command(d->command)&&!d->sent&&!rs_peer(r.client)){d->command_id=0;d->command=0;d->sent=FALSE;wcscpy_s(d->info,96,L"FPS: Cần Agent V5.4");}
 if(d->command_id&&d->command==CMD_GAME_STOP&&!d->sent&&!d->game_v2){d->command_id=0;d->command=0;wcscpy_s(d->info,96,L"Cần Agent Hotfix 3 để dừng UPDATE GAME");}
 if(d->command_id&&d->command==CMD_GAME_UPDATE&&!d->sent&&(d->game_status==GU_UNAVAILABLE||gu_busy(d->game_status))){d->command_id=0;d->command=0;wcscpy_s(d->info,96,L"GAME MIR4: Agent chưa sẵn sàng / đang bận");}
 if(d->command_id&&d->command==CMD_TOOL_SYNC&&!d->sent){if(!tool_peer){d->command_id=0;d->command=0;wcscpy_s(d->info,96,L"Cần Agent V5.1 và quyền UPDATE TOOL MIR");}else if(d->seen-d->queued>TOOL_JOB_MS){d->command_id=0;d->command=0;wcscpy_s(d->info,96,L"TOOL MIR: hết hạn chờ");}}
 if(d->command_id&&!d->sent&&(d->command!=CMD_TOOL_SYNC||tool_transfers<2)){reply.id=d->command_id;reply.command=d->command;d->sent=TRUE;wcscpy_s(d->info,96,L"Đang gửi, chờ xác nhận");if(reply.command==CMD_TOOL_SYNC){transfer=TRUE;tool_transfers++;scope=d->tool_scope;wcscpy_s(root,TS_PATH,tool_sources[scope]);wcscpy_s(d->info,96,L"TOOL MIR: chờ Agent chuẩn bị");}}have=TRUE;}
 LeaveCriticalSection(&lock);
 if(transfer){DWORD result=0;unsigned verified_files=0;ToolProgressContext context={idx,reply.id};if(have&&sign_data(key,&reply,(ULONG)offsetof(Reply,tag),reply.tag)&&io_all(s,&reply,sizeof(reply),TRUE))result=tool_master_transfer(s,key,&reply,root,scope,master_tool_progress,&context,&verified_files);
 EnterCriticalSection(&lock);tool_transfers--;Device *d=&devices[idx];if(d->command_id==reply.id){d->tool_wait_ack=result==0?reply.id:0;d->command_id=0;d->command=0;d->sent=FALSE;if(result==TOOL_OK)swprintf_s(d->info,96,L"%ls: SHA-256 khớp %u/%u file",tool_scope_label(scope),verified_files,verified_files);else if(scope==TOOL_SCOPE_ALL&&result==TOOL_ERR_VERIFY)wcscpy_s(d->info,96,L"APPS: lỗi xác minh nguồn nhận; chưa ghi đè; AUTO OFF");else wcscpy_s(d->info,96,tool_result_text(result));}LeaveCriticalSection(&lock);goto done;}
 if(!have||!sign_data(key,&reply,(ULONG)offsetof(Reply,tag),reply.tag))goto done;
 if(io_all(s,&reply,sizeof(reply),TRUE)&&reply.id){EnterCriticalSection(&lock);Device *d=&devices[idx];if(d->command_id==reply.id){d->sent=TRUE;wcscpy_s(d->info,96,L"Đã gửi, chờ xác nhận");}LeaveCriticalSection(&lock);}
 done: SecureZeroMemory(key,sizeof(key));}
/* A bounded worker pool prevents one stalled peer from blocking every other client. */
typedef struct {SOCKET s;struct sockaddr_in addr;} Peer;
static HANDLE slots;
static DWORD WINAPI peer_thread(void *arg){Peer *p=arg;handle_peer(p->s,&p->addr);closesocket(p->s);HeapFree(GetProcessHeap(),0,p);ReleaseSemaphore(slots,1,NULL);return 0;}
static DWORD WINAPI server(void *arg){(void)arg;SOCKET s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(s==INVALID_SOCKET){InterlockedExchange(&server_state,-1);return 1;}struct sockaddr_in addr={0};addr.sin_family=AF_INET;addr.sin_port=htons(PORT);addr.sin_addr.s_addr=INADDR_ANY;BOOL exclusive=TRUE;setsockopt(s,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,(char*)&exclusive,sizeof(exclusive));u_long nb=1;ioctlsocket(s,FIONBIO,&nb);
 if(bind(s,(struct sockaddr*)&addr,sizeof(addr))||listen(s,64)){InterlockedExchange(&server_state,-1);closesocket(s);return 1;}InterlockedExchange(&server_state,1);
 while(WaitForSingleObject(stop_event,0)==WAIT_TIMEOUT){fd_set fd;FD_ZERO(&fd);FD_SET(s,&fd);struct timeval tv={0,250000};if(select(0,&fd,NULL,NULL,&tv)<=0)continue;struct sockaddr_in a;int n=sizeof(a);SOCKET c=accept(s,(struct sockaddr*)&a,&n);if(c==INVALID_SOCKET)continue;if(!trusted_ip(&a)||WaitForSingleObject(slots,0)!=WAIT_OBJECT_0){closesocket(c);continue;}if(ioctlsocket(c,FIONBIO,&nb)){closesocket(c);ReleaseSemaphore(slots,1,NULL);continue;}Peer *p=HeapAlloc(GetProcessHeap(),0,sizeof(*p));if(!p){closesocket(c);ReleaseSemaphore(slots,1,NULL);continue;}p->s=c;p->addr=a;HANDLE th=CreateThread(NULL,0,peer_thread,p,0,NULL);if(th)CloseHandle(th);else{HeapFree(GetProcessHeap(),0,p);closesocket(c);ReleaseSemaphore(slots,1,NULL);}}
 closesocket(s);for(int i=0;i<16;i++)WaitForSingleObject(slots,INFINITE);return 0;}
static void show_ips(void){ULONG len=15000;IP_ADAPTER_ADDRESSES *a=HeapAlloc(GetProcessHeap(),0,len);wchar_t lan[256]=L"",vpn[256]=L"",line[600];if(a){ULONG rc=GetAdaptersAddresses(AF_INET,GAA_FLAG_SKIP_ANYCAST|GAA_FLAG_SKIP_MULTICAST|GAA_FLAG_SKIP_DNS_SERVER,NULL,a,&len);if(rc==ERROR_BUFFER_OVERFLOW){HeapFree(GetProcessHeap(),0,a);a=HeapAlloc(GetProcessHeap(),0,len);if(a)rc=GetAdaptersAddresses(AF_INET,GAA_FLAG_SKIP_ANYCAST|GAA_FLAG_SKIP_MULTICAST|GAA_FLAG_SKIP_DNS_SERVER,NULL,a,&len);}
 if(a&&rc==NO_ERROR)for(IP_ADAPTER_ADDRESSES *p=a;p;p=p->Next){if(p->OperStatus!=IfOperStatusUp||p->IfType==IF_TYPE_SOFTWARE_LOOPBACK)continue;for(IP_ADAPTER_UNICAST_ADDRESS *u=p->FirstUnicastAddress;u;u=u->Next){if(u->Address.lpSockaddr->sa_family!=AF_INET)continue;struct sockaddr_in *v=(struct sockaddr_in*)u->Address.lpSockaddr;uint32_t ip=ntohl(v->sin_addr.s_addr);wchar_t b[32];if(!trusted_ip(v)||!InetNtopW(AF_INET,&v->sin_addr,b,32))continue;wchar_t *dst=((ip>>22)==0x191)?vpn:lan;if(wcslen(dst)+wcslen(b)+3<256){if(*dst)wcscat_s(dst,256,L", ");wcscat_s(dst,256,b);}}}if(a)HeapFree(GetProcessHeap(),0,a);}
 swprintf_s(line,600,L"IP LAN: %ls    |    IP VPN (CGNAT/Tailscale): %ls    |    TCP %d",*lan?lan:L"Chưa có",*vpn?vpn:L"Chưa có",PORT);SetWindowTextW(ips,line);}
/* UI identities are independent of mutable device slots and row numbers. */
static MasterIdentity view_ids[MAX_DEVICES];
static int view_count,view_online;
static BOOL refreshing,mouse_selecting,right_selecting,menu_active;
static int saved_order[PH_COLUMN_COUNT],saved_width[PH_COLUMN_COUNT];static BOOL columns_ready;
static const int default_width[PH_COLUMN_COUNT]={52,130,120,125,100,100,100,175,78,78,190,116,185,175,245};
typedef struct {int order[PH_COLUMN_COUNT],width[PH_COLUMN_COUNT];} ColumnLayout;
static void restore_columns(void){ColumnLayout c={0};BOOL valid=load_secret(HKEY_CURRENT_USER,MASTER_REG,L"Columns56",(BYTE*)&c,sizeof(c))&&resource_column_order_valid(c.order,PH_COLUMN_COUNT);if(!valid){struct {int order[14],width[14];} old={0};if(load_secret(HKEY_CURRENT_USER,MASTER_REG,L"Columns51",(BYTE*)&old,sizeof(old))&&resource_column_order_valid(old.order,14)){memcpy(c.order,old.order,sizeof(old.order));memcpy(c.width,old.width,sizeof(old.width));c.order[14]=14;c.width[14]=default_width[14];valid=TRUE;}else{struct {int order[13],width[13];} older={0};if(load_secret(HKEY_CURRENT_USER,MASTER_REG,L"Columns41",(BYTE*)&older,sizeof(older))&&resource_column_order_valid(older.order,13)){memcpy(c.order,older.order,sizeof(older.order));memcpy(c.width,older.width,sizeof(older.width));for(int i=13;i<15;i++){c.order[i]=i;c.width[i]=default_width[i];}valid=TRUE;}}}for(int i=0;i<PH_COLUMN_COUNT;i++){if(!valid||c.width[i]<35||c.width[i]>2000)c.width[i]=default_width[i];if(!valid)c.order[i]=i;ListView_SetColumnWidth(list,i,c.width[i]);}ListView_SetColumnOrderArray(list,PH_COLUMN_COUNT,c.order);memcpy(saved_order,c.order,sizeof(saved_order));memcpy(saved_width,c.width,sizeof(saved_width));columns_ready=TRUE;}
static void save_columns(void){if(!columns_ready||!list)return;ColumnLayout c={0};if(!ListView_GetColumnOrderArray(list,PH_COLUMN_COUNT,c.order)||!resource_column_order_valid(c.order,PH_COLUMN_COUNT))return;for(int i=0;i<PH_COLUMN_COUNT;i++){c.width[i]=ListView_GetColumnWidth(list,i);if(c.width[i]<35)c.width[i]=35;if(c.width[i]>2000)c.width[i]=2000;}if(!memcmp(c.order,saved_order,sizeof(saved_order))&&!memcmp(c.width,saved_width,sizeof(saved_width)))return;if(save_secret(HKEY_CURRENT_USER,MASTER_REG,L"Columns56",(BYTE*)&c,sizeof(c))){memcpy(saved_order,c.order,sizeof(saved_order));memcpy(saved_width,c.width,sizeof(saved_width));}}
static int right_row;
static int drag_anchor;
static POINT drag_start;
static BOOL drag_active,drag_add;
static unsigned char drag_base[MAX_DEVICES];
#define DRAG_TIMER 3401
static void setcell(int row,int col,wchar_t *s){ListView_SetItemText(list,row,col,s);}
static void show_list_status(void){
 wchar_t s[256];LONG state=InterlockedCompareExchange(&server_state,0,0);
 swprintf_s(s,256,L"%ls | %d/%d máy đang kết nối | Đã chọn: %u | Ctrl / Shift / kéo chuột; chuột phải để điều khiển",state==1?L"Đang lắng nghe":state==-1?L"Lỗi mở cổng TCP":L"Đang khởi tạo",view_online,view_count,(unsigned)ListView_GetSelectedCount(list));
 SetWindowTextW(status,s);
}
static MasterIdentity identity_of(const Device *d){MasterIdentity k={0};wcscpy_s(k.name,PH_ID_NAME_LEN,d->r.name);memcpy(k.device,d->r.device,sizeof(k.device));return k;}
/* Called with lock held. Do not use a saved slot index to issue an action. */
static int find_device(const MasterIdentity *id){
 for(int i=0;i<MAX_DEVICES;i++)if(devices[i].used&&!memcmp(devices[i].r.device,id->device,16)&&!wcscmp(devices[i].r.name,id->name))return i;
 return -1;
}
static void refresh(void){
 if(mouse_selecting||right_selecting||menu_active||refreshing||GetCapture()==ListView_GetHeader(list))return;
 refreshing=TRUE;
 MasterIdentity old[MAX_DEVICES];unsigned char selected[MAX_DEVICES]={0};int count=view_count;
 memcpy(old,view_ids,(size_t)count*sizeof(*old));
 int focus=ListView_GetNextItem(list,-1,LVNI_FOCUSED),mark=ListView_GetSelectionMark(list),new_mark=-1;
 for(int i=0;i<count;i++)selected[i]=(ListView_GetItemState(list,i,LVIS_SELECTED)&LVIS_SELECTED)!=0;
 int row=0,online=0;SendMessageW(list,WM_SETREDRAW,FALSE,0);EnterCriticalSection(&lock);ULONGLONG now=GetTickCount64();
 for(int i=0;i<MAX_DEVICES;i++){
  Device *d=&devices[i];if(!d->used)continue;BOOL live=device_live(d->used,d->live_seen,now,d->seen);
  if(d->command_id&&((d->command!=CMD_TOOL_SYNC&&now-d->queued>20000)||(d->command==CMD_TOOL_SYNC&&!d->sent&&now-d->queued>TOOL_JOB_MS))){d->command_id=0;d->command=0;d->sent=FALSE;wcscpy_s(d->info,96,L"Hết hạn / chưa xác nhận");}
  wchar_t t[128];swprintf_s(t,128,L"%d",row+1);LVITEMW item={0};item.mask=LVIF_TEXT|LVIF_PARAM;item.iItem=row;item.pszText=t;item.lParam=i;
  if(row>=ListView_GetItemCount(list)){if(ListView_InsertItem(list,&item)<0)continue;}else if(!ListView_SetItem(list,&item))continue;
  if(live)online++;
  view_ids[row]=identity_of(d);int oldrow=master_identity_index(old,count,&view_ids[row]);
  setcell(row,1,d->r.name);setcell(row,2,d->ip);setcell(row,3,!live?L"MẤT KẾT NỐI":d->game_status==GU_STOPPING?L"ĐANG DỪNG":(d->command==CMD_TOOL_SYNC&&d->sent)||gu_busy(d->game_status)?L"ĐANG UPDATE":L"KẾT NỐI");
  for(int j=0;j<3;j++){if(!live)wcscpy_s(t,128,L"--");else swprintf_s(t,128,L"%ls (%u)",d->r.pids[j]?L"ONLINE":L"OFFLINE",d->r.windows[j]);setcell(row,j+4,t);}
  if(live){uint64_t sec=d->r.uptime/1000;swprintf_s(t,128,L"%llu ngày %02llu:%02llu:%02llu",sec/86400,(sec/3600)%24,(sec/60)%60,sec%60);}else wcscpy_s(t,128,L"--");setcell(row,7,t);
  setcell(row,8,live?(d->r.automatic[0]?L"XT BẬT":L"XT TẮT"):L"--");
  setcell(row,9,live?(d->r.automatic[1]?L"TK BẬT":L"TK TẮT"):L"--");setcell(row,10,!live&&gu_busy(d->game_status)?L"GAME MIR4: mất kết nối; chưa rõ kết quả":d->info);
  if(live&&d->resource_peer&&d->resource.cpu<=100)swprintf_s(t,128,L"%u%%%ls",d->resource.cpu,d->resource.cpu_mode?L" (ON)":L"");else wcscpy_s(t,128,L"--");setcell(row,11,t);
  if(live&&d->resource_peer&&d->resource.ram<=100&&d->resource.ram_total)swprintf_s(t,128,L"%u%% | %.1f / %.1f GB",d->resource.ram,(double)d->resource.ram_used/1073741824.0,(double)d->resource.ram_total/1073741824.0);else wcscpy_s(t,128,L"--");setcell(row,12,t);
  if(live&&d->vram_peer&&d->vram_closed!=UINT64_MAX)swprintf_s(t,128,L"%llu",(unsigned long long)d->vram_closed);else wcscpy_s(t,128,L"--");setcell(row,13,t);
  if(live&&d->hung_peer&&d->hung_closed!=UINT64_MAX)swprintf_s(t,128,L"%llu",(unsigned long long)d->hung_closed);else wcscpy_s(t,128,L"--");setcell(row,14,t);
  UINT state=0;if(oldrow>=0&&selected[oldrow])state|=LVIS_SELECTED;if(oldrow>=0&&oldrow==focus)state|=LVIS_FOCUSED;if(oldrow>=0&&oldrow==mark)new_mark=row;
  ListView_SetItemState(list,row,state,LVIS_SELECTED|LVIS_FOCUSED);row++;
 }
 LeaveCriticalSection(&lock);while(ListView_GetItemCount(list)>row)ListView_DeleteItem(list,row);
 view_count=row;view_online=online;ListView_SetSelectionMark(list,new_mark);
 SendMessageW(list,WM_SETREDRAW,TRUE,0);InvalidateRect(list,NULL,FALSE);refreshing=FALSE;show_list_status();
}
static void layout(int w,int h){place(banner,12,8,w-24,64);place(ips,12,77,w-24,27);place(name_label,12,111,112,24);place(name_edit,125,108,170,26);place(make_btn,302,108,138,26);place(key_edit,447,108,w-459,26);place(help,12,142,w-24,26);place(tool_source_label,12,172,145,24);place(tool_source_edit,160,169,w-324,26);place(tool_source_btn,w-156,169,144,26);vk_layout(w,201);place(list,12,255,w-24,h-331);place(fw_status,12,h-72,w-265,29);place(fw_btn,w-245,h-76,233,34);place(status,12,h-32,w-24,24);}

/* Snapshot the selected identities before a modal menu/confirmation. Never
   retarget a command if a row disappears or a device slot is recycled. */
typedef struct {int count;MasterIdentity item[MAX_DEVICES];} TargetGroup;
static void snapshot_selection(TargetGroup *g){
 g->count=0;int r=-1;while((r=ListView_GetNextItem(list,r,LVNI_SELECTED))>=0&&g->count<MAX_DEVICES){if(r<view_count)g->item[g->count++]=view_ids[r];}
}
static void eligible_group(const TargetGroup *g,TargetGroup *out,BOOL removal){
 out->count=0;EnterCriticalSection(&lock);ULONGLONG now=GetTickCount64();
 for(int j=0;j<g->count;j++){int i=find_device(&g->item[j]);if(i<0)continue;Device *d=&devices[i];
  if(removal?(!d->command_id&&device_removable(d->used,d->live_seen,now,d->seen)):(master_can_dispatch(d->used,d->live_seen,now,d->seen,d->command_id)&&!gu_busy(d->game_status)))out->item[out->count++]=g->item[j];
 }LeaveCriticalSection(&lock);
}
static BOOL confirm_group(const wchar_t *action,const TargetGroup *g,int original,BOOL removal,BOOL warning){
 wchar_t prompt[1024];int n=swprintf_s(prompt,1024,L"%ls\n\nSố máy đủ điều kiện: %d/%d\n",action,g->count,original);
 if(n<0)return FALSE;
 for(int j=0;j<g->count&&j<5;j++){int len=swprintf_s(prompt+n,1024-n,L" - %ls\n",g->item[j].name);if(len<0)return FALSE;n+=len;}
 if(g->count>5){int len=swprintf_s(prompt+n,1024-n,L" ... và %d máy khác\n",g->count-5);if(len<0)return FALSE;n+=len;}
 wcscat_s(prompt,1024,removal?L"\nChỉ xóa bản ghi mất kết nối và lệnh chờ cục bộ. Khóa và máy con không thay đổi; máy sẽ xuất hiện lại nếu kết nối.":warning?L"\nCó thể làm mất dữ liệu chưa lưu. Chỉ gửi đến các máy đủ điều kiện đã chọn.":L"\nÁp dụng cho các máy đủ điều kiện đã chọn?");
 for(unsigned scope=0;scope<3;scope++)if(!wcscmp(action,tool_scope_label(scope))){wcsncat_s(prompt,1024,L"\nNguồn: ",_TRUNCATE);wcsncat_s(prompt,1024,tool_sources[scope],_TRUNCATE);wcsncat_s(prompt,1024,scope==TOOL_SCOPE_ALL?L"\nTắt AUTO cả hai, cố gắng đóng XT và TINKER; chép từng file vào Apps, bỏ qua file không ghi được, không rollback; chờ lệnh Master.":L"\nChỉ dừng tool được chọn; chép nội dung vào gói tool đã cấu hình trên Agent.",_TRUNCATE);wcsncat_s(prompt,1024,scope==TOOL_SCOPE_ALL?L" Không gửi lệnh đóng Mir4G. AUTO cả hai vẫn OFF. Ghi đè cả cấu hình. Chỉ dùng nguồn tin cậy.":L" Không gửi lệnh đóng Mir4G. Ghi đè file trùng tên (kể cả cấu hình). AUTO tool được chọn chỉ bật sau xác minh SHA-256. Chỉ dùng nguồn tin cậy.",_TRUNCATE);}
 if(!wcscmp(action,commands[CMD_GAME_STOP]))wcsncat_s(prompt,1024,L"\nHủy cập nhật, đóng Launcher và game số 1 đã xác minh; XT/TINKER vẫn tắt. Có thể cần kiểm tra bản vá khi cập nhật lại.",_TRUNCATE);
 if(!wcscmp(action,commands[CMD_GAME_UPDATE]))wcscat_s(prompt,1024,L"\nĐóng XT/TINKER/Mir4G, cập nhật game bằng Launcher chính thức; sau hoàn tất đóng Launcher/game và giữ dừng cho đến lệnh mới. Có thể dùng chuột trên máy con.");
 if(warning&&!wcscmp(action,commands[CMD_CLOSE_ALL]))wcscat_s(prompt,1024,L"\nMir4 sẽ bị buộc dừng tiến trình đã xác minh, không hiện xác nhận thoát game.");
 return MessageBoxW(win,prompt,APP_TITLE,MB_YESNO|(warning?MB_ICONWARNING:MB_ICONQUESTION)|MB_DEFBUTTON2)==IDYES;
}
static void delete_offline_group(const TargetGroup *selected){
 TargetGroup eligible;eligible_group(selected,&eligible,TRUE);if(!eligible.count){message(win,L"Không có máy đã mất kết nối trong nhóm được chọn.");return;}
 if(!confirm_group(L"Xóa máy đã mất kết nối khỏi danh sách?",&eligible,selected->count,TRUE,FALSE))return;
 int removed=0;EnterCriticalSection(&lock);ULONGLONG now=GetTickCount64();
 for(int j=0;j<eligible.count;j++){int i=find_device(&eligible.item[j]);if(i<0)continue;Device *d=&devices[i];
  if(!d->command_id&&device_removable(d->used,d->live_seen,now,d->seen)){ZeroMemory(d,sizeof(*d));removed++;}
 }
 if(removed)InterlockedExchange(&cache_dirty,1);LeaveCriticalSection(&lock);
 BOOL saved=removed?save_devices():TRUE;
 if(selected->count>1||removed!=selected->count||!saved){wchar_t t[256];swprintf_s(t,256,L"Đã xóa %d/%d máy đã chọn. Bỏ qua %d máy (đang kết nối hoặc không còn tồn tại).%ls",removed,selected->count,selected->count-removed,saved?L"":L"\nChưa lưu được danh sách; sẽ thử lưu lại.");message(win,t);}
}
static void queue_command_group(int cmd,const TargetGroup *selected,DWORD scope){
 if(cmd<1||cmd>CMD_MAX||cmd==12||cmd==13||cmd==CMD_TRIM||cmd==CMD_RAM_CPU||cmd==CMD_CPU_RESTORE||!selected->count)return;
 TargetGroup eligible;eligible_group(selected,&eligible,FALSE);
 if(cmd==CMD_GAME_STOP){eligible.count=0;EnterCriticalSection(&lock);ULONGLONG now=GetTickCount64();for(int j=0;j<selected->count;j++){int i=find_device(&selected->item[j]);if(i>=0){Device *d=&devices[i];if(device_live(d->used,d->live_seen,now,d->seen)&&gu_can_stop(d->game_v2,d->game_status,d->command))eligible.item[eligible.count++]=selected->item[j];}}LeaveCriticalSection(&lock);}
 if(cmd==CMD_TOOL_SYNC){if(!tool_scope_valid(scope)||!tool_root_valid(tool_sources[scope])){message(win,L"Chọn thư mục nguồn đúng loại trong menu TOOL MIR trước.");return;}}
 if(resource_command(cmd)||cmd==CMD_TOOL_SYNC||cmd==CMD_GAME_UPDATE){EnterCriticalSection(&lock);int kept=0;for(int j=0;j<eligible.count;j++){int i=find_device(&eligible.item[j]);if(i>=0&&!gu_busy(devices[i].game_status)&&(cmd==CMD_TOOL_SYNC?devices[i].tool_peer:cmd==CMD_GAME_UPDATE?devices[i].game_status!=GU_UNAVAILABLE:devices[i].resource_peer))eligible.item[kept++]=eligible.item[j];}eligible.count=kept;LeaveCriticalSection(&lock);}
 if(rs_is_command(cmd)){EnterCriticalSection(&lock);int kept=0;for(int j=0;j<eligible.count;j++){int i=find_device(&eligible.item[j]);if(i>=0&&rs_peer(devices[i].r.client))eligible.item[kept++]=eligible.item[j];}eligible.count=kept;LeaveCriticalSection(&lock);}
 if(!eligible.count){message(win,rs_is_command(cmd)?L"Không có Agent V5.4 online và sẵn sàng trong nhóm.":cmd==CMD_GAME_STOP?L"Không có Agent Hotfix 3 online đang cập nhật hoặc giữ dừng.":cmd==CMD_GAME_UPDATE?L"Không có Agent V4.5 sẵn sàng / đã chọn Launcher.":cmd==CMD_TOOL_SYNC?L"Không có Agent V5.1 đã cho phép UPDATE TOOL MIR trong nhóm đang online.":resource_command(cmd)?L"Không có Agent V4.1 đang online và sẵn sàng trong nhóm.":L"Máy đã mất kết nối hoặc còn lệnh đang chờ.");return;}
 BOOL warning=cmd==CMD_GAME_STOP||cmd==CMD_GAME_UPDATE||cmd==CMD_TOOL_SYNC||cmd==CMD_CLOSE_ALL||cmd==CMD_UPDATE||cmd==CMD_REBOOT||cmd==CMD_SHUTDOWN;
 if((warning||selected->count>1)&&!confirm_group(cmd==CMD_TOOL_SYNC?tool_scope_label(scope):commands[cmd],&eligible,selected->count,FALSE,warning))return;
 int queued=0;EnterCriticalSection(&lock);ULONGLONG now=GetTickCount64();
 for(int j=0;j<eligible.count;j++){int i=find_device(&eligible.item[j]);if(i<0)continue;Device *d=&devices[i];
  if((cmd==CMD_GAME_STOP?(device_live(d->used,d->live_seen,now,d->seen)&&gu_can_stop(d->game_v2,d->game_status,d->command)):(master_can_dispatch(d->used,d->live_seen,now,d->seen,d->command_id)&&(!resource_command(cmd)||d->resource_peer)&&(cmd!=CMD_TOOL_SYNC||d->tool_peer)&&(!rs_is_command(cmd)||rs_peer(d->r.client))&&!gu_busy(d->game_status)&&(cmd!=CMD_GAME_UPDATE||d->game_status!=GU_UNAVAILABLE)))){uint64_t id=0;if(random_bytes(&id,sizeof(id))&&id){d->command_id=id;d->command=cmd;d->tool_scope=scope;d->sent=FALSE;d->queued=now;wcscpy_s(d->info,96,cmd==CMD_TOOL_SYNC?L"TOOL MIR: chờ lượt":cmd==CMD_GAME_STOP?L"GAME MIR4: chờ gửi lệnh dừng":L"Đang chờ gửi");queued++;}}
 }LeaveCriticalSection(&lock);
 if(selected->count>1||!queued){wchar_t t[256];swprintf_s(t,256,L"Đã xếp lệnh cho %d/%d máy đã chọn. Bỏ qua %d máy (mất kết nối, có lệnh chờ hoặc không còn đủ điều kiện).\nXem cột Kết quả lệnh để theo dõi xác nhận.",queued,selected->count,selected->count-queued);message(win,t);}
}
static void context_menu(int row,POINT p){
 if(row<0||row>=view_count||menu_active||mouse_selecting)return;
 SetFocus(list);
 if(!(ListView_GetItemState(list,row,LVIS_SELECTED)&LVIS_SELECTED)){
  ListView_SetItemState(list,-1,0,LVIS_SELECTED);ListView_SetItemState(list,row,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);ListView_SetSelectionMark(list,row);
 }else {ListView_SetItemState(list,row,LVIS_FOCUSED,LVIS_FOCUSED);}
 TargetGroup g; snapshot_selection(&g);if(!g.count)return;
 menu_active=TRUE;show_list_status();
 TargetGroup offline;eligible_group(&g,&offline,TRUE);
 HMENU m=CreatePopupMenu();if(m){wchar_t label[96];swprintf_s(label,96,L"Đã chọn %d máy",g.count);AppendMenuW(m,MF_STRING|MF_GRAYED,0,label);AppendMenuW(m,MF_SEPARATOR,0,NULL);
 for(int i=1;i<=CMD_GAME_STOP;i++){if(i==CMD_UPDATE||i==12||i==13||i==CMD_TRIM||i==CMD_RAM_CPU||i==CMD_CPU_RESTORE)continue;if(i==4||i==7||i==10||i==14||i==CMD_TOOL_SYNC||i==CMD_GAME_UPDATE)AppendMenuW(m,MF_SEPARATOR,0,NULL);if(i==CMD_TOOL_SYNC){AppendMenuW(m,MF_STRING,ID_TOOL_TINKER,tool_scope_label(TOOL_SCOPE_TINKER));AppendMenuW(m,MF_STRING,ID_TOOL_XT,tool_scope_label(TOOL_SCOPE_XT));}AppendMenuW(m,MF_STRING,ID_MENU+i,commands[i]);}
 {HMENU a=CreatePopupMenu(),r=CreatePopupMenu();if(a&&r){for(unsigned i=0;i<RS_COUNT;i++){AppendMenuW(a,MF_STRING,ID_MENU+RS_APPLY_FIRST+i,commands[RS_APPLY_FIRST+i]);AppendMenuW(r,MF_STRING,ID_MENU+RS_RESTORE_FIRST+i,commands[RS_RESTORE_FIRST+i]);}AppendMenuW(m,MF_SEPARATOR,0,NULL);AppendMenuW(m,MF_POPUP,(UINT_PTR)a,L"Áp dụng FPS GAME cho máy con");AppendMenuW(m,MF_POPUP,(UINT_PTR)r,L"Khôi phục FPS GAME cho máy con");}else{if(a)DestroyMenu(a);if(r)DestroyMenu(r);}}
 AppendMenuW(m,MF_SEPARATOR,0,NULL);AppendMenuW(m,MF_STRING|(offline.count?MF_ENABLED:MF_GRAYED),ID_DELETE_OFFLINE,L"Xoá máy đã mất kết nối");
 UINT choice=(UINT)TrackPopupMenu(m,TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,win,NULL);DestroyMenu(m);
 if(choice==ID_DELETE_OFFLINE&&offline.count)delete_offline_group(&g);else if(choice==ID_TOOL_XT||choice==ID_TOOL_TINKER)queue_command_group(CMD_TOOL_SYNC,&g,choice==ID_TOOL_XT?TOOL_SCOPE_XT:TOOL_SCOPE_TINKER);else if(choice>ID_MENU&&choice<=ID_MENU+CMD_MAX)queue_command_group((int)choice-ID_MENU,&g,TOOL_SCOPE_ALL);
 }menu_active=FALSE;refresh();
}
/* Report view: drag vertically across full rows. Ctrl+drag adds a range.
   UI refresh pauses only during selection/menu; networking keeps running. */
static int row_at_y(int y,BOOL clamp){
 int n=ListView_GetItemCount(list);if(!n)return -1;int top=ListView_GetTopIndex(list);if(top<0||top>=n)top=0;
 RECT r;if(!ListView_GetItemRect(list,top,&r,LVIR_BOUNDS))return -1;
 if(y<r.top)return clamp?top:-1;
 int height=r.bottom-r.top;if(height<=0)return -1;
 int i=top+(y-r.top)/height;
 if(i>=n)return clamp?n-1:-1;return i;
}
static void select_range(int a,int b,BOOL additive){
 if(a<0||b<0)return;
 for(int i=0;i<view_count;i++){UINT state=master_range_selected(i,a,b,additive,drag_base[i])?LVIS_SELECTED:0;if(ListView_GetItemState(list,i,LVIS_SELECTED)!=state){ListView_SetItemState(list,i,state,LVIS_SELECTED);}}
 ListView_SetItemState(list,b,LVIS_FOCUSED,LVIS_FOCUSED);ListView_SetSelectionMark(list,a);show_list_status();
}
static void end_drag(HWND h){
 if(!mouse_selecting)return;mouse_selecting=FALSE;drag_active=FALSE;KillTimer(h,DRAG_TIMER);if(GetCapture()==h)ReleaseCapture();refresh();
}
static void drag_move(HWND h,int x,int y){
 if(!mouse_selecting)return;
 if(!drag_active){if(abs(x-drag_start.x)<GetSystemMetrics(SM_CXDRAG)&&abs(y-drag_start.y)<GetSystemMetrics(SM_CYDRAG))return;drag_active=TRUE;}
 RECT client;GetClientRect(h,&client);int top=ListView_GetTopIndex(h);RECT r;
 if(top>=0&&ListView_GetItemRect(h,top,&r,LVIR_BOUNDS)){
  int dy=r.bottom-r.top;if(y<r.top)ListView_Scroll(h,0,-dy);else if(y>=client.bottom)ListView_Scroll(h,0,dy);
  if(y>=client.bottom)y=client.bottom-1;
 }
 int row=row_at_y(y,TRUE);select_range(drag_anchor,row,drag_add);
}
static LRESULT CALLBACK list_proc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR sub,DWORD_PTR ref){
 (void)ref;
 switch(msg){
 case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:{
  if(menu_active||right_selecting)return 0;SetFocus(h);int row=row_at_y(GET_Y_LPARAM(lp),FALSE);BOOL ctrl=(wp&MK_CONTROL)!=0,shift=(wp&MK_SHIFT)!=0;
  for(int i=0;i<view_count;i++)drag_base[i]=(ListView_GetItemState(h,i,LVIS_SELECTED)&LVIS_SELECTED)!=0;
  int mark=ListView_GetSelectionMark(h);if(mark<0||mark>=view_count)mark=row;
  drag_start=(POINT){GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};drag_anchor=shift?mark:row;if(drag_anchor<0)drag_anchor=row_at_y(drag_start.y,TRUE);
  drag_add=ctrl;drag_active=FALSE;mouse_selecting=TRUE;
  if(row>=0){if(shift&&mark>=0)select_range(mark,row,ctrl);else{if(!ctrl){ListView_SetItemState(h,-1,0,LVIS_SELECTED);}UINT state=ctrl&&drag_base[row]?0:LVIS_SELECTED;ListView_SetItemState(h,row,state|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);ListView_SetSelectionMark(h,row);}}
  else if(!ctrl&&!shift){ListView_SetItemState(h,-1,0,LVIS_SELECTED);ListView_SetSelectionMark(h,-1);}
  show_list_status();SetCapture(h);if(GetCapture()!=h){end_drag(h);return 0;}SetTimer(h,DRAG_TIMER,100,NULL);return 0;}
 case WM_MOUSEMOVE:if(mouse_selecting){drag_move(h,GET_X_LPARAM(lp),GET_Y_LPARAM(lp));return 0;}break;
 case WM_TIMER:if(wp==DRAG_TIMER){if(mouse_selecting&&drag_active){POINT p;GetCursorPos(&p);ScreenToClient(h,&p);RECT r;GetClientRect(h,&r);int top=ListView_GetTopIndex(h);RECT item;if(p.y>=r.bottom||(top>=0&&ListView_GetItemRect(h,top,&item,LVIR_BOUNDS)&&p.y<item.top))drag_move(h,p.x,p.y);}return 0;}break;
 case WM_LBUTTONUP:if(mouse_selecting){drag_move(h,GET_X_LPARAM(lp),GET_Y_LPARAM(lp));end_drag(h);return 0;}break;
 case WM_CAPTURECHANGED:case WM_CANCELMODE:
  if(mouse_selecting)end_drag(h);
  if(right_selecting){right_selecting=FALSE;if(GetCapture()==h)ReleaseCapture();refresh();}break;
 case WM_RBUTTONDOWN:case WM_RBUTTONDBLCLK:
  if(!mouse_selecting&&!menu_active){right_row=row_at_y(GET_Y_LPARAM(lp),FALSE);right_selecting=TRUE;SetCapture(h);if(GetCapture()!=h)right_selecting=FALSE;}return 0;
 case WM_RBUTTONUP:{if(mouse_selecting||!right_selecting)return 0;POINT p={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};int row=row_at_y(p.y,FALSE);right_selecting=FALSE;if(GetCapture()==h)ReleaseCapture();ClientToScreen(h,&p);if(row==right_row&&row>=0)context_menu(row,p);else refresh();return 0;}
 case WM_CONTEXTMENU:{if(GET_X_LPARAM(lp)==-1&&GET_Y_LPARAM(lp)==-1){int row=ListView_GetNextItem(h,-1,LVNI_FOCUSED);if(row<0)row=ListView_GetNextItem(h,-1,LVNI_SELECTED);RECT r;if(row>=0&&ListView_GetItemRect(h,row,&r,LVIR_BOUNDS)){POINT p={r.left,r.bottom};ClientToScreen(h,&p);context_menu(row,p);}}return 0;}
 case WM_KEYDOWN:if(wp=='A'&&(GetKeyState(VK_CONTROL)&0x8000)){ListView_SetItemState(h,-1,LVIS_SELECTED,LVIS_SELECTED);show_list_status();return 0;}if(wp==VK_ESCAPE&&mouse_selecting){end_drag(h);return 0;}break;
 case WM_NCDESTROY:KillTimer(h,DRAG_TIMER);mouse_selecting=FALSE;right_selecting=FALSE;RemoveWindowSubclass(h,list_proc,sub);break;
 }
 return DefSubclassProc(h,msg,wp,lp);
}
/* Paint whole status cells, not only the text background. Retain normal
   selection on other columns and a system highlight border on colored cells. */
static LRESULT draw_status_cell(NMLVCUSTOMDRAW *d){
 int col=d->iSubItem,row=(int)d->nmcd.dwItemSpec;
 BOOL resource_col=col==11||col==12;if(!resource_col&&!master_status_column(col))return CDRF_DODEFAULT;
 wchar_t text[128]=L"";ListView_GetItemText(list,row,col,text,128);
 BOOL updating=col==3&&!wcscmp(text,L"ĐANG UPDATE");int state=master_status_kind(text),level=0;if(resource_col){wchar_t *end=NULL;unsigned long v=wcstoul(text,&end,10);if(end==text||*end!=L'%'||v>100)return CDRF_DODEFAULT;level=resource_color((uint32_t)v);}else if(state==MASTER_STATUS_NEUTRAL&&!updating)return CDRF_DODEFAULT;
 RECT r;if(!ListView_GetSubItemRect(list,row,col,LVIR_BOUNDS,&r))return CDRF_DODEFAULT;
 if(r.right-r.left<3||r.bottom-r.top<3)return CDRF_DODEFAULT;
 r.right--;r.bottom--;HDC dc=d->nmcd.hdc;int saved=SaveDC(dc);if(!saved)return CDRF_DODEFAULT;
 IntersectClipRect(dc,r.left,r.top,r.right,r.bottom);
 COLORREF bg=updating?RGB(173,101,11):resource_col?(level==1?RGB(20,117,65):level==2?RGB(173,101,11):RGB(181,39,50)):(state==MASTER_STATUS_GOOD?RGB(20,117,65):RGB(181,39,50));
 SetBkColor(dc,bg);ExtTextOutW(dc,0,0,ETO_OPAQUE,&r,L"",0,NULL);
 if(ListView_GetItemState(list,row,LVIS_SELECTED)&LVIS_SELECTED){
  FrameRect(dc,&r,GetSysColorBrush(COLOR_HIGHLIGHT));InflateRect(&r,-1,-1);FrameRect(dc,&r,GetSysColorBrush(COLOR_HIGHLIGHT));
 }
 HFONT font=(HFONT)SendMessageW(list,WM_GETFONT,0,0);if(font)SelectObject(dc,font);
 SetTextColor(dc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);
 r.left+=4;r.right-=4;DrawTextW(dc,text,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
 RestoreDC(dc,saved);return CDRF_SKIPDEFAULT;
}
static LRESULT CALLBACK wnd(HWND h,UINT msg,WPARAM wp,LPARAM lp){switch(msg){case WM_CREATE:win=h;banner=ctl(h,L"STATIC",BANNER,SS_LEFT,0);ips=ctl(h,L"STATIC",L"",0,0);name_label=ctl(h,L"STATIC",L"Tên máy cấp khóa:",0,0);name_edit=ctl(h,L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP,ID_NAME);SendMessageW(name_edit,EM_SETLIMITTEXT,63,0);make_btn=ctl(h,L"BUTTON",L"Tạo khóa riêng",WS_TABSTOP,ID_MAKE);key_edit=ctl(h,L"EDIT",L"",ES_READONLY|ES_AUTOHSCROLL|WS_TABSTOP,ID_KEY);help=ctl(h,L"STATIC",L"Tạo khóa theo tên máy; kéo tiêu đề cột để đổi vị trí, tự lưu bố cục.",0,0);list=ctl(h,WC_LISTVIEWW,L"",LVS_REPORT|LVS_SHOWSELALWAYS|WS_BORDER|WS_TABSTOP,ID_LIST);ListView_SetExtendedListViewStyle(list,LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES|LVS_EX_DOUBLEBUFFER|LVS_EX_HEADERDRAGDROP);const wchar_t *cols[]={L"STT",L"Tên máy con",L"IP kết nối",L"Máy con",L"XT",L"TINKER",L"Mir4global",L"Uptime Windows",L"Auto XT",L"Auto TK",L"Kết quả lệnh",L"CPU",L"RAM (đã dùng / tổng)",L"Số lần đã đóng lỗi VRAM",L"Số lượt cửa sổ bị treo đã tắt"};for(int i=0;i<PH_COLUMN_COUNT;i++){LVCOLUMNW c={0};c.mask=LVCF_TEXT|LVCF_WIDTH;c.pszText=(wchar_t*)cols[i];c.cx=100;ListView_InsertColumn(list,i,&c);}restore_columns();status=ctl(h,L"STATIC",L"",0,0);if(!SetWindowSubclass(list,list_proc,1,0)){message(h,L"Không thể khởi tạo chức năng chọn nhiều máy.");return -1;}fw_status=ctl(h,L"STATIC",L"Firewall: đang kiểm tra LAN / VPN...",0,0);fw_btn=ctl(h,L"BUTTON",L"Kiểm tra / sửa mạng LAN - VPN",WS_TABSTOP,ID_FIREWALL);{HMENU bar=CreateMenu(),sub=CreatePopupMenu();if(bar&&sub){AppendMenuW(sub,MF_STRING,ID_TOOL_SOURCE,L"Chọn nguồn toàn bộ Apps...");AppendMenuW(sub,MF_STRING,ID_TOOL_SOURCE_XT,L"Chọn nguồn XT...");AppendMenuW(sub,MF_STRING,ID_TOOL_SOURCE_TINKER,L"Chọn nguồn TINKER...");AppendMenuW(sub,MF_STRING,ID_TOOL_SHOW,L"Xem thư mục nguồn hiện tại");AppendMenuW(bar,MF_POPUP,(UINT_PTR)sub,L"TOOL MIR");SetMenu(h,bar);}else{if(bar)DestroyMenu(bar);if(sub)DestroyMenu(sub);}}tool_source_label=ctl(h,L"STATIC",L"Nguồn Apps:",0,0);tool_source_edit=ctl(h,L"EDIT",L"",ES_READONLY|ES_AUTOHSCROLL|WS_TABSTOP,0);tool_source_btn=ctl(h,L"BUTTON",L"Chọn thư mục...",WS_TABSTOP,ID_TOOL_SOURCE);tool_load_source();restore_key_fields();vk_create(h);show_ips();SetTimer(h,1,1000,NULL);return 0;
 case WM_SIZE:layout(LOWORD(lp),HIWORD(lp));return 0;case WM_GETMINMAXINFO:((MINMAXINFO*)lp)->ptMinTrackSize=(POINT){840,460};return 0;case WM_TIMER:if(vk_poll()){show_ips();if(fw_event)SetEvent(fw_event);}refresh();show_firewall();{static int t=0;if(++t%15==0)show_ips();if(t%5==0){save_devices();if(GetCapture()!=ListView_GetHeader(list))save_columns();}}return 0;
 case WM_COMMAND:if(LOWORD(wp)==ID_VPN_KEY_APPLY&&HIWORD(wp)==BN_CLICKED){BOOL busy=FALSE;EnterCriticalSection(&lock);busy=tool_transfers!=0;for(int i=0;i<MAX_DEVICES;i++)if(devices[i].command_id&&devices[i].command==CMD_TOOL_SYNC)busy=TRUE;LeaveCriticalSection(&lock);if(busy)message(h,L"Đang UPDATE TOOL, chưa áp dụng KEY VPN.");else vk_apply(h,stop_event);return 0;}if(LOWORD(wp)==ID_TOOL_SHOW){wchar_t paths[3*TS_PATH+100];swprintf_s(paths,3*TS_PATH+100,L"Apps: %ls\nXT: %ls\nTINKER: %ls",tool_sources[0],tool_sources[1],tool_sources[2]);message(h,paths);return 0;}if(LOWORD(wp)==ID_TOOL_SOURCE||LOWORD(wp)==ID_TOOL_SOURCE_XT||LOWORD(wp)==ID_TOOL_SOURCE_TINKER){BOOL busy=FALSE;EnterCriticalSection(&lock);if(tool_transfers)busy=TRUE;for(int i=0;i<MAX_DEVICES;i++)if(devices[i].command_id&&devices[i].command==CMD_TOOL_SYNC)busy=TRUE;LeaveCriticalSection(&lock);if(busy)message(h,L"Đang có máy chờ/đồng bộ TOOL MIR; chưa thể đổi nguồn.");else tool_choose_source(LOWORD(wp)==ID_TOOL_SOURCE_XT?TOOL_SCOPE_XT:LOWORD(wp)==ID_TOOL_SOURCE_TINKER?TOOL_SCOPE_TINKER:TOOL_SCOPE_ALL);return 0;}if(LOWORD(wp)==ID_FIREWALL){repair_firewall(h);return 0;}if(LOWORD(wp)==ID_NAME&&HIWORD(wp)==EN_CHANGE){if(key_edit)SetWindowTextW(key_edit,L"");return 0;}if(LOWORD(wp)==ID_MAKE){wchar_t n[64]={0},hex[65];BYTE k[32];GetWindowTextW(name_edit,n,64);if(!valid_name(n)||!derive_key(n,k)){message(h,L"Tên không hợp lệ hoặc lỗi tạo khóa.");return 0;}if(!save_secret(HKEY_CURRENT_USER,MASTER_REG,L"LastName31",(BYTE*)n,sizeof(n)))message(h,L"Không lưu được tên cấp khóa gần nhất.");key_hex(k,hex);SetWindowTextW(key_edit,hex);SendMessageW(key_edit,EM_SETSEL,0,-1);SetFocus(key_edit);SecureZeroMemory(k,32);}return 0;
 case WM_NOTIFY:{NMHDR *n=(NMHDR*)lp;if(n->hwndFrom==list&&n->code==LVN_ITEMCHANGED){if(!refreshing&&!mouse_selecting&&status)show_list_status();return 0;}if(n->hwndFrom==list&&n->code==NM_CUSTOMDRAW){NMLVCUSTOMDRAW *d=(NMLVCUSTOMDRAW*)lp;if(d->nmcd.dwDrawStage==CDDS_PREPAINT)return CDRF_NOTIFYITEMDRAW;if(d->nmcd.dwDrawStage==CDDS_ITEMPREPAINT)return CDRF_NOTIFYSUBITEMDRAW;if(d->nmcd.dwDrawStage==(CDDS_ITEMPREPAINT|CDDS_SUBITEM))return draw_status_cell(d);}break;}
 case WM_CLOSE:save_columns();save_window(h,HKEY_CURRENT_USER,MASTER_REG);DestroyWindow(h);return 0;case WM_DESTROY:KillTimer(h,1);SetEvent(stop_event);PostQuitMessage(0);return 0;}return DefWindowProcW(h,msg,wp,lp);}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE prev,PWSTR args,int show){(void)prev;(void)args;HANDLE mutex=CreateMutexW(NULL,TRUE,L"Local\\PhamHungLinkMaster");if(!mutex||GetLastError()==ERROR_ALREADY_EXISTS){if(mutex)CloseHandle(mutex);return 0;}WSADATA ws;if(WSAStartup(MAKEWORD(2,2),&ws))return 1;if(!load_secret(HKEY_CURRENT_USER,MASTER_REG,L"Key",master_key,32)){if(secret_exists(HKEY_CURRENT_USER,MASTER_REG,L"Key")){message(NULL,L"Không đọc được khóa cũ. Không tạo khóa mới để tránh mất liên kết. Mở bằng tài khoản Windows đã cấp khóa.");return 1;}if(!random_bytes(master_key,32)||!save_secret(HKEY_CURRENT_USER,MASTER_REG,L"Key",master_key,32)){message(NULL,L"Không lưu được khóa máy chính.");return 1;}}InitializeCriticalSection(&lock);load_devices();stop_event=CreateEventW(NULL,TRUE,FALSE,NULL);fw_event=CreateEventW(NULL,FALSE,FALSE,NULL);slots=CreateSemaphoreW(NULL,16,16,NULL);if(!stop_event||!slots||!fw_event)return 1;INITCOMMONCONTROLSEX ic={sizeof(ic),ICC_LISTVIEW_CLASSES};InitCommonControlsEx(&ic);WNDCLASSW wc={0};wc.lpfnWndProc=wnd;wc.hInstance=inst;wc.lpszClassName=L"PhamHungMaster";wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101));wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);if(!RegisterClassW(&wc))return 1;HWND h=CreateWindowW(wc.lpszClassName,L"PhamHung Link V5.5.1 - MÁY CHÍNH",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,650,NULL,NULL,inst,NULL);if(!h)return 1;ShowWindow(h,show);restore_window(h,HKEY_CURRENT_USER,MASTER_REG);UpdateWindow(h);vpn_open(L"Master",vpn_notice,320);worker=CreateThread(NULL,0,server,NULL,0,NULL);if(!worker)InterlockedExchange(&server_state,-1);fw_worker=CreateThread(NULL,0,firewall_loop,NULL,0,NULL);if(!fw_worker){SetWindowTextW(fw_status,L"Không tạo được luồng kiểm tra Firewall.");}MSG m;while(GetMessageW(&m,NULL,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}SetEvent(stop_event);if(worker){WaitForSingleObject(worker,INFINITE);CloseHandle(worker);}if(fw_worker){WaitForSingleObject(fw_worker,INFINITE);CloseHandle(fw_worker);}/* Drain all peer threads before freeing shared state. */for(int i=0;i<16;i++)WaitForSingleObject(slots,INFINITE);save_devices();vk_shutdown();vpn_close();CloseHandle(fw_event);CloseHandle(slots);CloseHandle(stop_event);DeleteCriticalSection(&lock);SecureZeroMemory(master_key,32);WSACleanup();CloseHandle(mutex);return 0;}
