#include "master_selection.h"
#include <stdio.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 MasterIdentity before[4]={{L"PC-A",{1}},{L"PC-B",{2}},{L"PC-B",{3}},{L"PC-C",{4}}};
 MasterIdentity after[4]={before[2],before[0],{L"PC-D",{2}},before[3]};
 CHECK(master_identity_index(before,4,&after[0])==2);
 CHECK(master_identity_index(before,4,&after[1])==0);
 CHECK(master_identity_index(before,4,&after[2])==-1); /* reused slot/ID with other name */
 CHECK(master_identity_index(after,4,&before[1])==-1); /* selected device removed */
 CHECK(master_identity_index(after,4,&before[2])==0); /* same name, other device */
 CHECK(master_range_selected(2,1,3,0,0));CHECK(master_range_selected(1,3,1,0,0));
 CHECK(!master_range_selected(0,1,3,0,1));CHECK(master_range_selected(0,1,3,1,1));
 CHECK(!master_range_selected(4,1,3,1,0));CHECK(!master_range_selected(0,-1,3,0,0));
 CHECK(master_can_dispatch(1,1,1000,1000,0));
 CHECK(!master_can_dispatch(1,1,1000,1000,7)); /* previous command pending */
 CHECK(!master_can_dispatch(1,1,13000,1000,0)); /* offline while confirming */
 CHECK(!master_can_dispatch(0,1,1000,1000,0)); /* deleted or recycled */
 CHECK(!master_can_dispatch(1,0,1000,1000,0)); /* cached only */
 puts("master-selection-test OK");return 0;
}
