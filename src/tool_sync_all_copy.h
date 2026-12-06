#ifndef PH_TOOL_SYNC_ALL_COPY_H
#define PH_TOOL_SYNC_ALL_COPY_H
/* Source tree was authenticated and hashed before this worker runs. Each
   file is moved independently on the same volume. Never delete local-only
   files, change target ACLs, follow links, or truncate a locked destination. */
static BOOL tool_copy_all_parents(const wchar_t *root,const wchar_t *rel,wchar_t out[TS_PATH],BOOL (*safe_acl)(wchar_t *)){
 if(!tool_relative(rel)||!ts_join(out,root,rel)||!ts_valid_dir(root)||!safe_acl((wchar_t*)root))return FALSE;
 for(wchar_t *q=out+wcslen(root)+1;*q;q++)if(*q==L'\\'){
  *q=0;BOOL ok=ts_valid_dir(out)&&safe_acl(out);*q=L'\\';if(!ok)return FALSE;
 }return TRUE;
}
static BOOL tool_copy_all_item(const ToolExpected *e,const wchar_t *incoming,const wchar_t *dest,HANDLE stop,BYTE *buf,BOOL (*safe_acl)(wchar_t *),BOOL (*make_dir)(const wchar_t *)){
 wchar_t src[TS_PATH],dst[TS_PATH];
 if(!tool_copy_all_parents(dest,e->path,dst,safe_acl)||!ts_parents(incoming,e->path,src))return FALSE;
 if(e->dir){if(ts_missing(dst)&&!make_dir(dst))return FALSE;return ts_valid_dir(dst)&&safe_acl(dst);}
 if(!ts_missing(dst)){HANDLE h=ts_open(dst,FALSE);if(h==INVALID_HANDLE_VALUE)return FALSE;CloseHandle(h); /* old file need not have protected ACL; new file inherits staging protection */}
 if(!tool_verify_file(src,e,buf,stop)||!safe_acl(src))return FALSE;
 if(!MoveFileExW(src,dst,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return FALSE;
 return tool_verify_file(dst,e,buf,stop)&&safe_acl(dst);
}
static BOOL tool_copy_all_run(const ToolManifest *m,const wchar_t *incoming,const wchar_t *dest,HANDLE stop,unsigned *ok,unsigned *skipped,BOOL (*safe_acl)(wchar_t *),BOOL (*make_dir)(const wchar_t *)){
 *ok=*skipped=0;BYTE *buf=HeapAlloc(GetProcessHeap(),0,65536u);if(!buf)return FALSE;
 BOOL complete=TRUE;
 for(unsigned i=0;i<m->count;i++){
  if(WaitForSingleObject(stop,0)!=WAIT_TIMEOUT){complete=FALSE;break;}
  if(tool_copy_all_item(&m->items[i],incoming,dest,stop,buf,safe_acl,make_dir))++*ok;else ++*skipped;
 }
 SecureZeroMemory(buf,65536u);HeapFree(GetProcessHeap(),0,buf);return complete;
}
#ifndef TOOL_COPY_ALL_TEST
static BOOL tool_copy_all(const ToolManifest *m,const wchar_t *incoming,const wchar_t *dest,HANDLE stop,unsigned *ok,unsigned *skipped){return tool_copy_all_run(m,incoming,dest,stop,ok,skipped,protected_acl,tool_secure_dir);}
#endif
#endif
