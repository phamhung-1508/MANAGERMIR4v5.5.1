#include <stdio.h>
#include "master_status.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d\n",__LINE__);return 1;}}while(0)
int main(void){
 const wchar_t *good[]={L"KẾT NỐI",L"ONLINE (0)",L"ONLINE (4)",L"XT BẬT",L"TK BẬT"};
 const wchar_t *bad[]={L"MẤT KẾT NỐI",L"OFFLINE (0)",L"XT TẮT",L"TK TẮT"};
 for(unsigned i=0;i<sizeof(good)/sizeof(*good);i++)CHECK(master_status_kind(good[i])==MASTER_STATUS_GOOD);
 for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++)CHECK(master_status_kind(bad[i])==MASTER_STATUS_BAD);
 CHECK(master_status_kind(L"--")==MASTER_STATUS_NEUTRAL);
 for(int i=0;i<11;i++)CHECK(master_status_column(i)==((i>=3&&i<=6)||i==8||i==9));
 puts("master-status-test PASS");return 0;
}
