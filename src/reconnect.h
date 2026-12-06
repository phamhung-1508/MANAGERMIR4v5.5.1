#ifndef PH_RECONNECT_H
#define PH_RECONNECT_H
#include <stdint.h>
/* Local connection state only. Does not change the persisted Config or wire ABI. */
enum { LINK_NONE=0, LINK_LAN=1, LINK_VPN=2 };
enum { NET_TRY=0, NET_TCP=1, NET_HANDSHAKE=2, NET_AUTH=3 };
static inline int link_route(int linked,int lan_ok,int vpn_ok){return !linked?LINK_NONE:lan_ok?LINK_LAN:vpn_ok?LINK_VPN:LINK_NONE;}
static inline int link_view(int linked,int route){return !linked?0:route==LINK_LAN?1:route==LINK_VPN?2:3;}
static inline int link_error(int route,int lan_error,int vpn_error){return route!=LINK_NONE?NET_TRY:lan_error>vpn_error?lan_error:vpn_error;}
static inline int link_current(uint32_t sent,uint32_t current){return sent==current;}
#endif
