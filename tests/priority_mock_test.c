#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <stdarg.h>
#include "resource_policy.h"
typedef int BOOL;typedef uint32_t DWORD;typedef uint64_t ULONGLONG;typedef unsigned char BYTE;
typedef struct {DWORD dwLowDateTime,dwHighDateTime;} FILETIME;
typedef struct {DWORD dwLength,dwMemoryLoad;uint64_t ullTotalPhys,ullAvailPhys;} MEMORYSTATUSEX;
typedef struct {DWORD pid;int app;DWORD windows;BOOL game,title_only,force_allowed,trim_allowed;FILETIME born;} Proc;
#define TRUE 1
#define FALSE 0
#define MAX_PROCS 8
#define HKEY_LOCAL_MACHINE 0
#define REG_AGENT L"test"
#define PROCESS_QUERY_LIMITED_INFORMATION 1
#define SYNCHRONIZE 2
#define PROCESS_SET_INFORMATION 4
#define WAIT_OBJECT_0 0
#define WAIT_TIMEOUT 258
#define ERROR_INVALID_PARAMETER 87
#define NORMAL_PRIORITY_CLASS 32
#define BELOW_NORMAL_PRIORITY_CLASS 16384
#define HIGH_PRIORITY_CLASS 128
#define ZeroMemory(a,b) memset(a,0,b)
typedef struct {DWORD pid,priority;FILETIME born;BOOL alive,allowed;} Fake;
typedef Fake *HANDLE;
static Fake fake[8];static Proc procs[MAX_PROCS];static int proc_count;
static DWORD error;static int fail_save,fail_set;static unsigned char storage[4096];static size_t stored;static ULONGLONG now;
static BOOL save_secret(int root,const wchar_t *reg,const wchar_t *name,const BYTE *data,DWORD n){(void)root;(void)reg;(void)name;if(fail_save||n>sizeof(storage))return FALSE;memcpy(storage,data,n);stored=n;return TRUE;}
static BOOL load_secret(int root,const wchar_t *reg,const wchar_t *name,BYTE *data,DWORD n){(void)root;(void)reg;(void)name;if(stored!=n)return FALSE;memcpy(data,storage,n);return TRUE;}
static BOOL secret_exists(int root,const wchar_t *reg,const wchar_t *name){(void)root;(void)reg;(void)name;return stored!=0;}
static int CompareFileTime(const FILETIME *a,const FILETIME *b){return a->dwLowDateTime!=b->dwLowDateTime||a->dwHighDateTime!=b->dwHighDateTime;}
static HANDLE OpenProcess(DWORD access,BOOL inherit,DWORD pid){(void)access;(void)inherit;for(int i=0;i<8;i++)if(fake[i].pid==pid&&fake[i].alive){if(fake[i].allowed)return &fake[i];error=5;return NULL;}error=ERROR_INVALID_PARAMETER;return NULL;}
static DWORD GetLastError(void){return error;}
static DWORD WaitForSingleObject(HANDLE h,DWORD t){(void)t;return h->alive?WAIT_TIMEOUT:WAIT_OBJECT_0;}
static BOOL process_birth(HANDLE h,FILETIME *born){*born=h->born;return TRUE;}
static BOOL same_session(DWORD pid){(void)pid;return TRUE;}
static BOOL same_user(HANDLE h){return h->allowed;}
static DWORD GetPriorityClass(HANDLE h){return h->priority;}
static BOOL SetPriorityClass(HANDLE h,DWORD p){if(fail_set)return FALSE;h->priority=p;return TRUE;}
static void CloseHandle(HANDLE h){(void)h;}
static HANDLE open_verified(const Proc *p,DWORD access){HANDLE h=OpenProcess(access,FALSE,p->pid);return h&&!CompareFileTime(&p->born,&h->born)?h:NULL;}
static void scan(void){}
static void note(const wchar_t *s){(void)s;}
static ULONGLONG GetTickCount64(void){return now;}
static BOOL GetSystemTimes(FILETIME *i,FILETIME *k,FILETIME *u){*i=(FILETIME){(DWORD)(now/4),0};*k=(FILETIME){(DWORD)(now/2),0};*u=(FILETIME){(DWORD)(now/2),0};return TRUE;}
static BOOL GlobalMemoryStatusEx(MEMORYSTATUSEX *m){m->dwMemoryLoad=50;m->ullTotalPhys=1024;m->ullAvailPhys=512;return TRUE;}
#ifndef _MSC_VER
#define swprintf_s swprintf
#endif
/* The production header only needs the sampled fields in this test. */
typedef struct {BYTE report_tag[32];uint32_t cpu,ram;uint64_t ram_used,ram_total;uint32_t cpu_mode;BYTE tag[32];} ResourceReport;
#include "app_resources.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
static void add(int i,DWORD pid,DWORD born,DWORD cls,BOOL verified){fake[i]=(Fake){pid,cls,{born,0},TRUE,TRUE};procs[i]=(Proc){pid,0,1,FALSE,FALSE,verified,verified,{born,0}};if(proc_count<=i)proc_count=i+1;}
int main(void){
 add(0,101,1,NORMAL_PRIORITY_CLASS,TRUE);add(1,102,2,HIGH_PRIORITY_CLASS,TRUE);add(2,103,3,NORMAL_PRIORITY_CLASS,FALSE);
 CHECK(priority_command(TRUE));CHECK(fake[0].priority==BELOW_NORMAL_PRIORITY_CLASS&&fake[1].priority==HIGH_PRIORITY_CLASS&&fake[2].priority==NORMAL_PRIORITY_CLASS);CHECK(priority_state.count==1);
 /* Restart Agent, then observe a new process. */
 memset(&priority_state,0,sizeof(priority_state));priority_load();CHECK(priority_state.enabled&&priority_state.count==1);
 add(3,104,4,NORMAL_PRIORITY_CLASS,TRUE);now=11000;priority_tick();CHECK(fake[3].priority==BELOW_NORMAL_PRIORITY_CLASS&&priority_state.count==2);
 /* PID reuse: a new process with the same numeric PID must not be restored. */
 fake[0].born.dwLowDateTime=999;fake[0].priority=BELOW_NORMAL_PRIORITY_CLASS;
 CHECK(priority_command(FALSE));CHECK(fake[0].priority==BELOW_NORMAL_PRIORITY_CLASS&&fake[3].priority==NORMAL_PRIORITY_CLASS&&priority_state.count==0&&!priority_state.enabled);
 /* A fresh scan no longer identifies the reused PID as a managed process. */
 procs[0].trim_allowed=FALSE;
 /* Persistence failure prevents any change. */
 fail_save=1;CHECK(!priority_command(TRUE));CHECK(fake[3].priority==NORMAL_PRIORITY_CLASS);fail_save=0;
 /* Repeated commands do not lower an unrelated process or raise HIGH. */
 CHECK(priority_command(TRUE));CHECK(priority_command(TRUE));CHECK(fake[1].priority==HIGH_PRIORITY_CLASS&&fake[2].priority==NORMAL_PRIORITY_CLASS&&priority_state.count==1);
 fail_set=1;CHECK(!priority_command(FALSE));CHECK(priority_state.count==1&&!priority_state.enabled);fail_set=0;now=22000;priority_tick();CHECK(priority_state.count==0&&fake[3].priority==NORMAL_PRIORITY_CLASS);
 ResourceReport a=resource_sample();CHECK(a.cpu==PH_UNKNOWN_PERCENT&&a.ram==50);now+=2000;a=resource_sample();CHECK(a.cpu==75&&a.ram_used==512&&a.ram_total==1024);
 puts("PASS priority apply/restore, verified scope, restart, PID reuse and failed persistence/API (mock)");return 0;
}
