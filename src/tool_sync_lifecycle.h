#ifndef PH_TOOL_SYNC_LIFECYCLE_H
#define PH_TOOL_SYNC_LIFECYCLE_H
/* Actual Agent lifecycle, also compiled against mocks in the portable test.
   Full Apps transfer supports unconfigured tools; scoped transfer requires a separate configured package. */
/* Shared with the regression test: never archive active/untrusted staging.
   Retire only after the persisted journal is known clear (or no backup). */
static BOOL tool_stage_ready(void){
 if(tool_journal.state)return FALSE;
 if(ts_missing(tool_stage))return TRUE;
 if(!ts_valid_dir(tool_stage)||!protected_acl(tool_stage)||!tool_retired_journal_safe())return FALSE;
 wchar_t archived[TS_PATH];if(!ts_archive_stage(tool_stage,archived))return FALSE;
 note(L"TOOL MIR: đã lưu thư mục tạm cũ thành ToolSync47-saved-...; tiếp tục đồng bộ.");return TRUE;
}
static BOOL tool_recover(BOOL allow_resume){if(!tool_journal_valid()||!tool_pause_selected()||!tool_restore_dirs())return FALSE;
 if(tool_journal.state==TJ_DONE&&!tool_refresh_profiles())return FALSE;
 DWORD a=tool_scope_auto(tool_journal.scope,0,allow_resume&&tool_journal.state==TJ_DONE,cfg.automatic[0]),b=tool_scope_auto(tool_journal.scope,1,allow_resume&&tool_journal.state==TJ_DONE,cfg.automatic[1]); /* V4.6: failed/interrupted update stays stopped. */
 if(!tool_auto(a,b))return FALSE;
 if(!tool_journal_save(0)){tool_pause_selected();return FALSE;}
 if(!tool_remove_tree(tool_stage,0)&&!tool_stage_ready())note(L"TOOL MIR: còn bản sao ToolSync47; lần sau sẽ thử lưu riêng, không xóa dữ liệu.");
 return TRUE;}
static BOOL tool_prepare(void){
 tool_prepare_code=TOOL_ERR_PERMISSION;tool_prepare_error=L"TOOL MIR: chưa cấp quyền, đang bận hoặc liên kết không còn hợp lệ.";
 if(!tool_opt||tool_blocked||tool_generation!=generation||!cfg.linked||power_pending||close_pending||choosing||tool_id==last_ack)return FALSE;
 tool_prepare_code=TOOL_ERR_PATH;tool_prepare_error=L"TOOL MIR: thư mục Apps không hợp lệ hoặc chưa được bảo vệ.";
 if(!tool_paths())return FALSE;
 tool_prepare_code=TOOL_ERR_STALE;tool_prepare_error=L"TOOL MIR: chưa thể lưu riêng ToolSync47 cũ; giữ nguyên bản sao, kiểm tra nhật ký/quyền/file đang mở.";
 if(!tool_stage_ready())return FALSE;
 ZeroMemory(&tool_journal,sizeof(tool_journal));for(int j=0;j<2;j++)tool_journal.old_auto[j]=cfg.automatic[j];
 tool_prepare_code=TOOL_ERR_SCOPE;tool_prepare_error=L"TOOL MIR: thư mục tool chưa cấu hình, nằm ở gốc Apps hoặc dùng chung với tool/game khác.";
 if(!tool_choose_dest())return FALSE;
 tool_prepare_code=TOOL_ERR_JOURNAL;tool_prepare_error=L"TOOL MIR: không lưu được nhật ký hoặc trạng thái tạm dừng.";
 if(!tool_journal_save(TJ_PREP)||!tool_pause_selected())return FALSE;
 tool_prepare_code=TOOL_ERR_PROCESS;tool_prepare_error=L"TOOL MIR: chưa dừng được tiến trình tool an toàn; không tắt Mir4G.";
 if(tool_scope==TOOL_SCOPE_ALL){
  tool_all_stopped=tool_stop_all_best_effort(); /* attempt both even if one refuses */
  if(!tool_journal_save(TJ_COPY)){tool_prepare_code=TOOL_ERR_JOURNAL;tool_prepare_error=L"APPS: không lưu được trạng thái sao chép.";return FALSE;}
 }else if(!tool_quiet(TRUE))return FALSE;
 tool_prepare_code=TOOL_ERR_STAGE;tool_prepare_error=L"TOOL MIR: không tạo được thư mục nhận file hoặc sao lưu.";
 if(!tool_secure_dir(tool_stage)||!tool_secure_dir(tool_incoming)||!tool_secure_dir(tool_backup))return FALSE;
 tool_prepare_code=TOOL_OK;tool_prepare_error=NULL;
 sync_buttons();note(tool_scope==TOOL_SCOPE_ALL?(tool_all_stopped?L"APPS: XT/TINKER đã dừng; đang nhận file, chờ lệnh Master sau cập nhật.":L"APPS: đã tắt AUTO cả hai; có tiến trình chưa dừng được, vẫn chép file có thể ghi."):L"TOOL MIR: đã tạm dừng tool được chọn, đang nhận file. Không tắt Mir4G.");return TRUE;}
/* The durable TJ_COPY marker prevents AUTO resume after a crash. No backups
   and no rollback for this mode; already applied files remain applied. */
static DWORD tool_finish_all(BOOL received){
 if(!tool_recover(FALSE)){InterlockedExchange(&tool_blocked,1);tool_auto(0,0);note(L"APPS: lỗi lưu/thu dọn giao dịch; giữ AUTO tắt, không rollback.");return TOOL_RECOVERY;}
 wchar_t detail[320];swprintf_s(detail,320,L"APPS: %u mục đã chép/xác minh, %u mục bỏ qua/chưa xác minh%ls. AUTO XT/TINKER OFF; chờ Master.",tool_all_ok,tool_all_skipped,tool_all_stopped?L"":L"; còn tiến trình chưa dừng");note(detail);
 if(!received){note(L"APPS: chưa hoàn tất nhận/xác minh hoặc sao chép; AUTO cả hai OFF, không rollback; chờ Master.");return tool_failure_code?tool_failure_code:TOOL_FAIL;}
 return tool_all_skipped||!tool_all_stopped?TOOL_ALL_PARTIAL:TOOL_ALL_DONE;
}
/* UI thread performs transactional renames only. Worker verifies actual Apps
   after the swap, while TJ_SWAP is still recoverable and AUTO is suspended. */
static BOOL tool_apply(void){
 if(tool_journal.state!=TJ_PREP||!tool_journal.count){tool_failure_code=TOOL_ERR_PLAN;return FALSE;}
 tool_failure_code=TOOL_ERR_LAUNCH_PATH;if(!tool_launch_paths_verified())return FALSE;
 tool_failure_code=TOOL_ERR_PROCESS;if(!tool_quiet(FALSE)||!tool_targets_quiet())return FALSE;
 tool_failure_code=TOOL_ERR_JOURNAL;if(!tool_journal_save(TJ_SWAP))return FALSE;
 tool_failure_code=TOOL_ERR_SWAP;
 for(DWORD j=0;j<tool_journal.count;j++){ToolItem *i=&tool_journal.item[j];wchar_t dst[TS_PATH],in[TS_PATH],bak[TS_PATH];if(!tool_item_paths(i,dst,in,bak)||!ts_swap_item(dst,in,bak,i->dir,(int)i->had))return FALSE;}
 return TRUE;
}
static DWORD tool_finish(BOOL verified){if(!tool_journal.state)return TOOL_FAIL;
 BOOL ok=FALSE;
 if(verified&&tool_journal.state==TJ_SWAP){
  tool_failure_code=TOOL_ERR_PROCESS;
  if(tool_quiet(FALSE)&&tool_targets_quiet()){
   tool_failure_code=TOOL_ERR_JOURNAL;ok=tool_journal_save(TJ_DONE);
  }
 }else if(verified)tool_failure_code=TOOL_ERR_VERIFY;
 BOOL committed=tool_journal.state==TJ_DONE&&ok;
 if(tool_journal.state==TJ_DONE&&!committed){InterlockedExchange(&tool_blocked,1);tool_auto(0,0);note(L"TOOL MIR: không lưu được trạng thái hoàn tất, giữ bản sao ToolSync47.");return TOOL_RECOVERY;}
 if(!tool_recover(committed)){InterlockedExchange(&tool_blocked,1);tool_auto(0,0);note(L"TOOL MIR: lỗi phục hồi/lưu nhận diện, giữ XT/TINKER dừng. Kiểm tra ToolSync47; không xóa bản sao.");return TOOL_RECOVERY;}
 if(committed){for(int j=0;j<2;j++)if(tool_scope_has(tool_journal.scope,j)){last_launch[j]=0;absence_streak[j]=0;}if(tool_scope_has(tool_journal.scope,1))crash_resume();note(L"TOOL MIR: SHA-256 toàn bộ file nguồn đã khớp tại đích; Đã làm mới nhận diện; AUTO tool được chọn đã bật. Chọn EXE nếu chưa cấu hình.");return TOOL_OK;}
 if(tool_failure_code==TOOL_ERR_LAUNCH_PATH){wchar_t detail[320];swprintf_s(detail,320,L"TOOL MIR: nguồn thiếu EXE hoặc hồ sơ ngoài gói: %.200ls. AUTO tool được chọn tắt.",tool_bad);note(detail);}
 else if(tool_failure_code==TOOL_ERR_VERIFY){wchar_t detail[320];swprintf_s(detail,320,L"TOOL MIR: SHA-256 sai/không đọc được: %.200ls. Đã giữ/khôi phục bản cũ; AUTO tool được chọn tắt.",tool_bad);note(detail);}
 else note(tool_failure_code==TOOL_ERR_SOURCE?L"TOOL MIR: Master báo lỗi nguồn; AUTO tool được chọn tắt.":tool_failure_code==TOOL_ERR_RECEIVE?L"TOOL MIR: lỗi nhận file/mạng; AUTO tool được chọn tắt.":tool_failure_code==TOOL_ERR_PLAN?L"TOOL MIR: xung đột tên, quyền hoặc dữ liệu đích; AUTO tool được chọn tắt.":tool_failure_code==TOOL_ERR_PROCESS?L"TOOL MIR: tiến trình còn sử dụng thư mục đích; AUTO tool được chọn tắt.":tool_failure_code==TOOL_ERR_JOURNAL?L"TOOL MIR: lỗi ghi nhật ký; AUTO tool được chọn tắt.":tool_failure_code==TOOL_ERR_SWAP?L"TOOL MIR: lỗi thay thế; đã phục hồi bản cũ; AUTO tool được chọn tắt.":L"TOOL MIR: không hoàn tất; đã giữ/khôi phục bản cũ; AUTO tool được chọn tắt.");return tool_failure_code?tool_failure_code:TOOL_FAIL;}
#endif
