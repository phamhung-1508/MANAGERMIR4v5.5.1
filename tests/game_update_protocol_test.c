#include "game_update_protocol.h"
#include "vram_wire.h"
#include "resource_policy.h"
#include "tool_sync_policy.h"
#include "render_scale.h"
#include <stdio.h>
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
static int rs_tests(void){
 unsigned char nonce[32],before[32];for(unsigned i=0;i<32;i++)nonce[i]=(unsigned char)(i+1);memcpy(before,nonce,32);
 CHECK(!rs_peer(nonce));rs_mark_client(nonce);CHECK(rs_peer(nonce)&&!memcmp(nonce+8,before+8,24));nonce[3]^=1;CHECK(!rs_peer(nonce));
 const unsigned fps[]={3,5,8,10,20,30,60,0};
 for(unsigned i=0;i<8;i++){unsigned a=99,b=99;CHECK(rs_decode(RS_APPLY_FIRST+i,&a)&&rs_decode(RS_RESTORE_FIRST+i,&b)&&a==fps[i]&&b==fps[i]);}
 for(unsigned c=0;c<64;c++){unsigned v=123;CHECK(rs_is_command(c)==(c>=20&&c<=35));if(!rs_is_command(c)){CHECK(!rs_decode(c,&v)&&v==123);}}
 CHECK(RS_APPLY_FIRST==CMD_GAME_STOP+1);CHECK(RS_CMD_MAX==35);
 for(unsigned a=0;a<=120;a++){CHECK(rs_valid_scale(a)==(a==1||(a>=5&&a<=100&&a%5==0)));int valid=0;for(unsigned i=0;i<8;i++)if(fps[i]==a)valid=1;CHECK(rs_valid_fps(a)==valid);}
 for(unsigned a=1;a<=100;a++)if(rs_valid_scale(a))for(unsigned i=0;i<8;i++){char z[32];int n=snprintf(z,sizeof(z),"%u %u",a,fps[i]);unsigned x=0,y=0;CHECK(n>0&&rs_parse(z,(unsigned)n,&x,&y)&&x==a&&y==fps[i]);}
 const char *bad[]={"","100","100 11","2 10","100 -1","100 10 20","10010","100 10x","100 10.0","0000 10","101 10","100\t","100 1000"};
 for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);i++){unsigned a=111,b=222;CHECK(!rs_parse(bad[i],(unsigned)strlen(bad[i]),&a,&b)&&a==111&&b==222);}
 unsigned a=0,b=0;CHECK(rs_parse(" 100\t0\r\n",(unsigned)strlen(" 100\t0\r\n"),&a,&b)&&a==100&&b==0);char longbuf[64];memset(longbuf,' ',sizeof(longbuf));memcpy(longbuf,"100 10",6);CHECK(!rs_parse(longbuf,sizeof(longbuf),&a,&b));
 /* Exhaustive 5 x 3 x 2 x 2 x 2 x 2 plans (240 combinations). */
 for(int action=0;action<=RS_UNINSTALL;action++)for(int dll=0;dll<=RS_FOREIGN;dll++)for(int cfg=0;cfg<2;cfg++)for(int valid=0;valid<2;valid++)for(int running=0;running<2;running++)for(int cold=0;cold<2;cold++){
  int plan=rs_plan(action,dll,cfg,valid,running,cold);
  if(dll==RS_FOREIGN)CHECK(plan==RS_REFUSE);
  if(action==RS_REMOTE_FPS||action==RS_LOCAL_RESTORE)CHECK(plan==(dll==RS_OWNED&&valid?RS_WRITE:RS_REFUSE));
  if(plan==RS_INSTALL)CHECK(dll==RS_MISSING&&!cfg&&!running&&cold&&(action==RS_GRAPHICS||action==RS_LOCAL_APPLY));
  if(plan==RS_REMOVE)CHECK(dll==RS_OWNED&&!running&&cold&&action==RS_UNINSTALL);
  if(action==RS_GRAPHICS&&(running||!cold))CHECK(plan==RS_REFUSE);
  if(action==RS_UNINSTALL)CHECK(plan==(dll==RS_OWNED&&!running&&cold?RS_REMOVE:RS_REFUSE));
 }
 return 0;
}
int main(void){
 int rs=rs_tests();if(rs)return rs;
 unsigned char n[32]={0};resource_mark_challenge(n);tool_mark(n);CHECK(!gu_challenge(n));gu_mark(n);CHECK(gu_challenge(n)&&gu_v2_challenge(n)&&tool_challenge(n)&&resource_challenge(n));memcpy(n+20,"G45!",4);CHECK(gu_challenge(n)&&!gu_v2_challenge(n));
 CHECK(CMD_GAME_UPDATE!=CMD_TOOL_SYNC&&CMD_GAME_STOP!=CMD_TOOL_SYNC&&CMD_GAME_STOP!=CMD_GAME_UPDATE);
 for(unsigned s=0;s<=GU_INTERRUPTED;s++){
  int busy=s==GU_CLOSING||s==GU_RUNNING||(s>=GU_LAUNCHER&&s<=GU_STOPPING);
  for(unsigned m=0;m<=1;m++){uint32_t v=gu_pack(m,s),legacy=gu_legacy(v);CHECK(gu_mode_valid(v));CHECK(v&GU_V2_BIT);CHECK(gu_state(v)==s);CHECK((v&1u)==m);CHECK(resource_data_valid(20,30,30,100,v&1u));CHECK(!(legacy&GU_V2_BIT));CHECK(gu_state(legacy)<=GU_CLEANUP_FAILED);CHECK((legacy&1u)==m);CHECK(gu_mode_valid(legacy));}
  CHECK(gu_busy(s)==busy);CHECK(!gu_auto_allowed(1,s));CHECK(gu_auto_allowed(0,s)==(s==GU_UNAVAILABLE||s==GU_READY));
  for(unsigned cap=0;cap<2;cap++)for(unsigned cmd=0;cmd<=CMD_GAME_STOP;cmd++)CHECK(gu_can_stop(cap,s,cmd)==(cap&&s!=GU_STOPPING&&(cmd==CMD_GAME_UPDATE||(!cmd&&(busy||gu_terminal(s))))));
 }
 CHECK(!gu_mode_valid(0x2000u));CHECK(!gu_mode_valid(0x0900u));CHECK(!gu_mode_valid(2u));CHECK(gu_mode_valid(0));CHECK(gu_state(1)==GU_UNAVAILABLE);
 CHECK(gu_exit_state(0)==GU_DONE);CHECK(gu_exit_state(4)==GU_NO_OCR);CHECK(gu_exit_state(19)==GU_CLEANUP_FAILED);CHECK(gu_exit_state(15)==GU_FAILED);CHECK(gu_exit_state(12)==GU_INTERRUPTED);CHECK(gu_exit_state(25)==GU_INTERRUPTED);CHECK(gu_exit_state(26)==GU_INTERRUPTED);
 CHECK(!gu_window_lost(14999,0,1,0));CHECK(gu_window_lost(15000,0,1,0));CHECK(!gu_window_lost(89999,0,0,0));CHECK(gu_window_lost(90000,0,0,0));CHECK(!gu_window_lost(89999,0,1,1));CHECK(gu_window_lost(90000,0,1,1));
 CHECK(!gu_elapsed(5,UINT32_MAX-4,11));CHECK(gu_elapsed(5,UINT32_MAX-4,10));CHECK(!gu_elapsed(GU_STALL_MS-1,0,GU_STALL_MS));CHECK(gu_elapsed(GU_STALL_MS,0,GU_STALL_MS));
 CHECK(gu_confirm_exit(0,GU_DONE,0)==0);CHECK(gu_confirm_exit(0,GU_GAME_DOWNLOAD,0)==26);CHECK(gu_confirm_exit(0,GU_STOPPED,1)==0);CHECK(gu_confirm_exit(0,GU_STOPPING,1)==26);CHECK(gu_confirm_exit(19,GU_STOPPING,1)==19);
 CHECK(gu_next_spawn(GU_CLOSING,0,0,1)==GU_SPAWN_NONE);CHECK(gu_next_spawn(GU_CLOSING,0,0,0)==GU_SPAWN_UPDATE);
 CHECK(gu_next_spawn(GU_CLOSING,1,0,0)==GU_SPAWN_CLEANUP);CHECK(gu_next_spawn(GU_STOPPING,1,0,1)==GU_SPAWN_NONE);CHECK(gu_next_spawn(GU_STOPPING,1,1,0)==GU_SPAWN_NONE);CHECK(gu_next_spawn(GU_STOPPING,1,0,0)==GU_SPAWN_CLEANUP);CHECK(gu_next_spawn(GU_STOPPED,0,0,0)==GU_SPAWN_NONE);
 CHECK(gu_watch(0,0,0,0,GU_STALL_MS-1)==GU_WATCH_NONE);CHECK(gu_watch(0,0,0,0,GU_STALL_MS)==GU_WATCH_STALL);CHECK(gu_watch(1,0,GU_STOP_GRACE_MS-1,0,GU_STALL_MS)==GU_WATCH_NONE);CHECK(gu_watch(1,0,GU_STOP_GRACE_MS,0,0)==GU_WATCH_STOP);CHECK(gu_watch(1,1,GU_STOP_GRACE_MS,GU_CLEANUP_MS-1,GU_STALL_MS)==GU_WATCH_NONE);CHECK(gu_watch(1,1,0,GU_CLEANUP_MS,0)==GU_WATCH_CLEANUP);
 CHECK(!gu_elapsed(GU_STOP_GRACE_MS-1,0,GU_STOP_GRACE_MS));CHECK(gu_elapsed(GU_STOP_GRACE_MS,0,GU_STOP_GRACE_MS));vram_mark(n);CHECK(vram_challenge(n)&&tool_challenge(n)&&resource_challenge(n));CHECK(vram_report_magic(MAGIC_VRAM_TOOL)&&vram_report_magic(MAGIC_VRAM_RESOURCE)&&!vram_report_magic(MAGIC_TOOL_SYNC));CHECK(sizeof(VramReport)==72);wd_mark(n);CHECK(wd_challenge(n)&&vram_challenge(n)&&tool_challenge(n)&&resource_challenge(n));CHECK(wd_magic(MAGIC_HUNG_TOOL)&&wd_magic(MAGIC_HUNG_RESOURCE)&&!wd_magic(MAGIC_VRAM_TOOL)&&sizeof(HungReport)==72);tool_mark(n);CHECK(!vram_challenge(n)&&tool_challenge(n));return 0;
}
