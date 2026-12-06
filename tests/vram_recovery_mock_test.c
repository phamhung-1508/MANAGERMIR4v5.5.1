/* Compile and execute the actual production vram_recovery.h against Win32
   stubs. No real window, process, registry, or mouse is touched. */
#include <stdio.h>
#include <stdint.h>
#include <wchar.h>
#include <string.h>
#include <stdlib.h>
#include "app_identity.h"
#define CHECK(x) do { if(!(x)){fprintf(stderr,"Failed line %d: %s\n",__LINE__,#x);return 1;} } while(0)
#define PATH_LEN 1024
#define TRUE 1
#define FALSE 0
#define CALLBACK
#define WAIT_TIMEOUT 258
#define PROCESS_QUERY_LIMITED_INFORMATION 0x1000
#define SYNCHRONIZE 0x100000
#define IDOK 1
#define GWL_STYLE (-16)
#define SS_TYPEMASK 31
#define SS_LEFT 0
#define SS_CENTER 1
#define SS_RIGHT 2
#define SS_SIMPLE 11
#define SS_LEFTNOWORDWRAP 12
#define BS_TYPEMASK 15
#define BS_PUSHBUTTON 0
#define BS_DEFPUSHBUTTON 1
#define BS_OWNERDRAW 11
#define WM_SYSCOMMAND 0x112
#define SC_CLOSE 0xf060
#define SMTO_ABORTIFHUNG 2
#define SMTO_BLOCK 1
#define BM_CLICK 0xf5
#define WM_COMMAND 0x111
#define WM_CLOSE 0x10
#define BN_CLICKED 0
#define MAKEWPARAM(a,b) ((uintptr_t)(a)|((uintptr_t)(b)<<16))
#define TP_IDLE 0
#define ZeroMemory(p,n) memset((p),0,(n))
#define HKEY_LOCAL_MACHINE NULL
#define REG_AGENT L"mock"
#define KEY_SET_VALUE 2
#define ERROR_SUCCESS 0
#define REG_SZ 1
#define swprintf_s swprintf
/* Windows LLP64 DWORD is unsigned long; only mock IDs are used here. */
typedef unsigned long DWORD;
typedef unsigned int UINT;
typedef uintptr_t DWORD_PTR;
typedef int BOOL;
typedef uint64_t ULONGLONG;
typedef intptr_t LPARAM,LONG_PTR;
typedef unsigned char BYTE;
typedef void *HKEY;
typedef struct {uint32_t lo,hi;} FILETIME;
typedef struct {unsigned short wYear,wMonth,wDay,wHour,wMinute,wSecond;} SYSTEMTIME;
typedef struct MockProcess {DWORD pid;FILETIME born;const wchar_t *image;BOOL local,user,alive;} MockProcess,*HANDLE;
typedef struct MockWindow {const wchar_t *cls,*text;DWORD pid;BOOL visible,enabled,exists;int id;LONG_PTR style;struct MockWindow *parent;unsigned clicks,fallbacks,closes;} MockWindow,*HWND;
static MockProcess mp[8];static MockWindow mw[128];
static unsigned np,nw,notes;static HWND fail_read;static int post_fail,store_fail,store_exists,store_bad;static uint64_t stored;static ULONGLONG tick_ms;
static int held,game_busy,phase,tool_blocked,close_pending,close_count,power_pending,choosing;
static struct {wchar_t path[3][PATH_LEN];} cfg;
static struct {wchar_t image[PATH_LEN];} profile[3];
static struct {DWORD pid;int app,game,force_allowed;DWORD windows;FILETIME born;} procs[8];
static int proc_count,app_scan_complete=1;
static wchar_t game_launcher[PATH_LEN],rs_exe[PATH_LEN];
static int gu_held(void){return held;}static int gu_status(void){return game_busy;}static int gu_busy(int s){return s;}
static int tool_get_phase(void){return phase;}static int gu_valid(const wchar_t *p){return *p!=0;}
#define wcscpy_s mock_wcscpy_s
static int mock_wcscpy_s(wchar_t *d,size_t n,const wchar_t *s){if(wcslen(s)>=n)return 1;wcscpy(d,s);return 0;}
static const wchar_t *image_base(const wchar_t *p){const wchar_t *q=wcsrchr(p,L'\\');return q?q+1:p;}
static int final_path(const wchar_t *p,wchar_t *out,DWORD n){if(!*p)return 0;if(app_prefix(p,L"\\\\?\\"))return !wcscpy_s(out,n,p);return swprintf(out,n,L"\\\\?\\%ls",p)>0;}
static int eq_path(const wchar_t *a,const wchar_t *b){return *a&&*b&&app_equal(a,b);}
static int same_image(const wchar_t *a,const wchar_t *b){wchar_t x[PATH_LEN],y[PATH_LEN];return final_path(a,x,PATH_LEN)&&final_path(b,y,PATH_LEN)&&eq_path(x,y);}
static int profile_valid(int j){return !!*profile[j].image;}
static HANDLE find_proc(DWORD p){for(unsigned i=0;i<np;i++)if(mp[i].pid==p)return &mp[i];return NULL;}
static DWORD GetCurrentProcessId(void){return 999;}
static BOOL same_session(DWORD p){HANDLE h=find_proc(p);return h&&h->local;}
static HANDLE OpenProcess(DWORD access,BOOL inherit,DWORD p){(void)access;(void)inherit;return find_proc(p);}
static void CloseHandle(HANDLE h){(void)h;}
static DWORD WaitForSingleObject(HANDLE h,DWORD n){(void)n;return h->alive?WAIT_TIMEOUT:0;}
static BOOL same_user(HANDLE h){return h->user;}
static BOOL process_birth(HANDLE h,FILETIME *b){*b=h->born;return TRUE;}
static BOOL query_image(HANDLE h,wchar_t *out){return !wcscpy_s(out,PATH_LEN,h->image);}
static BOOL selectable_image(const wchar_t *p){return app_prefix(p,L"\\\\?\\");}
static int CompareFileTime(const FILETIME *a,const FILETIME *b){return a->lo!=b->lo||a->hi!=b->hi;}
static ULONGLONG GetTickCount64(void){return tick_ms;}
static BOOL IsWindow(HWND h){return h&&h->exists;}
static BOOL IsWindowVisible(HWND h){return IsWindow(h)&&h->visible;}
static BOOL IsWindowEnabled(HWND h){return IsWindow(h)&&h->enabled;}
static HWND GetParent(HWND h){return h->parent;}
static BOOL IsChild(HWND parent,HWND h){for(h=h->parent;h;h=h->parent)if(h==parent)return TRUE;return FALSE;}
static int GetDlgCtrlID(HWND h){return h->id;}
static LONG_PTR GetWindowLongPtrW(HWND h,int i){(void)i;return h->style;}
static DWORD GetWindowThreadProcessId(HWND h,DWORD *p){*p=h?h->pid:0;return 1;}
static int GetWindowTextW(HWND h,wchar_t *out,int n){if(wcscpy_s(out,(size_t)n,h->text))return 0;return (int)wcslen(out);}
static BOOL crash_class(HWND h,const wchar_t *s){return IsWindow(h)&&app_equal(h->cls,s);}
static BOOL crash_read(HWND h,wchar_t *out,size_t n,ULONGLONG deadline){return h!=fail_read&&tick_ms<deadline&&!wcscpy_s(out,n,h->text);}
typedef struct {wchar_t body[2048];HWND button;unsigned buttons,reads;BOOL bad;ULONGLONG deadline;DWORD pid;} CrashText;
static BOOL EnumWindows(BOOL (*fn)(HWND,LPARAM),LPARAM p){for(unsigned i=0;i<nw;i++)if(mw[i].exists&&!mw[i].parent&&!fn(&mw[i],p))return FALSE;return TRUE;}
static BOOL EnumChildWindows(HWND h,BOOL (*fn)(HWND,LPARAM),LPARAM p){for(unsigned i=0;i<nw;i++)if(mw[i].exists&&IsChild(h,&mw[i])&&!fn(&mw[i],p))return FALSE;return TRUE;}
static BOOL PostMessageW(HWND h,unsigned m,uintptr_t w,LPARAM p){(void)w;(void)p;if(post_fail)return FALSE;if(m==BM_CLICK)h->clicks++;else if(m==WM_COMMAND)h->fallbacks++;else if(m==WM_CLOSE||m==WM_SYSCOMMAND)h->closes++;else return FALSE;return TRUE;}
static BOOL SendMessageTimeoutW(HWND h,UINT m,uintptr_t w,LPARAM p,UINT flags,UINT ms,DWORD_PTR *result){(void)flags;(void)ms;*result=0;return PostMessageW(h,m,w,p);}
static void GetLocalTime(SYSTEMTIME *s){memset(s,0,sizeof(*s));}
static int RegCreateKeyExW(HKEY a,const wchar_t *b,DWORD c,void*d,DWORD e,DWORD f,void*g,HKEY*h,void*i){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)i;return 5;}
static int RegSetValueExW(HKEY a,const wchar_t*b,DWORD c,DWORD d,const BYTE*e,DWORD f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return 5;}
static void RegCloseKey(HKEY h){(void)h;}
static void note(const wchar_t *s){(void)s;notes++;}
static BOOL secret_exists(HKEY r,const wchar_t *sub,const wchar_t *name){(void)r;(void)sub;(void)name;return store_exists;}
static BOOL load_secret(HKEY r,const wchar_t *sub,const wchar_t *name,BYTE *out,DWORD n){(void)r;(void)sub;(void)name;if(store_bad||!store_exists||n!=sizeof(stored))return FALSE;memcpy(out,&stored,n);return TRUE;}
static BOOL save_secret(HKEY r,const wchar_t *sub,const wchar_t *name,const BYTE *in,DWORD n){(void)r;(void)sub;(void)name;if(store_fail||n!=sizeof(stored))return FALSE;memcpy(&stored,in,n);store_exists=1;return TRUE;}
#include "vram_recovery.h"
static const wchar_t *fatal=L"Out of video memory trying to allocate a texture! Make sure your video card has the minimum required memory, try lowering the resolution and/or closing other applications that are running. Exiting...";
static void proc(DWORD pid,const wchar_t *image,BOOL user){mp[np++]=(MockProcess){pid,{(uint32_t)pid,0},image,1,user,1};}
static HWND window(const wchar_t *cls,const wchar_t *text,DWORD pid,HWND parent,int id,LONG_PTR style){HWND h=&mw[nw++];*h=(MockWindow){cls,text,pid,1,1,1,id,style,parent,0,0,0};return h;}
static HWND dialog(DWORD pid,const wchar_t *title,const wchar_t *body,const wchar_t *label){HWND d=window(L"#32770",title,pid,NULL,0,0);window(L"Static",body,pid,d,0,SS_LEFT);window(L"Button",label,pid,d,IDOK,BS_DEFPUSHBUTTON);return d;}
static HWND button(HWND d){return d+2;}
int main(void){
 const wchar_t *game=L"C:\\Wemade\\Mir4Global\\Mir4Client\\MirMobile\\Binaries\\Win64\\Mir4G.exe";
 vram_boot();CHECK(vram_count()==0);
 proc(1,game,1);proc(2,game,1);proc(3,L"D:\\Other\\Fake.exe",1);proc(4,game,0);proc(5,game,1);
 proc(6,L"C:\\Wemade\\Mir4Global\\Mir4Client\\MirMobile\\Binaries\\Win64\\Mir4G12.exe",1);
 HWND a=dialog(1,L"错误",fatal,L"确定"),b=dialog(2,L"Error",fatal,L"OK");
 HWND wrong=dialog(3,L"Error",fatal,L"OK"),otheruser=dialog(4,L"Error",fatal,L"OK");
 HWND normal=dialog(5,L"Error",L"Network error. Exiting...",L"OK"),cancel=dialog(5,L"Error",fatal,L"Cancel");
 HWND alt=dialog(6,L"Error",fatal,L"&OK");button(alt)->id=101;
 tick_ms=1000;vram_tick();CHECK(!a->fallbacks&&!b->fallbacks);
 held=1;tick_ms=3000;vram_tick();CHECK(!a->fallbacks&&!b->fallbacks);
 held=0;tick_ms=5000;vram_tick();CHECK(a->fallbacks==1&&b->fallbacks==1&&button(alt)->clicks==1);
 CHECK(vram_count()==0); /* posting alone is not confirmation */
 CHECK(!wrong->fallbacks&&!otheruser->fallbacks&&!normal->fallbacks&&!cancel->fallbacks);
 tick_ms=7000;vram_tick();CHECK(!button(a)->clicks&&!button(b)->clicks);
 /* Hidden English popup is not closed. Destroyed Chinese popup is counted once. */
 a->exists=0;button(a)->exists=0;b->visible=0;tick_ms=9000;vram_tick();CHECK(vram_count()==1&&stored==1&&alt->fallbacks==1&&!button(b)->clicks);
 b->visible=1;tick_ms=11000;vram_tick();CHECK(button(b)->clicks==1&&vram_count()==1);
 b->exists=0;alt->exists=0;tick_ms=13000;vram_tick();CHECK(vram_count()==3&&stored==3);
 tick_ms=15000;vram_tick();CHECK(vram_count()==3); /* no duplicates */
 /* Failed messages, stale disappearance, and a Master hold cannot count. */
 HWND c=dialog(1,L"Error",fatal,L"OK"),d=dialog(2,L"Error",fatal,L"OK");
 tick_ms=17000;vram_tick();post_fail=1;tick_ms=19000;vram_tick();CHECK(!c->fallbacks&&!d->fallbacks);
 c->exists=0;post_fail=0;tick_ms=23000;vram_tick();CHECK(vram_count()==3&&button(d)->clicks==1);
 held=1;d->exists=0;tick_ms=25000;vram_tick();CHECK(vram_count()==3);held=0;
 HWND e=dialog(1,L"Error",fatal,L"OK");tick_ms=27000;vram_tick();tick_ms=29000;vram_tick();CHECK(e->fallbacks==1);
 tick_ms=45000;e->exists=0;vram_tick();CHECK(vram_count()==3);
 /* Persist count across restart; retry failed registry write without double counting. */
 HWND f=dialog(1,L"Error",fatal,L"OK");tick_ms=47000;vram_tick();tick_ms=49000;vram_tick();CHECK(f->fallbacks==1);
 f->exists=0;store_fail=1;tick_ms=51000;vram_tick();CHECK(vram_count()==4&&stored==3&&vram_count_dirty);
 store_fail=0;tick_ms=81000;vram_tick();CHECK(stored==4&&!vram_count_dirty);
 /* Third attempt targets the verified dialog only, and remains bounded. */
 HWND g=dialog(1,L"Error",fatal,L"OK");tick_ms=83000;vram_tick();tick_ms=85000;vram_tick();tick_ms=89000;vram_tick();tick_ms=93000;vram_tick();CHECK(g->fallbacks==1&&button(g)->clicks==1&&g->closes==1);tick_ms=97000;vram_tick();CHECK(g->closes==1&&button(g)->clicks==2&&vram_count()==4);
 tick_ms=101000;vram_tick();CHECK(g->closes==2);tick_ms=105000;vram_tick();CHECK(g->closes==2&&button(g)->clicks==2);
 g->exists=0;tick_ms=107000;vram_tick();CHECK(vram_count()==5&&stored==5);
 /* New: alternate verified game path, nonstandard dialog class, ownerdraw
    button without command ID and nested child controls. */
 proc(7,L"C:\\Wemade\\Mir4Global\\Alternate\\Mir4G.exe",1);
 HWND custom=window(L"CustomError",L"Error",7,NULL,0,0);
 HWND panel=window(L"Panel",L"",7,custom,0,0);
 window(L"Edit",fatal,7,panel,0,0);HWND nested=window(L"Button",L"OK",7,panel,0,BS_OWNERDRAW);
 HWND unrelated=dialog(7,L"Error",L"Out of video memory trying to allocate a texture! Retry?",L"OK");
 HWND extra=dialog(7,L"Error",fatal,L"OK");window(L"Button",L"Cancel",7,extra,2,0);
 tick_ms=109000;vram_tick();tick_ms=111000;vram_tick();CHECK(nested->clicks==1&&!unrelated->fallbacks&&!extra->fallbacks);
 custom->exists=0;tick_ms=113000;vram_tick();CHECK(vram_count()==6&&stored==6);
 HWND blank=dialog(7,L"Error",fatal,L"");VramDialog info={0};HANDLE verified=vram_inspect(blank,&info,tick_ms+400);CHECK(verified&&info.button==button(blank));CloseHandle(verified);
 button(blank)->text=L"Cancel";CHECK(!vram_inspect(blank,&info,tick_ms+400));button(blank)->text=L"OK";
 fail_read=blank+1;verified=vram_inspect(blank,&info,tick_ms+400);CHECK(verified);CloseHandle(verified);fail_read=NULL;
 /* A name alone, or a prefix-collision directory, is not a trusted game. */
 proc(8,L"C:\\Wemade\\Mir4GlobalFake\\Mir4G.exe",1);HWND untrusted=dialog(8,L"Error",fatal,L"OK");CHECK(!vram_inspect(untrusted,&info,tick_ms+400));CHECK(app_equal(vram_owner_reason,L"OWNER_PATH"));
 /* Exact diagnostic shapes: #32770, sole Button ID=2, both fatal messages.
    Verify explicit Cancel/blank/disabled buttons and unrelated errors stay untouched. */
 HWND actual=dialog(1,L"Error",fatal,L"OK");button(actual)->id=2;
 HWND actual2=dialog(2,L"Error",L"Out of video memory trying to allocate a rendering resource. Make sure your video card has the minimum required memory, try lowering the resolution and/or closing other applications that are running. Exiting...",L"OK");button(actual2)->id=2;
 HWND neg=dialog(1,L"Error",fatal,L"Cancel");button(neg)->id=2;
 HWND unlabeled=dialog(1,L"Error",fatal,L"");button(unlabeled)->id=2;
 HWND disabled=dialog(1,L"Error",fatal,L"OK");button(disabled)->id=2;button(disabled)->enabled=0;
 HWND unrelated2=dialog(1,L"Error",L"Network error. Exiting...",L"OK");button(unrelated2)->id=2;
 CHECK(!vram_inspect(neg,&info,tick_ms+400)&&!vram_inspect(unlabeled,&info,tick_ms+400)&&!vram_inspect(disabled,&info,tick_ms+400)&&!vram_inspect(unrelated2,&info,tick_ms+400));
 verified=vram_inspect(actual,&info,tick_ms+400);CHECK(verified&&info.id==2);CloseHandle(verified);
 const wchar_t *event=NULL;CHECK(vram_send(&info,VRAM_CLICK,tick_ms+400,&event)&&button(actual)->clicks==1);
 CHECK(vram_send(&info,VRAM_FALLBACK,tick_ms+400,&event)&&actual->fallbacks==1);
 verified=vram_inspect(actual2,&info,tick_ms+400);CHECK(verified&&info.id==2);CloseHandle(verified);
 CHECK(vram_send(&info,VRAM_CLICK,tick_ms+400,&event)&&button(actual2)->clicks==1);
 /* Explicit RenderScale path authorizes only the exact canonical EXE. */
 mp[7].image=L"D:\\Games\\Mir4G.exe";wcscpy(rs_exe,mp[7].image);
 verified=vram_inspect(untrusted,&info,tick_ms+400);CHECK(verified);CloseHandle(verified);rs_exe[0]=0;
 CHECK(!vram_inspect(untrusted,&info,tick_ms+400));
 vram_closed_count=0;vram_boot();CHECK(vram_count()==6);store_bad=1;vram_boot();CHECK(vram_count()==VRAM_COUNT_UNKNOWN);
 /* Run the real scanner and complete escalation/retry on overlapping ID2 dialogs. */
 for(unsigned i=0;i<nw;i++)mw[i].exists=0;
 actual->exists=(actual+1)->exists=button(actual)->exists=1;
 actual2->exists=(actual2+1)->exists=button(actual2)->exists=1;
 actual->fallbacks=actual->closes=button(actual)->clicks=0;
 actual2->fallbacks=actual2->closes=button(actual2)->clicks=0;
 memset(vram_tracks,0,sizeof(vram_tracks));vram_count_known=TRUE;vram_closed_count=0;store_bad=0;
 tick_ms=200000;vram_tick();CHECK(!button(actual)->clicks&&!button(actual2)->clicks);
 tick_ms=202000;vram_tick();CHECK(button(actual)->clicks==1&&button(actual2)->clicks==1);
 tick_ms=206000;vram_tick();CHECK(actual->fallbacks==1&&actual2->fallbacks==1);
 actual2->exists=0;tick_ms=210000;vram_tick();CHECK(vram_count()==1&&actual->closes==1);
 tick_ms=214000;vram_tick();CHECK(button(actual)->clicks==2);
 tick_ms=218000;vram_tick();CHECK(actual->closes==2);
 tick_ms=277999;vram_tick();CHECK(button(actual)->clicks==2);
 tick_ms=278000;vram_tick();CHECK(button(actual)->clicks==3);
 tick_ms=280000;vram_tick();CHECK(button(actual)->clicks==3);
 actual->exists=0;tick_ms=282000;vram_tick();CHECK(vram_count()==2);
 puts("PASS V5.4.1 watcher (ID2 / rendering resource / exact RS path): EN/ZH, 5 bounded attempts, alternate game path/class, nested controls, IDOK unreadable, text fallback, rejected prefix collision, failure/hold/expiry, destruction-only count, persistence");return 0;
}
