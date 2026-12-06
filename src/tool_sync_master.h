#ifndef PH_TOOL_SYNC_MASTER_H
#define PH_TOOL_SYNC_MASTER_H
#include "tool_sync_wire.h"
#include "tool_sync_transfer.h"
#include <shlobj.h>
static wchar_t tool_sources[3][TS_PATH];
#define tool_source tool_sources[TOOL_SCOPE_ALL]
static const wchar_t *tool_source_key(unsigned scope){return scope==TOOL_SCOPE_XT?L"ToolSourceXT47":scope==TOOL_SCOPE_TINKER?L"ToolSourceTinker47":L"ToolSource42";}
static const wchar_t *tool_scope_label(unsigned scope){return scope==TOOL_SCOPE_XT?L"UPDATE XT":scope==TOOL_SCOPE_TINKER?L"UPDATE TINKER":L"UPDATE toàn bộ thư mục Apps";}
static int tool_transfers;
static HWND tool_source_edit;
static BOOL tool_root_valid(const wchar_t *root){return *root&&ts_valid_dir(root);}
static void tool_choose_source(unsigned scope){wchar_t path[TS_PATH]=L"";BROWSEINFOW bi={0};bi.hwndOwner=win;bi.lpszTitle=scope==TOOL_SCOPE_ALL?L"Chọn nguồn Apps (toàn bộ nội dung)":scope==TOOL_SCOPE_XT?L"Chọn thư mục nguồn XT (nội dung gói XT)":L"Chọn thư mục nguồn TINKER (nội dung gói TINKER)";bi.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
 HRESULT co=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);if(FAILED(co)){message(win,L"Không mở được hộp chọn thư mục.");return;}PIDLIST_ABSOLUTE id=SHBrowseForFolderW(&bi);BOOL ok=id&&SHGetPathFromIDListW(id,path);if(id)CoTaskMemFree(id);CoUninitialize();if(!ok)return;
 if(!tool_root_valid(path)){message(win,L"Chọn thư mục cục bộ hợp lệ, không dùng junction/symlink.");return;}
 if(!save_secret(HKEY_CURRENT_USER,MASTER_REG,tool_source_key(scope),(BYTE*)path,sizeof(path))){message(win,L"Không lưu được đường dẫn.");return;}EnterCriticalSection(&lock);wcscpy_s(tool_sources[scope],TS_PATH,path);LeaveCriticalSection(&lock);if(scope==TOOL_SCOPE_ALL&&tool_source_edit)SetWindowTextW(tool_source_edit,tool_source);}
static void tool_load_source(void){for(unsigned j=0;j<3;j++){if(load_secret(HKEY_CURRENT_USER,MASTER_REG,tool_source_key(j),(BYTE*)tool_sources[j],sizeof(tool_sources[j])))tool_sources[j][TS_PATH-1]=0;}if(tool_source_edit)SetWindowTextW(tool_source_edit,*tool_source?tool_source:L"Chưa chọn thư mục nguồn");}
static const wchar_t *tool_result_text(DWORD result){switch(result){case TOOL_ALL_DONE:return L"APPS: đã chép xong; AUTO XT/TINKER OFF, chờ lệnh";case TOOL_ALL_PARTIAL:return L"APPS: hoàn tất một phần; có mục bỏ qua/chưa xác minh hoặc tool chưa dừng; AUTO OFF";case TOOL_OK:return L"TOOL MIR: hoàn tất, SHA-256 đã khớp";case TOOL_RECOVERY:return L"TOOL MIR: cần phục hồi Agent";case TOOL_ERR_SCOPE:return L"TOOL MIR: thư mục tool chưa cấu hình / dùng chung / không hợp lệ";case TOOL_ERR_PERMISSION:return L"TOOL MIR: quyền / Agent bận";case TOOL_ERR_PATH:return L"TOOL MIR: Apps / ACL không hợp lệ";case TOOL_ERR_STALE:return L"TOOL MIR: chưa lưu riêng được bản sao cũ";case TOOL_ERR_JOURNAL:return L"TOOL MIR: lỗi nhật ký / lưu cấu hình";case TOOL_ERR_PROCESS:return L"TOOL MIR: tiến trình chưa dừng an toàn";case TOOL_ERR_STAGE:return L"TOOL MIR: lỗi tạo thư mục tạm";case TOOL_ERR_RECEIVE:return L"TOOL MIR: lỗi nhận file / mạng";case TOOL_ERR_PLAN:return L"TOOL MIR: lỗi tên, quyền hoặc dữ liệu đích";case TOOL_ERR_SWAP:return L"TOOL MIR: lỗi thay thế, đã rollback";case TOOL_ERR_SOURCE:return L"TOOL MIR: nguồn lỗi / giới hạn / file khóa";case TOOL_ERR_VERIFY:return L"TOOL MIR: SHA-256 sai / không đọc được; đã phục hồi";case TOOL_ERR_LAUNCH_PATH:return L"TOOL MIR: nguồn thiếu EXE đang cấu hình; chưa cập nhật";case TOOL_FAIL:return L"TOOL MIR: Agent từ chối / lỗi";default:return L"TOOL MIR: mất kết nối / chưa xác nhận";}}
static DWORD tool_master_transfer(SOCKET sock,const BYTE key[32],const Reply *reply,const wchar_t *root,DWORD scope,ToolProgress progress,void *context,unsigned *verified_files){*verified_files=0;ToolWire w;DWORD result=0,ready=0;if(!tool_wire_open(&w,sock,stop_event,key,reply,TRUE))return 0;
 if(!tool_scope_valid(scope)||!tool_code(&w,TF_SCOPE,scope))goto done;
 if(!tool_read_code(&w,TF_READY,&ready,300000))goto done;if(ready!=TOOL_OK){result=ready;goto done;}
 if(progress)progress(context,L"TOOL MIR: Agent sẵn sàng, bắt đầu gửi file");
 ToolSender s={0};s.progress=progress;s.context=context;s.wire=&w;s.data=HeapAlloc(GetProcessHeap(),0,TOOL_BLOCK);BOOL ok=s.data&&tool_root_valid(root);if(ok)ok=tool_send_tree(&s,root,L"",0)&&s.top>0&&(scope==TOOL_SCOPE_ALL||s.files>0);
 if(s.data){SecureZeroMemory(s.data,TOOL_BLOCK);HeapFree(GetProcessHeap(),0,s.data);}
 if(!tool_code(&w,ok?TF_END:TF_ABORT,ok?TOOL_OK:TOOL_FAIL))goto done;
 if(progress)progress(context,ok?L"TOOL MIR: đã gửi xong, chờ xác minh SHA-256":L"TOOL MIR: lỗi nguồn, chờ Agent phục hồi");
 if(!tool_read_code(&w,TF_RESULT,&result, (DWORD)TOOL_TRANSFER_MS))result=0;else if(!ok&&(result==TOOL_FAIL||result==TOOL_OK||result==TOOL_ALL_DONE||result==TOOL_ALL_PARTIAL))result=TOOL_ERR_SOURCE;
 if(result==TOOL_OK)*verified_files=s.files;
 done:tool_wire_close(&w);return result;}
#endif
