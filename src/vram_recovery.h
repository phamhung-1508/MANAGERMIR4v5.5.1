#ifndef PH_VRAM_RECOVERY_H
#define PH_VRAM_RECOVERY_H
#include "vram_policy.h"
/* Included after game_update_agent.h. All state is owned by the Agent UI
   thread. No input injection, focus changes, game launch or process termination. */
#define VRAM_MAX_WINDOWS 512u
#define VRAM_TRACKED 128u
typedef struct {HWND dialog,button;DWORD pid;FILETIME born;int id;} VramDialog;
typedef struct {VramDialog d;unsigned sightings,attempts;ULONGLONG seen,sent,accepted_at;BOOL accepted;} VramTrack;
typedef struct {HWND windows[VRAM_MAX_WINDOWS];unsigned count;} VramList;
static VramTrack vram_tracks[VRAM_TRACKED];
static unsigned vram_cursor,vram_sent_count;
static uint64_t vram_closed_count;
static BOOL vram_count_known=TRUE,vram_count_dirty;
static ULONGLONG vram_last_save,vram_last_reject,vram_last_scan;
static unsigned vram_scan_candidates,vram_scan_verified,vram_scan_rejected;
static int vram_previous_gate=-1;
static const wchar_t *vram_reason=L"NONE";
static void vram_boot(void){
 if(secret_exists(HKEY_LOCAL_MACHINE,REG_AGENT,L"VramClosed51")&&(!load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"VramClosed51",(BYTE*)&vram_closed_count,sizeof(vram_closed_count))||vram_closed_count==VRAM_COUNT_UNKNOWN))vram_count_known=FALSE;
}
static uint64_t vram_count(void){return vram_count_known?vram_closed_count:VRAM_COUNT_UNKNOWN;}
static void vram_save_count(BOOL force){
 ULONGLONG now=GetTickCount64();if(!vram_count_dirty||(!force&&now-vram_last_save<30000))return;
 vram_last_save=now;if(save_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"VramClosed51",(const BYTE*)&vram_closed_count,sizeof(vram_closed_count)))vram_count_dirty=FALSE;
 else note(L"VRAM: đã đóng popup nhưng chưa lưu được bộ đếm; sẽ thử lại.");
}
static BOOL vram_active(void){return vram_allowed(gu_held(),gu_busy(gu_status()),tool_get_phase()==TP_IDLE,tool_blocked,close_pending||close_count,power_pending,choosing);}
static BOOL vram_title(const wchar_t *s){return app_equal(s,L"Error")||app_equal(s,L"错误")||app_equal(s,L"錯誤");}
/* A strict game basename within the canonical approved installation root
   is sufficient even if a crashed client has no normal game window. */
static BOOL vram_expected(const wchar_t *actual){
 wchar_t root[PATH_LEN],resolved[PATH_LEN];
 if(*cfg.path[2]&&final_path(cfg.path[2],resolved,PATH_LEN)&&eq_path(actual,resolved))return TRUE;
 if(profile_valid(2)&&eq_path(actual,profile[2].image))return TRUE;
 if(*rs_exe&&final_path(rs_exe,resolved,PATH_LEN)&&eq_path(actual,resolved))return TRUE;
 if(!app_game_force_image(image_base(actual)))return FALSE;
 if(app_in_package(actual,L"\\\\?\\C:\\Wemade\\Mir4Global"))return TRUE;
 if(!gu_valid(game_launcher)||!final_path(game_launcher,root,PATH_LEN))return FALSE;
 wchar_t *slash=wcsrchr(root,L'\\');if(!slash)return FALSE;*slash=0;
 if(!app_equal(image_base(root),L"Mir4Launcher"))return FALSE;
 slash=wcsrchr(root,L'\\');if(!slash)return FALSE;*slash=0;
 return wcslen(root)>6&&app_in_package(actual,root);
}
static const wchar_t *vram_owner_reason=L"REJECT_OWNER";
static HANDLE vram_owner(DWORD pid,FILETIME *born){
 vram_owner_reason=L"OWNER_SESSION";
 if(!pid||pid==GetCurrentProcessId()||!same_session(pid))return NULL;
 vram_owner_reason=L"OWNER_OPEN";
 HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);if(!h)return NULL;
 wchar_t image[PATH_LEN],actual[PATH_LEN];
 if(WaitForSingleObject(h,0)!=WAIT_TIMEOUT){vram_owner_reason=L"OWNER_EXITED";goto reject;}
 if(!same_user(h)){vram_owner_reason=L"OWNER_USER";goto reject;}
 if(!process_birth(h,born)||!query_image(h,image)||!final_path(image,actual,PATH_LEN)||!selectable_image(actual)){vram_owner_reason=L"OWNER_IMAGE_READ";goto reject;}
 if(!app_game_force_image(image_base(actual))){vram_owner_reason=L"OWNER_EXE_NAME";goto reject;}
 BOOL known=vram_expected(actual);
 for(int i=0;!known&&app_scan_complete&&i<proc_count;i++)if(procs[i].pid==pid&&procs[i].app==2&&procs[i].game&&procs[i].force_allowed&&procs[i].windows&&!CompareFileTime(&procs[i].born,born))known=TRUE;
 if(!known){vram_owner_reason=L"OWNER_PATH";goto reject;}
 for(int j=0;j<2;j++)if((*cfg.path[j]&&same_image(cfg.path[j],actual))||(profile_valid(j)&&eq_path(profile[j].image,actual))){vram_owner_reason=L"OWNER_TOOL_CONFLICT";goto reject;}
 return h;
 reject: CloseHandle(h);return NULL;
}
typedef struct {CrashText t;HWND dialog;BOOL fatal_text;} VramText;
static BOOL vram_read(HWND h,wchar_t *text,size_t cap,ULONGLONG deadline){
 if(crash_read(h,text,cap,deadline)&&*text)return TRUE;
 if(GetTickCount64()>=deadline)return FALSE;
 int n=GetWindowTextW(h,text,(int)cap);return n>0&&(size_t)n<cap-1;
}
static BOOL CALLBACK vram_child(HWND h,LPARAM param){
 VramText *v=(VramText*)param;CrashText *c=&v->t;DWORD pid=0;GetWindowThreadProcessId(h,&pid);
 if(!IsWindowVisible(h))return TRUE;
 BOOL button=crash_class(h,L"Button"),is_static=crash_class(h,L"Static"),label=is_static||crash_class(h,L"Edit")||crash_class(h,L"RichEdit20W")||crash_class(h,L"RICHEDIT50W");if(!button&&!label)return TRUE;
 if(pid!=c->pid){c->bad=TRUE;return FALSE;}
 if(is_static){LONG_PTR style=GetWindowLongPtrW(h,GWL_STYLE)&SS_TYPEMASK;if(style!=SS_LEFT&&style!=SS_CENTER&&style!=SS_RIGHT&&style!=SS_SIMPLE&&style!=SS_LEFTNOWORDWRAP)return TRUE;}
 wchar_t text[2048]={0};if(++c->reads>32){c->bad=TRUE;return FALSE;}
 BOOL read=vram_read(h,text,2048,c->deadline);
 if(GetTickCount64()>=c->deadline){c->bad=TRUE;return FALSE;}
 if(button){c->buttons++;LONG_PTR style=GetWindowLongPtrW(h,GWL_STYLE)&BS_TYPEMASK;int id=GetDlgCtrlID(h);
  /* On a standard dialog a single native IDOK pushbutton can be confirmed
     without readable text, but never override a readable negative label. */
  BOOL idok=!read&&!*text&&id==IDOK&&GetParent(h)==v->dialog&&crash_class(v->dialog,L"#32770")&&(style==BS_PUSHBUTTON||style==BS_DEFPUSHBUTTON);
  /* MIR4 uses IDCANCEL (2) for its sole, visibly labelled OK button.
     Require direct native dialog ownership and a real positive label for ID 2. */
  BOOL id2_safe=id!=2||(read&&vram_ok_label(text)&&GetParent(h)==v->dialog&&crash_class(v->dialog,L"#32770")&&(style==BS_PUSHBUTTON||style==BS_DEFPUSHBUTTON));
  if(id2_safe&&IsWindowEnabled(h)&&(style==BS_PUSHBUTTON||style==BS_DEFPUSHBUTTON||style==BS_OWNERDRAW)&&((read&&vram_ok_label(text))||idok))c->button=h;
 }else if(read&&*text){if(vram_signature(L"Error",text))v->fatal_text=TRUE;size_t used=wcslen(c->body),n=wcslen(text);if(used+n+2>=2048){c->bad=TRUE;return FALSE;}if(used)c->body[used++]=L' ';memcpy(c->body+used,text,(n+1)*sizeof(wchar_t));}
 return TRUE;
}
static BOOL vram_same(const VramDialog *a,const VramDialog *b){return a->dialog==b->dialog&&a->button==b->button&&a->pid==b->pid&&a->id==b->id&&!CompareFileTime(&a->born,&b->born);}
static void vram_log(const VramDialog *d,const wchar_t *event){
 HKEY key;SYSTEMTIME t;wchar_t line[256];GetLocalTime(&t);
 swprintf_s(line,256,L"%04u-%02u-%02u %02u:%02u:%02u | MIR4 VRAM pid=%lu event=%ls button_id=%d confirmed=%llu",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,d->pid,event,d->id,(unsigned long long)vram_count());
 if(RegCreateKeyExW(HKEY_LOCAL_MACHINE,REG_AGENT,0,NULL,0,KEY_SET_VALUE,NULL,&key,NULL)==ERROR_SUCCESS){RegSetValueExW(key,L"LastVram45",0,REG_SZ,(const BYTE*)line,(DWORD)((wcslen(line)+1)*sizeof(wchar_t)));RegCloseKey(key);}
}
static void vram_reject(DWORD pid,const wchar_t *reason){vram_scan_rejected++;if(app_equal(reason,L"REJECT_SIGNATURE"))return;vram_reason=reason;ULONGLONG now=GetTickCount64();if(vram_last_reject&&now-vram_last_reject<30000)return;vram_last_reject=now;VramDialog d={0};d.pid=pid;vram_log(&d,reason);}
/* Keep the process handle open across the final validation and message. */
static HANDLE vram_inspect(HWND h,VramDialog *out,ULONGLONG deadline){
 if(!IsWindowVisible(h)||!IsWindowEnabled(h))return NULL;
 wchar_t title[128];if(GetWindowTextW(h,title,128)<=0||!vram_title(title))return NULL;
 DWORD pid=0;GetWindowThreadProcessId(h,&pid);if(!pid||pid==GetCurrentProcessId())return NULL;FILETIME born;
 VramText v={0};v.dialog=h;v.t.pid=pid;v.t.deadline=deadline;
 EnumChildWindows(h,vram_child,(LPARAM)&v);
 if(v.t.bad){vram_reject(pid,L"REJECT_TEXT_READ");return NULL;}
 if(!v.fatal_text&&!vram_signature(title,v.t.body)){vram_reject(pid,L"REJECT_SIGNATURE");return NULL;}
 if(v.t.buttons!=1||!v.t.button){vram_reject(pid,L"REJECT_BUTTON");return NULL;}
 HANDLE owner=vram_owner(pid,&born);if(!owner){vram_reject(pid,vram_owner_reason);return NULL;}
 if(WaitForSingleObject(owner,0)!=WAIT_TIMEOUT){CloseHandle(owner);return NULL;}
 out->dialog=h;out->button=v.t.button;out->pid=pid;out->born=born;out->id=GetDlgCtrlID(v.t.button);return owner;
}
static BOOL CALLBACK vram_collect(HWND h,LPARAM param){
 VramList *list=(VramList*)param;wchar_t title[128];
 if(IsWindowVisible(h)&&GetWindowTextW(h,title,128)>0&&vram_title(title)){
  if(list->count>=VRAM_MAX_WINDOWS)return FALSE;
  list->windows[list->count++]=h;
 }return TRUE;
}
static VramTrack *vram_slot(const VramDialog *d,ULONGLONG now){
 VramTrack *empty=NULL;
 for(unsigned i=0;i<VRAM_TRACKED;i++){VramTrack *s=&vram_tracks[i];
  if(s->d.dialog&&vram_same(&s->d,d))return s;
  if(s->d.dialog==d->dialog){if(s->d.pid==d->pid&&!CompareFileTime(&s->d.born,&d->born)){s->d=*d;s->sightings=0;return s;}empty=s;break;}
  if(!s->d.dialog){if(!empty)empty=s;}
 }
 if(!empty)return NULL;
 ZeroMemory(empty,sizeof(*empty));empty->d=*d;empty->seen=now;return empty;
}
/* Count once, only after an accepted request and actual HWND destruction.
   Never count merely hidden/disabled windows, stale requests, or a hold/close
   operation. Attribution is temporal; another actor can also close a popup. */
static void vram_confirm_pending(BOOL active){
 ULONGLONG now=GetTickCount64();BOOL changed=FALSE;
 for(unsigned i=0;i<VRAM_TRACKED;i++){VramTrack *s=&vram_tracks[i];if(!s->d.dialog)continue;
  BOOL missing=!IsWindow(s->d.dialog);
  if(vram_confirmed(s->accepted,missing,active,now,s->accepted_at)){
   if(vram_count_known){vram_closed_count=vram_count_next(vram_closed_count);vram_count_dirty=TRUE;changed=TRUE;}
   vram_log(&s->d,L"CONFIRMED_CLOSED");note(L"MIR4: cửa sổ lỗi VRAM đã đóng.");
  }
  if(missing){ZeroMemory(s,sizeof(*s));continue;}
  DWORD pid=0;GetWindowThreadProcessId(s->d.dialog,&pid);
  wchar_t title[128];if(pid!=s->d.pid||GetWindowTextW(s->d.dialog,title,128)<=0||!vram_title(title)){ZeroMemory(s,sizeof(*s));continue;}
  if(s->accepted&&now-s->accepted_at>VRAM_CONFIRM_MS){vram_log(&s->d,L"NOT_CONFIRMED");s->accepted=FALSE;}
  if(!active)s->accepted=FALSE;
 }
 vram_save_count(changed);
}
static void vram_scan_log(BOOL active){
 ULONGLONG now=GetTickCount64();if(vram_previous_gate==(int)active&&vram_last_scan&&now-vram_last_scan<30000)return;
 vram_previous_gate=active;vram_last_scan=now;
 wchar_t line[384];HKEY key;
 swprintf_s(line,384,L"tick=%llu active=%d hold=%d game_busy=%d tool_phase=%d blocked=%d closing=%d power=%d selecting=%d candidates=%u verified=%u rejected=%u last=%ls",(unsigned long long)now,(int)active,(int)gu_held(),(int)gu_busy(gu_status()),(int)tool_get_phase(),(int)tool_blocked,(int)!!(close_pending||close_count),(int)!!power_pending,(int)!!choosing,vram_scan_candidates,vram_scan_verified,vram_scan_rejected,vram_reason);
 if(RegCreateKeyExW(HKEY_LOCAL_MACHINE,REG_AGENT,0,NULL,0,KEY_SET_VALUE,NULL,&key,NULL)==ERROR_SUCCESS){RegSetValueExW(key,L"VramScan52",0,REG_SZ,(const BYTE*)line,(DWORD)((wcslen(line)+1)*sizeof(wchar_t)));RegCloseKey(key);}
}
static BOOL vram_send(const VramDialog *d,int action,ULONGLONG deadline,const wchar_t **event){
 BOOL command=vram_button_id(d->id)&&GetParent(d->button)==d->dialog&&vram_command_first(d->id,action==VRAM_FALLBACK);
 if(action==VRAM_CLOSE){*event=L"POST_CLOSE";return PostMessageW(d->dialog,WM_CLOSE,0,0);}
 if(action==VRAM_SYSTEM_CLOSE){*event=L"POST_SYSCLOSE";return PostMessageW(d->dialog,WM_SYSCOMMAND,SC_CLOSE,0);}
 if(action==VRAM_SYNC_CLICK||(action==VRAM_FALLBACK&&(!vram_button_id(d->id)||GetParent(d->button)!=d->dialog))){
  ULONGLONG now=GetTickCount64();if(now>=deadline){*event=L"SYNC_BUDGET";return FALSE;}UINT wait=(UINT)(deadline-now);if(wait>60)wait=60;
  DWORD_PTR result=0;*event=L"SYNC_CLICK";return SendMessageTimeoutW(d->button,BM_CLICK,0,0,SMTO_ABORTIFHUNG|SMTO_BLOCK,wait,&result)!=0;
 }
 if(command){*event=L"POST_COMMAND";return PostMessageW(d->dialog,WM_COMMAND,MAKEWPARAM(d->id,BN_CLICKED),(LPARAM)d->button);}
 *event=L"POST_CLICK";return PostMessageW(d->button,BM_CLICK,0,0);
}
static void vram_tick(void){
 BOOL active=vram_active();vram_confirm_pending(active);
 vram_scan_candidates=vram_scan_verified=vram_scan_rejected=0;vram_reason=active?L"NONE":L"PAUSED";
 if(!active){vram_scan_log(active);return;}
 VramList list={0};EnumWindows(vram_collect,(LPARAM)&list);vram_scan_candidates=list.count;if(!list.count){vram_cursor=0;vram_scan_log(active);return;}
 ULONGLONG deadline=GetTickCount64()+400;unsigned max=list.count<12?list.count:12;
 for(unsigned i=0;i<max&&GetTickCount64()<deadline;i++){
  HWND h=list.windows[vram_cursor++%list.count];VramDialog d={0};ULONGLONG now=GetTickCount64();
  HANDLE p=vram_inspect(h,&d,deadline);if(!p)continue;vram_scan_verified++;CloseHandle(p);
  VramTrack *s=vram_slot(&d,now);if(!s)continue;
  if(now-s->seen>120000)s->sightings=0; /* require two fresh sightings after a long gap */
  s->seen=now;if(s->sightings<2)s->sightings++;
  int action=vram_action(1,s->sightings,s->attempts,now,s->sent);if(action==VRAM_WAIT)continue;
  VramDialog fresh={0};p=vram_inspect(h,&fresh,deadline);if(!p)continue;
  DWORD button_pid=0,dialog_pid=0;GetWindowThreadProcessId(fresh.button,&button_pid);GetWindowThreadProcessId(h,&dialog_pid);
  if(vram_active()&&vram_same(&d,&fresh)&&button_pid==d.pid&&dialog_pid==d.pid&&IsChild(h,d.button)&&GetDlgCtrlID(d.button)==d.id&&IsWindowEnabled(d.button)&&WaitForSingleObject(p,0)==WAIT_TIMEOUT){
   const wchar_t *event=L"UNKNOWN";BOOL sent=vram_send(&d,action,deadline,&event);
   if(action==VRAM_CLICK&&s->attempts>=5)s->attempts=0;
   s->attempts++;s->sent=GetTickCount64();if(sent){s->accepted=TRUE;s->accepted_at=s->sent;if(action==VRAM_CLICK)vram_sent_count++;}
   vram_log(&d,sent?event:L"SEND_FAILED");note(sent?L"MIR4: đã gửi thao tác đóng lỗi VRAM; chờ xác minh.":L"MIR4: gửi thao tác đóng VRAM thất bại; sẽ thử phương thức khác.");
  }CloseHandle(p);
 }
 vram_scan_log(active);
}
#endif
