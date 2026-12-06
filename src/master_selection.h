#ifndef PH_MASTER_SELECTION_H
#define PH_MASTER_SELECTION_H
#include <wchar.h>
#include <string.h>
#include "device_status.h"
#define PH_ID_NAME_LEN 64
/* Identity used for the view only; not a change to protocol or saved data. */
typedef struct { wchar_t name[PH_ID_NAME_LEN]; unsigned char device[16]; } MasterIdentity;
static inline int master_identity_index(const MasterIdentity *items,int count,const MasterIdentity *key){
 for(int i=0;i<count;i++)if(!memcmp(items[i].device,key->device,16)&&!wcscmp(items[i].name,key->name))return i;
 return -1;
}
static inline int master_range_selected(int row,int a,int b,int additive,int previous){
 if(a>b){int t=a;a=b;b=t;}
 return (a>=0&&row>=a&&row<=b)||(additive&&previous);
}
static inline int master_can_dispatch(int used,int seen,uint64_t now,uint64_t last,uint64_t pending){
 return device_live(used,seen,now,last)&&!pending;
}
#endif
