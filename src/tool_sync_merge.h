#ifndef PH_TOOL_SYNC_MERGE_H
#define PH_TOOL_SYNC_MERGE_H
/* Merge only local-only children into staging. Never overwrite a source file.
   A file/directory type conflict fails the whole transaction. */
static BOOL tool_copy_missing(const wchar_t *src,const wchar_t *dst,unsigned depth,uint64_t *total,unsigned *count,HANDLE stop,BOOL (*make_dir)(const wchar_t *)){if(depth>24||!ts_valid_dir(src)||!ts_valid_dir(dst))return FALSE;wchar_t pat[TS_PATH],a[TS_PATH],b[TS_PATH];if(!ts_join(pat,src,L"*"))return FALSE;WIN32_FIND_DATAW f;HANDLE find=FindFirstFileW(pat,&f);if(find==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;BOOL ok=TRUE;
 do{if(!wcscmp(f.cFileName,L".")||!wcscmp(f.cFileName,L".."))continue;if(WaitForSingleObject(stop,0)!=WAIT_TIMEOUT||!tool_component(f.cFileName,wcslen(f.cFileName))||(f.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)||!ts_join(a,src,f.cFileName)||!ts_join(b,dst,f.cFileName)||!tool_budget(*total,0,*count)){ok=FALSE;break;}(*count)++;
  BOOL dir=!!(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY);int present;if(!ts_item_state(b,dir,&present)){ok=FALSE;break;}
  if(dir){if((!present&&!make_dir(b))||!tool_copy_missing(a,b,depth+1,total,count,stop,make_dir)){ok=FALSE;break;}}
  else if(!present){HANDLE h=ts_open(a,FALSE);LARGE_INTEGER len;if(h==INVALID_HANDLE_VALUE){ok=FALSE;break;}ok=GetFileSizeEx(h,&len)&&len.QuadPart>=0&&tool_budget(*total,(uint64_t)len.QuadPart,*count-1)&&CopyFileW(a,b,TRUE);CloseHandle(h);if(!ok)break;*total+=(uint64_t)len.QuadPart;}}
 while(FindNextFileW(find,&f));if(ok&&GetLastError()!=ERROR_NO_MORE_FILES)ok=FALSE;FindClose(find);return ok;}
#endif
