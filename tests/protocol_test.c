#include "common.h"
#include <stddef.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;} }while(0)
/* Native Windows regression using actual RenderScale implementation with a
   fake Agent lifecycle and a disposable local test directory, no game launch. */
#include <tlhelp32.h>
#include <commdlg.h>
#include "app_identity.h"
#define PATH_LEN 1024
#define REG_AGENT L"Software\\PhamHungLink\\RenderScaleTestOnly"
#define TP_IDLE 0
static struct {wchar_t path[3][PATH_LEN];DWORD automatic[2];} cfg;
static DWORD auto_game;
static BOOL close_pending,power_pending,choosing,tool_blocked;
static HANDLE game_helper;
static HWND win;
static DWORD fake_game_state;
static LONG fake_tool_phase;
static DWORD gu_status(void){return fake_game_state;}
static BOOL gu_other_helper(void){return FALSE;}
static LONG tool_get_phase(void){return fake_tool_phase;}
static const wchar_t *image_base(const wchar_t *p){const wchar_t *q=wcsrchr(p,L'\\');return q?q+1:p;}
static void note(const wchar_t *p){(void)p;}
#define PH_RS_AGENT_IMPLEMENTATION
#include "render_scale.h"
#undef PH_RS_AGENT_IMPLEMENTATION
static int rs_windows_test(void){
 wchar_t root[PATH_LEN],folder[PATH_LEN],canonical[PATH_LEN],dll[PATH_LEN],conf[PATH_LEN],log[PATH_LEN];
 DWORD n=GetTempPathW(PATH_LEN,root);CHECK(n&&n<PATH_LEN);CHECK(GetTempFileNameW(root,L"RS5",0,folder));CHECK(DeleteFileW(folder)&&CreateDirectoryW(folder,NULL));
 HANDLE d=CreateFileW(folder,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);CHECK(d!=INVALID_HANDLE_VALUE);
 n=GetFinalPathNameByHandleW(d,canonical,PATH_LEN,FILE_NAME_NORMALIZED);CloseHandle(d);CHECK(n>4&&n<PATH_LEN&&!wcsncmp(canonical,L"\\\\?\\",4));wcscpy_s(folder,PATH_LEN,canonical+4);
 CHECK(rs_join(rs_exe,folder,L"Mir4G.exe")&&rs_join(dll,folder,L"d3d11.dll")&&rs_join(conf,folder,L"RenderScaleDX11.scale")&&rs_join(log,folder,L"RenderScaleDX11.log"));
 CHECK(rs_write_atomic(folder,rs_exe,"test",4,FALSE));CHECK(rs_dll_state(dll)==RS_MISSING);CHECK(!rs_remote(RS_APPLY_FIRST)&&rs_absent(dll)&&rs_absent(conf));
 CHECK(rs_write_atomic(folder,dll,"foreign",7,FALSE));CHECK(!rs_action(RS_LOCAL_APPLY,10)&&rs_dll_state(dll)==RS_FOREIGN&&rs_absent(conf));CHECK(DeleteFileW(dll));
 CHECK(rs_write_atomic(folder,conf,"other",5,FALSE));CHECK(!rs_action(RS_LOCAL_APPLY,10)&&rs_absent(dll));CHECK(DeleteFileW(conf));
 /* Never run the cold branch while a real MIR4 process exists. CI is clean. */
 CHECK(!rs_running());auto_game=1;CHECK(!rs_action(RS_LOCAL_APPLY,10)&&rs_absent(dll));auto_game=0;
 CHECK(rs_action(RS_LOCAL_APPLY,10)&&rs_dll_state(dll)==RS_OWNED);unsigned s=0,f=0;CHECK(rs_read_cfg(conf,&s,&f)&&s==100&&f==10);
 CHECK(rs_action(RS_GRAPHICS,40)&&rs_read_cfg(conf,&s,&f)&&s==40&&f==10);
 auto_game=1;cfg.automatic[0]=cfg.automatic[1]=1;CHECK(rs_remote(RS_APPLY_FIRST+2)&&rs_read_cfg(conf,&s,&f)&&s==40&&f==8);
 CHECK(rs_remote(RS_RESTORE_FIRST+7)&&rs_read_cfg(conf,&s,&f)&&s==40&&f==0);CHECK(auto_game==1&&cfg.automatic[0]==1&&cfg.automatic[1]==1);CHECK(!rs_action(RS_GRAPHICS,100)&&!rs_action(RS_UNINSTALL,0));
 fake_game_state=GU_RUNNING;CHECK(!rs_remote(RS_APPLY_FIRST+3));fake_game_state=GU_READY;fake_tool_phase=1;CHECK(!rs_remote(RS_APPLY_FIRST+3));fake_tool_phase=TP_IDLE;
 CHECK(rs_read_cfg(conf,&s,&f)&&s==40&&f==0);
 CHECK(rs_write_atomic(folder,conf,"broken",6,TRUE));CHECK(!rs_remote(RS_APPLY_FIRST+3));
 auto_game=0;cfg.automatic[0]=cfg.automatic[1]=0;CHECK(rs_action(RS_GRAPHICS,100)&&rs_read_cfg(conf,&s,&f)&&s==100&&f==10);
 CHECK(rs_write_atomic(folder,log,"old log",7,FALSE));CHECK(rs_action(RS_UNINSTALL,0)&&rs_absent(dll)&&rs_absent(conf)&&!rs_absent(log));CHECK(DeleteFileW(log)&&DeleteFileW(rs_exe)&&RemoveDirectoryW(folder));rs_exe[0]=0;
 puts("render-scale native file test OK");return 0;
}
int main(void){CHECK(!rs_windows_test());CHECK(sizeof(Challenge)==36);CHECK(sizeof(ResourceReport)==92);CHECK(offsetof(ResourceReport,tag)==60);CHECK(sizeof(Report)==296);CHECK(offsetof(Report,tag)==264);CHECK(sizeof(Reply)==112);CHECK(offsetof(Reply,tag)==80);BYTE key[32]={0},other[32]={1},tag[32];wchar_t hex[65];key_hex(key,hex);CHECK(key_parse(hex,other));CHECK(!memcmp(key,other,32));CHECK(!key_parse(L"bad",other));
 BYTE refkey[32]={0};memset(refkey,0x0b,20);BYTE expected[32]={0xb0,0x34,0x4c,0x61,0xd8,0xdb,0x38,0x53,0x5c,0xa8,0xaf,0xce,0xaf,0x0b,0xf1,0x2b,0x88,0x1d,0xc2,0x00,0xc9,0x83,0x3d,0xa7,0x26,0xe9,0x37,0x6c,0x2e,0x32,0xcf,0xf7};CHECK(sign_data(refkey,"Hi There",8,tag));CHECK(!memcmp(expected,tag,32));
 Report r={0};r.magic=MAGIC;wcscpy_s(r.name,64,L"PC-01");CHECK(random_bytes(r.server,32));CHECK(random_bytes(r.client,32));rs_mark_client(r.client);CHECK(rs_peer(r.client));CHECK(sign_data(key,&r,(ULONG)offsetof(Report,tag),r.tag));CHECK(check_tag(key,&r,(ULONG)offsetof(Report,tag),r.tag));r.client[0]^=1;CHECK(!rs_peer(r.client)&&!check_tag(key,&r,(ULONG)offsetof(Report,tag),r.tag));r.client[0]^=1;r.windows[0]=2;CHECK(!check_tag(key,&r,(ULONG)offsetof(Report,tag),r.tag));r.windows[0]=0;other[0]=1;CHECK(!check_tag(other,&r,(ULONG)offsetof(Report,tag),r.tag));
 ResourceReport ext={0};memcpy(ext.report_tag,r.tag,32);ext.cpu=51;ext.ram=70;ext.ram_used=7;ext.ram_total=10;ext.cpu_mode=1;CHECK(sign_data(key,&ext,(ULONG)offsetof(ResourceReport,tag),ext.tag));CHECK(check_tag(key,&ext,(ULONG)offsetof(ResourceReport,tag),ext.tag));ext.cpu=52;CHECK(!check_tag(key,&ext,(ULONG)offsetof(ResourceReport,tag),ext.tag));ext.cpu=51;ext.report_tag[0]^=1;CHECK(!check_tag(key,&ext,(ULONG)offsetof(ResourceReport,tag),ext.tag));
 VramReport vr={0};CHECK(sizeof(vr)==72&&offsetof(VramReport,tag)==40);memcpy(vr.report_tag,r.tag,32);vr.closed=5;CHECK(sign_data(key,&vr,(ULONG)offsetof(VramReport,tag),vr.tag));CHECK(check_tag(key,&vr,(ULONG)offsetof(VramReport,tag),vr.tag));vr.closed++;CHECK(!check_tag(key,&vr,(ULONG)offsetof(VramReport,tag),vr.tag));vr.closed--;vr.report_tag[0]^=1;CHECK(!check_tag(key,&vr,(ULONG)offsetof(VramReport,tag),vr.tag));
 Reply p={0};p.magic=MAGIC;p.command=CMD_PAUSE_X;p.id=123;memcpy(p.server,r.server,32);memcpy(p.client,r.client,32);CHECK(sign_data(key,&p,(ULONG)offsetof(Reply,tag),p.tag));CHECK(check_tag(key,&p,(ULONG)offsetof(Reply,tag),p.tag));p.client[0]^=1;CHECK(!check_tag(key,&p,(ULONG)offsetof(Reply,tag),p.tag));CHECK(valid_name(L"Máy 01"));CHECK(!valid_name(L""));CHECK(!valid_name(L"bad\nname"));WSADATA ws;CHECK(WSAStartup(MAKEWORD(2,2),&ws)==0);CHECK(valid_ip(L"192.168.1.2"));CHECK(!valid_ip(L"not-ip"));struct sockaddr_in addr={0};CHECK(InetPtonW(AF_INET,L"100.64.0.1",&addr.sin_addr)==1&&trusted_ip(&addr));CHECK(InetPtonW(AF_INET,L"8.8.8.8",&addr.sin_addr)==1&&!trusted_ip(&addr));WSACleanup();puts("protocol-test OK");return 0;}
