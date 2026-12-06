#define COBJMACROS
#include "setup_task.h"
#include <taskschd.h>
#include <oleauto.h>
#include <sddl.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>
static BOOL xml_escape(const wchar_t *in,wchar_t *out,size_t cap){size_t n=0;for(;*in;in++){const wchar_t *v=*in==L'&'?L"&amp;":*in==L'<'?L"&lt;":*in==L'>'?L"&gt;":NULL;size_t k=v?wcslen(v):1;if(n+k>=cap)return FALSE;if(v)memcpy(out+n,v,k*sizeof(wchar_t));else out[n]=*in;n+=k;}out[n]=0;return TRUE;}
static wchar_t *current_sid(void){HANDLE t=NULL;DWORD n=0;TOKEN_USER *u=NULL;wchar_t *sid=NULL;if(!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&t))return NULL;GetTokenInformation(t,TokenUser,NULL,0,&n);if(n&&(u=HeapAlloc(GetProcessHeap(),0,n))&&GetTokenInformation(t,TokenUser,u,n,&n))ConvertSidToStringSidW(u->User.Sid,&sid);if(u)HeapFree(GetProcessHeap(),0,u);CloseHandle(t);return sid;}
int setup_agent_task(const wchar_t *root,BOOL launch){
 HRESULT hr=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);if(FAILED(hr)){fwprintf(stderr,L"Task COM initialize: 0x%08lX\n",(unsigned long)hr);return 30;}
 ITaskService *svc=NULL;ITaskFolder *folder=NULL;IRegisteredTask *old=NULL,*task=NULL,*verified=NULL;IRunningTask *running=NULL;
 BSTR task_name=NULL,folder_name=NULL,xml=NULL;VARIANT empty,user;VariantInit(&empty);VariantInit(&user);VARIANT_BOOL enabled=VARIANT_TRUE,actual=VARIANT_FALSE;int rc=30;const wchar_t *step=L"Get current user SID";
 wchar_t *sid=current_sid();wchar_t escaped[MAX_PATH*6],doc[4096];if(!sid){hr=E_FAIL;goto done;}
 if(!xml_escape(root,escaped,sizeof(escaped)/sizeof(escaped[0]))){hr=E_INVALIDARG;goto done;}
 step=L"COM security";hr=CoInitializeSecurity(NULL,-1,NULL,NULL,RPC_C_AUTHN_LEVEL_PKT_PRIVACY,RPC_C_IMP_LEVEL_IMPERSONATE,NULL,0,NULL);if(FAILED(hr)&&hr!=RPC_E_TOO_LATE)goto done;
 step=L"Create TaskScheduler";CLSID cls;IID iid;
 #define TRY(x) do{hr=(x);if(FAILED(hr))goto done;}while(0)
 TRY(CLSIDFromProgID(L"Schedule.Service",&cls));TRY(IIDFromString(L"{2FABA4C7-4DA9-4013-9697-20CC3FD40F85}",&iid));TRY(CoCreateInstance(&cls,NULL,CLSCTX_INPROC_SERVER,&iid,(void**)&svc));
 step=L"Connect";TRY(ITaskService_Connect(svc,empty,empty,empty,empty));
 task_name=SysAllocString(L"PhamHungLink-Agent");folder_name=SysAllocString(L"\\");user.vt=VT_BSTR;user.bstrVal=SysAllocString(sid);if(!task_name||!folder_name||!user.bstrVal){hr=E_OUTOFMEMORY;goto done;}
 step=L"Open root folder";TRY(ITaskService_GetFolder(svc,folder_name,&folder));
 step=L"Read previous task";hr=ITaskFolder_GetTask(folder,task_name,&old);
 if(SUCCEEDED(hr)){TRY(IRegisteredTask_get_Enabled(old,&enabled));wprintf(L"Previous task enabled=%d\n",enabled!=VARIANT_FALSE);}
 else if(hr==HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND)||hr==HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND)){wprintf(L"No previous Agent task; default enabled.\n");}
 else goto done;
 step=L"Build task XML";
 if(swprintf_s(doc,sizeof(doc)/sizeof(doc[0]),L"<Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\">"
 L"<RegistrationInfo><Description>Visible PhamHung Link Agent, approved by local administrator</Description></RegistrationInfo>"
 L"<Triggers><LogonTrigger><Enabled>true</Enabled><UserId>%ls</UserId></LogonTrigger></Triggers>"
 L"<Principals><Principal id=\"Agent\"><UserId>%ls</UserId><LogonType>InteractiveToken</LogonType><RunLevel>HighestAvailable</RunLevel></Principal></Principals>"
 L"<Settings><MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy><DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries><StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>"
 L"<StartWhenAvailable>true</StartWhenAvailable><Enabled>%ls</Enabled><Hidden>false</Hidden><ExecutionTimeLimit>PT0S</ExecutionTimeLimit><RestartOnFailure><Interval>PT1M</Interval><Count>99</Count></RestartOnFailure></Settings>"
 L"<Actions Context=\"Agent\"><Exec><Command>%ls\\PhamHung-Agent.exe</Command><WorkingDirectory>%ls</WorkingDirectory></Exec></Actions></Task>",sid,sid,enabled!=VARIANT_FALSE?L"true":L"false",escaped,escaped)<0){hr=E_INVALIDARG;goto done;}
 xml=SysAllocString(doc);if(!xml){hr=E_OUTOFMEMORY;goto done;}
 step=L"Register task";TRY(ITaskFolder_RegisterTask(folder,task_name,xml,TASK_CREATE_OR_UPDATE,user,empty,TASK_LOGON_INTERACTIVE_TOKEN,empty,&task));
 step=L"Verify registered task";TRY(ITaskFolder_GetTask(folder,task_name,&verified));TRY(IRegisteredTask_get_Enabled(verified,&actual));if(actual!=enabled){hr=E_FAIL;goto done;}
 wprintf(L"Agent task registered and verified; enabled=%d\n",actual!=VARIANT_FALSE);rc=0;
 if(launch&&enabled!=VARIANT_FALSE){step=L"Start registered task";hr=IRegisteredTask_Run(verified,empty,&running);if(FAILED(hr)){rc=3;goto done;}}
 hr=S_OK;
 done:if(FAILED(hr))fwprintf(stderr,L"Task %ls failed: HRESULT 0x%08lX\n",step,(unsigned long)hr);
 if(running)IRunningTask_Release(running);if(verified)IRegisteredTask_Release(verified);if(task)IRegisteredTask_Release(task);if(old)IRegisteredTask_Release(old);if(folder)ITaskFolder_Release(folder);if(svc)ITaskService_Release(svc);
 SysFreeString(xml);SysFreeString(task_name);SysFreeString(folder_name);VariantClear(&user);if(sid)LocalFree(sid);CoUninitialize();return rc;
 #undef TRY
}
