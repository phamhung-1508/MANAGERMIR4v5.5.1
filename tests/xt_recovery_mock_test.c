/* Execute the real XT recovery header against a deterministic process/window
   model. No process on the host is terminated. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "app_identity.h"
typedef int BOOL;typedef uint32_t DWORD;typedef unsigned long long ULONGLONG;typedef intptr_t LPARAM;
#define TRUE 1
#define FALSE 0
#define CALLBACK
#define PATH_LEN 128
#define MAX_PROCS 8
#define WAIT_OBJECT_0 0u
#define WAIT_TIMEOUT 258u
#define PROCESS_TERMINATE 1u
typedef struct {DWORD pid;int app;DWORD windows;BOOL game,title_only,force_allowed,trim_allowed;unsigned born;} Proc;
typedef struct {Proc p;BOOL alive,visible,verified,safe,can_kill;unsigned killed;} Fake;
typedef Fake *HANDLE;typedef Fake *HWND;
static Fake f[MAX_PROCS];static unsigned nf;
static Proc procs[MAX_PROCS];static int proc_count;
static BOOL app_scan_complete,xt_uncertain,xt_visible,scan_ok=TRUE,tracked,fail_store,show_on_scan;
static unsigned xt_members,absence_streak[3];static ULONGLONG tick,last_launch[3];
static wchar_t xt_root[PATH_LEN]=L"C:\\Apps\\XT";
static struct {wchar_t image[PATH_LEN];BOOL pending;} profile[3];
static BOOL profile_valid(int j){return j==0&&profile[0].image[0];}
static BOOL profile_confirm(int j,const wchar_t *image){(void)image;if(fail_store)return FALSE;profile[j].pending=FALSE;return TRUE;}
static BOOL tracked_active(int j){(void)j;return tracked;}
static ULONGLONG GetTickCount64(void){return tick;}
static void note(const wchar_t *s){(void)s;}
static Fake *lookup(DWORD pid){for(unsigned i=0;i<nf;i++)if(f[i].p.pid==pid)return &f[i];return NULL;}
static HANDLE open_verified(const Proc *p,DWORD access){(void)access;Fake *q=lookup(p->pid);return q&&q->alive&&q->verified&&q->p.born==p->born?q:NULL;}
static BOOL query_image(HANDLE h,wchar_t *out){wcscpy(out,h->safe?L"C:\\Apps\\XT\\worker.exe":L"C:\\Apps\\Other\\worker.exe");return TRUE;}
static BOOL final_path(const wchar_t *p,wchar_t *out,DWORD n){(void)n;wcscpy(out,p);return TRUE;}
static BOOL xt_safe_image(const wchar_t *p,const wchar_t *actual,const wchar_t *root){(void)p;return xt_in_root(actual,root);}
static BOOL IsWindowVisible(HWND h){return h->visible;}
static DWORD GetWindowThreadProcessId(HWND h,DWORD *pid){*pid=h->p.pid;return 1;}
static BOOL EnumWindows(BOOL (*cb)(HWND,LPARAM),LPARAM arg){for(unsigned i=0;i<nf;i++)if(f[i].alive&&!cb(&f[i],arg))return FALSE;return TRUE;}
static DWORD WaitForSingleObject(HANDLE h,DWORD ms){(void)ms;return h->alive?WAIT_TIMEOUT:WAIT_OBJECT_0;}
static BOOL TerminateProcess(HANDLE h,unsigned code){(void)code;if(!h->can_kill)return FALSE;h->killed++;return TRUE; /* asynchronous, not exited yet */}
static void CloseHandle(HANDLE h){(void)h;}
static void scan(void){app_scan_complete=scan_ok;xt_members=0;xt_visible=FALSE;proc_count=0;if(show_on_scan&&nf)f[0].visible=TRUE;
 for(unsigned i=0;i<nf;i++)if(f[i].alive){procs[proc_count++]=f[i].p;if(f[i].p.app==0){xt_members++;if(f[i].p.windows)xt_visible=TRUE;}}
}
#include "xt_recovery.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d\n",__LINE__);return 1;}}while(0)
static void reset(void){memset(f,0,sizeof(f));nf=0;memset(profile,0,sizeof(profile));wcscpy(profile[0].image,L"\\\\?\\C:\\Apps\\XT\\main.exe");memset(&xt_recovery,0,sizeof(xt_recovery));xt_cleanup_pending=FALSE;tick=0;last_launch[0]=0;scan_ok=TRUE;xt_uncertain=tracked=fail_store=show_on_scan=FALSE;absence_streak[0]=2;scan();}
static Fake *add(int app){Fake *q=&f[nf++];q->p.pid=nf;q->p.app=app;q->p.game=app==2;q->p.born=1;q->p.force_allowed=TRUE;q->alive=q->verified=q->safe=q->can_kill=TRUE;return q;}
static void step(ULONGLONG t,BOOL allowed){tick=t;scan();xt_recovery_tick(allowed);}
int main(void){
 CHECK(xt_in_root(L"\\\\?\\C:\\Apps\\XT\\bin\\a.exe",L"C:\\Apps\\XT"));CHECK(!xt_in_root(L"C:\\Apps\\XT2\\a.exe",L"C:\\Apps\\XT"));CHECK(!xt_in_root(L"C:\\Apps\\XT.exe",L"C:\\Apps\\XT"));
 CHECK(xt_reserved_image(L"Mir4G[2].exe")&&xt_reserved_image(L"MirMobile-Win64-Shipping.exe")&&xt_reserved_image(L"PhamHung-Agent.exe")&&!xt_reserved_image(L"XT.exe"));
 for(int slot=0;slot<3;slot++)for(int opt=0;opt<2;opt++)for(int game=0;game<2;game++)CHECK(xt_job_blocks(slot,opt,game)==!(game&&(slot==0||(slot==1&&opt))));
 reset();Fake *a=add(0),*b=add(0),*t=add(1),*g=add(2);profile[0].pending=TRUE;
 step(0,TRUE);step(30000,TRUE);step(44999,TRUE);CHECK(!a->killed&&!b->killed);step(45000,TRUE);CHECK(a->killed==1&&b->killed==1&&!t->killed&&!g->killed&&xt_cleanup_pending&&!absence_streak[0]);
 step(90000,TRUE);CHECK(a->killed==1&&b->killed==1&&profile[0].pending);a->alive=b->alive=FALSE;tracked=TRUE;step(92000,TRUE);CHECK(xt_cleanup_pending&&profile[0].pending);tracked=FALSE;fail_store=TRUE;step(94000,TRUE);CHECK(xt_cleanup_pending&&profile[0].pending);fail_store=FALSE;step(96000,TRUE);CHECK(!xt_cleanup_pending&&!profile[0].pending);
 reset();a=add(0);a->p.windows=1;a->visible=TRUE;step(0,TRUE);step(60000,TRUE);CHECK(!a->killed);a->p.windows=0;a->visible=FALSE;step(62000,TRUE);step(91999,TRUE);CHECK(!a->killed);step(92000,TRUE);CHECK(a->killed==1);
 reset();a=add(0);step(0,FALSE);step(60000,FALSE);CHECK(!a->killed);step(62000,TRUE);step(91999,TRUE);CHECK(!a->killed);step(92000,TRUE);CHECK(a->killed==1);
 reset();a=add(0);b=add(0);b->verified=FALSE;step(0,TRUE);step(45000,TRUE);CHECK(!a->killed&&!b->killed);
 reset();a=add(0);b=add(0);b->safe=FALSE;step(0,TRUE);step(45000,TRUE);CHECK(!a->killed&&!b->killed);
 reset();a=add(0);step(0,TRUE);show_on_scan=TRUE;step(45000,TRUE);CHECK(!a->killed); /* newly visible even with no title evidence */
 reset();a=add(0);xt_uncertain=TRUE;step(0,TRUE);step(90000,TRUE);CHECK(!a->killed);
 reset();a=add(0);scan_ok=FALSE;step(0,TRUE);step(90000,TRUE);CHECK(!a->killed);
 reset();a=add(0);profile[0].image[0]=0;step(0,TRUE);step(90000,TRUE);CHECK(!a->killed);
 reset();a=add(0);a->can_kill=FALSE;step(0,TRUE);step(45000,TRUE);step(90000,TRUE);CHECK(!a->killed&&!xt_cleanup_pending);
 puts("XT recovery mock PASS: headless grace, startup grace, two residuals, other slots untouched, async exit, job gate, pending persistence, AUTO off, visible window, PID verification, unsafe image, uncertainty, missing profile, denied termination");return 0;
}
