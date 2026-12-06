#ifndef PH_FIREWALL_H
#define PH_FIREWALL_H
#include "common.h"
/* Results describe local rule configuration, not end-to-end connectivity. */
typedef struct {
    BOOL lan_ok, vpn_ok, vpn_present, profiles_known, public_active;
    LONG block_profiles;
    HRESULT lan_hr, vpn_hr;
} FirewallReport;
/* Only changes PhamHung-owned allow rules for the installed Master executable. */
int firewall_configure(const wchar_t *master_path, BOOL remove, FirewallReport *out);
/* Interactive, explicit approval for each connected LAN network profile. */
void firewall_offer_private(HWND owner);
#endif
