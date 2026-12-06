#ifndef PH_VPN_RECOVERY_H
#define PH_VPN_RECOVERY_H
#include "common.h"
#include "vpn_recovery_policy.h"
/* Agent uses the automatic monitor; both roles use local manual enrollment.
   Mutations require local administrator action/opt-in. */
BOOL vpn_recovery_enabled(void);
BOOL vpn_recovery_enable(BOOL enabled);
int vpn_recovery_probe(HANDLE stop,wchar_t ip[64]);
BOOL vpn_recovery_apply(int action,HANDLE stop);
const wchar_t *vpn_recovery_text(int status);
void vpn_recovery_log(int state,int action,BOOL ok);
/* Manual local enrollment: does not switch an already running profile. */
enum { VK_OK, VK_ALREADY, VK_BUSY, VK_MISSING, VK_DISABLED, VK_SERVICE, VK_APPROVAL, VK_NOT_READY, VK_REJECTED, VK_STORAGE, VK_CLEANUP, VK_CANCELLED };
int vpn_key_apply(const wchar_t *key,HANDLE stop,int *state,wchar_t ip[64]);
#endif
