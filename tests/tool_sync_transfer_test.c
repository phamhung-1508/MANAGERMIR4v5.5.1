/* Real production tree sender/receiver over authenticated local TCP, with
   independent staging and final filesystem verification. No installed apps. */
#include "common.h"
#include "tool_sync_transfer.h"
#include "tool_sync_merge.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s (Win32 %lu, WSA %d)\n",__LINE__,#x,(unsigned long)GetLastError(),WSAGetLastError());return 1;}}while(0)
static BOOL make_dir(const wchar_t *p){return CreateDirectoryW(p,NULL)&&ts_valid_dir(p);}
static BYTE contents[TOOL_BLOCK+17];
static BOOL put(const wchar_t *p,const BYTE *buf,DWORD size){HANDLE h=CreateFileW(p,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);if(h==INVALID_HANDLE_VALUE)return FALSE;DWORD n=0;BOOL ok=WriteFile(h,buf,size,&n,NULL)&&n==size;CloseHandle(h);return ok;}
static BOOL has(const wchar_t *p,const BYTE *buf,DWORD size){HANDLE h=ts_open(p,FALSE);if(h==INVALID_HANDLE_VALUE)return FALSE;BYTE *b=HeapAlloc(GetProcessHeap(),0,(SIZE_T)size+1);DWORD n=0;BOOL ok=b&&ReadFile(h,b,size+1,&n,NULL)&&n==size&&!memcmp(b,buf,n);if(b)HeapFree(GetProcessHeap(),0,b);CloseHandle(h);return ok;}
typedef struct {ToolWire *w;const wchar_t *root;BOOL ok;} SendCtx;
static DWORD WINAPI send_worker(void *arg){SendCtx *c=arg;ToolSender s={0};s.wire=c->w;s.data=HeapAlloc(GetProcessHeap(),0,TOOL_BLOCK);BOOL ok=s.data&&tool_send_tree(&s,c->root,L"",0)&&s.top==4&&s.files==3;if(s.data)HeapFree(GetProcessHeap(),0,s.data);c->ok=ok&&tool_code(c->w,TF_END,TOOL_OK);if(!c->ok)tool_code(c->w,TF_ABORT,TOOL_FAIL);return c->ok?0:1;}
int main(int argc,char **argv){
 (void)argv;BOOL scoped=argc>1;
 for(unsigned i=0;i<sizeof(contents);i++)contents[i]=(BYTE)(i%251);
 wchar_t temp[MAX_PATH],unique[MAX_PATH],root[TS_PATH],actual[TS_PATH];CHECK(GetTempPathW(MAX_PATH,temp)&&GetTempFileNameW(temp,L"PH4",0,unique)&&DeleteFileW(unique)&&CreateDirectoryW(unique,NULL));
 HANDLE h=CreateFileW(unique,FILE_READ_ATTRIBUTES,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);CHECK(h!=INVALID_HANDLE_VALUE);DWORD len=GetFinalPathNameByHandleW(h,actual,TS_PATH,FILE_NAME_NORMALIZED);CloseHandle(h);CHECK(len>4&&len<TS_PATH&&!wcsncmp(actual,L"\\\\?\\",4)&&!wcscpy_s(root,TS_PATH,actual+4));
 wchar_t src[TS_PATH],incoming[TS_PATH],apps[TS_PATH],backup[TS_PATH];CHECK(ts_join(src,root,L"source")&&make_dir(src)&&ts_join(incoming,root,L"incoming")&&make_dir(incoming)&&ts_join(apps,root,L"Apps")&&make_dir(apps)&&ts_join(backup,root,L"backup")&&make_dir(backup));
 wchar_t apps_root[TS_PATH],xt[TS_PATH],locked_path[TS_PATH];HANDLE locked=INVALID_HANDLE_VALUE;
 CHECK(!wcscpy_s(apps_root,TS_PATH,apps));
 if(scoped){CHECK(ts_join(xt,apps_root,L"XT")&&make_dir(xt)&&ts_join(locked_path,xt,L"XT.exe")&&put(locked_path,(const BYTE*)"locked XT",9));
  locked=CreateFileW(locked_path,GENERIC_READ,0,NULL,OPEN_EXISTING,0,NULL);CHECK(locked!=INVALID_HANDLE_VALUE);
  CHECK(ts_join(apps,apps_root,L"TINKER")&&make_dir(apps));}
 wchar_t path[TS_PATH],nested[TS_PATH];CHECK(ts_join(path,src,L"任意 TOOL")&&make_dir(path)&&ts_join(nested,path,L"nested")&&make_dir(nested)&&ts_join(path,nested,L"配置.bin")&&put(path,contents,sizeof(contents)));
 CHECK(ts_join(path,src,L"Empty folder")&&make_dir(path)&&ts_join(path,src,L"README.txt")&&put(path,(const BYTE*)"readme",6));
 CHECK(ts_join(path,src,L"empty.bin")&&put(path,(const BYTE*)"",0));
 /* Existing same-name, same-size old versions plus a local-only account file. */
 BYTE old[sizeof(contents)];memcpy(old,contents,sizeof(old));old[0]^=1;
 CHECK(ts_join(path,apps,L"任意 TOOL")&&make_dir(path)&&ts_join(nested,path,L"nested")&&make_dir(nested)&&ts_join(path,nested,L"配置.bin")&&put(path,old,sizeof(old)));
 CHECK(ts_join(path,nested,L"local-only.ini")&&put(path,(const BYTE*)"private",7));
 CHECK(ts_join(path,apps,L"README.txt")&&put(path,(const BYTE*)"OLD!!!",6));
 CHECK(ts_join(path,apps,L"Empty folder")&&make_dir(path)&&ts_join(path,apps,L"empty.bin")&&put(path,(const BYTE*)"",0));
 WSADATA ws;CHECK(!WSAStartup(MAKEWORD(2,2),&ws));SOCKET listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);CHECK(listener!=INVALID_SOCKET);
 struct sockaddr_in addr={0};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);CHECK(!bind(listener,(struct sockaddr*)&addr,sizeof(addr))&&!listen(listener,1));int alen=sizeof(addr);CHECK(!getsockname(listener,(struct sockaddr*)&addr,&alen));
 SOCKET client=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);CHECK(client!=INVALID_SOCKET&&!connect(client,(struct sockaddr*)&addr,sizeof(addr)));SOCKET peer=accept(listener,NULL,NULL);CHECK(peer!=INVALID_SOCKET);closesocket(listener);u_long nb=1;CHECK(!ioctlsocket(client,FIONBIO,&nb)&&!ioctlsocket(peer,FIONBIO,&nb));
 BYTE key[32]={1};Reply r={0};r.magic=MAGIC;r.id=44;r.command=CMD_TOOL_SYNC;CHECK(random_bytes(r.server,32)&&random_bytes(r.client,32)&&sign_data(key,&r,(ULONG)offsetof(Reply,tag),r.tag));HANDLE stop=CreateEventW(NULL,TRUE,FALSE,NULL);CHECK(stop);ToolWire m,a;CHECK(tool_wire_open(&m,client,stop,key,&r,TRUE)&&tool_wire_open(&a,peer,stop,key,&r,FALSE));
 DWORD scope=scoped?TOOL_SCOPE_TINKER:TOOL_SCOPE_ALL,received_scope=99;
 CHECK(tool_code(&m,TF_SCOPE,scope)&&tool_read_code(&a,TF_SCOPE,&received_scope,1000)&&received_scope==scope&&tool_scope_valid(received_scope));
 SendCtx ctx={&m,src,FALSE};HANDLE worker=CreateThread(NULL,0,send_worker,&ctx,0,NULL);CHECK(worker);DWORD failure=TOOL_ERR_RECEIVE;ToolManifest manifest;CHECK(tool_manifest_init(&manifest));BOOL received=tool_receive_tree(&a,incoming,make_dir,&failure,&manifest);if(!received)SetEvent(stop);CHECK(WaitForSingleObject(worker,10000)==WAIT_OBJECT_0&&ctx.ok&&received);CloseHandle(worker);
 CHECK(ts_join(path,incoming,L"任意 TOOL\\nested\\配置.bin")&&has(path,contents,sizeof(contents)));CHECK(ts_join(path,incoming,L"Empty folder")&&ts_valid_dir(path));CHECK(ts_join(path,incoming,L"README.txt")&&has(path,(const BYTE*)"readme",6));
 /* Independently verify known SHA-256 for the zero-byte file. */
 const BYTE empty_hash[32]={0xe3,0xb0,0xc4,0x42,0x98,0xfc,0x1c,0x14,0x9a,0xfb,0xf4,0xc8,0x99,0x6f,0xb9,0x24,0x27,0xae,0x41,0xe4,0x64,0x9b,0x93,0x4c,0xa4,0x95,0x99,0x1b,0x78,0x52,0xb8,0x55};
 BOOL empty_found=FALSE;for(unsigned k=0;k<manifest.count;k++)if(!wcscmp(manifest.items[k].path,L"empty.bin")){CHECK(!memcmp(manifest.items[k].digest,empty_hash,32));empty_found=TRUE;}CHECK(empty_found&&manifest.files==3);
 wchar_t bad[TOOL_REL];CHECK(tool_manifest_verify(&manifest,incoming,stop,bad));
 CHECK(tool_manifest_has_file(&manifest,L"任意 TOOL\\nested\\配置.bin")&&!tool_manifest_has_file(&manifest,L"任意 TOOL\\nested\\local-only.ini"));
 CHECK(!tool_manifest_verify(&manifest,apps,stop,bad)&&*bad); /* old content cannot pass */
 const wchar_t *names[]={L"任意 TOOL",L"Empty folder",L"README.txt",L"empty.bin"};
 wchar_t dst[TS_PATH],in[TS_PATH],bak[TS_PATH];uint64_t total=0;unsigned count=0;
 CHECK(ts_join(dst,apps,names[0])&&ts_join(in,incoming,names[0])&&tool_copy_missing(dst,in,0,&total,&count,stop,make_dir));
 CHECK(tool_manifest_verify(&manifest,incoming,stop,bad));
 for(int i=0;i<4;i++){CHECK(ts_join(dst,apps,names[i])&&ts_join(in,incoming,names[i])&&ts_join(bak,backup,names[i])&&ts_swap_item(dst,in,bak,i<2,1));}
 CHECK(tool_manifest_verify(&manifest,apps,stop,bad));
 CHECK(ts_join(path,apps,L"任意 TOOL\\nested\\配置.bin")&&has(path,contents,sizeof(contents)));
 CHECK(ts_join(path,apps,L"任意 TOOL\\nested\\local-only.ini")&&has(path,(const BYTE*)"private",7));
 CHECK(ts_join(path,apps,L"README.txt")&&has(path,(const BYTE*)"readme",6));
 /* Inject same-length stale content after swap; final verification must fail. */
 CHECK(DeleteFileW(path)&&put(path,(const BYTE*)"OLD!!!",6));CHECK(!tool_manifest_verify(&manifest,apps,stop,bad)&&!wcscmp(bad,L"README.txt"));
 CHECK(DeleteFileW(path)&&put(path,(const BYTE*)"readme",6)&&tool_manifest_verify(&manifest,apps,stop,bad));
 /* Undo the entire transaction, verify old bytes and local-only data return. */
 for(int i=3;i>=0;i--){CHECK(ts_join(dst,apps,names[i])&&ts_join(in,incoming,names[i])&&ts_join(bak,backup,names[i])&&ts_restore_item(dst,in,bak,i<2,1));}
 CHECK(ts_join(path,apps,L"README.txt")&&has(path,(const BYTE*)"OLD!!!",6));
 CHECK(ts_join(path,apps,L"任意 TOOL\\nested\\配置.bin")&&has(path,old,sizeof(old)));
 CHECK(!tool_manifest_verify(&manifest,apps,stop,bad)&&tool_manifest_verify(&manifest,incoming,stop,bad));
 tool_manifest_free(&manifest);
 tool_wire_close(&a);tool_wire_close(&m);CloseHandle(stop);closesocket(client);closesocket(peer);WSACleanup();
 /* Clean only files this test created. */
 for(int i=0;i<3;i++){const wchar_t *base=i==0?src:i==1?apps:incoming;
  CHECK(ts_join(path,base,L"任意 TOOL\\nested\\配置.bin")&&DeleteFileW(path));
  if(i!=0)CHECK(ts_join(path,base,L"任意 TOOL\\nested\\local-only.ini")&&DeleteFileW(path));
  CHECK(ts_join(path,base,L"任意 TOOL\\nested")&&RemoveDirectoryW(path));CHECK(ts_join(path,base,L"任意 TOOL")&&RemoveDirectoryW(path));
  CHECK(ts_join(path,base,L"Empty folder")&&RemoveDirectoryW(path));CHECK(ts_join(path,base,L"empty.bin")&&DeleteFileW(path));
  CHECK(ts_join(path,base,L"README.txt")&&DeleteFileW(path));CHECK(RemoveDirectoryW(base));}
 if(scoped){CHECK(CloseHandle(locked)&&has(locked_path,(const BYTE*)"locked XT",9)&&DeleteFileW(locked_path)&&RemoveDirectoryW(xt)&&RemoveDirectoryW(apps_root));}
 CHECK(RemoveDirectoryW(backup)&&RemoveDirectoryW(root));puts("PASS authenticated transfer, source SHA-256, same-name/same-size overwrite, local-only preservation, post-swap tamper, rollback, empty file/directory");return 0;
}
