/* Compile the production UI header without the MSVC-only _countof macro.
 * Mock Win32 calls; test the actual buffer lengths, masked edit and apply flow. */
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <wchar.h>
#include "vpn_recovery_policy.h"
#define PH_VPN_RECOVERY_H
#define WINAPI
#define TRUE 1
#define FALSE 0
#define ES_PASSWORD 0x20
#define ES_AUTOHSCROLL 0x80
#define WS_TABSTOP 0x10000
#define EM_SETPASSWORDCHAR 1
#define EM_SETLIMITTEXT 2
#define EM_EMPTYUNDOBUFFER 3
#define WAIT_OBJECT_0 0
#define INFINITE 0xffffffffu
#define ZeroMemory(p,n) memset(p,0,n)
#define SecureZeroMemory(p,n) memset(p,0,n)
typedef int BOOL;
typedef uint32_t DWORD;
typedef void *HANDLE;
typedef struct {wchar_t text[600]; int enabled; DWORD style; unsigned mask,limit;} Control;
typedef Control *HWND;
static Control controls[4];static int used,applies,fail_thread;
static HWND ctl(HWND h,const wchar_t *c,const wchar_t *s,DWORD style,int id){(void)h;(void)c;(void)id;HWND p=&controls[used++];wcscpy(p->text,s);p->style=style;p->enabled=TRUE;return p;}
static void place(HWND h,int x,int y,int w,int ht){(void)h;(void)x;(void)y;(void)w;(void)ht;}
static void SendMessageW(HWND h,int msg,uintptr_t a,int b){(void)b;if(msg==EM_SETPASSWORDCHAR)h->mask=(unsigned)a;if(msg==EM_SETLIMITTEXT)h->limit=(unsigned)a;}
static int GetWindowTextW(HWND h,wchar_t *s,int n){if(n<=0)return 0;wcsncpy(s,h->text,(size_t)n-1);s[n-1]=0;return (int)wcslen(s);}
static BOOL SetWindowTextW(HWND h,const wchar_t *s){wcscpy(h->text,s);return TRUE;}
static void EnableWindow(HWND h,BOOL e){h->enabled=e;}
static int mock_copy(wchar_t *d,size_t n,const wchar_t *s){if(wcslen(s)>=n)return 1;wcscpy(d,s);return 0;}
static int mock_format(wchar_t *d,size_t n,const wchar_t *fmt,...){va_list a;va_start(a,fmt);int r=vswprintf(d,n,fmt,a);va_end(a);return r;}
#define wcscpy_s mock_copy
#define swprintf_s mock_format
static HANDLE CreateThread(void *a,size_t b,DWORD (*run)(void *),void *arg,DWORD c,void *d){(void)a;(void)b;(void)c;(void)d;if(fail_thread)return NULL;run(arg);return (HANDLE)(uintptr_t)1;}
static DWORD WaitForSingleObject(HANDLE h,DWORD ms){(void)h;(void)ms;return WAIT_OBJECT_0;}
static void CloseHandle(HANDLE h){(void)h;}
enum { VK_OK, VK_ALREADY, VK_BUSY, VK_MISSING, VK_DISABLED, VK_SERVICE, VK_APPROVAL, VK_NOT_READY, VK_REJECTED, VK_STORAGE, VK_CLEANUP, VK_CANCELLED };
static int vpn_key_apply(const wchar_t *key,HANDLE stop,int *state,wchar_t ip[64]){(void)stop;applies++;*state=VR_RUNNING;wcscpy(ip,L"100.64.0.1");return wcscmp(key,L"tskey-auth-TEST123")?VK_REJECTED:VK_OK;}
static const wchar_t *vpn_recovery_text(int state){(void)state;return L"mock";}
/* Deliberately poison the identifier: a regression must fail to compile. */
#ifdef _countof
#undef _countof
#endif
#define _countof DO_NOT_USE_MSVC_COUNTOF_IN_UI
#include "vpn_key_ui.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d\n",__LINE__);return 1;}}while(0)
int main(void){vk_create(NULL);vk_layout(840,10);CHECK(vk_edit->mask=='*'&&vk_edit->limit==VPN_KEY_MAX&&(vk_edit->style&ES_PASSWORD));CHECK(!vk_apply(NULL,NULL)&&applies==0);SetWindowTextW(vk_edit,L"bad-key");CHECK(!vk_apply(NULL,NULL)&&applies==0);SetWindowTextW(vk_edit,L"  tskey-auth-TEST123  ");CHECK(vk_apply(NULL,NULL)&&applies==1&&!vk_edit->enabled&&!vk_btn->enabled&&!vk_edit->text[0]&&!vk_job.key[0]);CHECK(!vk_apply(NULL,NULL));CHECK(vk_poll()&&vk_edit->enabled&&vk_btn->enabled&&wcsstr(vk_line->text,L"100.64.0.1"));CHECK(!vk_poll());fail_thread=1;SetWindowTextW(vk_edit,L"tskey-auth-TEST123");CHECK(!vk_apply(NULL,NULL)&&vk_edit->enabled&&vk_btn->enabled&&!vk_job.key[0]);vk_shutdown();puts("VPN UI mock PASS (mask, key validation, application, cleanup, no _countof dependency)");return 0;}
