/* Linux regression: actual production manifest/verification code, mocked
   Win32 file and CNG wrappers, SHA-256 from OpenSSL EVP. This is not CNG/NTFS. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <wchar.h>
#include <string.h>
#include <openssl/evp.h>
#include "tool_sync_policy.h"
#define PH_TOOL_SYNC_FS_H
#define TS_PATH 1024
#define TRUE 1
#define FALSE 0
#define WAIT_TIMEOUT 258u
#define HEAP_ZERO_MEMORY 8u
#define BCRYPT_SHA256_ALGORITHM L"SHA256"
#define ZeroMemory(p,n) memset(p,0,n)
#define SecureZeroMemory(p,n) memset(p,0,n)
typedef int BOOL;
typedef uint32_t DWORD;
typedef unsigned char BYTE,*PUCHAR;
typedef size_t SIZE_T;
typedef void *HANDLE,*BCRYPT_ALG_HANDLE;
typedef EVP_MD_CTX *BCRYPT_HASH_HANDLE;
typedef struct {long long QuadPart;} LARGE_INTEGER;
#define INVALID_HANDLE_VALUE NULL
#define _wcsicmp wcscasecmp
static int wcscpy_s(wchar_t *d,size_t n,const wchar_t *s){if(wcslen(s)>=n)return 1;wcscpy(d,s);return 0;}
static HANDLE GetProcessHeap(void){return NULL;}
static void *HeapAlloc(HANDLE h,DWORD flags,SIZE_T n){(void)h;return flags?calloc(1,n):malloc(n);}
static BOOL HeapFree(HANDLE h,DWORD flags,void *p){(void)h;(void)flags;free(p);return TRUE;}
static DWORD WaitForSingleObject(HANDLE stop,DWORD ms){(void)ms;return stop?0:WAIT_TIMEOUT;}
static int BCryptOpenAlgorithmProvider(BCRYPT_ALG_HANDLE *a,const wchar_t *id,void *impl,DWORD flags){(void)id;(void)impl;(void)flags;*a=(void*)1;return 0;}
static int BCryptCreateHash(BCRYPT_ALG_HANDLE a,BCRYPT_HASH_HANDLE *h,void *o,DWORD n,void *s,DWORD sn,DWORD flags){(void)a;(void)o;(void)n;(void)s;(void)sn;(void)flags;*h=EVP_MD_CTX_new();return *h&&EVP_DigestInit_ex(*h,EVP_sha256(),NULL)==1?0:-1;}
static int BCryptHashData(BCRYPT_HASH_HANDLE h,PUCHAR p,DWORD n,DWORD flags){(void)flags;return EVP_DigestUpdate(h,p,n)==1?0:-1;}
static int BCryptFinishHash(BCRYPT_HASH_HANDLE h,BYTE *d,DWORD n,DWORD flags){(void)flags;unsigned actual=0;return n==32&&EVP_DigestFinal_ex(h,d,&actual)==1&&actual==n?0:-1;}
static int BCryptDestroyHash(BCRYPT_HASH_HANDLE h){EVP_MD_CTX_free(h);return 0;}
static int BCryptCloseAlgorithmProvider(BCRYPT_ALG_HANDLE a,DWORD flags){(void)a;(void)flags;return 0;}
typedef struct {const wchar_t *name;const BYTE *data;size_t size,pos;BOOL exists,dir,readable;} Node;
static Node fs[64];static unsigned nodes;
static Node *find(const wchar_t *p){for(unsigned i=0;i<nodes;i++)if(fs[i].exists&&!wcscmp(fs[i].name,p))return &fs[i];return NULL;}
static BOOL ts_valid_dir(const wchar_t *p){Node *n=find(p);return n&&n->dir;}
static HANDLE ts_open(const wchar_t *p,BOOL dir){Node *n=find(p);if(!n||n->dir!=dir||!n->readable)return NULL;n->pos=0;return n;}
static BOOL CloseHandle(HANDLE h){(void)h;return TRUE;}
static BOOL GetFileSizeEx(HANDLE h,LARGE_INTEGER *len){len->QuadPart=(long long)((Node*)h)->size;return TRUE;}
static BOOL ReadFile(HANDLE h,BYTE *b,DWORD n,DWORD *got,void *ov){(void)ov;Node *f=h;size_t left=f->size-f->pos;*got=(DWORD)(left<n?left:n);memcpy(b,f->data+f->pos,*got);f->pos+=*got;return TRUE;}
static BOOL ts_parents(const wchar_t *root,const wchar_t *rel,wchar_t out[TS_PATH]){if(!tool_relative(rel)||!ts_valid_dir(root)||swprintf(out,TS_PATH,L"%ls\\%ls",root,rel)<0)return FALSE;for(wchar_t *p=out+wcslen(root)+1;*p;p++)if(*p==L'\\'){*p=0;BOOL ok=ts_valid_dir(out);*p=L'\\';if(!ok)return FALSE;}return TRUE;}
#include "tool_sync_manifest.h"
#define TOOL_COPY_ALL_TEST
#define MOVEFILE_REPLACE_EXISTING 1
#define MOVEFILE_WRITE_THROUGH 8
static BOOL ts_join(wchar_t *out,const wchar_t *a,const wchar_t *b){return swprintf(out,TS_PATH,L"%ls\\%ls",a,b)>0;}
static BOOL ts_missing(const wchar_t *p){return !find(p);}
static wchar_t created[64][TS_PATH];
static Node *add_node(const wchar_t *p,BOOL dir){if(nodes>=64)return NULL;wcscpy(created[nodes],p);Node *n=&fs[nodes];*n=(Node){created[nodes],NULL,0,0,TRUE,dir,TRUE};nodes++;return n;}
static BOOL make_dir(const wchar_t *p){return !find(p)&&add_node(p,TRUE)!=NULL;}
static BOOL safe_acl(wchar_t *p){return find(p)!=NULL;}
static BOOL MoveFileExW(const wchar_t *src,const wchar_t *dst,DWORD flags){(void)flags;Node *a=find(src),*b=find(dst);if(!a||a->dir||(b&&(b->dir||!b->readable)))return FALSE;if(!b)b=add_node(dst,FALSE);if(!b)return FALSE;b->data=a->data;b->size=a->size;a->exists=FALSE;return TRUE;}
#include "tool_sync_all_copy.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
static const BYTE abc_hash[32]={0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
static const BYTE empty_hash[32]={0xe3,0xb0,0xc4,0x42,0x98,0xfc,0x1c,0x14,0x9a,0xfb,0xf4,0xc8,0x99,0x6f,0xb9,0x24,0x27,0xae,0x41,0xe4,0x64,0x9b,0x93,0x4c,0xa4,0x95,0x99,0x1b,0x78,0x52,0xb8,0x55};
int main(void){ToolHash h;BYTE d[32];CHECK(tool_hash_open(&h)&&tool_hash_data(&h,(const BYTE*)"a",1)&&tool_hash_data(&h,(const BYTE*)"bc",2)&&tool_hash_end(&h,d)&&!memcmp(d,abc_hash,32));tool_hash_close(&h);
 ToolManifest m;CHECK(tool_manifest_init(&m));CHECK(tool_manifest_add(&m,L"XT",TRUE,0,NULL)&&tool_manifest_add(&m,L"XT\\XT.exe",FALSE,3,abc_hash)&&tool_manifest_add(&m,L"empty.bin",FALSE,0,empty_hash));
 CHECK(m.count==3&&m.files==2&&tool_manifest_has_file(&m,L"xt\\xt.EXE")&&!tool_manifest_has_file(&m,L"XT")&&!tool_manifest_has_file(&m,L"TINKER.exe"));
 CHECK(!tool_manifest_add(&m,L"..\\x.exe",FALSE,3,abc_hash)&&!tool_manifest_add(&m,L"bad",FALSE,3,NULL));
 fs[0]=(Node){L"Apps",NULL,0,0,TRUE,TRUE,TRUE};fs[1]=(Node){L"Apps\\XT",NULL,0,0,TRUE,TRUE,TRUE};fs[2]=(Node){L"Apps\\XT\\XT.exe",(const BYTE*)"xyz",3,0,TRUE,FALSE,TRUE};fs[3]=(Node){L"Apps\\empty.bin",(const BYTE*)"",0,0,TRUE,FALSE,TRUE};fs[4]=(Node){L"Apps\\local.ini",(const BYTE*)"secret",6,0,TRUE,FALSE,TRUE};nodes=5;
 wchar_t bad[TOOL_REL];CHECK(!tool_manifest_verify(&m,L"Apps",NULL,bad)&&!wcscmp(bad,L"XT\\XT.exe")); /* same names, same sizes, old bytes */
 fs[2].data=(const BYTE*)"abc";CHECK(tool_manifest_verify(&m,L"Apps",NULL,bad));
 fs[2].exists=FALSE;CHECK(!tool_manifest_verify(&m,L"Apps",NULL,bad));fs[2].exists=TRUE;fs[2].readable=FALSE;CHECK(!tool_manifest_verify(&m,L"Apps",NULL,bad));fs[2].readable=TRUE;
 fs[3].size=1;fs[3].data=(const BYTE*)"x";CHECK(!tool_manifest_verify(&m,L"Apps",NULL,bad)&&!wcscmp(bad,L"empty.bin"));fs[3].size=0;
 fs[1].dir=FALSE;CHECK(!tool_manifest_verify(&m,L"Apps",NULL,bad));fs[1].dir=TRUE;
 CHECK(!tool_manifest_verify(&m,L"Apps",(HANDLE)1,bad));CHECK(tool_manifest_verify(&m,L"Apps",NULL,bad));tool_manifest_free(&m);CHECK(!m.items&&!m.count&&!m.files);
 /* Same-size overwrite, locked old file, new folder and file, local-only retained. */
 memset(fs,0,sizeof(fs));nodes=0;
 CHECK(add_node(L"incoming",TRUE)&&add_node(L"Apps",TRUE));
 CHECK(add_node(L"incoming\\XT",TRUE)&&add_node(L"Apps\\XT",TRUE));
 const wchar_t *names[]={L"XT\\old.exe",L"XT\\locked.dll",L"new\\data.bin"};
 CHECK(add_node(L"incoming\\new",TRUE));
 for(unsigned i=0;i<3;i++){wchar_t path[TS_PATH];CHECK(ts_join(path,L"incoming",names[i]));Node *a=add_node(path,FALSE);CHECK(a);a->data=(const BYTE*)"abc";a->size=3;if(i<2){CHECK(ts_join(path,L"Apps",names[i]));Node *b=add_node(path,FALSE);CHECK(b);b->data=(const BYTE*)"xyz";b->size=3;if(i==1)b->readable=FALSE;}}
 CHECK(add_node(L"Apps\\local.ini",FALSE));
 CHECK(tool_manifest_init(&m)&&tool_manifest_add(&m,L"XT",TRUE,0,NULL)&&tool_manifest_add(&m,names[0],FALSE,3,abc_hash)&&tool_manifest_add(&m,names[1],FALSE,3,abc_hash)&&tool_manifest_add(&m,L"new",TRUE,0,NULL)&&tool_manifest_add(&m,names[2],FALSE,3,abc_hash));
 CHECK(tool_manifest_verify(&m,L"incoming",NULL,bad));unsigned copied=0,skipped=0;CHECK(tool_copy_all_run(&m,L"incoming",L"Apps",NULL,&copied,&skipped,safe_acl,make_dir)&&copied==4&&skipped==1);
 CHECK(!memcmp(find(L"Apps\\XT\\old.exe")->data,"abc",3)&&!memcmp(find(L"Apps\\XT\\locked.dll")->data,"xyz",3)&&!memcmp(find(L"Apps\\new\\data.bin")->data,"abc",3)&&find(L"Apps\\local.ini"));
 CHECK(!tool_copy_all_run(&m,L"incoming",L"Apps",(HANDLE)1,&copied,&skipped,safe_acl,make_dir)&&copied==0&&skipped==0);tool_manifest_free(&m);
 puts("PASS production full-copy worker: overwrite, locked skip, new directory, local-only retained, cancellation");
 puts("PASS production manifest + real OpenSSL SHA-256 via mocked Windows I/O: known vectors, all-existing same-size stale file rejected, correct content accepted, missing/unreadable/dir/empty/cancel");return 0;}
