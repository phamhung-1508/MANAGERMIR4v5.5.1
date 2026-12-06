#ifndef PH_VPN_RECOVERY_POLICY_H
#define PH_VPN_RECOVERY_POLICY_H
#include <stdint.h>
#include <string.h>
#include <ctype.h>
/* Status is independent of the authenticated PhamHung connection. */
enum { VR_IDLE, VR_CHECKING, VR_MISSING, VR_SERVICE_STOPPED, VR_DISABLED, VR_DEPENDENCY,
 VR_NOSTATE, VR_STARTING, VR_LOGIN, VR_APPROVAL, VR_STOPPED, VR_RUNNING, VR_NOIP,
 VR_UNKNOWN, VR_REPAIRING, VR_LIMIT, VR_FAILED, VR_TCP_OK, VR_TCP_FAIL };
enum { VA_NONE, VA_START, VA_RESTART, VA_UP };
typedef struct { int last; unsigned streak, attempts; uint64_t window, last_attempt; int login_tried; } VpnPolicy;
/* The status command returns JSON with BackendState at the top level. Only
   consume the exact member and known values; do not parse localized prose. */
static inline int vpn_backend(const char *json){
 const char *p=strstr(json,"\"BackendState\""); if(!p)return VR_UNKNOWN;
 p+=strlen("\"BackendState\"");while(isspace((unsigned char)*p))p++;
 if(*p++!=':')return VR_UNKNOWN;
 while(isspace((unsigned char)*p))p++;
 if(*p++!='\"')return VR_UNKNOWN;
 if(!strncmp(p,"Running\"",8))return VR_RUNNING;
 if(!strncmp(p,"NoState\"",8))return VR_NOSTATE;
 if(!strncmp(p,"Starting\"",9))return VR_STARTING;
 if(!strncmp(p,"NeedsLogin\"",11))return VR_LOGIN;
 if(!strncmp(p,"NeedsMachineAuth\"",17))return VR_APPROVAL;
 if(!strncmp(p,"Stopped\"",8))return VR_STOPPED;
 return VR_UNKNOWN;
}
/* Three consecutive bad samples, at most three changes per hour and a two
   minute cooldown. No automatic logout, reset, or service policy changes.
   Login recovery is attempted once per episode, never in a tight loop. */
static inline int vpn_action(VpnPolicy *p,int state,int permitted,int vpn_connected,uint64_t now){
 if(state!=p->last){p->last=state;p->streak=1;}else if(p->streak<100)p->streak++;
 if(state==VR_RUNNING){p->login_tried=0;return VA_NONE;}
 if(!p->attempts||now-p->window>=3600000){p->window=now;p->attempts=0;}
 if(!permitted||vpn_connected||p->streak<3||p->attempts>=3||(p->last_attempt&&now-p->last_attempt<120000))return VA_NONE;
 if(state==VR_SERVICE_STOPPED)return VA_START;
 if(state==VR_NOSTATE)return VA_RESTART;
 if(state==VR_STOPPED)return VA_UP;
 if(state==VR_LOGIN&&!p->login_tried)return VA_UP;
 return VA_NONE;
}
static inline void vpn_attempt(VpnPolicy *p,int state,uint64_t now){if(!p->attempts)p->window=now;p->attempts++;p->last_attempt=now;p->streak=0;if(state==VR_LOGIN)p->login_tried=1;}
#endif
