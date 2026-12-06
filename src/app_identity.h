#ifndef PH_APP_IDENTITY_H
#define PH_APP_IDENTITY_H
#include <wchar.h>
#include <wctype.h>
#include "app_launch_policy.h"
/* Names/titles never identify arbitrary linked applications. */
static inline int app_prefix(const wchar_t *s,const wchar_t *p){while(*p){if(!*s||towlower(*s++)!=towlower(*p++))return 0;}return 1;}
static inline int app_equal(const wchar_t *a,const wchar_t *b){return app_prefix(a,b)&&wcslen(a)==wcslen(b);}
static inline int app_in_package(const wchar_t *path,const wchar_t *dir){size_t n=wcslen(dir);return n&&app_prefix(path,dir)&&path[n]==L'\\'&&path[n+1]!=0;}
static inline int app_game_title(const wchar_t *s){if(!app_prefix(s,L"Mir4G["))return 0;s+=6;if(*s<L'0'||*s>L'9')return 0;while(*s>=L'0'&&*s<=L'9')s++;return *s==L']'&&!s[1];}
static inline int app_game_exe(const wchar_t *s){if(!app_prefix(s,L"Mir4G"))return 0;s+=5;if(*s==L'['){s++;if(*s<L'0'||*s>L'9')return 0;while(*s>=L'0'&&*s<=L'9')s++;if(*s++!=L']')return 0;}else while(*s>=L'0'&&*s<=L'9')s++;return app_equal(s,L".exe");}
/* A title is not sufficient for a destructive operation. A game must have
   a verified configured/profile identity, or a strict Mir4 executable name
   together with its numbered game window and a permitted real image. */
static inline int app_game_force_image(const wchar_t *name){return app_game_exe(name)||app_equal(name,L"MirMobile-Win64-Shipping.exe");}
static inline int app_game_may_force(int primary_verified,int title,int image_allowed,int game_exe){return primary_verified||(title&&image_allowed&&game_exe);}
static inline int app_known_helper(const wchar_t *s){return app_equal(s,L"msedgewebview2.exe")||app_equal(s,L"crashpad_handler.exe");}
static inline unsigned app_absence_next(unsigned old,int presence){return presence==APP_ABSENT?(old<2?old+1:2):0;}
/* Exact profile has precedence, then the launched executable, then a visible
   member of the slot's own job in its package. Ambiguous ownership fails closed. */
static inline int app_pick_slot(unsigned known,unsigned exact,unsigned job){unsigned m=known|exact|job;if(!m||(m&(m-1)))return -1;return m==1?0:m==2?1:m==4?2:-1;}
static inline int app_profile_allows(int known,int trial,int pending){return !pending&&(known||trial);}
/* V5.3 XT-only policy. A package is a local trust boundary, never a
   basename or a window title. Keep all game and manager images excluded. */
static inline int xt_reserved_image(const wchar_t *base){return app_prefix(base,L"Mir4G")||app_game_force_image(base)||app_prefix(base,L"PhamHung-")||app_equal(base,L"Mir4Launcher.exe")||app_equal(base,L"Mir4.exe");}
static inline const wchar_t *xt_dos_path(const wchar_t *p){return app_prefix(p,L"\\\\?\\")?p+4:p;}
static inline int xt_in_root(const wchar_t *image,const wchar_t *root){return app_in_package(xt_dos_path(image),xt_dos_path(root));}
/* This policy is intentionally independent of TOOL MIR opt-in for XT only. */
static inline int xt_job_blocks(int slot,int opt_in,int games_only){return !(games_only&&(slot==0||(slot==1&&opt_in)));}
/* No teardown until stable headless state and startup grace; one attempt per
   headless episode until a visible window or clean exit is observed. */
typedef struct {unsigned long long since;int watching,attempted;} XtRecoveryPolicy;
static inline int xt_recovery_due(XtRecoveryPolicy *p,int allowed,int complete,int known,int running,int visible,int uncertain,unsigned long long now,unsigned long long launch_elapsed){
 if(!allowed||!complete||!known||visible||uncertain||!running){p->watching=0;if(visible||(!running&&complete&&!uncertain))p->attempted=0;return 0;}
 if(!p->watching){p->watching=1;p->since=now;return 0;}
 return !p->attempted&&now-p->since>=30000ULL&&launch_elapsed>=45000ULL;
}
#endif
