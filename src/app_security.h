#ifndef PH_APP_SECURITY_H
#define PH_APP_SECURITY_H
/* Included by agent.c after protected_acl(). Local, administrator-approved repairs only.
   No cmd/PowerShell; no reparse points, hard-linked files, or repair outside Apps. */
#include <sddl.h>
static BOOL app_location(const wchar_t *input,wchar_t *normalized,wchar_t *package){
 wchar_t pf[MAX_PATH],root[PATH_LEN],parent[PATH_LEN],full[PATH_LEN],resolved[PATH_LEN],current[PATH_LEN];
 if(FAILED(SHGetFolderPathW(NULL,CSIDL_PROGRAM_FILES,NULL,SHGFP_TYPE_CURRENT,pf))||
 swprintf_s(parent,PATH_LEN,L"%ls\\PhamHung Link",pf)<0||swprintf_s(root,PATH_LEN,L"%ls\\Apps",parent)<0)return FALSE;
 DWORD n=GetFullPathNameW(input,PATH_LEN,full,NULL);size_t k=wcslen(root);
 if(!n||n>=PATH_LEN||_wcsicmp(full,input)||_wcsnicmp(full,root,k)||full[k]!=L'\\'||!full[k+1]||wcschr(full+k+1,L':'))return FALSE;
 const wchar_t *ext=wcsrchr(full,L'.');if(!ext||_wcsicmp(ext,L".exe"))return FALSE;
 if(wcscpy_s(current,PATH_LEN,full))return FALSE;
 for(wchar_t *p=current+3;*p;p++)if(*p==L'\\'){
  *p=0;DWORD a=GetFileAttributesW(current);*p=L'\\';
  if(a==INVALID_FILE_ATTRIBUTES||!(a&FILE_ATTRIBUTE_DIRECTORY)||(a&FILE_ATTRIBUTE_REPARSE_POINT))return FALSE;
 }
 DWORD a=GetFileAttributesW(full);if(a==INVALID_FILE_ATTRIBUTES||(a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return FALSE;
 if(!final_path(full,resolved,PATH_LEN)||wcsncmp(resolved,L"\\\\?\\",4)||_wcsicmp(resolved+4,full))return FALSE;
 if(!protected_acl(parent)||!protected_acl(root))return FALSE;
 const wchar_t *slash=wcschr(full+k+1,L'\\');size_t len=slash?(size_t)(slash-full):wcslen(full);
 if(wcsncpy_s(package,PATH_LEN,full,len)||wcscpy_s(normalized,PATH_LEN,full))return FALSE;
 return TRUE;
}
/* Security is applied using a validated handle. MAXIMUM_ALLOWED avoids automatic
   ACE propagation; every child is independently checked and protected. */
static DWORD secure_node(const wchar_t *path,BOOL repair,BOOL verify,unsigned depth,unsigned *budget){
 if(depth>32||!*budget)return ERROR_BUFFER_OVERFLOW;--*budget;
 DWORD a=GetFileAttributesW(path);if(a==INVALID_FILE_ATTRIBUTES)return GetLastError();
 if(a&FILE_ATTRIBUTE_REPARSE_POINT)return ERROR_NOT_SUPPORTED;
 BOOL dir=(a&FILE_ATTRIBUTE_DIRECTORY)!=0;
 HANDLE h=CreateFileW(path,repair?MAXIMUM_ALLOWED:(FILE_READ_ATTRIBUTES|READ_CONTROL),(dir?FILE_SHARE_READ|FILE_SHARE_WRITE:FILE_SHARE_READ),NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_BACKUP_SEMANTICS,NULL);
 if(h==INVALID_HANDLE_VALUE)return GetLastError();
 DWORD result=ERROR_SUCCESS;BY_HANDLE_FILE_INFORMATION fi;wchar_t actual[PATH_LEN];
 DWORD n=GetFinalPathNameByHandleW(h,actual,PATH_LEN,FILE_NAME_NORMALIZED);
 if(!GetFileInformationByHandle(h,&fi)||!n||n>=PATH_LEN||wcsncmp(actual,L"\\\\?\\",4)||_wcsicmp(actual+4,path)||(fi.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)||!!(fi.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)!=!!dir||(!dir&&fi.nNumberOfLinks!=1)){result=ERROR_NOT_SUPPORTED;goto done;}
 if(repair){
  PSECURITY_DESCRIPTOR sd=NULL;PSID owner=NULL;PACL acl=NULL;BOOL present=FALSE,def=FALSE;
  if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(dir?L"O:BAD:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;FRFX;;;BU)":L"O:BAD:P(A;;FA;;;SY)(A;;FA;;;BA)(A;;FRFX;;;BU)",SDDL_REVISION_1,&sd,NULL))result=GetLastError();
  else if(!GetSecurityDescriptorOwner(sd,&owner,&def)||!GetSecurityDescriptorDacl(sd,&present,&acl,&def)||!present||!acl)result=ERROR_INVALID_SECURITY_DESCR;
  else result=SetSecurityInfo(h,SE_FILE_OBJECT,OWNER_SECURITY_INFORMATION|DACL_SECURITY_INFORMATION|PROTECTED_DACL_SECURITY_INFORMATION,owner,NULL,acl,NULL);
  if(sd)LocalFree(sd);
  if(result!=ERROR_SUCCESS)goto done;
 }
 if(verify&&!protected_acl((wchar_t*)path)){result=ERROR_ACCESS_DENIED;goto done;}
 if(dir){
  wchar_t pattern[PATH_LEN],child[PATH_LEN];WIN32_FIND_DATAW f;
  if(swprintf_s(pattern,PATH_LEN,L"%ls\\*",path)<0){result=ERROR_BUFFER_OVERFLOW;goto done;}
  HANDLE search=FindFirstFileW(pattern,&f);
  if(search==INVALID_HANDLE_VALUE){result=GetLastError();if(result==ERROR_FILE_NOT_FOUND)result=ERROR_SUCCESS;goto done;}
  do{
   if(!wcscmp(f.cFileName,L".")||!wcscmp(f.cFileName,L".."))continue;
   if(swprintf_s(child,PATH_LEN,L"%ls\\%ls",path,f.cFileName)<0){result=ERROR_BUFFER_OVERFLOW;break;}
   result=secure_node(child,repair,verify,depth+1,budget);if(result!=ERROR_SUCCESS)break;
  }while(FindNextFileW(search,&f));
  if(result==ERROR_SUCCESS&&GetLastError()!=ERROR_NO_MORE_FILES)result=GetLastError();
  FindClose(search);
 }
 done:CloseHandle(h);return result;
}
static DWORD package_check(const wchar_t *path,BOOL repair,BOOL verify){unsigned budget=100000;return secure_node(path,repair,verify,0,&budget);}
static BOOL approved(const wchar_t *path){
 wchar_t normalized[PATH_LEN],package[PATH_LEN];
 if(!app_location(path,normalized,package))return FALSE;
 /* For an EXE directly in Apps, verify the whole Apps tree; never repair it as a unit. */
 if(!_wcsicmp(normalized,package)){wchar_t *slash=wcsrchr(package,L'\\');if(!slash)return FALSE;*slash=0;}
 return package_check(package,FALSE,TRUE)==ERROR_SUCCESS;
}
static BOOL approve_selection(HWND hwnd,wchar_t *path){
 wchar_t normalized[PATH_LEN],package[PATH_LEN],prompt[PATH_LEN+500];
 if(!app_location(path,normalized,package)){message(hwnd,L"Chọn EXE thật trong C:\\Program Files\\PhamHung Link\\Apps. Không hỗ trợ shortcut, junction, symlink hoặc thư mục Apps chưa được bộ cài bảo vệ.");return FALSE;}
 if(approved(normalized)){wcscpy_s(path,PATH_LEN,normalized);return TRUE;}
 if(!_wcsicmp(normalized,package)){message(hwnd,L"Hãy đặt toàn bộ ứng dụng vào một thư mục con riêng trong Apps để sửa quyền an toàn (không sửa cả Apps).");return FALSE;}
 DWORD error=package_check(package,FALSE,FALSE);
 if(error!=ERROR_SUCCESS){swprintf_s(prompt,PATH_LEN+500,L"Không thể kiểm tra an toàn thư mục ứng dụng (lỗi Windows %lu). Hãy đóng ứng dụng, bỏ liên kết/hard link hoặc kiểm tra quyền rồi thử lại.",error);message(hwnd,prompt);return FALSE;}
 swprintf_s(prompt,PATH_LEN+500,L"Thiết lập quyền bảo mật cho toàn bộ thư mục sau?\n\n%ls\n\nChỉ tiếp tục nếu bạn tin cậy tất cả EXE, DLL và plugin trong thư mục. Administrator/SYSTEM: toàn quyền; Users: đọc/chạy. Quyền tùy chỉnh cũ sẽ được thay thế; dữ liệu không bị xóa. Hãy đóng ứng dụng trước khi tiếp tục.",package);
 if(MessageBoxW(hwnd,prompt,L"PhamHung Link - Bảo vệ ứng dụng",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return FALSE;
 /* Revalidate after the modal dialog, then protect top-down and verify all nodes. */
 if(!app_location(path,normalized,package))return FALSE;
 error=package_check(package,TRUE,TRUE);
 if(error!=ERROR_SUCCESS||!approved(normalized)){swprintf_s(prompt,PATH_LEN+500,L"Không hoàn tất thiết lập quyền (mã Windows %lu). Đường dẫn cũ được giữ nguyên. Một số quyền có thể đã thay đổi; đóng ứng dụng và thử lại.",error?error:ERROR_ACCESS_DENIED);message(hwnd,prompt);return FALSE;}
 wcscpy_s(path,PATH_LEN,normalized);return TRUE;
}
#endif
