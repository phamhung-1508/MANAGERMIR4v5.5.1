
#include <stdio.h>
#include <wchar.h>
#include "vpn_key_policy.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL at line %d\n",__LINE__);return 1;}}while(0)
int main(void){
 const struct {const wchar_t *in;int result;const wchar_t *out;} cases[]={
 {L"",0,L""},{L" \t\r\n",0,L""},{L"tskey-auth-TEST_12-abc",1,L"tskey-auth-TEST_12-abc"},
 {L"\t tskey-auth-TEST123 \r\n",1,L"tskey-auth-TEST123"},{L"tskey-auth-",-1,NULL},
 {L"TSKEY-AUTH-a",-1,NULL},{L"tskey-api-abc",-1,NULL},{L"file:C:\\foo",-1,NULL},
 {L"tskey-auth-a\" --reset",-1,NULL},{L"tskey-auth-a b",-1,NULL},{L"tskey-auth-a\nb",-1,NULL},
 {L"tskey-auth-a&b",-1,NULL},{L"tskey-auth-a/../../x",-1,NULL},{L"tskey-auth-a\u4e2d",-1,NULL}
 };
 wchar_t key[VPN_KEY_MAX+2];for(size_t i=0;i<sizeof(cases)/sizeof(*cases);i++){wcscpy(key,cases[i].in);CHECK(vpn_key_normalize(key)==cases[i].result);if(cases[i].out)CHECK(!wcscmp(key,cases[i].out));}
 wcscpy(key,L"tskey-auth-");for(int i=11;i<VPN_KEY_MAX+1;i++)key[i]=L'a';key[VPN_KEY_MAX+1]=0;CHECK(vpn_key_normalize(key)==-1);key[VPN_KEY_MAX]=0;CHECK(vpn_key_normalize(key)==1);
 for(int state=VR_IDLE;state<=VR_TCP_FAIL;state++){
 int expected=VK_PLAN_REFUSE;
 if(state==VR_RUNNING)expected=VK_PLAN_ALREADY;
 else if(state==VR_APPROVAL)expected=VK_PLAN_APPROVAL;
 else if(state==VR_LOGIN||state==VR_STOPPED||state==VR_NOSTATE||state==VR_STARTING)expected=VK_PLAN_APPLY;
 CHECK(vpn_key_plan(state)==expected);
 }
 puts("vpn-key-policy PASS: 16 format cases + all 19 VPN states");return 0;
}
