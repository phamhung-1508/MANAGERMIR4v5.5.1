#include <stdio.h>
#include "app_identity.h"
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL at %d\n",__LINE__);return 1;} } while(0)
int main(void){
 CHECK(app_in_package(L"C:\\Apps\\Any folder\\child.exe",L"c:\\apps\\any folder"));
 CHECK(!app_in_package(L"C:\\Apps\\Any folder2\\child.exe",L"C:\\Apps\\Any folder"));
 CHECK(!app_in_package(L"C:\\Apps\\Any folder",L"C:\\Apps\\Any folder"));
 CHECK(app_game_title(L"Mir4G[1]")&&app_game_title(L"mir4g[1234]"));
 CHECK(!app_game_title(L"Mir4G[]")&&!app_game_title(L"Mir4G[1] other")&&!app_game_title(L"not Mir4G[1]"));
 CHECK(app_game_exe(L"Mir4G.exe")&&app_game_exe(L"Mir4G[4].exe")&&!app_game_exe(L"Mir4Gfake.exe"));
 CHECK(app_game_force_image(L"Mir4G.exe")&&app_game_force_image(L"MirMobile-Win64-Shipping.exe")&&!app_game_force_image(L"notepad.exe"));
 for(int primary=0;primary<2;primary++)for(int title=0;title<2;title++)for(int allowed=0;allowed<2;allowed++)for(int name=0;name<2;name++)CHECK(app_game_may_force(primary,title,allowed,name)==(primary||(title&&allowed&&name)));
 CHECK(app_pick_slot(1,0,0)==0); /* arbitrary saved primary, not launcher name */
 CHECK(app_pick_slot(0,0,2)==1); /* same package + job evidence */
 CHECK(app_pick_slot(0,4,0)==2); CHECK(app_pick_slot(1,0,1)==0);
 CHECK(app_pick_slot(1,2,0)==-1); CHECK(app_pick_slot(0,0,0)==-1);
 for(int known=0;known<2;known++)for(int trial=0;trial<2;trial++)for(int pending=0;pending<2;pending++)CHECK(app_profile_allows(known,trial,pending)==(!pending&&(known||trial)));
 /* Unconfirmed migration, launcher exit, and unknown scan may never relaunch. */
 CHECK(!app_profile_allows(0,0,0)); CHECK(app_profile_allows(0,1,0)); CHECK(!app_profile_allows(0,0,1));
 CHECK(!app_profile_allows(1,0,1));CHECK(app_profile_allows(1,0,0));
 unsigned streak=0;streak=app_absence_next(streak,APP_ABSENT);CHECK(streak==1);streak=app_absence_next(streak,APP_UNKNOWN);CHECK(streak==0);
 streak=app_absence_next(streak,APP_ABSENT);streak=app_absence_next(streak,APP_ABSENT);CHECK(streak==2);CHECK(app_absence_next(streak,APP_PRESENT)==0);
 puts("app-identity-test PASS");return 0;
}
