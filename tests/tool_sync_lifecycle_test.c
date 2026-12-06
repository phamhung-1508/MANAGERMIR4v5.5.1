/* Exercises actual Agent lifecycle with mock I/O. No configured EXE paths
   exist in this model: preparation, commit and recovery must not need them. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#define swprintf_s swprintf
#include "tool_sync_policy.h"
#define TRUE 1
#define FALSE 0
#define TJ_PREP 1u
#define TJ_SWAP 2u
#define TJ_DONE 3u
#define TJ_COPY 4u
#define TS_PATH 1024
#define ZeroMemory(p,n) memset(p,0,n)
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
typedef int BOOL;
typedef uint32_t DWORD;
typedef struct {DWORD had,dir;wchar_t name[TOOL_TOP_NAME];} ToolItem;
typedef struct {DWORD state,old_auto[2],count;ToolItem item[TOOL_TOP_LIMIT];DWORD scope;} ToolJournal;
static ToolJournal tool_journal;
static struct {DWORD automatic[2];BOOL linked;} cfg;
static DWORD tool_generation,generation,tool_scope;
static unsigned busy_mask,stopped_mask;static BOOL scope_ok;
static uint64_t tool_id,last_ack,last_launch[2];
static unsigned absence_streak[2];
static BOOL tool_opt,tool_blocked,power_pending,close_pending,choosing;
static const wchar_t *tool_prepare_error;
static DWORD tool_prepare_code,tool_failure_code;
static wchar_t tool_stage[]=L"stage",tool_incoming[]=L"incoming",tool_backup[]=L"backup";
static BOOL paths_ok,stage_missing,archive_ok,stage_acl_ok,journal_safe,cleanup_ok,quiet_ok,target_ok,swap_ok,restore_ok,dirs_ok,flush_ok;
static wchar_t tool_bad[TOOL_REL];
static BOOL launch_ok,verify_ok,tool_all_stopped;
static unsigned tool_all_ok,tool_all_skipped;
static BOOL tool_launch_paths_verified(void){return launch_ok;}
static unsigned refreshed_mask;static BOOL refresh_ok;
static BOOL tool_refresh_profiles(void){if(!refresh_ok)return FALSE;for(int j=0;j<2;j++)if(tool_scope_has(tool_journal.scope,j))refreshed_mask|=1u<<j;return TRUE;}
static int pause_count,swap_count,recover_count,crash_count,archive_count;
static BOOL tool_paths(void){return paths_ok;}
static BOOL ts_missing(const wchar_t *path){(void)path;return stage_missing;}
static BOOL ts_valid_dir(const wchar_t *path){(void)path;return !stage_missing;}
static BOOL protected_acl(wchar_t *path){(void)path;return stage_acl_ok;}
static BOOL tool_retired_journal_safe(void){return journal_safe;}
static BOOL ts_archive_stage(const wchar_t *path,wchar_t *archived){(void)path;(void)archived;if(!archive_ok)return FALSE;archive_count++;stage_missing=TRUE;return TRUE;}
static BOOL tool_journal_save(DWORD state){if(!flush_ok)return FALSE;tool_journal.state=state;return TRUE;}
static BOOL tool_auto(DWORD a,DWORD b){cfg.automatic[0]=a;cfg.automatic[1]=b;if(!a&&!b)pause_count++;return TRUE;}
static BOOL tool_choose_dest(void){tool_journal.scope=tool_scope;return scope_ok&&tool_scope_valid(tool_scope);}
static BOOL tool_pause_selected(void){return tool_auto(tool_scope_auto(tool_journal.scope,0,0,cfg.automatic[0]),tool_scope_auto(tool_journal.scope,1,0,cfg.automatic[1]));}
static BOOL tool_quiet(BOOL close){for(int j=0;j<2;j++)if(tool_scope_has(tool_journal.scope,j)){if(cfg.automatic[j])return FALSE;if(busy_mask&(1u<<j)){if(!close||!quiet_ok)return FALSE;busy_mask&=~(1u<<j);stopped_mask|=1u<<j;}}return quiet_ok;}
static BOOL tool_stop_all_best_effort(void){return tool_quiet(TRUE);}
static BOOL tool_secure_dir(const wchar_t *p){if(dirs_ok&&p==tool_stage)stage_missing=FALSE;return dirs_ok;}
static void sync_buttons(void){}
static void note(const wchar_t *p){(void)p;}
static BOOL tool_journal_valid(void){return tool_journal.state>=TJ_PREP&&tool_journal.state<=TJ_COPY&&paths_ok;}
static BOOL tool_restore_dirs(void){recover_count++;return restore_ok;}
static BOOL tool_remove_tree(const wchar_t *p,unsigned n){(void)p;(void)n;if(cleanup_ok)stage_missing=TRUE;return cleanup_ok;}
static BOOL tool_targets_quiet(void){return target_ok;}
static BOOL tool_item_paths(const ToolItem *i,wchar_t *d,wchar_t *n,wchar_t *b){(void)i;*d=*n=*b=0;return TRUE;}
static BOOL ts_swap_item(const wchar_t *d,const wchar_t *i,const wchar_t *b,BOOL dir,int had){(void)d;(void)i;(void)b;(void)dir;(void)had;swap_count++;return swap_ok;}
static void crash_resume(void){crash_count++;}
static void InterlockedExchange(BOOL *p,BOOL n){*p=n;}
#include "tool_sync_lifecycle.h"
static DWORD finish_test(BOOL received){if(tool_journal.state==TJ_COPY)return tool_finish_all(received);if(received&&tool_apply()){if(!verify_ok){tool_failure_code=TOOL_ERR_VERIFY;return tool_finish(FALSE);}return tool_finish(TRUE);}return tool_finish(FALSE);}
static void reset(void){refreshed_mask=0;refresh_ok=TRUE;memset(&tool_journal,0,sizeof(tool_journal));cfg.automatic[0]=1;cfg.automatic[1]=0;cfg.linked=1;tool_generation=generation=1;tool_id=1;last_ack=0;tool_opt=1;tool_blocked=power_pending=close_pending=choosing=0;launch_ok=verify_ok=paths_ok=stage_missing=archive_ok=stage_acl_ok=journal_safe=cleanup_ok=quiet_ok=target_ok=swap_ok=restore_ok=dirs_ok=flush_ok=1;pause_count=swap_count=recover_count=crash_count=archive_count=0;tool_prepare_code=0;tool_failure_code=TOOL_ERR_RECEIVE;tool_all_ok=tool_all_skipped=0;tool_all_stopped=FALSE;tool_scope=TOOL_SCOPE_ALL;busy_mask=stopped_mask=0;scope_ok=1;}
int main(void){
 reset();CHECK(tool_prepare());CHECK(tool_journal.state==TJ_COPY&&!cfg.automatic[0]&&!cfg.automatic[1]);tool_all_ok=3;CHECK(finish_test(TRUE)==TOOL_ALL_DONE);CHECK(swap_count==0&&recover_count==1&&crash_count==0&&!cfg.automatic[0]&&!cfg.automatic[1]&&!tool_journal.state&&refreshed_mask==0);
 reset();tool_opt=0;CHECK(!tool_prepare()&&pause_count==0&&tool_prepare_error);
 reset();paths_ok=0;CHECK(!tool_prepare()&&pause_count==0);
 reset();stage_missing=0;CHECK(tool_prepare()&&archive_count==1&&tool_journal.state==TJ_COPY);
 reset();stage_missing=0;archive_ok=0;CHECK(!tool_prepare()&&pause_count==0&&tool_prepare_code==TOOL_ERR_STALE&&archive_count==0);
 reset();CHECK(tool_prepare());cleanup_ok=0;CHECK(finish_test(TRUE)==TOOL_ALL_DONE&&archive_count==1&&stage_missing);CHECK(tool_prepare());
 reset();CHECK(tool_prepare());cleanup_ok=archive_ok=0;CHECK(finish_test(TRUE)==TOOL_ALL_DONE&&!stage_missing);CHECK(!tool_prepare()&&tool_prepare_code==TOOL_ERR_STALE);archive_ok=1;CHECK(tool_prepare()&&archive_count==1);
 reset();tool_journal.state=TJ_SWAP;stage_missing=0;CHECK(!tool_prepare()&&archive_count==0);
 reset();stage_missing=0;stage_acl_ok=0;CHECK(!tool_prepare()&&archive_count==0&&pause_count==0);
 reset();stage_missing=0;journal_safe=0;CHECK(!tool_prepare()&&archive_count==0&&pause_count==0);
 reset();quiet_ok=0;CHECK(tool_prepare()&&!tool_all_stopped);tool_all_ok=4;tool_all_skipped=1;CHECK(finish_test(TRUE)==TOOL_ALL_PARTIAL&&!cfg.automatic[0]&&!cfg.automatic[1]&&!swap_count);
 reset();dirs_ok=0;CHECK(!tool_prepare());CHECK(finish_test(FALSE)==TOOL_ERR_RECEIVE&&!cfg.automatic[0]&&!cfg.automatic[1]);
 reset();CHECK(tool_prepare());tool_journal.state=TJ_PREP;tool_journal.count=2;target_ok=0;CHECK(finish_test(TRUE)==TOOL_ERR_PROCESS&&swap_count==0&&!cfg.automatic[0]&&!cfg.automatic[1]);
 reset();CHECK(tool_prepare());tool_journal.state=TJ_PREP;tool_journal.count=2;swap_ok=0;CHECK(finish_test(TRUE)==TOOL_ERR_SWAP&&swap_count==1&&!cfg.automatic[0]&&!cfg.automatic[1]);
 reset();CHECK(tool_prepare());tool_journal.state=TJ_PREP;tool_journal.count=2;swap_ok=restore_ok=0;CHECK(finish_test(TRUE)==TOOL_RECOVERY&&tool_blocked&&!cfg.automatic[0]&&!cfg.automatic[1]);
 reset();CHECK(tool_prepare());CHECK(finish_test(FALSE)==TOOL_ERR_RECEIVE&&swap_count==0&&!cfg.automatic[0]&&!cfg.automatic[1]);
 reset();tool_journal.state=TJ_DONE;tool_journal.count=1;CHECK(tool_recover(FALSE)&&!cfg.automatic[0]&&!cfg.automatic[1]);
 reset();tool_journal.state=TJ_SWAP;tool_journal.count=1;tool_journal.old_auto[0]=0;tool_journal.old_auto[1]=1;CHECK(tool_recover(FALSE)&&!cfg.automatic[0]&&!cfg.automatic[1]);
 reset();CHECK(tool_prepare());tool_journal.state=TJ_PREP;tool_journal.count=2;launch_ok=0;CHECK(finish_test(TRUE)==TOOL_ERR_LAUNCH_PATH&&swap_count==0&&!cfg.automatic[0]&&!cfg.automatic[1]);
 reset();CHECK(tool_prepare());tool_journal.state=TJ_PREP;tool_journal.count=2;verify_ok=0;CHECK(finish_test(TRUE)==TOOL_ERR_VERIFY&&swap_count==2&&recover_count==1&&!crash_count&&!cfg.automatic[0]&&!cfg.automatic[1]);
 reset();CHECK(tool_prepare());tool_journal.state=TJ_PREP;tool_journal.count=2;CHECK(tool_apply()&&tool_journal.state==TJ_SWAP&&!cfg.automatic[0]&&!cfg.automatic[1]);CHECK(tool_finish(TRUE)==TOOL_OK&&cfg.automatic[0]&&cfg.automatic[1]);
 reset();CHECK(tool_prepare());tool_journal.state=TJ_PREP;CHECK(tool_finish(TRUE)==TOOL_ERR_VERIFY&&!cfg.automatic[0]&&!cfg.automatic[1]);
 /* Actual lifecycle: unrelated running/locked tool remains untouched, including on rollback. */
 for(unsigned scope=1;scope<=2;scope++)for(unsigned other_auto=0;other_auto<=1;other_auto++){
  int j=(int)scope-1,other=1-j;
  reset();tool_scope=scope;cfg.automatic[j]=1;cfg.automatic[other]=other_auto;busy_mask=3;
  CHECK(tool_prepare()&&tool_journal.scope==scope&&!cfg.automatic[j]&&cfg.automatic[other]==other_auto);
  CHECK(busy_mask==(1u<<other)&&stopped_mask==(1u<<j));tool_journal.count=2;
  CHECK(finish_test(TRUE)==TOOL_OK&&cfg.automatic[j]&&cfg.automatic[other]==other_auto&&busy_mask==(1u<<other));
  CHECK(crash_count==(j==1)&&refreshed_mask==(1u<<j));
  reset();tool_scope=scope;cfg.automatic[j]=1;cfg.automatic[other]=other_auto;busy_mask=3;CHECK(tool_prepare());tool_journal.state=TJ_PREP;tool_journal.count=2;verify_ok=0;
  CHECK(finish_test(TRUE)==TOOL_ERR_VERIFY&&!cfg.automatic[j]&&cfg.automatic[other]==other_auto&&busy_mask==(1u<<other)&&!refreshed_mask);
  reset();tool_scope=scope;cfg.automatic[j]=1;cfg.automatic[other]=other_auto;CHECK(tool_prepare());tool_journal.state=TJ_PREP;tool_journal.count=2;CHECK(tool_apply());
  CHECK(tool_recover(FALSE)&&!cfg.automatic[j]&&cfg.automatic[other]==other_auto);
 }
 reset();tool_scope=TOOL_SCOPE_TINKER;scope_ok=0;CHECK(!tool_prepare()&&tool_prepare_code==TOOL_ERR_SCOPE&&!tool_journal.state&&cfg.automatic[0]);
 reset();CHECK(tool_prepare());tool_journal.state=TJ_PREP;tool_journal.count=2;refresh_ok=0;CHECK(finish_test(TRUE)==TOOL_RECOVERY&&tool_journal.state==TJ_DONE&&!cfg.automatic[0]&&!cfg.automatic[1]&&tool_blocked);
 reset();tool_journal.state=TJ_DONE;tool_journal.scope=TOOL_SCOPE_TINKER;tool_journal.count=1;CHECK(tool_recover(FALSE)&&refreshed_mask==2&&!cfg.automatic[1]);
 reset();busy_mask=3;CHECK(tool_prepare()&&stopped_mask==3&&!busy_mask);tool_all_ok=2;tool_all_skipped=1;CHECK(finish_test(TRUE)==TOOL_ALL_PARTIAL&&!cfg.automatic[0]&&!cfg.automatic[1]&&!swap_count&&!refreshed_mask);
 reset();CHECK(tool_prepare());CHECK(tool_recover(FALSE)&&!cfg.automatic[0]&&!cfg.automatic[1]&&!swap_count&&!refreshed_mask);
 puts("PASS full-copy hold, skip, independent scoped lifecycle, scoped XT/TINKER, other AUTO unchanged, other busy process ignored, reboot rollback, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback");return 0;
}
