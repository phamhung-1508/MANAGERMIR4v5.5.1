/* Windows-only test of the actual transaction helpers using harmless text files.
   No Apps, no game, no network and no administrator privileges required. */
#include "common.h"
#include "tool_sync_manifest.h"
#define TOOL_COPY_ALL_TEST
#include "tool_sync_all_copy.h"
static BOOL test_acl(wchar_t *p){(void)p;return TRUE;}
static BOOL test_mkdir(const wchar_t *p){return CreateDirectoryW(p,NULL);}
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s (Win32 %lu)\n",__LINE__,#x,(unsigned long)GetLastError());return 1;}}while(0)
static BOOL put(const wchar_t *path,const char *data){HANDLE h=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);if(h==INVALID_HANDLE_VALUE)return FALSE;DWORD n=(DWORD)strlen(data),w=0;BOOL ok=WriteFile(h,data,n,&w,NULL)&&n==w&&FlushFileBuffers(h);CloseHandle(h);return ok;}
static BOOL has(const wchar_t *path,const char *data){HANDLE h=ts_open(path,FALSE);if(h==INVALID_HANDLE_VALUE)return FALSE;char b[32];DWORD n=0;BOOL ok=ReadFile(h,b,sizeof(b),&n,NULL)&&n==strlen(data)&&!memcmp(b,data,n);CloseHandle(h);return ok;}
int main(void){
 wchar_t temp[MAX_PATH],unique[MAX_PATH],root[TS_PATH],actual[TS_PATH];
 CHECK(GetTempPathW(MAX_PATH,temp));CHECK(GetTempFileNameW(temp,L"PHT",0,unique));CHECK(DeleteFileW(unique));CHECK(CreateDirectoryW(unique,NULL));
 HANDLE h=CreateFileW(unique,FILE_READ_ATTRIBUTES,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);CHECK(h!=INVALID_HANDLE_VALUE);DWORD n=GetFinalPathNameByHandleW(h,actual,TS_PATH,FILE_NAME_NORMALIZED);CloseHandle(h);CHECK(n>4&&n<TS_PATH&&!wcsncmp(actual,L"\\\\?\\",4));CHECK(!wcscpy_s(root,TS_PATH,actual+4));
 wchar_t apps[TS_PATH],incoming[TS_PATH],backup[TS_PATH],d[TS_PATH],i[TS_PATH],b[TS_PATH],df[TS_PATH],inf[TS_PATH],bf[TS_PATH],empty[TS_PATH];
 CHECK(ts_join(apps,root,L"Apps")&&CreateDirectoryW(apps,NULL));CHECK(ts_join(incoming,root,L"incoming")&&CreateDirectoryW(incoming,NULL));CHECK(ts_join(backup,root,L"backup")&&CreateDirectoryW(backup,NULL));
 CHECK(ts_join(d,apps,L"Tinker 3.1")&&ts_join(i,incoming,L"Tinker 3.1")&&ts_join(b,backup,L"Tinker 3.1"));CHECK(CreateDirectoryW(d,NULL)&&CreateDirectoryW(i,NULL));
 CHECK(ts_join(df,d,L"配置.txt")&&ts_join(inf,i,L"配置.txt")&&ts_join(bf,b,L"配置.txt"));CHECK(put(df,"old")&&put(inf,"new"));CHECK(ts_join(empty,i,L"Empty folder")&&CreateDirectoryW(empty,NULL));
 wchar_t newd[TS_PATH],newi[TS_PATH],newb[TS_PATH];CHECK(ts_join(newd,apps,L"README.txt")&&ts_join(newi,incoming,L"README.txt")&&ts_join(newb,backup,L"README.txt")&&put(newi,"fresh"));
 CHECK(ts_swap_item(d,i,b,TRUE,1)&&has(df,"new")&&has(bf,"old"));CHECK(ts_swap_item(newd,newi,newb,FALSE,0)&&has(newd,"fresh"));
 /* Roll back a completed directory swap and a newly created root file. */
 CHECK(ts_restore_item(newd,newi,newb,FALSE,0)&&ts_missing(newd)&&has(newi,"fresh"));CHECK(ts_restore_item(d,i,b,TRUE,1)&&has(df,"old")&&has(inf,"new"));
 CHECK(ts_restore_item(d,i,b,TRUE,1)&&ts_restore_item(newd,newi,newb,FALSE,0)); /* retry is idempotent */
 /* Simulate crash after original was moved, before incoming was moved. */
 CHECK(MoveFileExW(d,b,MOVEFILE_WRITE_THROUGH));CHECK(ts_restore_item(d,i,b,TRUE,1)&&has(df,"old")&&has(inf,"new"));
 CHECK(!ts_swap_item(newd,newi,newb,TRUE,0)); /* file/dir conflict */
 CHECK(ts_valid_dir(empty));CHECK(DeleteFileW(df)&&DeleteFileW(inf)&&RemoveDirectoryW(empty)&&DeleteFileW(newi));CHECK(RemoveDirectoryW(d)&&RemoveDirectoryW(i)&&RemoveDirectoryW(apps)&&RemoveDirectoryW(incoming)&&RemoveDirectoryW(backup));
 /* Regression: retired staging tree is preserved byte-for-byte; a second
    transaction can immediately create the original staging name again. */
 wchar_t stage[TS_PATH],archive[TS_PATH],archive2[TS_PATH],oldfile[TS_PATH],savedfile[TS_PATH];
 CHECK(ts_join(stage,root,L"ToolSync43")&&CreateDirectoryW(stage,NULL));
 CHECK(ts_join(oldfile,stage,L"old-backup.txt")&&put(oldfile,"keep me"));
 CHECK(ts_archive_stage(stage,archive)&&ts_missing(stage)&&ts_join(savedfile,archive,L"old-backup.txt")&&has(savedfile,"keep me"));
 CHECK(CreateDirectoryW(stage,NULL)&&put(oldfile,"second"));
 CHECK(ts_archive_stage(stage,archive2)&&_wcsicmp(archive,archive2)&&has(savedfile,"keep me"));
 CHECK(DeleteFileW(savedfile)&&RemoveDirectoryW(archive));
 CHECK(ts_join(savedfile,archive2,L"old-backup.txt")&&has(savedfile,"second")&&DeleteFileW(savedfile)&&RemoveDirectoryW(archive2));
 /* Actual full copy: exclusive lock must not stop later files; no backup or rollback. */
 CHECK(CreateDirectoryW(apps,NULL)&&CreateDirectoryW(incoming,NULL));
 wchar_t lock_src[TS_PATH],lock_dst[TS_PATH],ok_src[TS_PATH],ok_dst[TS_PATH],local[TS_PATH],newdir[TS_PATH],newsrc[TS_PATH],newdst[TS_PATH],srcdir[TS_PATH];
 CHECK(ts_join(lock_src,incoming,L"locked.dll")&&ts_join(lock_dst,apps,L"locked.dll")&&ts_join(ok_src,incoming,L"replace.dll")&&ts_join(ok_dst,apps,L"replace.dll")&&ts_join(local,apps,L"local.ini"));
 CHECK(put(lock_src,"new")&&put(lock_dst,"old")&&put(ok_src,"new")&&put(ok_dst,"old")&&put(local,"local"));
 CHECK(ts_join(srcdir,incoming,L"New folder")&&CreateDirectoryW(srcdir,NULL)&&ts_join(newsrc,srcdir,L"new.bin")&&put(newsrc,"new"));
 CHECK(ts_join(newdir,apps,L"New folder")&&ts_join(newdst,newdir,L"new.bin"));
 ToolHash hash;BYTE digest[32];CHECK(tool_hash_open(&hash)&&tool_hash_data(&hash,(const BYTE*)"new",3)&&tool_hash_end(&hash,digest));tool_hash_close(&hash);
 ToolManifest m;CHECK(tool_manifest_init(&m)&&tool_manifest_add(&m,L"locked.dll",FALSE,3,digest)&&tool_manifest_add(&m,L"replace.dll",FALSE,3,digest)&&tool_manifest_add(&m,L"New folder",TRUE,0,NULL)&&tool_manifest_add(&m,L"New folder\\new.bin",FALSE,3,digest));
 HANDLE stop=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(stop);wchar_t bad[TOOL_REL];CHECK(tool_manifest_verify(&m,incoming,stop,bad));
 HANDLE locked=CreateFileW(lock_dst,GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);CHECK(locked!=INVALID_HANDLE_VALUE);unsigned copied=0,skipped=0;
 CHECK(tool_copy_all_run(&m,incoming,apps,stop,&copied,&skipped,test_acl,test_mkdir)&&copied==3&&skipped==1);CloseHandle(locked);
 CHECK(has(lock_dst,"old")&&has(ok_dst,"new")&&has(newdst,"new")&&has(local,"local")&&has(lock_src,"new")&&ts_missing(ok_src)&&ts_missing(newsrc));
 CloseHandle(stop);tool_manifest_free(&m);CHECK(DeleteFileW(lock_dst)&&DeleteFileW(ok_dst)&&DeleteFileW(newdst)&&DeleteFileW(local)&&DeleteFileW(lock_src)&&RemoveDirectoryW(newdir)&&RemoveDirectoryW(srcdir)&&RemoveDirectoryW(apps)&&RemoveDirectoryW(incoming)&&RemoveDirectoryW(root));
 puts("PASS actual Windows filesystem swap/rollback, Unicode, root file, empty directory, interrupted rename and idempotence");return 0;
}
