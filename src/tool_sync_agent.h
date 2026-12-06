#ifndef PH_TOOL_SYNC_AGENT_H
#define PH_TOOL_SYNC_AGENT_H
#include "tool_sync_wire.h"
#include "tool_sync_transfer.h"
/* V4.3: one source tree, preserve relative paths; stage and swap only affected
   top-level entries, never the whole Apps directory. Journal is flushed before
   the first destination rename. UI owns configuration, worker owns staging. */
#define TOOL_OPT_ID 153
#define TOOL_JOURNAL L"ToolJournal47"
#define TOOL_LEGACY_JOURNAL L"ToolJournal43"
#define TOOL_OPT L"ToolOpt43"
#define TJ_PREP 1u
#define TJ_SWAP 2u
#define TJ_DONE 3u
#define TJ_COPY 4u /* Full Apps: nontransactional per-file overwrite; never rollback. */
#define TP_IDLE 0
#define TP_PREP 1
#define TP_READY 2
#define TP_FINISH 3
#define TP_RESULT 4
#define TP_VERIFY 5
#define TP_COMMIT 6
static volatile LONG tool_phase,tool_blocked;
static HMENU tool_agent_menu;
static DWORD tool_generation,tool_result,tool_scope;
static uint64_t tool_id;
static BOOL tool_received;
static BOOL tool_all_stopped;
static unsigned tool_all_ok,tool_all_skipped;
static ToolManifest tool_manifest;
static wchar_t tool_bad[TOOL_REL];
static wchar_t tool_stage[TS_PATH],tool_apps[TS_PATH],tool_dest[TS_PATH],tool_incoming[TS_PATH],tool_backup[TS_PATH];
static const wchar_t *tool_prepare_error;
static DWORD tool_prepare_code,tool_failure_code;
typedef struct {DWORD had,dir;wchar_t name[TOOL_TOP_NAME];} ToolItem;
typedef struct {DWORD state,old_auto[2],count;ToolItem item[TOOL_TOP_LIMIT];} ToolLegacyJournal;
typedef struct {DWORD state,old_auto[2],count;ToolItem item[TOOL_TOP_LIMIT];DWORD scope;wchar_t root[TOOL_TOP_NAME];} ToolJournal;
static ToolJournal tool_journal;
static LONG tool_get_phase(void){return InterlockedCompareExchange(&tool_phase,0,0);}
static BOOL tool_flush(void){HKEY h; if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,REG_AGENT,0,KEY_QUERY_VALUE,&h)!=ERROR_SUCCESS)return FALSE;LONG rc=RegFlushKey(h);RegCloseKey(h);return rc==ERROR_SUCCESS;}
static BOOL tool_journal_save(DWORD state){DWORD previous=tool_journal.state;tool_journal.state=state;if(!save_secret(HKEY_LOCAL_MACHINE,REG_AGENT,TOOL_JOURNAL,(BYTE*)&tool_journal,(DWORD)sizeof(tool_journal))){tool_journal.state=previous;return FALSE;}return tool_flush();}
static BOOL tool_auto(DWORD a,DWORD b){Config n=cfg;n.automatic[0]=a;n.automatic[1]=b;return publish_config(&n)&&tool_flush();}
/* The destination is derived locally, not accepted from the wire. */
static BOOL tool_paths(void){wchar_t pf[MAX_PATH],parent[TS_PATH];return SUCCEEDED(SHGetFolderPathW(NULL,CSIDL_PROGRAM_FILES,NULL,SHGFP_TYPE_CURRENT,pf))&&ts_join(parent,pf,L"PhamHung Link")&&ts_join(tool_apps,parent,L"Apps")&&ts_join(tool_stage,parent,L"ToolSync47")&&ts_join(tool_incoming,tool_stage,L"incoming")&&ts_join(tool_backup,tool_stage,L"backup")&&ts_valid_dir(parent)&&ts_valid_dir(tool_apps)&&protected_acl(parent)&&protected_acl(tool_apps);}
/* Scoped updates map source contents to the configured tool's top-level package
   under Apps (the same package boundary used by app_location). No remote path.
   The resolved root is persisted for rollback, independent of missing EXEs. */
static BOOL tool_dest_root(void){
 if(!tool_scope_valid(tool_journal.scope)||tool_journal.root[TOOL_TOP_NAME-1])return FALSE;
 if(tool_journal.scope==TOOL_SCOPE_ALL)return !*tool_journal.root&&!wcscpy_s(tool_dest,TS_PATH,tool_apps);
 return tool_component(tool_journal.root,wcslen(tool_journal.root))&&ts_join(tool_dest,tool_apps,tool_journal.root)&&ts_valid_dir(tool_dest)&&protected_acl(tool_dest);
}
static BOOL tool_path_in(const wchar_t *path,const wchar_t *root){if(!wcsncmp(path,L"\\\\?\\",4))path+=4;return *path&&ts_prefix(path,root);}
static BOOL tool_choose_dest(void){
 tool_journal.scope=tool_scope;tool_journal.root[0]=0;
 if(tool_scope!=TOOL_SCOPE_ALL){
  int j=(int)tool_scope-1,other=1-j;wchar_t norm[PATH_LEN],pkg[PATH_LEN];size_t n=wcslen(tool_apps);
  if(!tool_scope_valid(tool_scope)||!*cfg.path[j]||!app_location(cfg.path[j],norm,pkg)||!ts_prefix(pkg,tool_apps)||pkg[n]!=L'\\'||!_wcsicmp(pkg,norm)||!tool_component(pkg+n+1,wcslen(pkg+n+1))||wcscpy_s(tool_journal.root,TOOL_TOP_NAME,pkg+n+1))return FALSE;
  /* Refuse a shared package, including a learned runtime image or game. */
  if(tool_path_in(cfg.path[other],pkg)||(profile_valid(other)&&tool_path_in(profile[other].image,pkg))||tool_path_in(cfg.path[2],pkg)||(profile_valid(2)&&tool_path_in(profile[2].image,pkg)))return FALSE;
 }
 return tool_dest_root();
}
static BOOL tool_pause_selected(void){return tool_auto(tool_scope_auto(tool_journal.scope,0,0,cfg.automatic[0]),tool_scope_auto(tool_journal.scope,1,0,cfg.automatic[1]));}
static BOOL tool_allow_auto(int j){return j==2||(!tool_blocked&&(tool_get_phase()==TP_IDLE||!tool_scope_has(tool_scope,j)));}
static BOOL tool_stop_scope(int j,const wchar_t *path){
 wchar_t normalized[PATH_LEN],package[PATH_LEN];
 return j>=0&&j<2&&*cfg.path[j]&&app_location(cfg.path[j],normalized,package)&&ts_prefix(path,package)&&(tool_journal.scope==TOOL_SCOPE_ALL||ts_prefix(path,tool_dest));
}
static BOOL tool_secure_dir(const wchar_t *p){PSECURITY_DESCRIPTOR sd=NULL; if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(L"O:BAD:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;FRFX;;;BU)",SDDL_REVISION_1,&sd,NULL))return FALSE;SECURITY_ATTRIBUTES sa={sizeof(sa),sd,FALSE};BOOL ok=CreateDirectoryW(p,&sa);LocalFree(sd);return ok&&ts_valid_dir(p)&&protected_acl((wchar_t*)p);}
/* Only delete the private staging tree. Never follow links or remove original roots. */
static BOOL tool_remove_tree(const wchar_t *p,unsigned depth){if(ts_missing(p))return TRUE;if(depth>32||!ts_valid_dir(p)||!protected_acl((wchar_t*)p))return FALSE;wchar_t pat[TS_PATH],child[TS_PATH];if(!ts_join(pat,p,L"*"))return FALSE;WIN32_FIND_DATAW f;HANDLE find=FindFirstFileW(pat,&f);BOOL ok=TRUE;
 if(find!=INVALID_HANDLE_VALUE){do{if(!wcscmp(f.cFileName,L".")||!wcscmp(f.cFileName,L".."))continue;if(!ts_join(child,p,f.cFileName)||(f.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)){ok=FALSE;break;}if(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){if(!tool_remove_tree(child,depth+1)){ok=FALSE;break;}}else{HANDLE h=ts_open(child,FALSE);if(h==INVALID_HANDLE_VALUE){ok=FALSE;break;}CloseHandle(h);if(!SetFileAttributesW(child,FILE_ATTRIBUTE_NORMAL)||!DeleteFileW(child)){ok=FALSE;break;}}}while(FindNextFileW(find,&f));if(ok&&GetLastError()!=ERROR_NO_MORE_FILES)ok=FALSE;FindClose(find);}else ok=GetLastError()==ERROR_FILE_NOT_FOUND;
 return ok&&RemoveDirectoryW(p);}
/* An orphan with no journal and nonempty/unknown backup is not safe to
   retire automatically: it might contain the only original files. */
static BOOL tool_backup_empty_at(wchar_t *backup){
 if(ts_missing(backup))return TRUE;
 if(!ts_valid_dir(backup)||!protected_acl(backup))return FALSE;
 wchar_t pattern[TS_PATH];if(!ts_join(pattern,backup,L"*"))return FALSE;
 WIN32_FIND_DATAW f;HANDLE h=FindFirstFileW(pattern,&f);if(h==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;
 BOOL empty=TRUE;do{if(wcscmp(f.cFileName,L".")&&wcscmp(f.cFileName,L"..")){empty=FALSE;break;}}while(FindNextFileW(h,&f));
 if(empty&&GetLastError()!=ERROR_NO_MORE_FILES)empty=FALSE;FindClose(h);return empty;
}
static BOOL tool_retired_journal_safe(void){
 if(secret_exists(HKEY_LOCAL_MACHINE,REG_AGENT,TOOL_JOURNAL)){
  ToolJournal saved={0};return load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,TOOL_JOURNAL,(BYTE*)&saved,(DWORD)sizeof(saved))&&!saved.state&&tool_flush();
 }
 return tool_backup_empty_at(tool_backup);
}
static BOOL tool_item_paths(const ToolItem *i,wchar_t dst[TS_PATH],wchar_t incoming[TS_PATH],wchar_t backup[TS_PATH]){return ts_join(dst,tool_dest,i->name)&&ts_join(incoming,tool_incoming,i->name)&&ts_join(backup,tool_backup,i->name);}
static BOOL tool_journal_valid(void){if(tool_journal.state<TJ_PREP||tool_journal.state>TJ_COPY||tool_journal.old_auto[0]>1||tool_journal.old_auto[1]>1||tool_journal.count>TOOL_TOP_LIMIT||(tool_journal.state!=TJ_PREP&&tool_journal.state!=TJ_COPY&&!tool_journal.count)||!tool_paths()||!tool_dest_root())return FALSE;
 if(tool_journal.state==TJ_COPY)return tool_journal.scope==TOOL_SCOPE_ALL&&!tool_journal.count;
 if(tool_journal.state==TJ_PREP)return TRUE; /* no original entry has moved yet */
 for(DWORD j=0;j<tool_journal.count;j++){ToolItem *i=&tool_journal.item[j];if(i->had>1||i->dir>1||i->name[TOOL_TOP_NAME-1]||!tool_component(i->name,wcslen(i->name)))return FALSE;for(DWORD k=0;k<j;k++)if(!_wcsicmp(i->name,tool_journal.item[k].name))return FALSE;}return TRUE;}
static BOOL tool_restore_dirs(void){if(tool_journal.state!=TJ_SWAP)return TRUE;if(!ts_valid_dir(tool_stage)||!protected_acl(tool_stage)||!ts_valid_dir(tool_incoming)||!protected_acl(tool_incoming)||!ts_valid_dir(tool_backup)||!protected_acl(tool_backup))return FALSE;
 for(DWORD j=tool_journal.count;j>0;j--){ToolItem *i=&tool_journal.item[j-1];wchar_t dst[TS_PATH],in[TS_PATH],bak[TS_PATH];
  if(!tool_item_paths(i,dst,in,bak)||!ts_restore_item(dst,in,bak,i->dir,(int)i->had))return FALSE;
 }return TRUE;}
static BOOL tool_recover(BOOL allow_resume);
static void tool_boot(void){DWORD opt=0;if(load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,TOOL_OPT,(BYTE*)&opt,sizeof(opt))&&opt==1)InterlockedExchange(&tool_opt,1);
 /* V4.2 used different transaction semantics. Never reinterpret an old pending journal. */
 if(secret_exists(HKEY_LOCAL_MACHINE,REG_AGENT,L"ToolJournal42")){typedef struct {DWORD state,old_auto[2];wchar_t root[2][TS_PATH];} OldJournal;OldJournal old={0};if(!load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"ToolJournal42",(BYTE*)&old,sizeof(old))||old.state){InterlockedExchange(&tool_blocked,1);tool_auto(0,0);note(L"TOOL MIR: cần phục hồi giao dịch V4.2 trước; giữ ToolSync42.");return;}}
 /* Old transactions are not reinterpreted. Leave their backup untouched. */
 if(secret_exists(HKEY_LOCAL_MACHINE,REG_AGENT,TOOL_LEGACY_JOURNAL)){ToolLegacyJournal old={0};if(!load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,TOOL_LEGACY_JOURNAL,(BYTE*)&old,sizeof(old))||old.state){InterlockedExchange(&tool_blocked,1);tool_auto(0,0);note(L"TOOL MIR: cần phục hồi giao dịch V4.6 trước; giữ ToolSync43.");return;}}
 else {wchar_t pf[MAX_PATH],legacy[TS_PATH],parent[TS_PATH],backup[TS_PATH];if(FAILED(SHGetFolderPathW(NULL,CSIDL_PROGRAM_FILES,NULL,SHGFP_TYPE_CURRENT,pf))||!ts_join(parent,pf,L"PhamHung Link")||!ts_join(legacy,parent,L"ToolSync43")||!ts_join(backup,legacy,L"backup")||!tool_backup_empty_at(backup)){InterlockedExchange(&tool_blocked,1);tool_auto(0,0);note(L"TOOL MIR: bản sao ToolSync43 cũ chưa rõ trạng thái; cần kiểm tra trước khi cập nhật.");return;}}
 if(secret_exists(HKEY_LOCAL_MACHINE,REG_AGENT,TOOL_JOURNAL)){if(!load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,TOOL_JOURNAL,(BYTE*)&tool_journal,(DWORD)sizeof(tool_journal))||(tool_journal.state&&!tool_recover(FALSE))){InterlockedExchange(&tool_blocked,1);tool_auto(0,0);note(L"TOOL MIR: cần phục hồi thủ công. XT/TINKER bị khóa tự động; giữ thư mục ToolSync47.");}}}
static void tool_toggle(void){if(tool_get_phase()!=TP_IDLE||tool_blocked)return;DWORD n=tool_opt?0:1;if(n&&MessageBoxW(win,L"Cho phép Master đã liên kết sao chép và thay thế EXE/DLL, thư mục và file trong Apps? File trùng tên có thể bị ghi đè (kể cả cấu hình). Chỉ bật nếu tin cậy Master và nguồn TOOL MIR. Không gửi lệnh đóng Mir4.",APP_TITLE,MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return;
 if(save_secret(HKEY_LOCAL_MACHINE,REG_AGENT,TOOL_OPT,(BYTE*)&n,sizeof(n))){InterlockedExchange(&tool_opt,n);if(tool_agent_menu)CheckMenuItem(tool_agent_menu,TOOL_OPT_ID,MF_BYCOMMAND|(n?MF_CHECKED:MF_UNCHECKED));note(n?L"Đã cho phép UPDATE TOOL MIR từ Master.":L"Đã tắt quyền UPDATE TOOL MIR.");}else note(L"Không lưu được quyền UPDATE TOOL MIR.");}
static BOOL tool_quiet_mask(BOOL close_it,unsigned mask){ULONGLONG until=GetTickCount64()+(close_it?18000:1000);int quiet=0;do{scan();if(!app_scan_complete)return FALSE;BOOL busy=FALSE,failed=FALSE;
 if((mask&1u)&&xt_uncertain){if(tool_journal.scope!=TOOL_SCOPE_ALL)return FALSE;failed=TRUE;} /* ALL still tries verified processes; scoped fails closed. */
 for(int i=0;i<proc_count;i++){Proc *p=&procs[i];if(p->app<0||p->app>1||!(mask&(1u<<p->app))||p->game)continue;busy=TRUE;if(!close_it)return FALSE;if(!p->force_allowed||p->title_only){if(tool_journal.scope!=TOOL_SCOPE_ALL)return FALSE;failed=TRUE;continue;}
  HANDLE h=open_verified(p,PROCESS_TERMINATE);if(!h){if(tool_journal.scope!=TOOL_SCOPE_ALL)return FALSE;failed=TRUE;continue;}wchar_t path[TS_PATH];AppWindow ev=evidence_for(p->pid);BOOL ok=query_image(h,path)&&tool_stop_scope(p->app,path)&&!ts_game_name(path)&&!app_game_force_image(image_base(path))&&!ev.game&& !same_image(path,cfg.path[2]);
  if(ok&&p->app==0){wchar_t actual[PATH_LEN];ok=final_path(path,actual,PATH_LEN)&&xt_safe_image(path,actual,xt_root);}
  /* Do not send WM_CLOSE to the tool: its own exit handler could close games. Never terminate a job. */
  if(ok){DWORD w=WaitForSingleObject(h,0);ok=w==WAIT_OBJECT_0||(w==WAIT_TIMEOUT&&TerminateProcess(h,1)&&WaitForSingleObject(h,3000)==WAIT_OBJECT_0);}
  CloseHandle(h);if(!ok){if(tool_journal.scope!=TOOL_SCOPE_ALL)return FALSE;failed=TRUE;}if(GetTickCount64()>=until)return FALSE;}
 if(failed)return FALSE;
 for(int j=0;j<2;j++)if((mask&(1u<<j))&&tracked_active(j))busy=TRUE;
 if(!busy){if(++quiet>=2)return TRUE;}else quiet=0;if(!close_it&&busy)return FALSE;Sleep(180);
 }while(GetTickCount64()<until);return FALSE;}
static BOOL tool_quiet(BOOL close_it){unsigned mask=tool_journal.scope==TOOL_SCOPE_ALL?3u:1u<<(tool_journal.scope-1);return tool_quiet_mask(close_it,mask);}
static BOOL tool_stop_all_best_effort(void){BOOL xt=tool_quiet_mask(TRUE,1u);BOOL tk=tool_quiet_mask(TRUE,2u);return xt&&tk;}
/* Receive the exact source tree in an empty private directory. Source names win;
   a duplicate file or unsafe path is an error, never silently redirected. */
#include "tool_sync_merge.h"
static BOOL tool_hits(const wchar_t *path){if(!path||!*path)return FALSE;if(!wcsncmp(path,L"\\\\?\\",4))path+=4;for(DWORD j=0;j<tool_journal.count;j++){wchar_t dst[TS_PATH];if(!ts_join(dst,tool_dest,tool_journal.item[j].name)||ts_prefix(path,dst))return TRUE;}return FALSE;}
/* Do not swap a folder containing any running process, including the game.
   A separately configured game directory is untouched even if under Apps. */
static BOOL tool_targets_quiet(void){if(tool_hits(cfg.path[2])||(profile_valid(2)&&tool_hits(profile[2].image)))return FALSE;
 HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(snap==INVALID_HANDLE_VALUE)return FALSE;PROCESSENTRY32W pe={0};pe.dwSize=sizeof(pe);BOOL have=Process32FirstW(snap,&pe),ok=have;
 while(have){if(pe.th32ProcessID){HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pe.th32ProcessID);if(h){wchar_t path[TS_PATH];if(query_image(h,path)){wchar_t resolved[TS_PATH];if(tool_hits(path)||(final_path(path,resolved,TS_PATH)&&tool_hits(resolved)))ok=FALSE;}else if(app_game_force_image(pe.szExeFile))ok=FALSE;CloseHandle(h);}else{if(app_game_force_image(pe.szExeFile))ok=FALSE;for(int j=0;j<3;j++)if(*cfg.path[j]&&!_wcsicmp(pe.szExeFile,image_base(cfg.path[j]))&&tool_hits(cfg.path[j]))ok=FALSE;}}
  if(!ok)break;have=Process32NextW(snap,&pe);}
 if(ok&&GetLastError()!=ERROR_NO_MORE_FILES)ok=FALSE;CloseHandle(snap);return ok;}
static BOOL tool_plan(void){wchar_t pat[TS_PATH],dst[TS_PATH],in[TS_PATH],bak[TS_PATH];if(!ts_join(pat,tool_incoming,L"*"))return FALSE;WIN32_FIND_DATAW f;HANDLE find=FindFirstFileW(pat,&f);if(find==INVALID_HANDLE_VALUE)return FALSE;BOOL ok=TRUE;tool_journal.count=0;
 do{if(!wcscmp(f.cFileName,L".")||!wcscmp(f.cFileName,L".."))continue;if(tool_journal.count>=TOOL_TOP_LIMIT||!tool_component(f.cFileName,wcslen(f.cFileName))||(f.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)){ok=FALSE;break;}ToolItem *i=&tool_journal.item[tool_journal.count++];ZeroMemory(i,sizeof(*i));i->dir=!!(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY);int had;
  if(wcscpy_s(i->name,TOOL_TOP_NAME,f.cFileName)||!tool_item_paths(i,dst,in,bak)||!ts_item_state(dst,i->dir,&had)){ok=FALSE;break;}i->had=(DWORD)had;
 }while(FindNextFileW(find,&f));if(ok&&GetLastError()!=ERROR_NO_MORE_FILES)ok=FALSE;FindClose(find);if(!ok||!tool_journal.count||tool_hits(cfg.path[2]))return FALSE;
 uint64_t total=0;unsigned count=0;for(DWORD j=0;j<tool_journal.count;j++){ToolItem *i=&tool_journal.item[j];if(!tool_item_paths(i,dst,in,bak)||!ts_missing(bak))return FALSE;if(i->had){if(package_check(dst,FALSE,TRUE)!=ERROR_SUCCESS)return FALSE;if(i->dir&&!tool_copy_missing(dst,in,0,&total,&count,stop_event,tool_secure_dir))return FALSE;}}
 return package_check(tool_incoming,TRUE,TRUE)==ERROR_SUCCESS;}
static BOOL tool_manifest_path(const wchar_t *path){
 if(!path||!*path)return TRUE;
 if(!wcsncmp(path,L"\\\\?\\",4))path+=4;
 size_t n=wcslen(tool_dest);
 if(!ts_prefix(path,tool_dest)||path[n]!=L'\\')return FALSE;
 return tool_manifest_has_file(&tool_manifest,path+n+1);
}
/* The configured launcher must be present in the authenticated source.
   A learned runtime image may change across versions; allow that only inside
   the same protected, selected package. External/manual identities are not
   silently forgotten (they may still be running outside the update root). */
static BOOL tool_identity_boundary(int j){
 if(!*cfg.path[j])return TRUE;
 wchar_t normalized[PATH_LEN],pkg[PATH_LEN];
 if(!app_location(cfg.path[j],normalized,pkg)||!tool_path_in(normalized,tool_dest))return FALSE;
 if(profile_valid(j)&&*profile[j].image){
  if(!tool_path_in(profile[j].image,pkg))return FALSE;
  if(!tool_path_in(profile[j].image,tool_dest))return FALSE;
 }
 return TRUE;
}
static BOOL tool_launch_paths_verified(void){
 for(int j=0;j<2;j++){
  if(!tool_scope_has(tool_journal.scope,j))continue;
  if(!tool_manifest_path(cfg.path[j])||!tool_identity_boundary(j)){wcsncpy_s(tool_bad,TOOL_REL,cfg.path[j],_TRUNCATE);return FALSE;}
 }return TRUE;
}
/* DONE is durable before this runs. On interrupted DONE recovery, refresh
   again but keep AUTO off as before. Never refresh on a rolled-back update. */
static BOOL tool_refresh_profiles(void){
 for(int j=0;j<2;j++)if(tool_scope_has(tool_journal.scope,j)&&*cfg.path[j]){
  if(!tool_identity_boundary(j)||!approved(cfg.path[j]))return FALSE;
 }
 for(int j=0;j<2;j++)if(tool_scope_has(tool_journal.scope,j)&&!profile_after_tool_update(j))return FALSE;
 return tool_flush();
}
#include "tool_sync_all_copy.h"
#include "tool_sync_lifecycle.h"
static void tool_result_ready(void){last_ack=tool_id;last_result=(tool_result==TOOL_OK||tool_result==TOOL_ALL_DONE)?ACK_OK:ACK_FAIL;sync_buttons();InterlockedExchange(&tool_phase,TP_RESULT);}
static void tool_tick(void){LONG phase=tool_get_phase();if(phase==TP_PREP){BOOL ok=FALSE;if(InterlockedCompareExchange(&game_hold,0,0)){tool_prepare_error=L"UPDATE GAME: đang giữ dừng; cần lệnh bắt đầu từ Master trước UPDATE TOOL.";tool_prepare_code=TOOL_ERR_PERMISSION;}else ok=tool_prepare();if(ok){tool_result=TOOL_OK;InterlockedExchange(&tool_phase,TP_READY);}else{if(tool_journal.state==TJ_COPY)tool_result=tool_finish_all(FALSE);else if(tool_journal.state)tool_result=tool_finish(FALSE);else tool_result=TOOL_FAIL;if(tool_result!=TOOL_RECOVERY&&tool_prepare_error){note(tool_prepare_error);tool_result=tool_prepare_code;}tool_result_ready();}}
 else if(phase==TP_FINISH){if(tool_journal.state==TJ_COPY){tool_result=tool_finish_all(tool_received);tool_result_ready();}else if(tool_received&&tool_apply()){note(L"TOOL MIR: đang kiểm tra SHA-256 tại thư mục đích; AUTO tool đang cập nhật vẫn tắt.");InterlockedExchange(&tool_phase,TP_VERIFY);}else{tool_result=tool_finish(FALSE);tool_result_ready();}}
 else if(phase==TP_COMMIT){tool_result=tool_finish(tool_received);tool_result_ready();}}
static BOOL tool_wait_phase(LONG target,DWORD ms){(void)ms;while(WaitForSingleObject(stop_event,0)==WAIT_TIMEOUT){LONG p=tool_get_phase();if(p==target||p==TP_RESULT)return TRUE;Sleep(100);}return FALSE;}
static void tool_agent_transfer(SOCKET sock,const Config *c,const Reply *r,DWORD gen){ToolWire w;if(!tool_wire_open(&w,sock,stop_event,c->key,r,FALSE))return;if(tool_get_phase()!=TP_IDLE||InterlockedCompareExchange(&game_hold,0,0)){tool_code(&w,TF_READY,TOOL_FAIL);goto done;}
 DWORD scope;if(!tool_read_code(&w,TF_SCOPE,&scope,30000)||!tool_scope_valid(scope)){tool_code(&w,TF_READY,TOOL_ERR_SCOPE);goto done;}
 tool_scope=scope;tool_all_ok=tool_all_skipped=0;tool_all_stopped=FALSE;tool_generation=gen;tool_id=r->id;tool_received=FALSE;tool_result=TOOL_FAIL;tool_failure_code=TOOL_ERR_RECEIVE;tool_bad[0]=0;InterlockedExchange(&tool_phase,TP_PREP);
 if(!tool_wait_phase(TP_READY,300000))goto done;
 if(tool_get_phase()==TP_RESULT){tool_code(&w,TF_READY,tool_result);InterlockedExchange(&tool_phase,TP_IDLE);goto done;}
 BOOL ready=tool_code(&w,TF_READY,TOOL_OK);if(ready&&tool_manifest_init(&tool_manifest)&&tool_receive_tree(&w,tool_incoming,tool_secure_dir,&tool_failure_code,&tool_manifest)){
  if(scope==TOOL_SCOPE_ALL){
   tool_failure_code=TOOL_ERR_VERIFY;tool_received=tool_manifest_verify(&tool_manifest,tool_incoming,stop_event,tool_bad);
   if(tool_received){tool_failure_code=TOOL_ERR_RECEIVE;tool_received=tool_copy_all(&tool_manifest,tool_incoming,tool_dest,stop_event,&tool_all_ok,&tool_all_skipped);}
  }else{
   tool_failure_code=TOOL_ERR_PLAN;tool_received=tool_manifest.files>0&&tool_plan();
   if(tool_received){tool_failure_code=TOOL_ERR_VERIFY;tool_received=tool_manifest_verify(&tool_manifest,tool_incoming,stop_event,tool_bad);}
  }
 }
 InterlockedExchange(&tool_phase,TP_FINISH);if(!tool_wait_phase(TP_VERIFY,300000))goto done;
 if(tool_get_phase()==TP_VERIFY){tool_failure_code=TOOL_ERR_VERIFY;tool_received=tool_manifest_verify(&tool_manifest,tool_dest,stop_event,tool_bad);InterlockedExchange(&tool_phase,TP_COMMIT);if(!tool_wait_phase(TP_RESULT,300000))goto done;}
 tool_code(&w,ready?TF_RESULT:TF_READY,tool_result);tool_manifest_free(&tool_manifest);InterlockedExchange(&tool_phase,TP_IDLE);
 done:tool_wire_close(&w);}
#endif
