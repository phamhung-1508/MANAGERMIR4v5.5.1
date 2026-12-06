#ifndef PH_VRAM_POLICY_H
#define PH_VRAM_POLICY_H
#include <wchar.h>
#include <wctype.h>
#include <stdint.h>
#include "app_identity.h"
/* Match the observed fatal texture allocation error, not arbitrary OK dialogs.
   The supplied dialog body is English even with a Simplified Chinese button. */
static inline int vram_signature(const wchar_t *title,const wchar_t *body){
 wchar_t normalized[2048];size_t n=0;int space=0;
 if(!app_equal(title,L"Error")&&!app_equal(title,L"错误")&&!app_equal(title,L"錯誤"))return 0;
 for(;*body;body++){
  if(iswspace(*body)){if(n)space=1;continue;}
  if(space){if(n+1>=2048)return 0;normalized[n++]=L' ';space=0;}
  if(n+1>=2048)return 0;
  normalized[n++]=(wchar_t)towlower(*body);
 }
 normalized[n]=0;
 const wchar_t *prefix=L"out of video memory trying to allocate a texture";
 if(!app_prefix(normalized,prefix))prefix=L"out of video memory trying to allocate a rendering resource";
 if(!app_prefix(normalized,prefix))return 0;
 wchar_t tail=normalized[wcslen(prefix)];
 if(tail!=L'!'&&tail!=L'.'&&tail!=L' '&&tail!=0)return 0;
 /* Only a fatal exit prompt, not an advisory about low memory. */
 const wchar_t *end=normalized+n;
 while(end>normalized&&(end[-1]==L'.'||end[-1]==L'!'||end[-1]==L'…'))end--;
 return end-normalized>=8&&end[-8]==L' '&&!wcsncmp(end-7,L"exiting",7);
}
static inline int vram_ok_label(const wchar_t *s){
 return app_equal(s,L"OK")||app_equal(s,L"&OK")||app_equal(s,L"确定")||app_equal(s,L"确认")||app_equal(s,L"確定")||app_equal(s,L"確認");
}
/* A standard message box receives WM_COMMAND/IDOK even in the background.
   For a differently numbered positive button, start with BM_CLICK. */
static inline int vram_button_id(int id){return id>0&&id<=65535;}
static inline int vram_command_first(int id,int fallback){return id==1?!fallback:fallback;}
#define VRAM_RETRY_MS UINT64_C(60000)
#define VRAM_CONFIRM_MS UINT64_C(12000)
#define VRAM_COUNT_UNKNOWN UINT64_MAX
static inline int vram_confirmed(int accepted,int missing,int active,uint64_t now,uint64_t sent){return accepted&&missing&&active&&now>=sent&&now-sent<=VRAM_CONFIRM_MS;}
static inline uint64_t vram_count_next(uint64_t n){return n<UINT64_MAX-1?n+1:n;}
static inline int vram_allowed(int held,int game_busy,int sync_idle,int blocked,int closing,int power,int selecting){
 return !held&&!game_busy&&sync_idle&&!blocked&&!closing&&!power&&!selecting;
}
enum { VRAM_WAIT,VRAM_CLICK,VRAM_FALLBACK,VRAM_CLOSE,VRAM_SYNC_CLICK,VRAM_SYSTEM_CLOSE };
static inline int vram_action(int verified,unsigned sightings,unsigned attempts,uint64_t now,uint64_t sent){
 if(!verified||sightings<2)return VRAM_WAIT;
 if(!attempts)return VRAM_CLICK;
 if(attempts>=5)return now>=sent&&now-sent>=VRAM_RETRY_MS?VRAM_CLICK:VRAM_WAIT;
 if(now>=sent&&now-sent>=4000){if(attempts==1)return VRAM_FALLBACK;if(attempts==2)return VRAM_CLOSE;if(attempts==3)return VRAM_SYNC_CLICK;if(attempts==4)return VRAM_SYSTEM_CLOSE;}
 return VRAM_WAIT;
}
/* V5.6: monotonic consecutive failed probes, never count a sampling gap. */
#define WD_INTERVAL_MS UINT64_C(10000)
#define WD_CONFIRM_MS UINT64_C(60000)
#define WD_GRACE_100NS UINT64_C(1800000000)
#define WD_MAX_GAP_MS UINT64_C(18000)
typedef struct {uint64_t first,last;unsigned samples;} WdPolicy;
static inline int wd_observe(WdPolicy *p,int bad,uint64_t now){
 if(!bad){p->first=p->last=0;p->samples=0;return 0;}
 if(!p->samples||now<p->last||now-p->last>WD_MAX_GAP_MS){p->first=now;p->samples=1;}
 else if(now>p->last&&p->samples<1000)p->samples++;
 p->last=now;
 return p->samples>=7&&now>=p->first&&now-p->first>=WD_CONFIRM_MS;
}
static inline int wd_age_ok(uint64_t now,uint64_t born){return now>=born&&now-born>=WD_GRACE_100NS;}

#endif
