#ifndef PH_TOOL_SYNC_WIRE_H
#define PH_TOOL_SYNC_WIRE_H
#include <stddef.h>
#include "tool_sync_policy.h"
#define TOOL_BLOCK 65536u
#define TF_READY 1u
#define TF_DIR 2u
#define TF_FILE 3u
#define TF_DATA 4u
#define TF_END 5u
#define TF_RESULT 6u
#define TF_ABORT 7u
#define TF_HASH 8u
#define TF_SCOPE 9u
#pragma pack(push,1)
typedef struct {uint32_t type,size;uint64_t seq;} ToolHeader;
typedef struct {uint32_t slot;uint64_t bytes;wchar_t path[TOOL_REL];} ToolEntry;
#pragma pack(pop)
typedef struct {SOCKET s;HANDLE stop;ULONGLONG deadline;uint64_t seq;BOOL master;BCRYPT_ALG_HANDLE alg;BCRYPT_KEY_HANDLE key;BYTE *buf;} ToolWire;
static void tool_wire_close(ToolWire *w){if(w->key)BCryptDestroyKey(w->key);if(w->alg)BCryptCloseAlgorithmProvider(w->alg,0);if(w->buf){SecureZeroMemory(w->buf,TOOL_BLOCK);HeapFree(GetProcessHeap(),0,w->buf);}ZeroMemory(w,sizeof(*w));}
static BOOL tool_wire_open(ToolWire *w,SOCKET s,HANDLE stop,const BYTE key[32],const Reply *r,BOOL master){BYTE session[32];ZeroMemory(w,sizeof(*w));w->s=s;w->stop=stop;w->master=master;w->deadline=GetTickCount64()+TOOL_TRANSFER_MS;BOOL ok=FALSE;
 if(!sign_data(key,r,sizeof(*r),session))goto done;
 if(BCryptOpenAlgorithmProvider(&w->alg,BCRYPT_AES_ALGORITHM,NULL,0)!=0||BCryptSetProperty(w->alg,BCRYPT_CHAINING_MODE,(PUCHAR)BCRYPT_CHAIN_MODE_GCM,sizeof(BCRYPT_CHAIN_MODE_GCM),0)!=0||BCryptGenerateSymmetricKey(w->alg,&w->key,NULL,0,session,sizeof(session),0)!=0)goto done;
 w->buf=HeapAlloc(GetProcessHeap(),0,TOOL_BLOCK);ok=w->buf!=NULL;
 done:SecureZeroMemory(session,sizeof(session));if(!ok)tool_wire_close(w);return ok;}
static BOOL tool_io(ToolWire *w,void *data,DWORD len,BOOL sending,DWORD timeout){char *p=data;ULONGLONG until=GetTickCount64()+timeout;while(len){ULONGLONG now=GetTickCount64();if(now>=until||now>=w->deadline||WaitForSingleObject(w->stop,0)!=WAIT_TIMEOUT)return FALSE;fd_set set;FD_ZERO(&set);FD_SET(w->s,&set);struct timeval tv={0,250000};int rc=select(0,sending?NULL:&set,sending?&set:NULL,NULL,&tv);if(rc==0)continue;if(rc<0)return FALSE;int n=sending?send(w->s,p,(int)len,0):recv(w->s,p,(int)len,0);if(n==SOCKET_ERROR&&WSAGetLastError()==WSAEWOULDBLOCK)continue;if(n<=0)return FALSE;p+=n;len-=(DWORD)n;}return TRUE;}
static BOOL tool_crypt(ToolWire *w,ToolHeader *h,BYTE *in,BYTE *out,BYTE tag[16],BOOL sending){BYTE nonce[12]={'P','H','4','3'};nonce[3]=(BYTE)((w->master==sending)?'M':'A');memcpy(nonce+4,&h->seq,8);BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO a;BCRYPT_INIT_AUTH_MODE_INFO(a);a.pbNonce=nonce;a.cbNonce=sizeof(nonce);a.pbAuthData=(BYTE*)h;a.cbAuthData=sizeof(*h);a.pbTag=tag;a.cbTag=16;ULONG got=0;NTSTATUS rc=sending?BCryptEncrypt(w->key,in,h->size,&a,NULL,0,out,h->size,&got,0):BCryptDecrypt(w->key,in,h->size,&a,NULL,0,out,h->size,&got,0);return rc==0&&got==h->size;}
static BOOL tool_send(ToolWire *w,uint32_t type,const void *data,DWORD size){if(!size||size>TOOL_BLOCK)return FALSE;ToolHeader h={type,size,w->seq++};BYTE tag[16];return tool_crypt(w,&h,(BYTE*)data,w->buf,tag,TRUE)&&tool_io(w,&h,sizeof(h),TRUE,30000)&&tool_io(w,w->buf,size,TRUE,30000)&&tool_io(w,tag,16,TRUE,30000);}
static BOOL tool_recv(ToolWire *w,DWORD *type,void *out,DWORD cap,DWORD *size,DWORD wait){ToolHeader h;BYTE tag[16];if(!tool_io(w,&h,sizeof(h),FALSE,wait)||h.seq!=w->seq||!h.size||h.size>cap||h.size>TOOL_BLOCK||!tool_io(w,w->buf,h.size,FALSE,30000)||!tool_io(w,tag,16,FALSE,30000)||!tool_crypt(w,&h,w->buf,out,tag,FALSE))return FALSE;w->seq++;*type=h.type;*size=h.size;return TRUE;}
static BOOL tool_code(ToolWire *w,DWORD type,DWORD code){return tool_send(w,type,&code,sizeof(code));}
static BOOL tool_read_code(ToolWire *w,DWORD expected,DWORD *code,DWORD wait){DWORD t,n;return tool_recv(w,&t,code,sizeof(*code),&n,wait)&&t==expected&&n==sizeof(*code);}
#endif
