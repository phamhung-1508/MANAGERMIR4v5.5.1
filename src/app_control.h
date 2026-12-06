#ifndef PH_APP_CONTROL_H
#define PH_APP_CONTROL_H
/* Use creation time to prevent a recycled PID from becoming a control target. */
static HANDLE open_verified(const Proc *p,DWORD access){
 HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE|access,FALSE,p->pid);if(!h)return NULL;
 FILETIME born;if(WaitForSingleObject(h,0)!=WAIT_TIMEOUT||!same_session(p->pid)||!same_user(h)||!process_birth(h,&born)||CompareFileTime(&born,&p->born)){CloseHandle(h);return NULL;}return h;
}
typedef struct {const Proc *proc;HANDLE handle;unsigned posted;BOOL failed;} CloseWindows;
static BOOL CALLBACK close_win(HWND h,LPARAM param){
 CloseWindows *c=(CloseWindows*)param;DWORD pid=0;GetWindowThreadProcessId(h,&pid);if(pid!=c->proc->pid||!IsWindowVisible(h)||WaitForSingleObject(c->handle,0)!=WAIT_TIMEOUT)return TRUE;
 if(PostMessageW(h,WM_CLOSE,0,0))c->posted++;else c->failed=TRUE;return TRUE;
}
static void queue_closes(void){
 for(int i=0;i<proc_count;i++){
  Proc *p=&procs[i];BOOL queued=FALSE;for(int k=0;k<close_count;k++)if(GetProcessId(closing[k].handle)==p->pid)queued=TRUE;if(queued)continue;if(close_count>=MAX_CLOSE){close_failed=TRUE;break;}
  /* Game processes: no WM_CLOSE, no confirmation dialog. Verify the PID,
     birth time, user and session through the existing open_verified guard.
     Keep the same handle until Windows signals that the process exited. */
  if(p->game){
   if(!p->force_allowed){close_failed=TRUE;continue;}
   HANDLE game=open_verified(p,PROCESS_TERMINATE);
   if(!game){close_failed=TRUE;continue;}
   BOOL terminated=TerminateProcess(game,1);
   if(!terminated&&WaitForSingleObject(game,0)!=WAIT_OBJECT_0)close_failed=TRUE;
   closing[close_count++]=(Closing){game,GetTickCount64(),TRUE,terminated,FALSE};
   continue;
  }
  HANDLE h=open_verified(p,p->force_allowed?PROCESS_TERMINATE:0);BOOL force=p->force_allowed;
  if(!h&&force){h=open_verified(p,0);force=FALSE;}
  if(!h){close_failed=TRUE;continue;}
  CloseWindows c={p,h,0,FALSE};EnumWindows(close_win,(LPARAM)&c);
  if(c.failed||(!c.posted&&!force))close_failed=TRUE;
  closing[close_count++]=(Closing){h,GetTickCount64()+4000,force,FALSE,p->title_only};
 }
}
static BOOL close_apps(void){
 if(close_pending)return FALSE;scan();close_pending=TRUE;close_failed=FALSE;close_deadline=GetTickCount64()+16000;queue_closes();
 note(L"Đã dừng tự động cả 3 ứng dụng; đang đóng và kiểm tra tiến trình...");return TRUE;
}
static void finish_close(void){
 if(!close_pending)return;ULONGLONG now=GetTickCount64();scan();
 for(int i=0;i<close_count;){Closing *c=&closing[i];DWORD wait=WaitForSingleObject(c->handle,0);
  if(wait==WAIT_TIMEOUT&&now<close_deadline){if(now>=c->deadline&&c->force_allowed&&!c->forced){c->forced=TRUE;if(!TerminateProcess(c->handle,1))close_failed=TRUE;}i++;continue;}
  if(wait!=WAIT_OBJECT_0)close_failed=TRUE;CloseHandle(c->handle);closing[i]=closing[--close_count];
 }
 if(now<close_deadline)queue_closes();
 if(close_count&&now<close_deadline)return;
 BOOL remaining=proc_count!=0;
 for(int j=0;j<3;j++)if(presence[j]==APP_UNKNOWN&&(*cfg.path[j]||j==2))remaining=TRUE;
 if(remaining&&now<close_deadline)return;
 BOOL ok=!remaining&&!close_failed;close_pending=FALSE;
 if(pending_ack){last_ack=pending_ack;last_result=ok?ACK_OK:ACK_FAIL;pending_ack=0;}
 note(ok?L"Đã đóng các ứng dụng nhận diện được; tự động đã dừng.":L"Đã dừng tự động; còn tiến trình hoặc lỗi quyền. Kiểm tra Task Manager; nếu Mir4 chưa xác minh, bấm Nhận diện Mir4.");
}
#endif
