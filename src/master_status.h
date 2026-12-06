#ifndef PH_MASTER_STATUS_H
#define PH_MASTER_STATUS_H
#include <wchar.h>
enum {MASTER_STATUS_NEUTRAL,MASTER_STATUS_GOOD,MASTER_STATUS_BAD};
static inline int master_status_column(int col){return (col>=3&&col<=6)||col==8||col==9;}
static inline int master_status_kind(const wchar_t *s){
 if(!wcscmp(s,L"KẾT NỐI")||!wcsncmp(s,L"ONLINE",6)||!wcscmp(s,L"XT BẬT")||!wcscmp(s,L"TK BẬT"))return MASTER_STATUS_GOOD;
 if(!wcscmp(s,L"MẤT KẾT NỐI")||!wcsncmp(s,L"OFFLINE",7)||!wcscmp(s,L"XT TẮT")||!wcscmp(s,L"TK TẮT"))return MASTER_STATUS_BAD;
 return MASTER_STATUS_NEUTRAL;
}
#endif
