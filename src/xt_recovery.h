#ifndef PH_XT_RECOVERY_H
#define PH_XT_RECOVERY_H
/* UI thread only. Never terminate a job, never send WM_CLOSE to XT during
   automatic cleanup (its own exit handler could close games). All handles
   are checked before any destructive operation. */
static XtRecoveryPolicy xt_recovery;
static BOOL xt_cleanup_pending;
typedef struct {HANDLE handles[MAX_PROCS];DWORD pids[MAX_PROCS];unsigned count;BOOL visible;} XtCloseSet;
static BOOL CALLBACK xt_check_window(HWND h,LPARAM arg){
 XtCloseSet *s=(XtCloseSet*)arg;DWORD pid=0;
 if(!IsWindowVisible(h))return TRUE;
 GetWindowThreadProcessId(h,&pid);
 for(unsigned i=0;i<s->count;i++)if(s->pids[i]==pid){s->visible=TRUE;return FALSE;}
 return TRUE;
}
static BOOL xt_known_package(void){return profile_valid(0)&&*profile[0].image&&xt_in_root(profile[0].image,xt_root);}
static void xt_recovery_tick(BOOL allowed){
 ULONGLONG now=GetTickCount64();
 BOOL known=xt_known_package();
 if(!allowed){xt_cleanup_pending=FALSE;xt_recovery.watching=0;return;}
 /* Never grant a new launch while any remnant or unverified process remains.
    If the old known profile was pending, confirm it only after cleanup and
    a complete absence check; retain its exact identity. */
 if(xt_cleanup_pending&&app_scan_complete&&!xt_uncertain&&!xt_members&&!xt_visible){
  BOOL remaining=FALSE;for(int i=0;i<proc_count;i++)if(procs[i].app==0)remaining=TRUE;
  if(!remaining&&!tracked_active(0)){
   if(known&&profile[0].pending&&!profile_confirm(0,profile[0].image)){
    note(L"XT: đã dọn tiến trình nhưng không lưu được nhận diện; chưa mở lại.");
   }else{xt_cleanup_pending=FALSE;absence_streak[0]=0;note(L"XT: đã dọn tiến trình chạy ngầm; chờ xác nhận đã thoát để tự mở lại.");}
  }
 }
 if(!xt_recovery_due(&xt_recovery,allowed,app_scan_complete,known,xt_members!=0,xt_visible,xt_uncertain,now,now-last_launch[0]))return;
 /* Fresh scan plus per-handle identity checks. A minimized or newly opened
    window aborts this attempt. Repeated timer ticks cannot repeatedly kill
    the same episode; a new visible window or verified absence resets it. */
 scan();
 if(!app_scan_complete||!xt_known_package()||xt_uncertain||xt_visible||!xt_members)return;
 xt_recovery.attempted=1;
 XtCloseSet set={0};BOOL ok=TRUE;unsigned terminated=0;
 for(int i=0;i<proc_count;i++){
  Proc *p=&procs[i];if(p->app!=0)continue;
  if(p->game||p->title_only||!p->force_allowed||p->windows||set.count>=MAX_PROCS){ok=FALSE;break;}
  HANDLE h=open_verified(p,PROCESS_TERMINATE);if(!h){ok=FALSE;break;}
  wchar_t image[PATH_LEN],actual[PATH_LEN];
  if(!query_image(h,image)||!final_path(image,actual,PATH_LEN)||!xt_safe_image(image,actual,xt_root)){
   CloseHandle(h);ok=FALSE;break;
  }
  set.pids[set.count]=p->pid;set.handles[set.count++]=h;
 }
 if(set.count!=xt_members)ok=FALSE;
 if(ok&&(!EnumWindows(xt_check_window,(LPARAM)&set)||set.visible))ok=FALSE;
 if(ok){
  /* Recheck before every termination; handles pin the original PID birth.
     Do not wait on process exit on the UI thread. The next scan verifies. */
  for(unsigned i=0;i<set.count;i++){
   if(!EnumWindows(xt_check_window,(LPARAM)&set)||set.visible){ok=FALSE;break;}
   DWORD state=WaitForSingleObject(set.handles[i],0);
   if(state==WAIT_OBJECT_0)continue;
   if(state!=WAIT_TIMEOUT||!TerminateProcess(set.handles[i],1)){ok=FALSE;break;}
   terminated++;
  }
 }
 for(unsigned i=0;i<set.count;i++)CloseHandle(set.handles[i]);
 if(terminated){xt_cleanup_pending=TRUE;absence_streak[0]=0;last_launch[0]=now;}
 if(set.visible&&!terminated){xt_recovery.attempted=0;xt_recovery.watching=0;}
 if(ok)note(L"XT: đã yêu cầu dừng tiến trình chạy ngầm; xác minh thoát trước khi tự mở.");
 else note(L"XT: dừng dọn tiến trình do cửa sổ mới, quyền hoặc nhận diện chưa chắc chắn; không mở trùng.");
}
#endif
