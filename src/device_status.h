#ifndef PH_DEVICE_STATUS_H
#define PH_DEVICE_STATUS_H
#include <stdint.h>
#define PH_DEVICE_TIMEOUT_MS UINT64_C(12000)
static inline int device_live(int used,int seen,uint64_t now,uint64_t last){
    return used && seen && (now-last)<PH_DEVICE_TIMEOUT_MS;
}
static inline int device_removable(int used,int seen,uint64_t now,uint64_t last){
    return used && !device_live(used,seen,now,last);
}
#endif
