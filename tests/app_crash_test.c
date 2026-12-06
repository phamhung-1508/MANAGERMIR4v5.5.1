#include <stdio.h>
#include "app_crash_policy.h"
#include "app_launch_policy.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
 const wchar_t *t=L"小叮当";
 const wchar_t *b[]={L"小叮当异常退出，退出码：1。 请打开程序文件夹，运行‘启动诊断.cmd’",L"小叮当异常退出，退出码：3221225501。 启动诊断.cmd",L"小叮当异常退出，退出码：3758096392。 启动诊断.cmd",L"小叮当异常退出，退出码：-9。 启动诊断.cmd"};
 const wchar_t *codes[]={L"1",L"3221225501",L"3758096392",L"-9"};wchar_t code[32];
 for(int i=0;i<4;i++){CHECK(crash_signature(t,b[i])==CRASH_EXIT);crash_extract_code(b[i],CRASH_EXIT,code,32);CHECK(!wcscmp(code,codes[i]));}
 const wchar_t *startup=L"程序无法启动或运行已中断。请完整解压程序包后重试。 错误类型：SEHException 错误代码：0x80004005 诊断日志：startup.log";
 CHECK(crash_signature(L"小叮当 · 程序异常",startup)==CRASH_STARTUP);CHECK(crash_signature(L"小叮当·程序异常",startup)==CRASH_STARTUP);
 crash_extract_code(startup,CRASH_STARTUP,code,32);CHECK(!wcscmp(code,L"0x80004005"));
 CHECK(crash_signature(t,L"更新完成！")==CRASH_NONE);CHECK(crash_signature(t,L"是否退出小叮当？")==CRASH_NONE);CHECK(crash_signature(t,L"小叮当异常退出，退出码：1")==CRASH_NONE);
 CHECK(crash_signature(L"Other",b[0])==CRASH_NONE);CHECK(crash_signature(L"小叮当 · 程序异常",L"错误代码：1")==CRASH_NONE);
 CHECK(crash_can_ack(1,1,1,1,1,2,1,0,0));
 CHECK(!crash_can_ack(0,1,1,1,1,2,1,0,0));CHECK(!crash_can_ack(1,0,1,1,1,2,1,0,0));CHECK(!crash_can_ack(1,1,0,1,1,2,1,0,0));CHECK(!crash_can_ack(1,1,1,0,1,2,1,0,0));CHECK(!crash_can_ack(1,1,1,1,0,2,1,0,0));CHECK(!crash_can_ack(1,1,1,1,1,1,1,0,0));CHECK(!crash_can_ack(1,1,1,1,1,2,0,0,0));CHECK(!crash_can_ack(1,1,1,1,1,2,1,1,0));CHECK(!crash_can_ack(1,1,1,1,1,2,1,0,1));
 CrashRate r={0};CHECK(crash_record(&r,0)==15000);CHECK(crash_record(&r,15000)==15000);CHECK(crash_record(&r,30000)==60000);CHECK(crash_record(&r,90000)==60000);CHECK(crash_record(&r,150000)==60000);CHECK(r.limited);crash_prune(&r,500000);CHECK(r.count==0&&r.limited);
 CHECK(!app_may_launch(1,1,1,0,APP_ABSENT,100000));CHECK(!app_may_launch(1,1,0,1,APP_ABSENT,100000));CHECK(!app_may_launch(1,1,0,0,APP_UNKNOWN,100000));CHECK(app_may_launch(1,1,0,0,APP_ABSENT,15000));
 puts("PASS: crash signatures, ACK guards, cooldown and launch gates");return 0;
}
