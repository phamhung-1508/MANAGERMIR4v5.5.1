#ifndef PH_APP_PROFILE_H
#define PH_APP_PROFILE_H
/* Separate DPAPI values: the V3.5 Config and wire structs are unchanged. */
typedef struct {DWORD version,trial,pending;wchar_t launcher[PATH_LEN],image[PATH_LEN];} AppProfile;
static AppProfile profile[3];
static wchar_t learning[3][PATH_LEN];static DWORD learning_pid[3];static unsigned learning_hits[3];static ULONGLONG learning_since[3];
static const wchar_t *profile_key[]={L"AppIdentity36-X",L"AppIdentity36-T",L"AppIdentity36-G"};
static BOOL profile_launcher_matches(int j,const AppProfile *p){return eq_path(p->launcher,cfg.path[j])||(j==2&&!*p->launcher&&!*cfg.path[j]);}
static BOOL profile_valid(int j){return profile[j].version==1&&profile_launcher_matches(j,&profile[j]);}
static BOOL profile_store(int j,const AppProfile *p){if(!save_secret(HKEY_LOCAL_MACHINE,REG_AGENT,profile_key[j],(const BYTE*)p,sizeof(*p)))return FALSE;profile[j]=*p;return TRUE;}
static AppProfile profile_base(int j){AppProfile p={0};p.version=1;wcscpy_s(p.launcher,PATH_LEN,cfg.path[j]);return p;}
static void profile_load(void){for(int j=0;j<3;j++){AppProfile p={0};if(load_secret(HKEY_LOCAL_MACHINE,REG_AGENT,profile_key[j],(BYTE*)&p,sizeof(p))){p.launcher[PATH_LEN-1]=p.image[PATH_LEN-1]=0;if(p.version==1&&p.trial<=1&&p.pending<=1&&profile_launcher_matches(j,&p))profile[j]=p;}}}
static BOOL profile_permits(int j){return profile_valid(j)&&app_profile_allows(*profile[j].image!=0,profile[j].trial,profile[j].pending);}
static BOOL profile_begin(int j){AppProfile p=profile_valid(j)?profile[j]:profile_base(j);if(!profile_permits(j))return FALSE;p.pending=1;p.trial=0;return profile_store(j,&p);}
static BOOL profile_confirm(int j,const wchar_t *image){AppProfile p=profile_base(j);wcscpy_s(p.image,PATH_LEN,image);return profile_store(j,&p);}
static void learn_reset(int j){learning[j][0]=0;learning_pid[j]=0;learning_hits[j]=0;learning_since[j]=0;}
/* Only called after a committed, verified tool update. One fresh launch is
   authorized; the old runtime image is not used as a launch path. */
static BOOL profile_after_tool_update(int j){
 if(j<0||j>=2)return FALSE;
 if(!*cfg.path[j])return TRUE;
 AppProfile fresh=profile_base(j);fresh.trial=1;
 if(!profile_store(j,&fresh))return FALSE;
 learn_reset(j);return TRUE;
}
static void profile_observe(int j,const wchar_t *image,DWORD pid,BOOL allow_learning){
 if(!*cfg.path[j]||!*image)return;
 BOOL known=profile_valid(j)&&*profile[j].image;
 if(known){
  /* A previously verified image does not need a second learning interval.
     Complete the pending launch on its first verified observation, including
     short-lived sessions. Never replace the saved identity implicitly. */
  if(allow_learning&&profile[j].pending&&eq_path(profile[j].image,image)){
   AppProfile verified=profile[j];verified.pending=0;verified.trial=0;
   if(!profile_store(j,&verified))note(L"Không lưu được xác nhận tiến trình; sẽ thử lại khi tiến trình còn chạy.");
  }
  learn_reset(j);return;
 }
 if(!allow_learning){learn_reset(j);return;}
 if(learning_pid[j]!=pid||!eq_path(learning[j],image)){wcscpy_s(learning[j],PATH_LEN,image);learning_pid[j]=pid;learning_hits[j]=1;learning_since[j]=GetTickCount64();return;}
 if(learning_hits[j]<3)learning_hits[j]++;
 if(learning_hits[j]>=3&&GetTickCount64()-learning_since[j]>=6000&&profile_confirm(j,image))learn_reset(j);
}
#endif
