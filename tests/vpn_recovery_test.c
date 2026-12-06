#include <stdio.h>
#include "vpn_recovery_policy.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 CHECK(vpn_backend("{\"BackendState\": \"NoState\"}")==VR_NOSTATE);
 CHECK(vpn_backend("{\"BackendState\":\"Running\"}")==VR_RUNNING);
 CHECK(vpn_backend("{\"BackendState\":\"NeedsLogin\"}")==VR_LOGIN);
 CHECK(vpn_backend("{\"BackendState\":\"NeedsMachineAuth\"}")==VR_APPROVAL);
 CHECK(vpn_backend("{\"BackendState\":\"Stopped\"}")==VR_STOPPED);
 CHECK(vpn_backend("{\"BackendState\":\"Starting\"}")==VR_STARTING);
 CHECK(vpn_backend("{\"BackendState\":\"RunningFake\"}")==VR_UNKNOWN);
 CHECK(vpn_backend("Logged out")==VR_UNKNOWN);
 VpnPolicy p={0};
 CHECK(vpn_action(&p,VR_NOSTATE,1,0,1000)==VA_NONE);
 CHECK(vpn_action(&p,VR_NOSTATE,1,0,16000)==VA_NONE);
 CHECK(vpn_action(&p,VR_NOSTATE,0,0,31000)==VA_NONE);
 CHECK(vpn_action(&p,VR_NOSTATE,1,1,46000)==VA_NONE);
 CHECK(vpn_action(&p,VR_NOSTATE,1,0,61000)==VA_RESTART);
 vpn_attempt(&p,VR_NOSTATE,61000);
 CHECK(vpn_action(&p,VR_NOSTATE,1,0,76000)==VA_NONE);
 CHECK(vpn_action(&p,VR_NOSTATE,1,0,91000)==VA_NONE);
 CHECK(vpn_action(&p,VR_NOSTATE,1,0,106000)==VA_NONE);
 CHECK(vpn_action(&p,VR_NOSTATE,1,0,181000)==VA_RESTART);
 vpn_attempt(&p,VR_NOSTATE,181000);
 CHECK(vpn_action(&p,VR_LOGIN,1,0,301000)==VA_NONE);
 CHECK(vpn_action(&p,VR_LOGIN,1,0,316000)==VA_NONE);
 CHECK(vpn_action(&p,VR_LOGIN,1,0,331000)==VA_UP);
 vpn_attempt(&p,VR_LOGIN,331000);
 CHECK(vpn_action(&p,VR_LOGIN,1,0,4000000)==VA_NONE);
 CHECK(vpn_action(&p,VR_LOGIN,1,0,4015000)==VA_NONE);
 CHECK(vpn_action(&p,VR_LOGIN,1,0,4030000)==VA_NONE);
 CHECK(vpn_action(&p,VR_RUNNING,1,0,4045000)==VA_NONE);
 for(int i=0;i<10;i++)CHECK(vpn_action(&p,VR_APPROVAL,1,0,4060000+i*15000)==VA_NONE);
 for(int i=0;i<10;i++)CHECK(vpn_action(&p,VR_DEPENDENCY,1,0,4300000+i*15000)==VA_NONE);
 for(int i=0;i<10;i++)CHECK(vpn_action(&p,VR_TCP_FAIL,1,0,4500000+i*15000)==VA_NONE);
 VpnPolicy q={0};for(int i=0;i<2;i++)CHECK(vpn_action(&q,VR_SERVICE_STOPPED,1,0,1000+i*15000)==VA_NONE);
 CHECK(vpn_action(&q,VR_SERVICE_STOPPED,1,0,31000)==VA_START);
 puts("vpn recovery policy PASS");return 0;
}
