#ifndef PH_SETUP_TASK_H
#define PH_SETUP_TASK_H
#include <windows.h>
/* 0 registered/verified; 3 registered but immediate launch failed; 30 failure. */
int setup_agent_task(const wchar_t *root,BOOL launch);
#endif
