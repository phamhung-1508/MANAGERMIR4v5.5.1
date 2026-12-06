#include <stdio.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"Failed line %d: %s\n",__LINE__,#x);return 1;} } while(0)
#include "vram_policy.h"
int main(void){
 const wchar_t *body=L"Out of video memory trying to allocate a texture! Make sure your video card has the minimum required memory, try lowering the resolution and/or closing other applications that are running. Exiting...";
 CHECK(vram_signature(L"Error",body));CHECK(vram_signature(L"错误",body));
 CHECK(vram_signature(L"ERROR",L"  Out of VIDEO memory\r\ntrying to allocate a texture!\nExiting..."));
 CHECK(!vram_signature(L"Notification",body));CHECK(!vram_signature(L"Error",L"Out of video memory trying to allocate a texture! Retry?"));
 CHECK(!vram_signature(L"Error",L"Not out of video memory trying to allocate a texture! Exiting..."));
 CHECK(!vram_signature(L"Error",L"Out of video memory trying to allocate a textureless object. Exiting..."));
 CHECK(!vram_signature(L"Error",L"Out of memory. Exiting..."));
 CHECK(!vram_signature(L"Error",L"Out of video memory trying to allocate a texture! Exiting is optional."));
 CHECK(vram_signature(L"Error",L"Out of video memory trying to allocate a rendering resource. Make sure your video card has the minimum required memory, try lowering the resolution and/or closing other applications that are running. Exiting..."));
 CHECK(!vram_signature(L"Error",L"Out of video memory trying to allocate a rendering resourceful object. Exiting..."));
 CHECK(!vram_signature(L"Error",L"Out of video memory trying to allocate a rendering resource. Retry?"));
 CHECK(vram_action(1,2,5,60099,100)==VRAM_WAIT);CHECK(vram_action(1,2,5,60100,100)==VRAM_CLICK);
 CHECK(vram_ok_label(L"OK")&&vram_ok_label(L"确定")&&vram_ok_label(L"确认"));CHECK(!vram_ok_label(L"Cancel")&&!vram_ok_label(L"Exit game"));
 CHECK(vram_allowed(0,0,1,0,0,0,0));
 for(unsigned mask=0;mask<128;mask++)CHECK(vram_allowed(mask&1,mask&2,!(mask&4),mask&8,mask&16,mask&32,mask&64)==!mask);
 CHECK(vram_action(0,2,0,100,0)==VRAM_WAIT);CHECK(vram_action(1,1,0,100,0)==VRAM_WAIT);
 CHECK(vram_action(1,2,0,100,0)==VRAM_CLICK);CHECK(vram_action(1,2,1,4099,100)==VRAM_WAIT);CHECK(vram_action(1,2,1,4100,100)==VRAM_FALLBACK);CHECK(vram_action(1,2,2,9000,100)==VRAM_CLOSE);CHECK(vram_action(1,2,3,15000,100)==VRAM_SYNC_CLICK);CHECK(vram_action(1,2,4,15000,100)==VRAM_SYSTEM_CLOSE);CHECK(vram_action(1,2,5,15000,100)==VRAM_WAIT);
 CHECK(vram_button_id(1)&&vram_button_id(101)&&vram_button_id(2)&&!vram_button_id(0)&&!vram_button_id(-1)&&!vram_button_id(65536));
 CHECK(vram_command_first(1,0)&&!vram_command_first(1,1)&&!vram_command_first(101,0)&&vram_command_first(101,1));
 CHECK(vram_confirmed(1,1,1,12000,0));CHECK(!vram_confirmed(1,1,1,12001,0));CHECK(!vram_confirmed(0,1,1,1,0));CHECK(!vram_confirmed(1,0,1,1,0));CHECK(!vram_confirmed(1,1,0,1,0));CHECK(vram_count_next(0)==1&&vram_count_next(UINT64_MAX-1)==UINT64_MAX-1);
 WdPolicy p={0};for(uint64_t i=0;i<6;i++)CHECK(!wd_observe(&p,1,i*10000));CHECK(wd_observe(&p,1,60000));CHECK(!wd_observe(&p,0,70000));CHECK(!wd_observe(&p,1,80000));CHECK(!wd_observe(&p,1,100000));CHECK(p.samples==1);CHECK(!wd_observe(&p,1,99999));CHECK(p.samples==1);CHECK(wd_age_ok(1800000000,0)&&!wd_age_ok(1799999999,0)&&!wd_age_ok(0,1));
 return 0;
}
