/* Exercise the actual app_control.h with simulated Win32 calls. No real process
   is opened or terminated; test both immediate game kill and old XT/TK path. */
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>
#include "app_launch_policy.h"
typedef int BOOL;
typedef uint32_t DWORD;
typedef unsigned long long ULONGLONG;
typedef intptr_t LPARAM;
typedef struct {DWORD low,high;} FILETIME;
#define TRUE 1
#define FALSE 0
#define CALLBACK
#define PROCESS_QUERY_LIMITED_INFORMATION 0x1000u
#define SYNCHRONIZE 0x100000u
#define PROCESS_TERMINATE 1u
#define WAIT_OBJECT_0 0u
#define WAIT_TIMEOUT 258u
#define WM_CLOSE 0x10u
#define MAX_CLOSE 16
#define ACK_OK 1
#define ACK_FAIL 2
#ifndef _MSC_VER
#define swprintf_s swprintf
#endif
typedef struct {DWORD pid;int app;DWORD windows;BOOL game,title_only,force_allowed,trim_allowed;FILETIME born;} Proc;
typedef struct {Proc p;BOOL running,user,session,can_kill,detect;unsigned kills,posts;} Fake;
typedef Fake *HANDLE;
typedef Fake *HWND;
typedef struct {HANDLE handle;ULONGLONG deadline;BOOL force_allowed,forced,title_only;} Closing;
static Fake fake[MAX_CLOSE];static int fake_count;
static Proc procs[MAX_CLOSE];static int proc_count;
static Closing closing[MAX_CLOSE];static int close_count;
static BOOL close_pending,close_failed;
static ULONGLONG tick,close_deadline,pending_ack,last_ack;
static int last_result,presence[3];
static struct {wchar_t path[3][8];} cfg;
static Fake *lookup(DWORD pid){for(int i=0;i<fake_count;i++)if(fake[i].p.pid==pid)return &fake[i];return NULL;}
static HANDLE OpenProcess(DWORD access,BOOL inherit,DWORD pid){(void)inherit;Fake *f=lookup(pid);return f&&f->running&&(!(access&PROCESS_TERMINATE)||f->can_kill)?f:NULL;}
static DWORD WaitForSingleObject(HANDLE h,DWORD ms){(void)ms;return h->running?WAIT_TIMEOUT:WAIT_OBJECT_0;}
static BOOL same_session(DWORD pid){Fake *f=lookup(pid);return f&&f->session;}
static BOOL same_user(HANDLE h){return h->user;}
static BOOL process_birth(HANDLE h,FILETIME *born){*born=h->p.born;return TRUE;}
static int CompareFileTime(const FILETIME *a,const FILETIME *b){return a->low!=b->low||a->high!=b->high;}
static void CloseHandle(HANDLE h){(void)h;}
static DWORD GetProcessId(HANDLE h){return h->p.pid;}
static DWORD GetWindowThreadProcessId(HWND h,DWORD *pid){*pid=h->p.pid;return 1;}
static BOOL IsWindowVisible(HWND h){return h->running;}
static BOOL PostMessageW(HWND h,DWORD msg,uintptr_t w,LPARAM l){(void)w;(void)l;if(msg==WM_CLOSE)h->posts++;return TRUE;}
static BOOL EnumWindows(BOOL (*cb)(HWND,LPARAM),LPARAM p){for(int i=0;i<fake_count;i++)if(fake[i].running&&!cb(&fake[i],p))return FALSE;return TRUE;}
static ULONGLONG GetTickCount64(void){return tick;}
/* Intentionally asynchronous: caller must wait for signal before ACK. */
static BOOL TerminateProcess(HANDLE h,unsigned code){(void)code;if(!h->running||!h->can_kill)return FALSE;h->kills++;return TRUE;}
static void scan(void){proc_count=0;for(int j=0;j<3;j++)presence[j]=APP_ABSENT;for(int i=0;i<fake_count;i++)if(fake[i].running&&fake[i].detect){procs[proc_count++]=fake[i].p;presence[fake[i].p.app]=APP_PRESENT;}}
static void note(const wchar_t *s){(void)s;}
#include "app_control.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d\n",__LINE__);return 1;}}while(0)
static void reset(void){memset(fake,0,sizeof(fake));fake_count=proc_count=close_count=0;close_pending=close_failed=FALSE;tick=close_deadline=pending_ack=last_ack=0;last_result=0;}
static Fake *add(int app,BOOL force){Fake *f=&fake[fake_count++];f->p.pid=(DWORD)fake_count;f->p.app=app;f->p.game=app==2;f->p.title_only=app==2;f->p.force_allowed=force;f->p.trim_allowed=TRUE;f->p.born.low=1;f->running=f->user=f->session=f->can_kill=f->detect=TRUE;return f;}
int main(void){
 reset();Fake *xt=add(0,TRUE),*tk=add(1,TRUE);for(int i=0;i<4;i++)add(2,TRUE);
 CHECK(close_apps());pending_ack=123;
 CHECK(xt->posts==1&&tk->posts==1&&xt->kills==0&&tk->kills==0);
 for(int i=2;i<6;i++)CHECK(fake[i].kills==1&&fake[i].posts==0);
 fake[2].detect=FALSE; /* title disappeared, but handle is still live */
 tick=1000;finish_close();CHECK(close_pending&&last_ack==0); /* asynchronous */
 for(int i=2;i<6;i++)CHECK(fake[i].kills==1&&fake[i].posts==0); /* no duplicate kills */
 for(int i=2;i<6;i++)fake[i].running=FALSE;
 xt->running=FALSE;tick=4000;finish_close();CHECK(tk->kills==1&&close_pending&&last_ack==0);
 tk->running=FALSE;tick=5000;finish_close();CHECK(!close_pending&&last_ack==123&&last_result==ACK_OK);
 reset();Fake *unknown=add(2,FALSE),*denied=add(2,TRUE);denied->can_kill=FALSE;
 CHECK(close_apps());pending_ack=456;CHECK(unknown->kills==0&&unknown->posts==0&&denied->kills==0&&denied->posts==0);
 tick=16001;finish_close();CHECK(!close_pending&&last_ack==456&&last_result==ACK_FAIL);
 reset();Fake *f=add(2,TRUE);Proc stale=f->p;f->p.born.low++;CHECK(!open_verified(&stale,PROCESS_TERMINATE));f->user=FALSE;CHECK(!open_verified(&f->p,PROCESS_TERMINATE));
 f->user=TRUE;f->session=FALSE;CHECK(!open_verified(&f->p,PROCESS_TERMINATE));
 f->session=TRUE;HANDLE verified=open_verified(&f->p,PROCESS_TERMINATE);CHECK(verified);CloseHandle(verified);
 puts("app-close-test PASS (four games, asynchronous exit, XT/TK, deny, PID reuse)");return 0;
}
