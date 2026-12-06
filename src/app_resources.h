#ifndef PH_APP_RESOURCES_H
#define PH_APP_RESOURCES_H
/* UI thread owns this state. Only verified managed applications are adjusted.
   Persist the original NORMAL priority before changing it. No affinity limits,
   system services, process suspension, or global power setting changes. */
typedef struct {DWORD pid; FILETIME born;} PriorityEntry;
typedef struct {DWORD version,enabled,count;PriorityEntry items[MAX_PROCS];} PriorityState;
static PriorityState priority_state={1,0,0,{{0}}};
static BOOL priority_valid=TRUE;
static BOOL priority_save(const PriorityState *s){return save_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"CpuPriority41",(const BYTE*)s,sizeof(*s));}
static BOOL priority_commit(const PriorityState *s){if(!priority_save(s))return FALSE;priority_state=*s;return TRUE;}
static void priority_load(void){
 if(!secret_exists(HKEY_LOCAL_MACHINE,REG_AGENT,L"CpuPriority41"))return;
 PriorityState s={0};if(!load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"CpuPriority41",(BYTE*)&s,sizeof(s))||s.version!=1||s.enabled>1||s.count>MAX_PROCS){priority_valid=FALSE;return;}
 for(DWORD i=0;i<s.count;i++){if(!s.items[i].pid||(!s.items[i].born.dwLowDateTime&&!s.items[i].born.dwHighDateTime)){priority_valid=FALSE;return;}}
 priority_state=s;
}
static int priority_find(DWORD pid,const FILETIME *born){for(DWORD i=0;i<priority_state.count;i++)if(priority_state.items[i].pid==pid&&!CompareFileTime(&priority_state.items[i].born,born))return (int)i;return -1;}
static BOOL priority_remove(DWORD i){PriorityState s=priority_state;if(i>=s.count)return FALSE;s.items[i]=s.items[--s.count];ZeroMemory(&s.items[s.count],sizeof(s.items[0]));return priority_commit(&s);}
/* Only restore a process that we previously recorded by PID + creation time,
   and only if its priority is still the one we applied. */
static BOOL priority_cleanup(BOOL restore,unsigned *changed,unsigned *failed){
 if(!priority_valid)return FALSE;
 for(DWORD i=0;i<priority_state.count;){PriorityEntry e=priority_state.items[i];BOOL remove=FALSE;
  HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE|(restore?PROCESS_SET_INFORMATION:0),FALSE,e.pid);
  if(!h){if(GetLastError()==ERROR_INVALID_PARAMETER)remove=TRUE;else if(restore)(*failed)++;}
  else{FILETIME born;DWORD wait=WaitForSingleObject(h,0);
   if(wait==WAIT_OBJECT_0)remove=TRUE;
   else if(wait!=WAIT_TIMEOUT||!process_birth(h,&born)){if(restore)(*failed)++;}
   else if(CompareFileTime(&born,&e.born))remove=TRUE;
   else if(restore){if(!same_session(e.pid)||!same_user(h))(*failed)++;
    else{DWORD p=GetPriorityClass(h);if(!p)(*failed)++;else if(p!=BELOW_NORMAL_PRIORITY_CLASS)remove=TRUE;else if(SetPriorityClass(h,NORMAL_PRIORITY_CLASS)){remove=TRUE;(*changed)++;}else (*failed)++;}}
   CloseHandle(h);}
  if(remove){if(!priority_remove(i)){(*failed)++;return FALSE;}}else i++;
 }
 return TRUE;
}
static BOOL priority_apply(unsigned *changed,unsigned *failed){
 if(!priority_valid||!priority_state.enabled)return FALSE;
 if(!priority_cleanup(FALSE,changed,failed))return FALSE;
 for(int i=0;i<proc_count;i++){Proc *p=&procs[i];if(!p->trim_allowed||(p->title_only&&!p->force_allowed)||priority_find(p->pid,&p->born)>=0)continue;
  HANDLE h=open_verified(p,PROCESS_SET_INFORMATION);if(!h){(*failed)++;continue;}
  DWORD old=GetPriorityClass(h);
  if(!old)(*failed)++;
  else if(old==NORMAL_PRIORITY_CLASS){
   if(priority_state.count>=MAX_PROCS){(*failed)++;CloseHandle(h);break;}
   PriorityState s=priority_state;s.items[s.count++]=(PriorityEntry){p->pid,p->born};
   if(!priority_commit(&s)){(*failed)++;CloseHandle(h);return FALSE;}
   if(SetPriorityClass(h,BELOW_NORMAL_PRIORITY_CLASS))(*changed)++;
   else{(*failed)++;if(!priority_remove(priority_state.count-1)){CloseHandle(h);return FALSE;}}
  }
  CloseHandle(h);
 }
 return *failed==0;
}
static BOOL priority_command(BOOL enable){
 if(!priority_valid){note(L"CPU: không đọc được cấu hình ưu tiên cũ; không thay đổi tiến trình.");return FALSE;}
 PriorityState s=priority_state;s.enabled=enable?1:0;if(!priority_commit(&s)){note(L"CPU: không lưu được chế độ tối ưu.");return FALSE;}
 unsigned changed=0,failed=0;scan();BOOL ok=enable?priority_apply(&changed,&failed):priority_cleanup(TRUE,&changed,&failed);
 wchar_t text[320];swprintf_s(text,320,L"CPU: %ls; %u tiến trình đổi ưu tiên, %u lỗi. %ls",enable?L"Below Normal":L"Khôi phục",changed,failed,enable?L"Tự áp dụng cho phiên mới.":L"Không áp dụng lại.");note(text);return ok&&failed==0;
}
static void priority_tick(void){
 static ULONGLONG last=0;ULONGLONG now=GetTickCount64();if(!priority_valid||now-last<10000)return;last=now;
 unsigned changed=0,failed=0;if(priority_state.enabled)priority_apply(&changed,&failed);else if(priority_state.count)priority_cleanup(TRUE,&changed,&failed);
}
static uint64_t resource_ft(FILETIME f){return ((uint64_t)f.dwHighDateTime<<32)|f.dwLowDateTime;}
static ResourceReport resource_sample(void){
 static BOOL prior=FALSE;static uint64_t oi,ok,ou;static ULONGLONG last=0;static uint32_t cpu=PH_UNKNOWN_PERCENT;ResourceReport r={0};r.cpu=cpu;r.ram=PH_UNKNOWN_PERCENT;r.cpu_mode=priority_valid&&priority_state.enabled;
 ULONGLONG now=GetTickCount64();if(!prior||now-last>=1000){FILETIME i,k,u;if(GetSystemTimes(&i,&k,&u)){uint64_t ni=resource_ft(i),nk=resource_ft(k),nu=resource_ft(u);cpu=prior?resource_cpu_percent(oi,ok,ou,ni,nk,nu):PH_UNKNOWN_PERCENT;oi=ni;ok=nk;ou=nu;prior=TRUE;}else{prior=FALSE;cpu=PH_UNKNOWN_PERCENT;}last=now;}r.cpu=cpu;
 MEMORYSTATUSEX m={0};m.dwLength=sizeof(m);if(GlobalMemoryStatusEx(&m)&&m.ullTotalPhys&&m.ullAvailPhys<=m.ullTotalPhys&&m.dwMemoryLoad<=100){r.ram=m.dwMemoryLoad;r.ram_total=m.ullTotalPhys;r.ram_used=m.ullTotalPhys-m.ullAvailPhys;}
 return r;
}
#endif
