#ifndef PH_VPN_KEY_POLICY_H
#define PH_VPN_KEY_POLICY_H
#include <stddef.h>
#include <wchar.h>
#include "vpn_recovery_policy.h"
/* Case sensitive opaque Tailscale auth key; only remove pasted outer whitespace.
   Do not accept CLI syntax, quotes, file paths, OAuth keys or internal spaces. */
#define VPN_KEY_MAX 512
static inline int vpn_key_normalize(wchar_t *s){
 size_t n=wcslen(s),a=0,b=n;
 while(a<b&&(s[a]==L' '||s[a]==L'\t'||s[a]==L'\r'||s[a]==L'\n'))a++;
 while(b>a&&(s[b-1]==L' '||s[b-1]==L'\t'||s[b-1]==L'\r'||s[b-1]==L'\n'))b--;
 size_t k=b-a;
 if(!k){s[0]=0;return 0;}
 if(k<=11||k>VPN_KEY_MAX||wcsncmp(s+a,L"tskey-auth-",11))return -1;
 for(size_t i=a+11;i<b;i++){wchar_t c=s[i];if(!((c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9')||c==L'-'||c==L'_'))return -1;}
 wmemmove(s,s+a,k);s[k]=0;return 1;
}
enum { VK_PLAN_REFUSE, VK_PLAN_APPLY, VK_PLAN_ALREADY, VK_PLAN_APPROVAL };
static inline int vpn_key_plan(int state){
 if(state==VR_RUNNING)return VK_PLAN_ALREADY;
 if(state==VR_APPROVAL)return VK_PLAN_APPROVAL;
 if(state==VR_LOGIN||state==VR_STOPPED||state==VR_NOSTATE||state==VR_STARTING)return VK_PLAN_APPLY;
 return VK_PLAN_REFUSE;
}
#endif
