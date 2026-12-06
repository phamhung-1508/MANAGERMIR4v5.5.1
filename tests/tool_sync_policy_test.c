#include <stdio.h>
#include "resource_policy.h"
#include "tool_sync_policy.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 CHECK(tool_relative(L"XT.exe"));CHECK(tool_relative(L"data\\配置\\tool.dll"));CHECK(tool_relative(L"some file.ini"));
 const wchar_t *bad[]={L"",L".\\xt.exe",L"..\\xt.exe",L"a\\..\\b",L"C:\\Windows\\x",L"\\\\server\\share",L"a/b",L"file.exe:stream",L"NUL.txt",L"Con",L"LPT1.txt",L"COM\u00b9.txt",L"abc.",L" abc",L"abc ",L"PROGRA~1\\tool",L"a\\\\b",L"a\\",L"Mir4G.exe",L"Mir4G[12].exe",L"Mir4G12.exe",L"Mir4global.exe",L"MirMobile-Win64-Shipping.exe",L"PhamHung-Agent.exe"};
 for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);i++)CHECK(!tool_relative(bad[i]));
 wchar_t longname[TOOL_REL];for(unsigned i=0;i<TOOL_REL;i++)longname[i]=L'a';CHECK(!tool_relative(longname));
 CHECK(tool_budget(0,TOOL_BYTES_LIMIT,0));CHECK(!tool_budget(TOOL_BYTES_LIMIT,1,0));CHECK(!tool_budget(UINT64_MAX,0,0));CHECK(!tool_budget(0,1,TOOL_FILE_LIMIT));
 unsigned char nonce[32];memset(nonce,0xA5,32);resource_mark_challenge(nonce);CHECK(!tool_challenge(nonce));tool_mark(nonce);CHECK(tool_challenge(nonce)&&resource_challenge(nonce));for(int i=20;i<32;i++)CHECK(nonce[i]==0xA5);
 CHECK(CMD_TOOL_SYNC==17&&!resource_command(CMD_TOOL_SYNC));
 /* All 16 presence combinations: old item and new-only item. */
 const int old_expected[8]={-1,-1,-1,1,-1,0,2,-1};
 const int new_expected[8]={-1,0,-1,-1,3,-1,-1,-1};
 for(int mask=0;mask<8;mask++){int root=!!(mask&4),bak=!!(mask&2),staged=!!(mask&1);CHECK(tool_restore_item(1,root,bak,staged)==old_expected[mask]);CHECK(tool_restore_item(0,root,bak,staged)==new_expected[mask]);}
 CHECK(tool_relative(L"Tinker version 3.1\\data\\config.json"));CHECK(tool_relative(L"XT_NEW\\子目录\\file.dat"));CHECK(tool_relative(L"README.txt"));CHECK(tool_relative(L"Empty folder"));CHECK(tool_relative(L"Mir4global Tools\\data"));
 nonce[18]='7';CHECK(!tool_challenge(nonce));nonce[18]='6';CHECK(!tool_challenge(nonce));nonce[18]='3';CHECK(!tool_challenge(nonce));nonce[18]='2';CHECK(!tool_challenge(nonce));tool_mark(nonce);CHECK(tool_challenge(nonce));
 for(unsigned scope=0;scope<3;scope++)for(int j=0;j<2;j++)for(unsigned success=0;success<2;success++)for(unsigned current=0;current<2;current++){
  CHECK(tool_scope_valid(scope));CHECK(tool_scope_has(scope,j)==(scope==0||scope==(unsigned)j+1));
  CHECK(tool_scope_auto(scope,j,success,current)==(tool_scope_has(scope,j)?success:current));
 }
 CHECK(!tool_scope_valid(3)&&!tool_scope_has(3,0)&&!tool_scope_has(0,-1)&&!tool_scope_has(0,2));
 CHECK(tool_auto_after(1,0)==1&&tool_auto_after(1,1)==1&&tool_auto_after(0,0)==0&&tool_auto_after(0,1)==0);
 puts("PASS tool path policy, limits, capability, rollback plan, auto state");return 0;
}
