#ifndef PH_TOOL_SYNC_POLICY_H
#define PH_TOOL_SYNC_POLICY_H
#include <stdint.h>
#include <wchar.h>
/* T49 retains the V4.9 tool transfer layout; T51 adds a signed VRAM
   report before the Reply. The tool transfer frames themselves are unchanged. */
#define TOOL_OK 1u
#define TOOL_FAIL 2u
#define TOOL_RECOVERY 3u
#define TOOL_ERR_PERMISSION 4u
#define TOOL_ERR_PATH 5u
#define TOOL_ERR_STALE 6u
#define TOOL_ERR_JOURNAL 7u
#define TOOL_ERR_PROCESS 8u
#define TOOL_ERR_STAGE 9u
#define TOOL_ERR_RECEIVE 10u
#define TOOL_ERR_PLAN 11u
#define TOOL_ERR_SWAP 12u
#define TOOL_ERR_SOURCE 13u
#define TOOL_ERR_VERIFY 14u
#define TOOL_ERR_LAUNCH_PATH 15u
#define CMD_TOOL_SYNC 17
#define MAGIC_TOOL_SYNC 0x50484c39u
#define TOOL_SCOPE_ALL 0u
#define TOOL_SCOPE_XT 1u
#define TOOL_SCOPE_TINKER 2u
#define TOOL_ERR_SCOPE 16u
#define TOOL_ALL_DONE 17u
#define TOOL_ALL_PARTIAL 18u
static inline int tool_scope_valid(unsigned scope){return scope<=TOOL_SCOPE_TINKER;}
static inline int tool_scope_has(unsigned scope,int j){return tool_scope_valid(scope)&&j>=0&&j<2&&(scope==TOOL_SCOPE_ALL||scope==(unsigned)j+1);}
static inline unsigned tool_scope_auto(unsigned scope,int j,int success,unsigned current){return tool_scope_has(scope,j)?(unsigned)!!success:current;}
#define TOOL_REL 480
#define TOOL_TOP_LIMIT 128u
#define TOOL_TOP_NAME 201u
#define TOOL_FILE_LIMIT 10000u
#define TOOL_BYTES_LIMIT (UINT64_C(4)*1024*1024*1024)
#define TOOL_JOB_MS (UINT64_C(60)*60*1000)
#define TOOL_TRANSFER_MS (UINT64_C(30)*60*1000)
static inline wchar_t tool_upper(wchar_t c){return c>=L'a'&&c<=L'z'?c-32:c;}
static inline int tool_eqn(const wchar_t *p,size_t n,const wchar_t *s){if(wcslen(s)!=n)return 0;for(size_t i=0;i<n;i++)if(tool_upper(p[i])!=tool_upper(s[i]))return 0;return 1;}
static inline int tool_starts(const wchar_t *p,size_t n,const wchar_t *s){size_t k=wcslen(s);if(n<k)return 0;for(size_t i=0;i<k;i++)if(tool_upper(p[i])!=tool_upper(s[i]))return 0;return 1;}
/* Permit arbitrary tool folder names, even names mentioning Mir4. Reject
   actual recognized game executable names and the control program binaries. */
static inline int tool_forbidden(const wchar_t *p,size_t n){
 if(tool_eqn(p,n,L"MirMobile-Win64-Shipping.exe")||tool_eqn(p,n,L"Mir4global.exe")||tool_eqn(p,n,L"PhamHung-Agent.exe")||tool_eqn(p,n,L"PhamHung-Master.exe")||tool_eqn(p,n,L"PhamHung-SetupConfig.exe")||tool_eqn(p,n,L"PhamHung-Updater.exe"))return 1;
 if(!tool_starts(p,n,L"Mir4G"))return 0;
 size_t i=5;if(i<n&&p[i]==L'['){i++;size_t first=i;while(i<n&&p[i]>=L'0'&&p[i]<=L'9')i++;if(i==first||i>=n||p[i++]!=L']')return 0;}else while(i<n&&p[i]>=L'0'&&p[i]<=L'9')i++;
 return tool_eqn(p+i,n-i,L".exe");
}
static inline int tool_component(const wchar_t *p,size_t n){
 if(!n||n>200||tool_forbidden(p,n)||p[n-1]==L'.'||p[n-1]==L' '||p[0]==L' ')return 0;
 size_t base=n;for(size_t i=0;i<n;i++){wchar_t c=p[i];if(c<32||c==127||c==L':'||c==L'/'||c==L'\\'||c==L'"'||c==L'<'||c==L'>'||c==L'|'||c==L'?'||c==L'*'||c==L'~')return 0;if(c==L'.'&&base==n)base=i;}
 while(base&&p[base-1]==L' ')base--;
 if(tool_eqn(p,base,L"CON")||tool_eqn(p,base,L"PRN")||tool_eqn(p,base,L"AUX")||tool_eqn(p,base,L"NUL")||tool_eqn(p,base,L"CONIN$")||tool_eqn(p,base,L"CONOUT$"))return 0;
 if(base==4&&(tool_eqn(p,3,L"COM")||tool_eqn(p,3,L"LPT"))&&((p[3]>=L'0'&&p[3]<=L'9')||p[3]==0xb9||p[3]==0xb2||p[3]==0xb3))return 0;
 return 1;
}
/* Paths are relative to the Apps root. No traversal, ADS, short aliases, devices. */
static inline int tool_relative(const wchar_t *p){size_t n=0;while(n<TOOL_REL&&p[n])n++;if(!n||n==TOOL_REL)return 0;size_t start=0;unsigned depth=0;for(size_t i=0;i<=n;i++)if(i==n||p[i]==L'\\'){if(!tool_component(p+start,i-start)||++depth>24)return 0;start=i+1;}return 1;}
static inline int tool_budget(uint64_t total,uint64_t next,unsigned count){return count<TOOL_FILE_LIMIT&&total<=TOOL_BYTES_LIMIT&&next<=TOOL_BYTES_LIMIT-total;}
static inline int tool_challenge(const unsigned char *n){return n[16]=='T'&&n[19]=='!'&&((n[17]=='4'&&n[18]=='9')||(n[17]=='5'&&(n[18]=='1'||n[18]=='6'))); }
static inline void tool_mark(unsigned char *n){n[16]='T';n[17]='4';n[18]='9';n[19]='!';}
/* Per top-level item, including newly introduced files/directories. */
static inline int tool_restore_item(int had,int root,int backup,int staged){
 if(had){if(!backup)return root&&staged?0:-1;if(!root)return staged?1:-1;return staged?-1:2;}
 if(backup)return -1;
 return !root&&staged?0:root&&!staged?3:-1;
}
static inline int tool_auto_after(int success,int old){(void)old;return !!success;}
#endif
