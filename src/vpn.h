#ifndef PH_VPN_H
#define PH_VPN_H
#include "common.h"
/* Only a dedicated installation, explicitly approved by the local admin,
   can manage the shared Windows Tailscale service. */
BOOL vpn_open(const wchar_t *role,wchar_t *error,size_t cap);
void vpn_close(void);
#endif
