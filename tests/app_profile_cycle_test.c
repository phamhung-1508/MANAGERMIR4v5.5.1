/* Exercise the actual profile header using an in-memory DPAPI/clock stub. */
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <stdint.h>
#include "app_identity.h"
#define PATH_LEN 128
#define TRUE 1
#define FALSE 0
#define HKEY_LOCAL_MACHINE 0
#define REG_AGENT L"test"
typedef int BOOL;typedef unsigned long DWORD;typedef unsigned char BYTE;typedef unsigned long long ULONGLONG;
static struct {wchar_t path[3][PATH_LEN];} cfg;
static ULONGLONG tick;
static int save_ok=1;
static unsigned char persisted[3][4096];
static size_t persisted_size[3];
static int storage_slot(const wchar_t *k){return app_equal(k,L"AppIdentity36-X")?0:app_equal(k,L"AppIdentity36-T")?1:app_equal(k,L"AppIdentity36-G")?2:-1;}
static BOOL eq_path(const wchar_t *a,const wchar_t *b){return *a&&*b&&app_equal(a,b);}
static ULONGLONG GetTickCount64(void){return tick;}
static void note(const wchar_t *msg){(void)msg;}
static BOOL save_secret(int h,const wchar_t *r,const wchar_t *k,const BYTE *b,size_t n){(void)h;(void)r;int i=storage_slot(k);if(!save_ok||i<0||n>sizeof(persisted[i]))return FALSE;memcpy(persisted[i],b,n);persisted_size[i]=n;return TRUE;}
static BOOL load_secret(int h,const wchar_t *r,const wchar_t *k,BYTE *b,size_t n){(void)h;(void)r;int i=storage_slot(k);if(i<0||n!=persisted_size[i])return FALSE;memcpy(b,persisted[i],n);return TRUE;}
#ifndef _MSC_VER
static int wcscpy_s(wchar_t *d,size_t n,const wchar_t *s){if(wcslen(s)>=n)return 1;wcscpy(d,s);return 0;}
#endif
#include "app_profile.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d\n",__LINE__);return 1;}}while(0)
int main(void){
 wcscpy_s(cfg.path[0],PATH_LEN,L"C:\\Apps\\launcher.exe");
 const wchar_t *image=L"C:\\Apps\\real.exe";
 CHECK(profile_confirm(0,image));
 for(unsigned i=0;i<10;i++){
  CHECK(profile_permits(0));CHECK(profile_begin(0));CHECK(!profile_permits(0));
  /* A single verified scan, before the old six-second interval. */
  tick+=100;profile_observe(0,image,100+i,TRUE);CHECK(profile_permits(0));
  CHECK(profile[0].pending==0&&eq_path(profile[0].image,image));
  /* Simulate app exit and Agent restart with the saved profile. */
  memset(profile,0,sizeof(profile));learn_reset(0);profile_load();CHECK(profile_permits(0));
 }
 CHECK(profile_begin(0));profile_observe(0,L"C:\\Apps\\unrelated.exe",300,TRUE);CHECK(!profile_permits(0));
 profile_observe(0,image,301,FALSE);CHECK(!profile_permits(0));
 save_ok=0;profile_observe(0,image,301,TRUE);CHECK(!profile_permits(0));
 save_ok=1;profile_observe(0,image,301,TRUE);CHECK(profile_permits(0));
 /* New unknown apps still require a stable observation, not a single sighting. */
 AppProfile p=profile_base(0);p.trial=1;CHECK(profile_store(0,&p));CHECK(profile_begin(0));
 learn_reset(0);profile_observe(0,image,400,TRUE);CHECK(!profile_permits(0));
 tick+=2000;profile_observe(0,image,400,TRUE);CHECK(!profile_permits(0));
 tick+=4000;profile_observe(0,image,400,TRUE);CHECK(profile_permits(0));
 /* Verified update resets only selected identity, including stale pending. */
 wcscpy_s(cfg.path[1],PATH_LEN,L"C:\\Apps\\Tinker.exe");
 CHECK(profile_confirm(1,L"C:\\Apps\\Tinker-real.exe"));
 AppProfile other=profile[1];CHECK(profile_begin(0));
 save_ok=0;CHECK(!profile_after_tool_update(0));CHECK(profile[0].pending);
 save_ok=1;CHECK(profile_after_tool_update(0));CHECK(profile_permits(0)&&!profile[0].image[0]);
 CHECK(!memcmp(&other,&profile[1],sizeof(other)));CHECK(!profile_after_tool_update(2));
 memset(profile,0,sizeof(profile));profile_load();CHECK(profile_permits(0));
 CHECK(profile_begin(0));CHECK(!profile_permits(0));
 const wchar_t *new_image=L"C:\\Apps\\real-085.exe";
 profile_observe(0,new_image,501,FALSE);CHECK(!profile_permits(0));
 profile_observe(0,new_image,501,TRUE);tick+=3000;profile_observe(0,new_image,501,TRUE);
 tick+=3000;profile_observe(0,new_image,501,TRUE);CHECK(profile_permits(0)&&eq_path(profile[0].image,new_image));
 CHECK(profile_begin(0));profile_observe(0,new_image,502,TRUE);CHECK(profile_permits(0));
 CHECK(profile_after_tool_update(1));CHECK(profile_permits(1)&&!profile[1].image[0]);
 CHECK(profile_permits(0)&&eq_path(profile[0].image,new_image));
 CHECK(profile_begin(1));memset(profile,0,sizeof(profile));profile_load();CHECK(!profile_permits(1));
 CHECK(profile_after_tool_update(1));CHECK(profile_permits(1));
 /* Failed/ambiguous observation never grants another launch. */
 CHECK(profile_begin(1));profile_observe(1,L"C:\\Apps\\other.exe",900,FALSE);CHECK(!profile_permits(1));
 /* V3.7: recognize-only Mir4 profile survives restart without setting a launcher. */
 CHECK(!*cfg.path[2]);CHECK(profile_confirm(2,L"C:\\Game\\game.exe"));CHECK(profile_valid(2));
 memset(profile,0,sizeof(profile));profile_load();CHECK(profile_valid(2));CHECK(eq_path(profile[2].image,L"C:\\Game\\game.exe"));CHECK(!*cfg.path[2]);
 wcscpy_s(cfg.path[2],PATH_LEN,L"C:\\Apps\\different.exe");CHECK(!profile_valid(2));
 puts("app-profile-cycle-test PASS (10 quick restarts, persistence, failed writes, selected-tool refresh, renamed runtime, one-shot trial)");return 0;
}
