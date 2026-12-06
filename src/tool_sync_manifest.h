#ifndef PH_TOOL_SYNC_MANIFEST_H
#define PH_TOOL_SYNC_MANIFEST_H
#include "tool_sync_fs.h"
#define TOOL_HASH_BYTES 32u
/* Hash exactly the bytes read by Master. The expected digest travels in an
   authenticated frame; never reconstruct expected hashes from the destination. */
typedef struct {BCRYPT_ALG_HANDLE alg;BCRYPT_HASH_HANDLE hash;} ToolHash;
static void tool_hash_close(ToolHash *h){if(h->hash)BCryptDestroyHash(h->hash);if(h->alg)BCryptCloseAlgorithmProvider(h->alg,0);ZeroMemory(h,sizeof(*h));}
static BOOL tool_hash_open(ToolHash *h){ZeroMemory(h,sizeof(*h));if(BCryptOpenAlgorithmProvider(&h->alg,BCRYPT_SHA256_ALGORITHM,NULL,0)==0&&BCryptCreateHash(h->alg,&h->hash,NULL,0,NULL,0,0)==0)return TRUE;tool_hash_close(h);return FALSE;}
static BOOL tool_hash_data(ToolHash *h,const BYTE *data,DWORD n){return BCryptHashData(h->hash,(PUCHAR)data,n,0)==0;}
static BOOL tool_hash_end(ToolHash *h,BYTE digest[TOOL_HASH_BYTES]){return BCryptFinishHash(h->hash,digest,TOOL_HASH_BYTES,0)==0;}
typedef struct {wchar_t path[TOOL_REL];uint64_t bytes;BOOL dir;BYTE digest[TOOL_HASH_BYTES];} ToolExpected;
typedef struct {ToolExpected *items;unsigned count,files;} ToolManifest;
static void tool_manifest_free(ToolManifest *m){if(m->items)HeapFree(GetProcessHeap(),0,m->items);ZeroMemory(m,sizeof(*m));}
static BOOL tool_manifest_init(ToolManifest *m){ZeroMemory(m,sizeof(*m));m->items=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,(SIZE_T)TOOL_FILE_LIMIT*sizeof(*m->items));return m->items!=NULL;}
static BOOL tool_manifest_add(ToolManifest *m,const wchar_t *rel,BOOL dir,uint64_t bytes,const BYTE *digest){
 if(!m->items||m->count>=TOOL_FILE_LIMIT||!tool_relative(rel)||(!dir&&!digest)||(dir&&bytes))return FALSE;
 ToolExpected *e=&m->items[m->count];if(wcscpy_s(e->path,TOOL_REL,rel))return FALSE;e->dir=dir;e->bytes=bytes;if(!dir){memcpy(e->digest,digest,TOOL_HASH_BYTES);m->files++;}m->count++;return TRUE;
}
static BOOL tool_manifest_has_file(const ToolManifest *m,const wchar_t *rel){for(unsigned i=0;i<m->count;i++)if(!m->items[i].dir&&!_wcsicmp(m->items[i].path,rel))return TRUE;return FALSE;}
static BOOL tool_verify_file(const wchar_t *p,const ToolExpected *e,BYTE *buf,HANDLE stop){
 HANDLE f=ts_open(p,FALSE);if(f==INVALID_HANDLE_VALUE)return FALSE;LARGE_INTEGER len;ToolHash h={0};BYTE digest[TOOL_HASH_BYTES];
 BOOL ok=GetFileSizeEx(f,&len)&&len.QuadPart>=0&&(uint64_t)len.QuadPart==e->bytes&&tool_hash_open(&h);
 for(uint64_t left=e->bytes;ok&&left;){DWORD want=(DWORD)(left>65536u?65536u:left),got=0;ok=WaitForSingleObject(stop,0)==WAIT_TIMEOUT&&ReadFile(f,buf,want,&got,NULL)&&got==want&&tool_hash_data(&h,buf,got);left-=want;}
 if(ok)ok=tool_hash_end(&h,digest)&&!memcmp(digest,e->digest,TOOL_HASH_BYTES);
 tool_hash_close(&h);CloseHandle(f);return ok;
}
/* Verify all source paths, including empty files/dirs, not local-only extras.
   Runs on the network worker, while the UI keeps tool AUTO suspended. */
static BOOL tool_manifest_verify(const ToolManifest *m,const wchar_t *root,HANDLE stop,wchar_t bad[TOOL_REL]){
 bad[0]=0;if(!m->items||!m->count||!ts_valid_dir(root))return FALSE;
 BYTE *buf=HeapAlloc(GetProcessHeap(),0,65536u);if(!buf)return FALSE;BOOL ok=TRUE;
 for(unsigned i=0;i<m->count;i++){const ToolExpected *e=&m->items[i];wchar_t p[TS_PATH];
  if(WaitForSingleObject(stop,0)!=WAIT_TIMEOUT||!ts_parents(root,e->path,p)||!(e->dir?ts_valid_dir(p):tool_verify_file(p,e,buf,stop))){wcscpy_s(bad,TOOL_REL,e->path);ok=FALSE;break;}}
 SecureZeroMemory(buf,65536u);HeapFree(GetProcessHeap(),0,buf);return ok;
}
#endif
