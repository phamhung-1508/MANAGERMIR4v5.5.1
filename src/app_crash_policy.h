#ifndef PH_APP_CRASH_POLICY_H
#define PH_APP_CRASH_POLICY_H
#include <wchar.h>
#include <stdint.h>
/* The numeric exit code is deliberately not a matching criterion. */
enum { CRASH_NONE, CRASH_EXIT, CRASH_STARTUP };
static inline int crash_title_kind(const wchar_t *title){
 const wchar_t *prefix=L"小叮当";size_t n=wcslen(prefix);
 if(wcsncmp(title,prefix,n))return CRASH_NONE;
 title+=n;if(!*title)return CRASH_EXIT;
 while(*title==L' '||*title==L'·'||*title==L'・'||*title==L'：'||*title==L':'||*title==L'-'||*title==L'　')title++;
 return !wcscmp(title,L"程序异常")?CRASH_STARTUP:CRASH_NONE;
}
static inline int crash_signature(const wchar_t *title,const wchar_t *body){
 int kind=crash_title_kind(title);
 if(kind==CRASH_EXIT&&wcsstr(body,L"小叮当异常退出")&&wcsstr(body,L"退出码")&&wcsstr(body,L"启动诊断.cmd"))return kind;
 if(kind==CRASH_STARTUP&&wcsstr(body,L"程序无法启动或运行已中断")&&wcsstr(body,L"错误类型")&&wcsstr(body,L"错误代码")&&wcsstr(body,L"诊断日志"))return kind;
 return CRASH_NONE;
}
/* Diagnostic only: the code never grants permission to click. */
static inline void crash_extract_code(const wchar_t *body,int kind,wchar_t *out,size_t cap){
 if(!cap)return;out[0]=0;
 const wchar_t *tag=kind==CRASH_EXIT?L"退出码":L"错误代码",*q=wcsstr(body,tag);if(!q)return;q+=wcslen(tag);
 while(*q==L' '||*q==L'\t'||*q==L':'||*q==L'：')q++;
 size_t n=0;if(*q==L'-'&&n+1<cap)out[n++]=*q++;
 int hex=q[0]==L'0'&&(q[1]==L'x'||q[1]==L'X');if(hex&&n+2<cap){out[n++]=*q++;out[n++]=*q++;}
 size_t first=n;while(n+1<cap&&((*q>=L'0'&&*q<=L'9')||(hex&&((*q>=L'a'&&*q<=L'f')||(*q>=L'A'&&*q<=L'F')))))out[n++]=*q++;
 out[n==first?0:n]=0;
}
static inline int crash_can_ack(int enabled,int owner,int native_ok,int dashboard_absent,int scan_complete,unsigned sightings,int unique,int attempted,int limited){
 return enabled&&owner&&native_ok&&dashboard_absent&&scan_complete&&sightings>=2&&unique&&!attempted&&!limited;
}
typedef struct {uint64_t times[5];unsigned count;int limited;} CrashRate;
static inline void crash_prune(CrashRate *r,uint64_t now){unsigned n=0;for(unsigned i=0;i<r->count;i++)if(now-r->times[i]<300000ULL)r->times[n++]=r->times[i];r->count=n;}
static inline unsigned crash_record(CrashRate *r,uint64_t now){crash_prune(r,now);if(r->count<5)r->times[r->count++]=now;if(r->count>=5)r->limited=1;return r->count>=3?60000u:15000u;}
#endif
