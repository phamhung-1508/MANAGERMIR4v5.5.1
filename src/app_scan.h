#ifndef PH_APP_SCAN_H
#define PH_APP_SCAN_H
/* UI thread only. One scan powers status, launch, close, and trim. */
typedef struct {DWORD pid,windows;BOOL game;wchar_t title[256];} AppWindow;
static AppWindow win_evidence[2048];static unsigned win_evidence_count;static BOOL evidence_overflow;static BOOL app_scan_complete;
static BOOL CALLBACK collect_window(HWND h,LPARAM child){
 if(!IsWindowVisible(h)||(!child&&GetWindow(h,GW_OWNER)))return TRUE;
 DWORD pid=0;GetWindowThreadProcessId(h,&pid);if(!pid||!same_session(pid))return TRUE;
 wchar_t title[256]=L"";GetWindowTextW(h,title,256);if(!*title||(child&&!app_game_title(title)))return TRUE;
 wchar_t cls[64];if(crash_title_kind(title)&&GetClassNameW(h,cls,64)>0&&!wcscmp(cls,L"#32770"))return TRUE;
 unsigned i;for(i=0;i<win_evidence_count;i++)if(win_evidence[i].pid==pid)break;
 if(i==win_evidence_count){if(i>=2048){evidence_overflow=TRUE;return TRUE;}ZeroMemory(&win_evidence[i],sizeof(win_evidence[i]));win_evidence[i].pid=pid;win_evidence_count++;}
 win_evidence[i].windows++;if(!*win_evidence[i].title)wcscpy_s(win_evidence[i].title,256,title);if(app_game_title(title))win_evidence[i].game=TRUE;return TRUE;
}
static BOOL CALLBACK collect_root(HWND h,LPARAM unused){(void)unused;collect_window(h,0);if(IsWindowVisible(h))EnumChildWindows(h,collect_window,1);return TRUE;}
static AppWindow evidence_for(DWORD pid){for(unsigned i=0;i<win_evidence_count;i++)if(win_evidence[i].pid==pid)return win_evidence[i];AppWindow empty={0};return empty;}
static BOOL canonical_dir(const wchar_t *path,wchar_t *out){HANDLE h=CreateFileW(path,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);if(h==INVALID_HANDLE_VALUE)return FALSE;DWORD n=GetFinalPathNameByHandleW(h,out,PATH_LEN,FILE_NAME_NORMALIZED);CloseHandle(h);return n>0&&n<PATH_LEN;}
static BOOL process_birth(HANDLE h,FILETIME *born){FILETIME exit,kernel,user;return GetProcessTimes(h,born,&exit,&kernel,&user);}
static void mark_unknown(int j){if(j>=0&&j<3&&presence[j]==APP_ABSENT)presence[j]=APP_UNKNOWN;}
static BOOL same_user(HANDLE p){HANDLE a=NULL,b=NULL;BYTE x[1024],y[1024];DWORD n;BOOL ok=FALSE;if(OpenProcessToken(p,TOKEN_QUERY,&a)&&OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&b)&&GetTokenInformation(a,TokenUser,x,sizeof(x),&n)&&GetTokenInformation(b,TokenUser,y,sizeof(y),&n))ok=EqualSid(((TOKEN_USER*)x)->User.Sid,((TOKEN_USER*)y)->User.Sid);if(a)CloseHandle(a);if(b)CloseHandle(b);return ok;}
static BOOL selectable_image(const wchar_t *actual){wchar_t sys[MAX_PATH],prefix[PATH_LEN];if(!app_prefix(actual,L"\\\\?\\")||!GetWindowsDirectoryW(sys,MAX_PATH)||swprintf_s(prefix,PATH_LEN,L"\\\\?\\%ls",sys)<0)return FALSE;if(app_in_package(actual,prefix))return FALSE;const wchar_t *b=image_base(actual);return !app_known_helper(b)&&!app_equal(b,L"PhamHung-Agent.exe")&&!app_equal(b,L"PhamHung-Master.exe")&&!app_equal(b,L"PhamHung-SetupConfig.exe")&&!app_equal(b,L"explorer.exe")&&!app_equal(b,L"taskmgr.exe")&&!app_equal(b,L"cmd.exe")&&!app_equal(b,L"powershell.exe");}
/* XT extra processes are identified by the administrator-selected dedicated
   package, canonical image path, ACL, same user/session and game exclusions.
   Other slots continue to use the original exact/profile/job rules. */
static BOOL xt_uncertain,xt_visible;static unsigned xt_members;
static wchar_t xt_root[PATH_LEN];
static BOOL xt_package_root(wchar_t *root){
 wchar_t norm[PATH_LEN],pkg[PATH_LEN];root[0]=0;
 if(!*cfg.path[0]||!app_location(cfg.path[0],norm,pkg)||eq_path(norm,pkg)||!protected_acl(pkg))return FALSE;
 for(int j=1;j<3;j++)if(xt_in_root(cfg.path[j],pkg)||(profile_valid(j)&&xt_in_root(profile[j].image,pkg)))return FALSE;
 return !wcscpy_s(root,PATH_LEN,pkg);
}
static BOOL xt_safe_image(const wchar_t *image,const wchar_t *actual,const wchar_t *root){
 wchar_t norm[PATH_LEN],pkg[PATH_LEN];
 if(!*root||!xt_in_root(actual,root)||xt_reserved_image(image_base(actual))||(!selectable_image(actual)&&!app_known_helper(image_base(actual))))return FALSE;
 if(!app_location(image,norm,pkg)||!eq_path(pkg,root)||!protected_acl(norm))return FALSE;
 for(int j=1;j<3;j++)if(same_image(cfg.path[j],image)||(profile_valid(j)&&eq_path(profile[j].image,actual)))return FALSE;
 return TRUE;
}
static void scan(void){
 app_scan_complete=FALSE;xt_uncertain=xt_visible=FALSE;xt_members=0;xt_package_root(xt_root);
 wchar_t target[3][PATH_LEN]={{0}},package[3][PATH_LEN]={{0}},candidate[3][PATH_LEN]={{0}};DWORD candidate_pid[3]={0};BOOL ambiguous[3]={0};DWORD seen_known[3]={0};
 proc_count=0;ZeroMemory(counts,sizeof(counts));ZeroMemory(pids,sizeof(pids));for(int a=0;a<3;a++)admin_state[a]=-1;
 for(int j=0;j<3;j++){presence[j]=APP_ABSENT;if(!*cfg.path[j])continue;tracked_active(j);
  wchar_t normalized[PATH_LEN],root[PATH_LEN];if(!final_path(cfg.path[j],target[j],PATH_LEN))mark_unknown(j);
  if(app_location(cfg.path[j],normalized,root)&&!eq_path(normalized,root))canonical_dir(root,package[j]);
 }
 /* Only unique package ownership supplies automatic learning evidence. */
 unsigned shared=0;for(int i=0;i<3;i++)for(int j=i+1;j<3;j++)if(*package[i]&&*package[j]&&eq_path(package[i],package[j]))shared|=(1u<<i)|(1u<<j);for(int j=0;j<3;j++)if(shared&(1u<<j))package[j][0]=0;
 win_evidence_count=0;evidence_overflow=FALSE;if(!EnumWindows(collect_root,0))evidence_overflow=TRUE;
 HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(snap==INVALID_HANDLE_VALUE){for(int j=0;j<3;j++)mark_unknown(j);return;}
 PROCESSENTRY32W pe={0};pe.dwSize=sizeof(pe);if(!Process32FirstW(snap,&pe)){CloseHandle(snap);for(int j=0;j<3;j++)mark_unknown(j);return;}
 BOOL complete=TRUE;
 do{
  DWORD pid=pe.th32ProcessID;if(!pid||pid==GetCurrentProcessId())continue;
  BOOL local=same_session(pid);
  AppWindow e=evidence_for(pid);unsigned possible=0;for(int j=0;j<3;j++)if((*cfg.path[j]&&eq_path(image_base(cfg.path[j]),pe.szExeFile))||(profile_valid(j)&&*profile[j].image&&eq_path(image_base(profile[j].image),pe.szExeFile)))possible|=1u<<j;
  if(!local&&!possible&&!*xt_root)continue;
  HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);if(!h){if(possible&1u)xt_uncertain=TRUE;for(int j=0;j<3;j++)if(possible&(1u<<j))mark_unknown(j);if(e.game)mark_unknown(2);continue;}
  wchar_t image[PATH_LEN]=L"",actual[PATH_LEN];FILETIME born;DWORD wait=WaitForSingleObject(h,0);
  if(wait!=WAIT_TIMEOUT||!query_image(h,image)||!process_birth(h,&born)||!final_path(image,actual,PATH_LEN)){
   if(wait!=WAIT_OBJECT_0){if((possible&1u)||xt_in_root(image,xt_root))xt_uncertain=TRUE;for(int j=0;j<3;j++)if(possible&(1u<<j))mark_unknown(j);if(e.game)mark_unknown(2);}CloseHandle(h);continue;}
  int elevated=token_admin_state(h);unsigned exact=0,known=0,job=0,scope=0;BOOL user=same_user(h),helper=app_known_helper(image_base(actual));
  for(int j=0;j<3;j++)if(*cfg.path[j]||(j==2&&profile_valid(j)&&*profile[j].image)){
   unsigned bit=1u<<j;BOOL in_job=FALSE;
   if(*target[j]&&eq_path(target[j],actual))exact|=bit;
   if(profile_valid(j)&&eq_path(profile[j].image,actual))known|=bit;
   if(*package[j]&&app_in_package(actual,package[j]))scope|=bit;
   if(launch_job[j]&&IsProcessInJob(h,launch_job[j],&in_job)&&in_job&&user&&!helper&&e.windows&&(scope&bit))job|=bit;
  }
  int app=app_pick_slot(known,exact,job);unsigned matches=known|exact|job;
  /* Only XT: include verified package helpers even without a visible
     window. They are never learning candidates or CPU-control targets. */
  if(xt_in_root(actual,xt_root)){
   if(!local||!user||e.game||xt_reserved_image(image_base(actual))||(matches&~1u)||!xt_safe_image(image,actual,xt_root)){
    /* A game is not an XT process, but an unverified occupant prevents
       automatic cleanup of the shared/uncertain package. */
    xt_uncertain=TRUE;
   }else{
    xt_members++;if(e.windows)xt_visible=TRUE;
    if(app<0&&!matches){
     if(proc_count<MAX_PROCS)procs[proc_count++]=(Proc){pid,0,e.windows,FALSE,FALSE,TRUE,FALSE,born};else complete=FALSE;
     mark_unknown(0);CloseHandle(h);continue;
    }
   }
  }
  if(app<0&&matches){for(int j=0;j<3;j++)if(matches&(1u<<j))mark_unknown(j);CloseHandle(h);continue;}
  if(app<0&&e.game&&user&&local&&selectable_image(actual))app=2;
  if(app<0||!user||!local){for(int j=0;j<3;j++)if((possible&(1u<<j))||((scope&(1u<<j))&&!helper&&e.windows)||((matches&(1u<<j))&&!user))mark_unknown(j);CloseHandle(h);continue;}
  if(app==0){if(e.windows)xt_visible=TRUE;if(!xt_in_root(actual,xt_root))xt_uncertain=TRUE;}
  unsigned bit=1u<<app;BOOL primary=(known&bit)||(exact&bit)||(job&bit);BOOL force=primary&&((exact&bit)||(scope&bit)||((known&bit)&&selectable_image(actual)));BOOL trim=primary||(!primary&&e.game&&app_game_exe(image_base(actual)));
  /* V3.7: title plus recognized game image, or an explicitly saved game
     identity, permits force-close. No termination based on title alone. */
  if(app==2)force=app_game_may_force(force,e.game,selectable_image(actual),app_game_force_image(image_base(actual)));
  BOOL main_image=!profile_valid(app)||!*profile[app].image||(known&bit)||(!primary&&e.game);
  if(main_image)presence[app]=APP_PRESENT;else mark_unknown(app);
  if(proc_count<MAX_PROCS){procs[proc_count++]=(Proc){pid,app,e.windows,app==2,!primary,force,trim,born};if(main_image){counts[app]+=e.windows;if(!pids[app]||e.windows){pids[app]=pid;admin_state[app]=elevated;}}}else complete=FALSE;
  if(known&bit)seen_known[app]=pid;
  if(primary&&e.windows&&selectable_image(actual)&&((exact&bit)||(job&bit))){if(!*candidate[app]){wcscpy_s(candidate[app],PATH_LEN,actual);candidate_pid[app]=pid;}else if(!eq_path(candidate[app],actual)||candidate_pid[app]!=pid)ambiguous[app]=TRUE;}
  CloseHandle(h);
 }while(Process32NextW(snap,&pe));
 if(GetLastError()!=ERROR_NO_MORE_FILES)complete=FALSE;CloseHandle(snap);
 app_scan_complete=complete&&!evidence_overflow;
 if(xt_uncertain&&*cfg.path[0])mark_unknown(0);
 for(int j=0;j<3;j++){
  if(!complete||evidence_overflow){mark_unknown(j);learn_reset(j);continue;}
  if(seen_known[j])profile_observe(j,profile[j].image,seen_known[j],TRUE);
  else if(*candidate[j]&&!ambiguous[j])profile_observe(j,candidate[j],candidate_pid[j],TRUE);else learn_reset(j);
  if(*cfg.path[j]&&(!profile_permits(j)||tracked_active(j)))mark_unknown(j);
 }
}
#endif
