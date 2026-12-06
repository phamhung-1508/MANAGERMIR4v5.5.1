#include "common.h"
#include <wincrypt.h>
#include <sddl.h>
#include <stddef.h>
BOOL random_bytes(void *p,ULONG n){return BCryptGenRandom(NULL,p,n,BCRYPT_USE_SYSTEM_PREFERRED_RNG)==0;}
BOOL sign_data(const BYTE key[32],const void *p,ULONG len,BYTE out[32]){
 BCRYPT_ALG_HANDLE alg=NULL; BCRYPT_HASH_HANDLE hash=NULL; BOOL ok=FALSE;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,BCRYPT_ALG_HANDLE_HMAC_FLAG)!=0) goto done;
 if(BCryptCreateHash(alg,&hash,NULL,0,(PUCHAR)key,32,0)!=0) goto done;
 if(BCryptHashData(hash,(PUCHAR)p,len,0)!=0) goto done;
 ok=BCryptFinishHash(hash,out,32,0)==0;
 done: if(hash) BCryptDestroyHash(hash); if(alg) BCryptCloseAlgorithmProvider(alg,0); return ok;
}
BOOL check_tag(const BYTE key[32],const void *p,ULONG len,const BYTE tag[32]){BYTE expected[32]; unsigned diff=0; if(!sign_data(key,p,len,expected))return FALSE; for(int i=0;i<32;i++)diff|=expected[i]^tag[i]; SecureZeroMemory(expected,32); return diff==0;}
static int hexval(wchar_t c){if(c>=L'0'&&c<=L'9')return c-L'0';if(c>=L'a'&&c<=L'f')return c-L'a'+10;if(c>=L'A'&&c<=L'F')return c-L'A'+10;return -1;}
BOOL key_parse(const wchar_t *s,BYTE out[32]){BYTE b[32]; if(wcslen(s)!=64)return FALSE; for(int i=0;i<32;i++){int a=hexval(s[2*i]),z=hexval(s[2*i+1]);if(a<0||z<0)return FALSE;b[i]=(BYTE)((a<<4)|z);}memcpy(out,b,32);SecureZeroMemory(b,32);return TRUE;}
void key_hex(const BYTE key[32],wchar_t out[65]){const wchar_t *h=L"0123456789abcdef";for(int i=0;i<32;i++){out[2*i]=h[key[i]>>4];out[2*i+1]=h[key[i]&15];}out[64]=0;}
BOOL io_all(SOCKET s,void *data,int len,BOOL sending){char *p=data; ULONGLONG deadline=GetTickCount64()+1800;while(len>0){ULONGLONG now=GetTickCount64();if(now>=deadline)return FALSE;long ms=(long)(deadline-now);struct timeval tv={ms/1000,(ms%1000)*1000};fd_set set;FD_ZERO(&set);FD_SET(s,&set);int r=select(0,sending?NULL:&set,sending?&set:NULL,NULL,&tv);if(r<=0)return FALSE;int n=sending?send(s,p,len,0):recv(s,p,len,0);if(n==SOCKET_ERROR&&WSAGetLastError()==WSAEWOULDBLOCK)continue;if(n<=0)return FALSE;p+=n;len-=n;}return TRUE;}
BOOL valid_ip(const wchar_t *ip){IN_ADDR a;return InetPtonW(AF_INET,ip,&a)==1;}
BOOL trusted_ip(const struct sockaddr_in *a){uint32_t ip=ntohl(a->sin_addr.s_addr);return (ip>>24)==10||(ip>>24)==127||(ip>>20)==0xac1||(ip>>16)==0xc0a8||(ip>>22)==0x191||(ip>>16)==0xa9fe;}
SOCKET connect_ip(const wchar_t *ip){struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_port=htons(PORT);if(InetPtonW(AF_INET,ip,&a.sin_addr)!=1||!trusted_ip(&a))return INVALID_SOCKET;SOCKET s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(s==INVALID_SOCKET)return s;u_long on=1;if(ioctlsocket(s,FIONBIO,&on)){closesocket(s);return INVALID_SOCKET;}if(connect(s,(struct sockaddr*)&a,sizeof(a))==SOCKET_ERROR){if(WSAGetLastError()!=WSAEWOULDBLOCK){closesocket(s);return INVALID_SOCKET;}fd_set wr,ex;FD_ZERO(&wr);FD_ZERO(&ex);FD_SET(s,&wr);FD_SET(s,&ex);struct timeval t={1,200000};int err=0,n=sizeof(err);if(select(0,NULL,&wr,&ex,&t)<=0||getsockopt(s,SOL_SOCKET,SO_ERROR,(char*)&err,&n)||err){closesocket(s);return INVALID_SOCKET;}}return s;}
HWND ctl(HWND p,const wchar_t *cls,const wchar_t *s,DWORD style,int id){HWND h=CreateWindowExW(!wcscmp(cls,L"EDIT")?WS_EX_CLIENTEDGE:0,cls,s,WS_CHILD|WS_VISIBLE|style,0,0,10,10,p,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);SendMessageW(h,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);return h;}
void place(HWND h,int x,int y,int w,int ht){MoveWindow(h,x,y,w>1?w:1,ht>1?ht:1,TRUE);}
void message(HWND h,const wchar_t *s){MessageBoxW(h,s,APP_TITLE,MB_OK|MB_ICONINFORMATION);}
BOOL valid_name(const wchar_t *name){size_t n=wcslen(name);if(!n||n>=NAME_LEN)return FALSE;for(size_t i=0;i<n;i++)if(name[i]<32||name[i]==127)return FALSE;return TRUE;}
/* The agent config must not be writable/readable by unelevated users. */
BOOL save_secret(HKEY root,const wchar_t *sub,const wchar_t *name,const BYTE *data,DWORD n){
 DATA_BLOB in={n,(BYTE*)data},out={0}; HKEY k=NULL; BOOL ok=FALSE;
 PSECURITY_DESCRIPTOR sd=NULL; SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,FALSE};
 if(root==HKEY_LOCAL_MACHINE){
  if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:P(A;;KA;;;SY)(A;;KA;;;BA)",SDDL_REVISION_1,&sd,NULL))return FALSE;
  sa.lpSecurityDescriptor=sd;
 }
 if(!CryptProtectData(&in,L"PhamHung Link",NULL,NULL,NULL,CRYPTPROTECT_UI_FORBIDDEN,&out))goto done;
 if(RegCreateKeyExW(root,sub,0,NULL,0,KEY_SET_VALUE|(sd?WRITE_DAC:0),sd?&sa:NULL,&k,NULL)==ERROR_SUCCESS){
  if(!sd||RegSetKeySecurity(k,DACL_SECURITY_INFORMATION|PROTECTED_DACL_SECURITY_INFORMATION,sd)==ERROR_SUCCESS)
   ok=RegSetValueExW(k,name,0,REG_BINARY,out.pbData,out.cbData)==ERROR_SUCCESS;
  RegCloseKey(k);
 }
 done:if(out.pbData)LocalFree(out.pbData);if(sd)LocalFree(sd);return ok;
}
BOOL load_secret(HKEY root,const wchar_t *sub,const wchar_t *name,BYTE *data,DWORD n){DWORD len=0;if(RegGetValueW(root,sub,name,RRF_RT_REG_BINARY,NULL,NULL,&len)!=ERROR_SUCCESS||len>(ULONGLONG)n+65536||!len)return FALSE;BYTE *p=HeapAlloc(GetProcessHeap(),0,len);if(!p)return FALSE;DATA_BLOB in={len,p},out={0};BOOL ok=FALSE;if(RegGetValueW(root,sub,name,RRF_RT_REG_BINARY,NULL,p,&len)==ERROR_SUCCESS){in.cbData=len;if(CryptUnprotectData(&in,NULL,NULL,NULL,NULL,CRYPTPROTECT_UI_FORBIDDEN,&out)){if(out.cbData==n){memcpy(data,out.pbData,n);ok=TRUE;}SecureZeroMemory(out.pbData,out.cbData);LocalFree(out.pbData);}}HeapFree(GetProcessHeap(),0,p);return ok;}

/* Distinguish absent configuration from a damaged or inaccessible one. */
BOOL secret_exists(HKEY root,const wchar_t *sub,const wchar_t *name){DWORD n=0;LONG rc=RegGetValueW(root,sub,name,RRF_RT_ANY,NULL,NULL,&n);return rc!=ERROR_FILE_NOT_FOUND&&rc!=ERROR_PATH_NOT_FOUND;}
void save_window(HWND h,HKEY root,const wchar_t *sub){WINDOWPLACEMENT w={0};w.length=sizeof(w);if(GetWindowPlacement(h,&w)){if(w.showCmd==SW_SHOWMINIMIZED)w.showCmd=SW_SHOWNORMAL;save_secret(root,sub,L"Window",(BYTE*)&w,sizeof(w));}}
void restore_window(HWND h,HKEY root,const wchar_t *sub){WINDOWPLACEMENT w={0};if(!load_secret(root,sub,L"Window",(BYTE*)&w,sizeof(w))||w.length!=sizeof(w))return;RECT r=w.rcNormalPosition;if(r.right-r.left<400||r.bottom-r.top<300||!MonitorFromRect(&r,MONITOR_DEFAULTTONULL))return;SetWindowPlacement(h,&w);}
