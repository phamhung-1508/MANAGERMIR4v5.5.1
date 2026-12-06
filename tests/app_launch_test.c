#include <stdio.h>
#include "app_launch_policy.h"
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL at line %d\n",__LINE__);return 1;} } while(0)
int main(void){
 /* Exhaustive gate checks; asserts not disabled in Release. */
 for(int enabled=0;enabled<=1;enabled++)for(int configured=0;configured<=1;configured++)
 for(int blocked=0;blocked<=1;blocked++)for(int tracked=0;tracked<=1;tracked++)
 for(int presence=APP_UNKNOWN;presence<=APP_PRESENT;presence++)for(int elapsed=0;elapsed<=1;elapsed++){
  int expected=enabled&&configured&&!blocked&&!tracked&&presence==APP_ABSENT&&elapsed;
  CHECK(app_may_launch(enabled,configured,blocked,tracked,presence,elapsed?15000:14999)==expected);
 }
 for(int slot=0;slot<3;slot++){
  int launches=0,tracked=0;
  for(int tick=0;tick<120;tick++){
   /* Slow start/hidden window: scan could be absent, retained handle blocks. */
   if(tick==0||tick==60)tracked=0;
   if(app_may_launch(1,1,0,tracked,APP_ABSENT,15000)){launches++;tracked=1;}
  }
  CHECK(launches==2);
  CHECK(!app_may_launch(1,1,0,0,APP_PRESENT,90000));
  CHECK(!app_may_launch(1,1,0,0,APP_UNKNOWN,90000));
 }

 CHECK(app_launch_retry_budget(0)==2u);
 CHECK(app_launch_retry_budget(1)==1u);
 CHECK(app_launch_retry_budget(99)==1u);
 CHECK(app_launch_cooldown_ms(0)==0u);
 CHECK(app_launch_cooldown_ms(1)==15000u);
 CHECK(app_launch_cooldown_ms(2)==60000u);
 CHECK(app_launch_cooldown_ms(9)==60000u);
 puts("app-launch-test PASS");return 0;
}
