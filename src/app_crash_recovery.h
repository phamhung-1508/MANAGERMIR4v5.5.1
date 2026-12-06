#ifndef PH_APP_CRASH_RECOVERY_H
#define PH_APP_CRASH_RECOVERY_H
#include "app_crash_policy.h"
/* UI-thread-only extension. Never starts a process, kills a process, or sends
   input to an unverified window. Existing launch_app remains the sole launcher. */
typedef struct { HWND dialog,button; DWORD pid; FILETIME born; int kind; BOOL verified; wchar_t code[32]; } CrashDialog;
typedef struct { wchar_t body[2048]; HWND button; unsigned buttons,reads; BOOL bad; ULONGLONG deadline; DWORD pid; } CrashText;
static CrashDialog crash_previous;
static unsigned crash_sightings;
static BOOL crash_attempted,crash_fallback,crash_wait_exit,crash_block;
static ULONGLONG crash_sent_at;
static ULONGLONG crash_until;
static CrashRate crash_rate;
static wchar_t crash_path[PATH_LEN];
static unsigned crash_total;
static BOOL crash_same(const CrashDialog *a,const CrashDialog *b){return a->dialog==b->dialog&&a->button==b->button&&a->pid==b->pid&&a->kind==b->kind&&!CompareFileTime(&a->born,&b->born);}
static BOOL crash_class(HWND h,const wchar_t *wanted){wchar_t cls[64];return GetClassNameW(h,cls,64)>0&&!_wcsicmp(cls,wanted);}
static BOOL crash_read(HWND h,wchar_t *text,size_t cap,ULONGLONG deadline){
 ULONGLONG now=GetTickCount64();if(now>=deadline)return FALSE;
 DWORD_PTR result=0;UINT wait=(UINT)(deadline-now);if(wait>80)wait=80;
 text[0]=0;if(!SendMessageTimeoutW(h,WM_GETTEXT,(WPARAM)cap,(LPARAM)text,SMTO_ABORTIFHUNG|SMTO_BLOCK,wait,&result)||result>=cap-1)return FALSE;
 text[cap-1]=0;return TRUE;
}
static BOOL CALLBACK crash_child(HWND h,LPARAM param){
 CrashText *c=(CrashText*)param;DWORD pid=0;GetWindowThreadProcessId(h,&pid);
 if(pid!=c->pid||!IsWindowVisible(h))return TRUE;
 BOOL button=crash_class(h,L"Button"),label=crash_class(h,L"Static");if(!button&&!label)return TRUE;
 if(label){LONG_PTR style=GetWindowLongPtrW(h,GWL_STYLE)&SS_TYPEMASK;if(style!=SS_LEFT&&style!=SS_CENTER&&style!=SS_RIGHT&&style!=SS_SIMPLE&&style!=SS_LEFTNOWORDWRAP)return TRUE;}
 wchar_t text[2048];if(++c->reads>16||!crash_read(h,text,2048,c->deadline)){c->bad=TRUE;return FALSE;}
 if(button){c->buttons++;if(GetDlgCtrlID(h)==IDOK&&IsWindowEnabled(h)&&!_wcsicmp(text,L"OK"))c->button=h;}
 else if(*text){size_t used=wcslen(c->body),n=wcslen(text);if(used+n+2>=2048){c->bad=TRUE;return FALSE;}if(used)c->body[used++]=L' ';memcpy(c->body+used,text,(n+1)*sizeof(wchar_t));}
 return TRUE;
}
/* Exact, canonical launcher or manually/previously verified TINKER image.
   No folder-wide, display-name-only or title-only authority to click. */
static HANDLE crash_owner(DWORD pid,FILETIME *born){
 if(!pid||!same_session(pid)||pid==GetCurrentProcessId()||!*cfg.path[1])return NULL;
 HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);if(!h)return NULL;
 wchar_t image[PATH_LEN],actual[PATH_LEN],launcher[PATH_LEN];
 BOOL ok=WaitForSingleObject(h,0)==WAIT_TIMEOUT&&same_user(h)&&process_birth(h,born)&&query_image(h,image)&&final_path(image,actual,PATH_LEN)&&selectable_image(actual)&&((final_path(cfg.path[1],launcher,PATH_LEN)&&eq_path(actual,launcher))||(profile_valid(1)&&eq_path(actual,profile[1].image)));
 /* Reject an identity also assigned to another slot. */
 if(ok)for(int j=0;j<3;j++)if(j!=1&&((*cfg.path[j]&&same_image(cfg.path[j],actual))||(profile_valid(j)&&eq_path(profile[j].image,actual))))ok=FALSE;
 if(!ok){CloseHandle(h);return NULL;}return h;
}
static BOOL crash_inspect(HWND h,CrashDialog *out,ULONGLONG deadline){
 if(!IsWindowVisible(h)||!crash_class(h,L"#32770"))return FALSE;
 wchar_t title[128];if(GetWindowTextW(h,title,128)<=0||!crash_title_kind(title))return FALSE;
 DWORD pid=0;GetWindowThreadProcessId(h,&pid);if(!pid||!same_session(pid))return FALSE;
 CrashText t={0};t.pid=pid;t.deadline=deadline;EnumChildWindows(h,crash_child,(LPARAM)&t);
 if(t.bad){ZeroMemory(out,sizeof(*out));out->dialog=h;out->pid=pid;return TRUE;}int kind=crash_signature(title,t.body);if(!kind)return FALSE;
 ZeroMemory(out,sizeof(*out));out->dialog=h;out->pid=pid;out->kind=kind;crash_extract_code(t.body,kind,out->code,32);
 if(t.buttons==1&&t.button&&GetParent(t.button)==h)out->button=t.button;
 HANDLE p=crash_owner(pid,&out->born);if(p){out->verified=TRUE;CloseHandle(p);}return TRUE;
}
typedef struct {CrashDialog found;unsigned count;ULONGLONG deadline;BOOL complete;} CrashFind;
static BOOL CALLBACK crash_find_win(HWND h,LPARAM param){
 CrashFind *f=(CrashFind*)param;if(GetTickCount64()>=f->deadline){f->complete=FALSE;return FALSE;}
 CrashDialog d;if(crash_inspect(h,&d,f->deadline)){if(!f->count)f->found=d;f->count++;}return TRUE;
}
static BOOL CALLBACK crash_dashboard(HWND h,LPARAM param){
 const CrashDialog *d=(const CrashDialog*)param;DWORD pid=0;
 if(h==d->dialog||!IsWindowVisible(h)||crash_class(h,L"#32770"))return TRUE;
 GetWindowThreadProcessId(h,&pid);BOOL owned=pid==d->pid;
 for(int i=0;i<proc_count;i++)if(procs[i].app==1&&procs[i].pid==pid)owned=TRUE;
 if(owned&&GetWindowTextLengthW(h)>0)return FALSE; /* minimized still counts */
 return TRUE;
}
static BOOL crash_dashboard_absent(const CrashDialog *d){
 /* A separate verified primary process, even with a hidden/tray UI, blocks ACK. */
 if(pids[1]&&pids[1]!=d->pid)return FALSE;
 return EnumWindows(crash_dashboard,(LPARAM)d)!=0;
}
static void crash_log(int kind,DWORD pid,const wchar_t *code,BOOL sent){
 HKEY key;SYSTEMTIME t;wchar_t line[256];GetLocalTime(&t);
 swprintf_s(line,256,L"%04u-%02u-%02u %02u:%02u:%02u | TINKER kind=%d pid=%lu code=%ls ack_sent=%d count_session=%u",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,kind,pid,*code?code:L"unknown",sent,crash_total);
 if(RegCreateKeyExW(HKEY_LOCAL_MACHINE,REG_AGENT,0,NULL,0,KEY_SET_VALUE,NULL,&key,NULL)==ERROR_SUCCESS){RegSetValueExW(key,L"LastCrash39",0,REG_SZ,(const BYTE*)line,(DWORD)((wcslen(line)+1)*sizeof(wchar_t)));RegCloseKey(key);}
}
static void crash_resume(void){ZeroMemory(&crash_rate,sizeof(crash_rate));crash_until=0;}
static BOOL crash_launch_blocked(void){return crash_block||crash_wait_exit||crash_rate.limited||GetTickCount64()<crash_until;}
static void crash_tick(void){
 if(wcscmp(crash_path,cfg.path[1])){wcscpy_s(crash_path,PATH_LEN,cfg.path[1]);ZeroMemory(&crash_previous,sizeof(crash_previous));crash_sightings=0;crash_attempted=crash_fallback=crash_wait_exit=crash_block=FALSE;crash_resume();}
 if(!*cfg.path[1])return;
 ULONGLONG now=GetTickCount64();CrashFind f={0};f.complete=TRUE;f.deadline=now+250;
 if(!EnumWindows(crash_find_win,(LPARAM)&f))f.complete=FALSE;
 if(!f.complete){crash_block=TRUE;return;}
 crash_block=f.count!=0;
 if(!f.count){
  ZeroMemory(&crash_previous,sizeof(crash_previous));crash_sightings=0;crash_attempted=crash_fallback=FALSE;
  if(crash_wait_exit&&app_scan_complete){
   BOOL alive=tracked_active(1);for(int i=0;i<proc_count;i++)if(procs[i].app==1)alive=TRUE;
   if(!alive){
    /* Recover a known profile when startup failed before profile_observe.
       An unlearned identity still needs the original manual recognition. */
    if(profile_valid(1)&&*profile[1].image&&profile[1].pending){AppProfile p=profile[1];p.pending=0;p.trial=0;if(!profile_store(1,&p))return;}
    crash_wait_exit=FALSE;absence_streak[1]=0;scan();
    if(!crash_rate.limited)note(L"TINKER: hộp lỗi đã đóng; chờ vòng tự mở lại an toàn.");
   }
  }
  return;
 }
 CrashDialog *d=&f.found;
 if(!crash_same(d,&crash_previous)){crash_previous=*d;crash_sightings=0;crash_attempted=crash_fallback=FALSE;}
 BOOL absent=app_scan_complete&&d->verified&&crash_dashboard_absent(d)&&f.count==1;
 if(!absent)crash_sightings=0;else if(crash_sightings<2)crash_sightings++;
 if(!automatic_for(1)||power_pending||close_pending||close_count||choosing)return;
 BOOL fallback=crash_attempted&&!crash_fallback&&now-crash_sent_at>=2000;
 if(!crash_can_ack(1,d->verified,d->button!=NULL,absent,app_scan_complete,crash_sightings,f.count==1,crash_attempted&&!fallback,crash_rate.limited&&!fallback))return;
 if(!fallback&&now<crash_until)return;
 /* Re-read immediately; keep the verified process handle alive. */
 CrashDialog again;FILETIME born;HANDLE owner=crash_owner(d->pid,&born);if(!owner)return;
 if(CompareFileTime(&born,&d->born)||!crash_inspect(d->dialog,&again,GetTickCount64()+250)||!again.verified||!crash_same(d,&again)||!crash_dashboard_absent(&again)||WaitForSingleObject(owner,0)!=WAIT_TIMEOUT){CloseHandle(owner);return;}
 DWORD pid=0;GetWindowThreadProcessId(d->button,&pid);if(pid!=d->pid||GetParent(d->button)!=d->dialog||!IsWindowEnabled(d->button)){CloseHandle(owner);return;}
 if(fallback){
  /* Native dialog IDOK/BN_CLICKED is the same notification as clicking OK.
     Some inactive dialogs ignore BM_CLICK. Never send Enter or WM_CLOSE. */
  crash_fallback=TRUE;BOOL sent=PostMessageW(d->dialog,WM_COMMAND,MAKEWPARAM(IDOK,BN_CLICKED),(LPARAM)d->button);CloseHandle(owner);
  crash_log(d->kind,d->pid,again.code,sent);note(sent?L"TINKER: đã gửi xác nhận OK dự phòng; chờ hộp lỗi đóng.":L"TINKER: không gửi được xác nhận OK.");return;
 }
 crash_attempted=TRUE;crash_wait_exit=TRUE;crash_sent_at=now;crash_total++;
 BOOL sent=PostMessageW(d->button,BM_CLICK,0,0);CloseHandle(owner);
 crash_until=now+crash_record(&crash_rate,now);last_launch[1]=now;absence_streak[1]=0;crash_log(d->kind,d->pid,again.code,sent);
 if(crash_rate.limited)note(L"TINKER: 5 lỗi trong 5 phút; dừng phục hồi. Bấm Dừng rồi Tiếp tục tự động để thử lại.");
 else note(sent?L"TINKER: phát hiện crash, đã gửi OK; chờ tiến trình cũ thoát.":L"TINKER: không gửi được OK; cần kiểm tra hộp thoại.");
}
#endif
