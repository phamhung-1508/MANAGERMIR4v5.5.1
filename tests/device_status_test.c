#include "device_status.h"
#include <stdio.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 CHECK(!device_removable(0,0,0,0));
 CHECK(device_removable(1,0,0,0)); /* restored cache, no live report */
 CHECK(!device_removable(1,1,12999,1000));
 CHECK(device_removable(1,1,13000,1000));
 CHECK(device_removable(1,1,13001,1000));
 CHECK(!device_removable(1,1,13001,13001)); /* heartbeat after confirmation */
 CHECK(device_live(1,1,5,UINT64_MAX-3));
 puts("device-status-test OK");return 0;
}
