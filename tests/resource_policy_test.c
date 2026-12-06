#include <stdio.h>
#include "resource_policy.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 CHECK(resource_cpu_percent(0,0,0,30,70,30)==70);
 CHECK(resource_cpu_percent(10,20,30,20,30,30)==0);
 CHECK(resource_cpu_percent(0,0,0,0,100,0)==100);
 CHECK(resource_cpu_percent(0,0,0,0,0,0)==PH_UNKNOWN_PERCENT);
 CHECK(resource_cpu_percent(5,5,5,4,5,5)==PH_UNKNOWN_PERCENT);
 CHECK(resource_cpu_percent(0,0,0,99,1,1)==PH_UNKNOWN_PERCENT);
 CHECK(resource_cpu_percent(0,0,0,0,UINT64_MAX,1)==PH_UNKNOWN_PERCENT);
 CHECK(resource_color(64)==1&&resource_color(65)==2&&resource_color(84)==2&&resource_color(85)==3&&resource_color(100)==3&&resource_color(PH_UNKNOWN_PERCENT)==0);
 CHECK(resource_data_valid(50,70,7,10,1));CHECK(resource_data_valid(PH_UNKNOWN_PERCENT,PH_UNKNOWN_PERCENT,0,0,0));
 CHECK(!resource_data_valid(101,50,5,10,0));CHECK(!resource_data_valid(1,1,11,10,0));CHECK(!resource_data_valid(1,1,0,0,0));CHECK(!resource_data_valid(1,1,1,2,2));
 int order[PH_COLUMN_COUNT];for(int i=0;i<PH_COLUMN_COUNT;i++)order[i]=i;CHECK(resource_column_order_valid(order,PH_COLUMN_COUNT));
 int a=order[0];order[0]=order[13];order[13]=a;CHECK(resource_column_order_valid(order,PH_COLUMN_COUNT));order[1]=order[0];CHECK(!resource_column_order_valid(order,PH_COLUMN_COUNT));order[1]=-1;CHECK(!resource_column_order_valid(order,PH_COLUMN_COUNT));
 int old14[14];for(int i=0;i<14;i++)old14[i]=13-i;CHECK(resource_column_order_valid(old14,14));old14[0]=14;CHECK(!resource_column_order_valid(old14,14));
 int old[13];for(int i=0;i<13;i++)old[i]=i;CHECK(resource_column_order_valid(old,13));CHECK(!resource_column_order_valid(old,12));
 unsigned char nonce[32];memset(nonce,0xA5,sizeof(nonce));CHECK(!resource_challenge(nonce));resource_mark_challenge(nonce);CHECK(resource_challenge(nonce));for(int i=16;i<32;i++)CHECK(nonce[i]==0xA5);nonce[4]^=1;CHECK(!resource_challenge(nonce));
 CHECK(!resource_command(12)&&!resource_command(13)&&resource_command(14)&&resource_command(15)&&resource_command(16)&&!resource_command(17));
 puts("PASS resource metrics, column order, protocol capability and command IDs");return 0;
}
