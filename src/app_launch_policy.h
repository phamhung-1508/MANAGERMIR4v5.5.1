#ifndef PH_APP_LAUNCH_POLICY_H
#define PH_APP_LAUNCH_POLICY_H
/* Fail closed: only a complete scan proving absence permits creation. */
enum { APP_UNKNOWN=-1, APP_ABSENT=0, APP_PRESENT=1 };
static inline int app_may_launch(int enabled,int configured,int blocked,int tracked,int presence,unsigned long long elapsed){
 return enabled && configured && !blocked && !tracked && presence==APP_ABSENT && elapsed>=15000ULL;
}
/* Auto-recovery policy for verified Administrator launch. The first failure gets
   one quick retry; repeated failures back off to avoid launch loops. */
static inline unsigned app_launch_retry_budget(unsigned failures){
 return failures?1u:2u;
}
static inline unsigned app_launch_cooldown_ms(unsigned failures){
 return failures>=2u?60000u:(failures?15000u:0u);
}
#endif
