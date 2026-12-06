#ifndef PH_TOOL_SYNC_TRANSFER_H
#define PH_TOOL_SYNC_TRANSFER_H
#include "tool_sync_wire.h"
#include "tool_sync_manifest.h"
/* Production sender and receiver, shared with the Windows loopback filesystem regression. */
typedef void (*ToolProgress)(void *ctx,const wchar_t *text);
typedef struct {ToolWire *wire;BYTE *data;uint64_t total,sent;unsigned count,top,files;ULONGLONG last_progress;ToolProgress progress;void *context;} ToolSender;
static void tool_send_progress(ToolSender *s){ULONGLONG now=GetTickCount64();if(s->progress&&now-s->last_progress>=1000){wchar_t text[96];swprintf_s(text,96,L"TOOL MIR: đã gửi %llu KiB; %u mục",(unsigned long long)(s->sent/1024),s->count);s->progress(s->context,text);s->last_progress=now;}}
static BOOL tool_send_tree(ToolSender *s,const wchar_t *base,const wchar_t *rel,DWORD slot){wchar_t dir[TS_PATH],pattern[TS_PATH];if(*rel){if(!ts_join(dir,base,rel))return FALSE;}else wcscpy_s(dir,TS_PATH,base);HANDLE hold=ts_open(dir,TRUE);if(hold==INVALID_HANDLE_VALUE)return FALSE;
 BOOL ok=FALSE;HANDLE find=INVALID_HANDLE_VALUE;WIN32_FIND_DATAW f;if(!ts_join(pattern,dir,L"*"))goto done;find=FindFirstFileW(pattern,&f);if(find==INVALID_HANDLE_VALUE){ok=GetLastError()==ERROR_FILE_NOT_FOUND;goto done;}
 do{if(!wcscmp(f.cFileName,L".")||!wcscmp(f.cFileName,L".."))continue;ToolEntry e={0};e.slot=slot;int n=*rel?swprintf_s(e.path,TOOL_REL,L"%ls\\%ls",rel,f.cFileName):swprintf_s(e.path,TOOL_REL,L"%ls",f.cFileName);if(n<=0||!tool_relative(e.path)||(f.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)||!tool_budget(s->total,0,s->count))goto done;
 if(!*rel&&++s->top>TOOL_TOP_LIMIT)goto done;
 s->count++;if(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){if(!tool_send(s->wire,TF_DIR,&e,sizeof(e))||!tool_send_tree(s,base,e.path,slot))goto done;continue;}
 wchar_t path[TS_PATH];if(!ts_join(path,base,e.path))goto done;HANDLE h=ts_open(path,FALSE);if(h==INVALID_HANDLE_VALUE)goto done;LARGE_INTEGER size;ToolHash hash={0};BYTE digest[TOOL_HASH_BYTES];BOOL file_ok=GetFileSizeEx(h,&size)&&size.QuadPart>=0&&tool_budget(s->total,(uint64_t)size.QuadPart,s->count-1);if(file_ok)file_ok=tool_hash_open(&hash);if(file_ok){e.bytes=(uint64_t)size.QuadPart;file_ok=tool_send(s->wire,TF_FILE,&e,sizeof(e));}
 for(uint64_t left=e.bytes;file_ok&&left;){DWORD want=(DWORD)(left>TOOL_BLOCK?TOOL_BLOCK:left),got=0;file_ok=ReadFile(h,s->data,want,&got,NULL)&&got==want&&tool_hash_data(&hash,s->data,got)&&tool_send(s->wire,TF_DATA,s->data,got);if(file_ok){s->sent+=got;tool_send_progress(s);}left-=want;}
 if(file_ok)file_ok=tool_hash_end(&hash,digest)&&tool_send(s->wire,TF_HASH,digest,sizeof(digest));tool_hash_close(&hash);CloseHandle(h);if(!file_ok)goto done;s->total+=e.bytes;s->files++;
 }while(FindNextFileW(find,&f));ok=GetLastError()==ERROR_NO_MORE_FILES;
 done:if(find!=INVALID_HANDLE_VALUE)FindClose(find);CloseHandle(hold);return ok;}
static BOOL tool_receive_tree(ToolWire *w,const wchar_t *incoming,BOOL (*make_dir)(const wchar_t *),DWORD *failure,ToolManifest *manifest){BYTE *buf=HeapAlloc(GetProcessHeap(),0,TOOL_BLOCK);if(!buf)return FALSE;BOOL ok=FALSE;DWORD type,n;unsigned count=0,top=0;uint64_t total=0;wchar_t path[TS_PATH];
 for(;;){if(!tool_recv(w,&type,buf,TOOL_BLOCK,&n,30000))break;if(type==TF_END){DWORD code=0;if(n==sizeof(code))memcpy(&code,buf,sizeof(code));ok=code==TOOL_OK&&count==manifest->count&&manifest->count>0;break;}if(type==TF_ABORT){*failure=TOOL_ERR_SOURCE;break;}
  if((type!=TF_DIR&&type!=TF_FILE)||n!=sizeof(ToolEntry))break;ToolEntry e;memcpy(&e,buf,sizeof(e));if(e.slot!=0||!tool_relative(e.path)||!tool_budget(total,e.bytes,count)||!ts_parents(incoming,e.path,path)||!ts_missing(path))break;count++;if(!wcschr(e.path,L'\\')&&++top>TOOL_TOP_LIMIT)break;
  if(type==TF_DIR){if(e.bytes||!make_dir(path)||!tool_manifest_add(manifest,e.path,TRUE,0,NULL))break;continue;}
  HANDLE file=CreateFileW(path,GENERIC_WRITE|FILE_READ_ATTRIBUTES,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,NULL);if(file==INVALID_HANDLE_VALUE)break;BOOL good=ts_canonical(file,path,FALSE);uint64_t left=e.bytes;
  while(good&&left){DWORD want=(DWORD)(left>TOOL_BLOCK?TOOL_BLOCK:left),put=0;good=tool_recv(w,&type,buf,TOOL_BLOCK,&n,30000)&&type==TF_DATA&&n==want&&WriteFile(file,buf,n,&put,NULL)&&put==n;if(good)left-=n;}
  if(good)good=FlushFileBuffers(file);CloseHandle(file);if(!good)break;BYTE digest[TOOL_HASH_BYTES];if(!tool_recv(w,&type,digest,sizeof(digest),&n,30000)||type!=TF_HASH||n!=sizeof(digest)||!tool_manifest_add(manifest,e.path,FALSE,e.bytes,digest))break;total+=e.bytes;
 }
 SecureZeroMemory(buf,TOOL_BLOCK);HeapFree(GetProcessHeap(),0,buf);return ok;}
#endif
