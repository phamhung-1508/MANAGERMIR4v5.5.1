#ifndef PH_GAME_UPDATE_AGENT_H
#define PH_GAME_UPDATE_AGENT_H
/* UI-thread-owned lifecycle. Only atomic status is read by the network thread. */
#define ID_GAME_LAUNCHER 154
/* WM_COMMAND uses the same ID space for menus and child controls. */
#if ID_GAME_LAUNCHER == TOOL_OPT_ID || ID_GAME_LAUNCHER == ID_LINK || ID_GAME_LAUNCHER == ID_AUTORUN || ID_GAME_LAUNCHER == ID_UNLINK || ID_GAME_LAUNCHER == ID_VPN_RECOVERY || ID_GAME_LAUNCHER == ID_VPN_CHECK || ID_GAME_LAUNCHER == ID_CPU_MENU || (ID_GAME_LAUNCHER >= ID_BROWSE && ID_GAME_LAUNCHER < ID_BROWSE+3) || (ID_GAME_LAUNCHER >= ID_STOP && ID_GAME_LAUNCHER < ID_STOP+3) || (ID_GAME_LAUNCHER >= ID_START && ID_GAME_LAUNCHER < ID_START+3) || (ID_GAME_LAUNCHER >= ID_RECOGNIZE && ID_GAME_LAUNCHER < ID_RECOGNIZE+3)
#error ID_GAME_LAUNCHER collides with another Agent command ID
#endif
static HWND game_label,game_path_edit,game_browse;
static wchar_t game_launcher[PATH_LEN];
#include "game_update_ipc.h"
static HANDLE game_helper,game_mapping;
static GuIpc *game_ipc;
static BOOL game_stop_requested,game_cleanup,game_watchdog;
static DWORD game_started_at,game_stop_at;
static void gu_drop_ipc(void){if(game_ipc)UnmapViewOfFile(game_ipc);if(game_mapping)CloseHandle(game_mapping);game_ipc=NULL;game_mapping=NULL;}
static DWORD gu_read(volatile LONG *v){return (DWORD)InterlockedCompareExchange(v,0,0);}
static volatile LONG game_state;
static DWORD gu_status(void){return (DWORD)InterlockedCompareExchange(&game_state,0,0);}
static BOOL gu_held(void){return InterlockedCompareExchange(&game_hold,0,0)!=0;}
static void gu_set(DWORD state,const wchar_t *text){InterlockedExchange(&game_state,(LONG)state);if(text)note(text);}
static BOOL gu_save_hold(DWORD value){if(!save_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"GameHold45",(BYTE*)&value,sizeof(value)))return FALSE;InterlockedExchange(&game_hold,(LONG)value);return tool_flush();}
static BOOL gu_pause(void){Config n=cfg;n.automatic[0]=n.automatic[1]=0;BOOL a=set_game_auto(0),b=publish_config(&n);return a&&b&&tool_flush();}
static BOOL gu_path_selected(const wchar_t *path){return path[0]&&path[1]==L':'&&path[2]==L'\\'&&!_wcsicmp(image_base(path),L"Mir4Launcher.exe");}
static BOOL gu_valid(const wchar_t *path){DWORD a=GetFileAttributesW(path);return gu_path_selected(path)&&a!=INVALID_FILE_ATTRIBUTES&&!(a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));}
static BOOL gu_helper_path(wchar_t out[PATH_LEN]){DWORD n=GetModuleFileNameW(NULL,out,PATH_LEN);if(!n||n>=PATH_LEN)return FALSE;wchar_t *p=wcsrchr(out,L'\\');if(!p)return FALSE;*p=0;if(!protected_acl(out))return FALSE;*p=L'\\';if(wcscpy_s(p+1,PATH_LEN-(size_t)(p+1-out),L"PhamHung-GameUpdate.exe"))return FALSE;DWORD a=GetFileAttributesW(out);return a!=INVALID_FILE_ATTRIBUTES&&!(a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))&&protected_acl(out);}
static BOOL gu_other_helper(void){HANDLE m=OpenMutexW(SYNCHRONIZE|MUTEX_MODIFY_STATE,FALSE,L"Local\\PhamHungGameUpdate45");if(!m)return GetLastError()!=ERROR_FILE_NOT_FOUND;DWORD w=WaitForSingleObject(m,0);if(w==WAIT_OBJECT_0||w==WAIT_ABANDONED)ReleaseMutex(m);CloseHandle(m);return w!=WAIT_OBJECT_0&&w!=WAIT_ABANDONED;}
static void gu_boot(void){DWORD hold=0;if(secret_exists(HKEY_LOCAL_MACHINE,REG_AGENT,L"GameHold45")&&(!load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"GameHold45",(BYTE*)&hold,sizeof(hold))||hold>1))hold=1;
 if(load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"GameLauncher45",(BYTE*)game_launcher,sizeof(game_launcher)))game_launcher[PATH_LEN-1]=0;else game_launcher[0]=0;
 if(hold){InterlockedExchange(&game_hold,1);gu_pause();gu_set(GU_HELD,L"UPDATE GAME: đang giữ dừng; chờ lệnh Master.");}else gu_set(gu_valid(game_launcher)?GU_READY:GU_UNAVAILABLE,NULL);}
static void gu_choose(void){wchar_t path[PATH_LEN]=L"";OPENFILENAMEW o={0};o.lStructSize=sizeof(o);o.hwndOwner=win;o.lpstrFile=path;o.nMaxFile=PATH_LEN;o.lpstrFilter=L"MIR4 Launcher\0Mir4Launcher.exe\0\0";o.lpstrInitialDir=L"C:\\Wemade\\Mir4Global\\Mir4Launcher";o.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_NODEREFERENCELINKS;
 choosing=TRUE;if(GetOpenFileNameW(&o)){if(!gu_valid(path))message(win,L"Chọn Mir4Launcher.exe chính thức trên ổ đĩa cục bộ.");else if(MessageBoxW(win,L"Cho phép Master đã liên kết đóng XT/TINKER/Mir4G, chạy Launcher này và dùng chuột để xác nhận tải bản vá? Chỉ chọn Launcher chính thức đáng tin cậy.",APP_TITLE,MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)==IDYES){if(save_secret(HKEY_LOCAL_MACHINE,REG_AGENT,L"GameLauncher45",(BYTE*)path,sizeof(path))){wcscpy_s(game_launcher,PATH_LEN,path);SetWindowTextW(game_path_edit,path);if(!gu_held())gu_set(GU_READY,NULL);note(L"Đã lưu Launcher MIR4.");}else message(win,L"Không lưu được đường dẫn Launcher.");}}choosing=FALSE;}
static BOOL gu_elevated(void){HANDLE token=NULL;TOKEN_ELEVATION elevation={0};DWORD n=0;if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))return FALSE;BOOL ok=GetTokenInformation(token,TokenElevation,&elevation,sizeof(elevation),&n)&&elevation.TokenIsElevated!=0;CloseHandle(token);return ok;}
static BOOL gu_begin(void){wchar_t helper[PATH_LEN];if(!gu_elevated()){note(L"UPDATE GAME: Agent chưa có quyền Administrator; mở lại Agent với quyền đã cấp.");return FALSE;}if(gu_busy(gu_status())||game_helper||gu_other_helper()||!gu_valid(game_launcher)||!gu_helper_path(helper)||power_pending||close_pending||choosing||tool_get_phase()!=TP_IDLE||tool_blocked){note(L"UPDATE GAME: chưa chọn Launcher, thiếu helper hoặc Agent đang bận.");return FALSE;}
 if(!gu_save_hold(1)){gu_set(GU_FAILED,L"UPDATE GAME: không lưu được trạng thái dừng.");return FALSE;}if(!gu_pause()){gu_set(GU_FAILED,L"UPDATE GAME: không lưu được chế độ tự động; giữ dừng.");return FALSE;}
 game_stop_requested=game_cleanup=game_watchdog=FALSE;gu_set(GU_CLOSING,L"UPDATE GAME: đang đóng XT/TINKER/Mir4G.");if(!close_apps()){gu_set(GU_FAILED,L"UPDATE GAME: không khởi tạo được đóng ứng dụng.");return FALSE;}sync_buttons();return TRUE;}
static BOOL gu_release(void){if(gu_busy(gu_status())||game_helper||gu_other_helper())return FALSE;if(gu_held()&&!gu_save_hold(0)){InterlockedExchange(&game_hold,1);gu_save_hold(1);return FALSE;}gu_set(gu_valid(game_launcher)?GU_READY:GU_UNAVAILABLE,NULL);return TRUE;}
/* Launch a separate cleanup-only helper after the updating helper has exited.
   No UI/OCR work or arbitrary executable path is used in cleanup mode. */
static BOOL gu_spawn(BOOL cleanup){
 wchar_t helper[PATH_LEN],cmd[PATH_LEN*2+160],cwd[PATH_LEN];
 if(game_helper||!(cleanup?gu_path_selected(game_launcher):gu_valid(game_launcher))||!gu_helper_path(helper)||gu_other_helper())return FALSE;
 wcscpy_s(cwd,PATH_LEN,helper);wchar_t *p=wcsrchr(cwd,L'\\');if(!p)return FALSE;*p=0;
 gu_drop_ipc();game_mapping=CreateFileMappingW(INVALID_HANDLE_VALUE,NULL,PAGE_READWRITE,0,sizeof(GuIpc),NULL);
 if(!game_mapping)return FALSE;game_ipc=(GuIpc*)MapViewOfFile(game_mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof(GuIpc));if(!game_ipc){gu_drop_ipc();return FALSE;}
 game_started_at=GetTickCount();InterlockedExchange(&game_ipc->heartbeat,(LONG)game_started_at);InterlockedExchange(&game_ipc->stage,cleanup?GU_STOPPING:GU_LAUNCHER);
 if(swprintf_s(cmd,_countof(cmd),L"\"%ls\" \"%ls\" %lu %llu %ls",helper,game_launcher,(unsigned long)GetCurrentProcessId(),(unsigned long long)(ULONG_PTR)game_mapping,cleanup?L"cleanup":L"update")<0){gu_drop_ipc();return FALSE;}
 STARTUPINFOW si={0};PROCESS_INFORMATION pi={0};si.cb=sizeof(si);
 if(!CreateProcessW(helper,cmd,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,cwd,&si,&pi)){DWORD error=GetLastError();wchar_t text[180];swprintf_s(text,_countof(text),L"UPDATE GAME: không mở được helper (Win32 %lu).",(unsigned long)error);note(text);gu_drop_ipc();return FALSE;}
 CloseHandle(pi.hThread);game_helper=pi.hProcess;game_cleanup=cleanup;game_watchdog=FALSE;return TRUE;
}
static BOOL gu_stop(void){
 if(!gu_elevated()||!gu_path_selected(game_launcher)||tool_get_phase()!=TP_IDLE||tool_blocked||power_pending||choosing)return FALSE;
 if(gu_status()==GU_STOPPING)return TRUE;
 if(!gu_held()&&!gu_save_hold(1)){note(L"UPDATE GAME: không lưu được trạng thái dừng; không gửi thao tác đóng.");return FALSE;}
 /* An active update already persisted hold. Cancellation must still work if
    saving the secondary auto flags fails; hold blocks all automatic launches. */
 (void)gu_pause();game_stop_requested=TRUE;game_stop_at=GetTickCount();if(game_ipc&&!game_cleanup)InterlockedExchange(&game_ipc->stop,1);
 gu_set(GU_STOPPING,L"UPDATE GAME: đã nhận lệnh dừng; đang đóng Launcher/Mir4G[1].");sync_buttons();return TRUE;
}
static const wchar_t *gu_stage_text(DWORD state){switch(state){case GU_LAUNCHER:return L"UPDATE GAME: kiểm tra / mở Launcher.";case GU_LAUNCHER_DOWNLOAD:return L"UPDATE GAME: đang UPDATE Launcher.";case GU_GAME_START:return L"UPDATE GAME: mở Mir4G[1] / xác nhận tải.";case GU_GAME_DOWNLOAD:return L"UPDATE GAME: đang tải dữ liệu game.";default:return NULL;}}
static void gu_tick(void){DWORD state=gu_status();DWORD now=GetTickCount();
 if(gu_next_spawn(state,game_stop_requested,game_helper!=NULL,close_pending)==GU_SPAWN_UPDATE){BOOL quiet=app_scan_complete&&!proc_count&&!close_failed;for(int j=0;j<3;j++)if(presence[j]!=APP_ABSENT&&(*cfg.path[j]||j==2))quiet=FALSE;
  if(!quiet||!gu_spawn(FALSE)){gu_set(GU_FAILED,L"UPDATE GAME: không đóng được ứng dụng an toàn hoặc thiếu Launcher/helper; giữ dừng.");return;}
  gu_set(GU_LAUNCHER,gu_stage_text(GU_LAUNCHER));return;
 }
 if(game_helper){DWORD w=WaitForSingleObject(game_helper,0);
  if(w==WAIT_TIMEOUT){
   DWORD beat=game_ipc?gu_read(&game_ipc->heartbeat):now;now=GetTickCount();int action=gu_watch(game_stop_requested,game_cleanup,now-game_stop_at,now-game_started_at,now-beat);
   if(action==GU_WATCH_STOP){if(!TerminateProcess(game_helper,15)){gu_set(GU_CLEANUP_FAILED,L"UPDATE GAME: không dừng được helper; giữ dừng.");}return;}
   if(action==GU_WATCH_CLEANUP){if(!TerminateProcess(game_helper,19))gu_set(GU_CLEANUP_FAILED,L"UPDATE GAME: helper đóng cửa sổ không phản hồi.");return;}
   if(action==GU_WATCH_STALL){game_watchdog=TRUE;if(!TerminateProcess(game_helper,26))gu_set(GU_INTERRUPTED,L"UPDATE GAME: helper không phản hồi; không xác nhận đã đóng.");return;}
   if(!game_stop_requested&&!game_cleanup&&!game_watchdog&&game_ipc){DWORD stage=gu_read(&game_ipc->stage);const wchar_t *text=gu_stage_text(stage);if(text&&stage!=state)gu_set(stage,text);}return;
  }
  DWORD rc=26;if(w==WAIT_OBJECT_0)GetExitCodeProcess(game_helper,&rc);else{gu_set(GU_INTERRUPTED,L"UPDATE GAME: lỗi kiểm tra helper; giữ dừng.");return;}
  rc=gu_confirm_exit(rc,game_ipc?gu_read(&game_ipc->stage):GU_UNAVAILABLE,game_cleanup);CloseHandle(game_helper);game_helper=NULL;gu_drop_ipc();
  if(game_cleanup){game_cleanup=game_stop_requested=FALSE;gu_set(rc==0?GU_STOPPED:GU_CLEANUP_FAILED,rc==0?L"UPDATE GAME: đã dừng, Launcher/game đã đóng; chờ lệnh Master.":L"UPDATE GAME: đã dừng helper nhưng chưa xác nhận đóng hết Launcher/game; xem log.");return;}
  if(game_stop_requested){gu_set(GU_STOPPING,NULL);return;}
  if(game_watchdog)rc=26;
  DWORD end=gu_exit_state(rc);if(end==GU_DONE)gu_set(end,L"UPDATE GAME: hoàn tất, Launcher/game đã đóng; chờ lệnh Master.");else if(end==GU_NO_OCR)gu_set(end,L"UPDATE GAME: thiếu OCR Windows; giữ dừng.");else if(end==GU_CLEANUP_FAILED)gu_set(end,L"UPDATE GAME: chưa đóng được hết cửa sổ; giữ dừng.");else if(end==GU_INTERRUPTED)gu_set(end,L"UPDATE GAME: gián đoạn / cửa sổ mất / helper không phản hồi; giữ dừng.");else{wchar_t text[240];swprintf_s(text,_countof(text),L"UPDATE GAME: lỗi/dừng (%lu); xem MIR4-Game-Update.txt. Chờ lệnh Master.",(unsigned long)rc);gu_set(end,text);}return;
 }
 if(gu_next_spawn(state,game_stop_requested,0,close_pending)==GU_SPAWN_CLEANUP){if(!gu_spawn(TRUE)){game_stop_requested=FALSE;gu_set(GU_CLEANUP_FAILED,L"UPDATE GAME: không mở được helper đóng cửa sổ; giữ dừng.");}else gu_set(GU_STOPPING,NULL);}
}
#endif
