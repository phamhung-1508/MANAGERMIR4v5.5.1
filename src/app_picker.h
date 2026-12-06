#ifndef PH_APP_PICKER_H
#define PH_APP_PICKER_H
/* Explicit, local administrator selection of an already-running application.
   A profile is never a launch path; launching still uses the protected Apps EXE. */
typedef struct {DWORD pid;FILETIME born;wchar_t image[PATH_LEN];} PickItem;
static BOOL pick_running_file(PickItem *out){
 wchar_t path[PATH_LEN]=L"",actual[PATH_LEN];OPENFILENAMEW of={0};of.lStructSize=sizeof(of);of.hwndOwner=win;of.lpstrFile=path;of.nMaxFile=PATH_LEN;of.lpstrFilter=L"EXE thực tế (*.exe)\0*.exe\0\0";of.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_NODEREFERENCELINKS;
 if(!GetOpenFileNameW(&of))return FALSE;
 if(!final_path(path,actual,PATH_LEN)||!selectable_image(actual))return FALSE;
 HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(snap==INVALID_HANDLE_VALUE)return FALSE;
 PROCESSENTRY32W pe={0};pe.dwSize=sizeof(pe);BOOL found=FALSE;
 if(Process32FirstW(snap,&pe))do{DWORD pid=pe.th32ProcessID;if(!pid||pid==GetCurrentProcessId()||!same_session(pid))continue;HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);if(!h)continue;
 wchar_t image[PATH_LEN],resolved[PATH_LEN];FILETIME born;
 if(WaitForSingleObject(h,0)==WAIT_TIMEOUT&&same_user(h)&&query_image(h,image)&&final_path(image,resolved,PATH_LEN)&&eq_path(actual,resolved)&&process_birth(h,&born)){out->pid=pid;out->born=born;wcscpy_s(out->image,PATH_LEN,actual);found=TRUE;}CloseHandle(h);if(found)break;
 }while(Process32NextW(snap,&pe));CloseHandle(snap);return found;
}
static void recognize_app(int j){
 if(!*cfg.path[j]&&j!=2){message(win,L"Hãy chọn EXE khởi động trước.");return;}
 if(choosing||close_pending||power_pending)return;
 choosing=TRUE;scan();HMENU menu=CreatePopupMenu();if(!menu)goto done;
 enum { PICK_TRIAL=1,PICK_FILE=2,PICK_FIRST=100,PICK_LIMIT=100 };PickItem *items=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,PICK_LIMIT*sizeof(*items));if(!items){DestroyMenu(menu);goto done;}
 AppendMenuW(menu,MF_STRING|(*cfg.path[j]?MF_ENABLED:MF_GRAYED),PICK_TRIAL,L"Xác nhận ứng dụng đã đóng – cho phép mở thử một lần");AppendMenuW(menu,MF_STRING,PICK_FILE,L"Chọn đường dẫn EXE thật đang chạy (kể cả chạy ngầm)...");AppendMenuW(menu,MF_SEPARATOR,0,NULL);
 unsigned n=0;for(unsigned i=0;i<win_evidence_count&&n<PICK_LIMIT;i++){
  AppWindow *e=&win_evidence[i];if(e->pid==GetCurrentProcessId())continue;
  HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,e->pid);if(!h)continue;
  wchar_t image[PATH_LEN],actual[PATH_LEN],label[360];FILETIME born;
  BOOL ok=WaitForSingleObject(h,0)==WAIT_TIMEOUT&&same_user(h)&&same_session(e->pid)&&query_image(h,image)&&final_path(image,actual,PATH_LEN)&&selectable_image(actual)&&process_birth(h,&born);CloseHandle(h);if(!ok)continue;
  BOOL conflict=FALSE;for(int k=0;k<3;k++)if(k!=j&&((profile_valid(k)&&eq_path(profile[k].image,actual))||same_image(cfg.path[k],image)))conflict=TRUE;if(conflict)continue;
  swprintf_s(label,360,L"%.100ls | %.180ls | PID %lu",image_base(actual),e->title,e->pid);for(wchar_t *s=label;*s;s++)if(*s==L'&'||*s==L'\t'||*s==L'\n'||*s==L'\r')*s=L' ';
  if(AppendMenuW(menu,MF_STRING,PICK_FIRST+n,label)){items[n].pid=e->pid;items[n].born=born;wcscpy_s(items[n].image,PATH_LEN,actual);n++;}
 }
 POINT pt={0};GetCursorPos(&pt);UINT choice=(UINT)TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,pt.x,pt.y,0,win,NULL);DestroyMenu(menu);
 PickItem selected={0};if(choice==PICK_FILE){if(pick_running_file(&selected))choice=PICK_FIRST+n;else{note(L"Không tìm thấy tiến trình đang chạy với đường dẫn đã chọn.");choice=0;}}
 if(choice==PICK_TRIAL&&*cfg.path[j]){
  if(MessageBoxW(win,L"Chỉ tiếp tục nếu bạn đã kiểm tra và đóng tất cả phiên của ứng dụng này. Agent sẽ thử mở một lần (nếu tự động đang bật); nếu không nhận diện được tiến trình thật, sẽ chờ bạn chọn lại, không mở liên tục.",L"Xác nhận mở thử",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)==IDYES){
   AppProfile p=profile_valid(j)?profile[j]:profile_base(j);p.pending=0;p.trial=1;if(profile_store(j,&p)){learn_reset(j);last_launch[j]=GetTickCount64();absence_streak[j]=0;note(L"Đã cho phép mở thử một lần. Hãy nhận diện tiến trình thật nếu cần.");}else note(L"Không lưu được hồ sơ nhận diện.");
  }
 }else if(choice>=PICK_FIRST&&choice<=PICK_FIRST+n){
  PickItem *p=choice==PICK_FIRST+n?&selected:&items[choice-PICK_FIRST];if(!p->pid)goto free_items;wchar_t prompt[PATH_LEN+400];swprintf_s(prompt,PATH_LEN+400,L"Ghi nhớ tiến trình thực tế cho %ls?\n\n%ls\n\nChỉ chọn ứng dụng của bạn. Đường dẫn này dùng để nhận diện, đóng (buộc dừng nếu không phản hồi) và thu gọn RAM; không dùng để tự chạy quyền Administrator.",names[j],p->image);
  if(MessageBoxW(win,prompt,L"Xác nhận nhận diện",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES){
   HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,p->pid);FILETIME born;wchar_t image[PATH_LEN],actual[PATH_LEN];
   BOOL ok=h&&WaitForSingleObject(h,0)==WAIT_TIMEOUT&&same_session(p->pid)&&same_user(h)&&process_birth(h,&born)&&!CompareFileTime(&born,&p->born)&&query_image(h,image)&&final_path(image,actual,PATH_LEN)&&eq_path(actual,p->image)&&selectable_image(actual);
   if(h)CloseHandle(h);
   for(int k=0;k<3;k++)if(k!=j&&((profile_valid(k)&&eq_path(profile[k].image,p->image))||same_image(cfg.path[k],p->image)))ok=FALSE;
   if(ok&&profile_confirm(j,p->image)){learn_reset(j);note(L"Đã ghi nhớ đường dẫn tiến trình thật. Tự nhận diện lại sau khi mở Agent hoặc reset PC.");}else message(win,L"Không lưu được nhận diện: tiến trình đã thay đổi, trùng liên kết khác hoặc lỗi lưu. Hãy thử lại.");
  }
 }
 free_items:HeapFree(GetProcessHeap(),0,items);
 done:choosing=FALSE;scan();update_ui();update_snapshot();
}
#endif
