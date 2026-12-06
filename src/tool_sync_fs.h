#ifndef PH_TOOL_SYNC_FS_H
#define PH_TOOL_SYNC_FS_H
#include "tool_sync_policy.h"
#define TS_PATH 1024
static BOOL ts_join(wchar_t out[TS_PATH],const wchar_t *a,const wchar_t *b){return swprintf_s(out,TS_PATH,L"%ls\\%ls",a,b)>0;}
static BOOL ts_dir(const wchar_t *p){DWORD a=GetFileAttributesW(p);return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY)&&!(a&FILE_ATTRIBUTE_REPARSE_POINT);}
static BOOL ts_missing(const wchar_t *p){DWORD a=GetFileAttributesW(p);DWORD e=GetLastError();return a==INVALID_FILE_ATTRIBUTES&&(e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND);}
static BOOL ts_canonical(HANDLE h,const wchar_t *p,BOOL dir){BY_HANDLE_FILE_INFORMATION i;wchar_t a[TS_PATH];DWORD n=GetFinalPathNameByHandleW(h,a,TS_PATH,FILE_NAME_NORMALIZED);return n>4&&n<TS_PATH&&!wcsncmp(a,L"\\\\?\\",4)&&!_wcsicmp(a+4,p)&&GetFileInformationByHandle(h,&i)&&!(i.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&!!(i.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)==!!dir&&(dir||i.nNumberOfLinks==1);}
static HANDLE ts_open(const wchar_t *p,BOOL dir){HANDLE h=CreateFileW(p,dir?FILE_READ_ATTRIBUTES:GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT|(dir?FILE_FLAG_BACKUP_SEMANTICS:FILE_FLAG_SEQUENTIAL_SCAN),NULL);if(h!=INVALID_HANDLE_VALUE&&!ts_canonical(h,p,dir)){CloseHandle(h);h=INVALID_HANDLE_VALUE;}return h;}
static BOOL ts_valid_dir(const wchar_t *p){HANDLE h=ts_open(p,TRUE);if(h==INVALID_HANDLE_VALUE)return FALSE;CloseHandle(h);return TRUE;}
static BOOL ts_prefix(const wchar_t *p,const wchar_t *root){size_t n=wcslen(root);return !_wcsnicmp(p,root,n)&&(!p[n]||p[n]==L'\\');}
/* Create parents only under the already protected private staging root. */
static BOOL ts_parents(const wchar_t *root,const wchar_t *rel,wchar_t out[TS_PATH]){if(!tool_relative(rel)||!ts_join(out,root,rel))return FALSE;size_t k=wcslen(root)+1;for(wchar_t *p=out+k;*p;p++)if(*p==L'\\'){*p=0;BOOL ok=ts_valid_dir(out);*p=L'\\';if(!ok)return FALSE;}return TRUE;}
static BOOL ts_game_name(const wchar_t *p){const wchar_t *b=wcsrchr(p,L'\\');b=b?b+1:p;return !_wcsnicmp(b,L"Mir4G",5)||!_wcsicmp(b,L"MirMobile-Win64-Shipping.exe")||!_wcsnicmp(b,L"PhamHung-",9);}
/* Shared by Agent and the Windows filesystem transaction test. All paths
   are derived under validated, protected staging/Apps roots by the caller. */
static BOOL ts_item_state(const wchar_t *p,BOOL dir,int *exists){
 if(ts_missing(p)){*exists=0;return TRUE;}
 HANDLE h=ts_open(p,dir);if(h==INVALID_HANDLE_VALUE)return FALSE;CloseHandle(h);*exists=1;return TRUE;
}
/* Move a retired private stage to a unique sibling. Never replace an existing
   archive. Caller must establish the journal is inactive and parent ACL safe. */
static BOOL ts_archive_stage(const wchar_t *stage,wchar_t archived[TS_PATH]){
 if(!ts_valid_dir(stage))return FALSE;
 ULONGLONG stamp=GetTickCount64();
 for(unsigned i=0;i<64;i++){
  if(swprintf_s(archived,TS_PATH,L"%ls-saved-%llu-%u",stage,(unsigned long long)stamp,i)<=0)return FALSE;
  if(!ts_missing(archived))continue;
  if(MoveFileExW(stage,archived,MOVEFILE_WRITE_THROUGH))return TRUE;
  if(GetLastError()!=ERROR_ALREADY_EXISTS&&GetLastError()!=ERROR_FILE_EXISTS)return FALSE;
 }return FALSE;
}
#include "tool_sync_transaction.h"
#endif
