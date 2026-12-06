#include "reconnect.h"
#include <stdio.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 CHECK(link_route(1,1,1)==LINK_LAN); /* LAN priority */
 CHECK(link_route(1,0,1)==LINK_VPN); /* failover */
 CHECK(link_route(1,0,0)==LINK_NONE); /* outage */
 CHECK(link_route(0,1,1)==LINK_NONE); /* explicit disconnect stays disconnected */
 CHECK(link_route(1,1,0)==LINK_LAN); /* recovery */
 CHECK(link_view(0,LINK_VPN)==0);CHECK(link_view(1,LINK_NONE)==3);
 CHECK(link_view(1,LINK_LAN)==1);CHECK(link_view(1,LINK_VPN)==2);
 CHECK(link_error(LINK_NONE,NET_TCP,NET_HANDSHAKE)==NET_HANDSHAKE);
 CHECK(link_error(LINK_NONE,NET_AUTH,NET_TCP)==NET_AUTH);
 CHECK(link_error(LINK_VPN,NET_TCP,NET_TRY)==NET_TRY);
 CHECK(link_current(7,7));CHECK(!link_current(7,8)); /* stale in-flight result */
 CHECK(!link_current(UINT32_MAX,0));
 puts("reconnect-test OK");return 0;
}
