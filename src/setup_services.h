#ifndef PH_SETUP_SERVICES_H
#define PH_SETUP_SERVICES_H
#include <windows.h>
/* Returns 0 only when all four dependency services are running. 12 otherwise. */
int setup_vpn_dependencies(BOOL repair);
#endif
