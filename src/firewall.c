#define COBJMACROS
#include "firewall.h"
#include <netfw.h>
#include <netlistmgr.h>
#include <oleauto.h>
#include <iphlpapi.h>
#include <netioapi.h>

static const wchar_t *LAN_RULE=L"PhamHungLink-LAN";
static const wchar_t *VPN_RULE=L"PhamHungLink-Tailscale";

static HRESULT object_from_progid(const wchar_t *prog,const wchar_t *iidstr,void **out){
 CLSID cls;IID iid;HRESULT hr=CLSIDFromProgID(prog,&cls);if(FAILED(hr))return hr;
 hr=IIDFromString(iidstr,&iid);if(FAILED(hr))return hr;
 return CoCreateInstance(&cls,NULL,CLSCTX_INPROC_SERVER,&iid,out);
}
static BOOL contains_ts(const wchar_t *s){if(!s)return FALSE;for(;*s;s++)if(!_wcsnicmp(s,L"Tailscale",9))return TRUE;return FALSE;}
static IP_ADAPTER_ADDRESSES *adapters(void){
 ULONG n=16384;
 for(int tries=0;tries<3;tries++){
  if(n>4*1024*1024)return NULL;
  IP_ADAPTER_ADDRESSES *a=HeapAlloc(GetProcessHeap(),0,n);if(!a)return NULL;
  ULONG r=GetAdaptersAddresses(AF_INET,GAA_FLAG_SKIP_ANYCAST|GAA_FLAG_SKIP_MULTICAST|GAA_FLAG_SKIP_DNS_SERVER,NULL,a,&n);
  if(r==NO_ERROR)return a;HeapFree(GetProcessHeap(),0,a);if(r!=ERROR_BUFFER_OVERFLOW)return NULL;
 }return NULL;
}
static BOOL vpn_ip(uint32_t ip){return (ip&0xffc00000u)==0x64400000u;}
static BOOL lan_ip(uint32_t ip){return (ip&0xff000000u)==0x0a000000u||(ip&0xfff00000u)==0xac100000u||(ip&0xffff0000u)==0xc0a80000u;}
static BOOL adapter_ip(IP_ADAPTER_ADDRESSES *a,BOOL vpn,wchar_t ip[32]){
 if(a->OperStatus!=IfOperStatusUp||!a->FriendlyName)return FALSE;
 for(IP_ADAPTER_UNICAST_ADDRESS *u=a->FirstUnicastAddress;u;u=u->Next){
  if(!u->Address.lpSockaddr||u->Address.lpSockaddr->sa_family!=AF_INET)continue;
  struct sockaddr_in *v=(struct sockaddr_in*)u->Address.lpSockaddr;uint32_t x=ntohl(v->sin_addr.s_addr);
  if((vpn?vpn_ip(x):lan_ip(x))&&InetNtopW(AF_INET,&v->sin_addr,ip,32))return TRUE;
 }return FALSE;
}
static BOOL get_vpn_alias(wchar_t alias[256]){
 IP_ADAPTER_ADDRESSES *a=adapters();BOOL ok=FALSE;wchar_t ip[32];if(!a)return FALSE;
 for(IP_ADAPTER_ADDRESSES *i=a;i;i=i->Next)if((contains_ts(i->FriendlyName)||contains_ts(i->Description))&&adapter_ip(i,TRUE,ip)&&wcslen(i->FriendlyName)<256){wcscpy_s(alias,256,i->FriendlyName);ok=TRUE;break;}
 HeapFree(GetProcessHeap(),0,a);return ok;
}
static BOOL one_interface(VARIANT *v,const wchar_t *iface){
 if(!iface)return v->vt==VT_EMPTY||v->vt==VT_NULL;
 if(!(v->vt&VT_ARRAY)||!v->parray||SafeArrayGetDim(v->parray)!=1)return FALSE;
 LONG lo=0,hi=-1;if(FAILED(SafeArrayGetLBound(v->parray,1,&lo))||FAILED(SafeArrayGetUBound(v->parray,1,&hi))||hi!=lo)return FALSE;
 BOOL ok=FALSE;
 if(v->vt==(VT_ARRAY|VT_VARIANT)){VARIANT item;VariantInit(&item);if(SUCCEEDED(SafeArrayGetElement(v->parray,&lo,&item))&&item.vt==VT_BSTR&&item.bstrVal)ok=!_wcsicmp(item.bstrVal,iface);VariantClear(&item);}
 else if(v->vt==(VT_ARRAY|VT_BSTR)){BSTR b=NULL;if(SUCCEEDED(SafeArrayGetElement(v->parray,&lo,&b))&&b)ok=!_wcsicmp(b,iface);SysFreeString(b);}
 return ok;
}
/* Keep rules that are already correct; do not rewrite them on every retry. */
static BOOL matches(INetFwRule *r,const wchar_t *path,const wchar_t *remote,long profiles,const wchar_t *iface){
 BSTR app=NULL,ports=NULL,addr=NULL;VARIANT v;VariantInit(&v);VARIANT_BOOL enabled=VARIANT_FALSE;long protocol=0,p=0;NET_FW_RULE_DIRECTION dir;NET_FW_ACTION action;BOOL ok=FALSE;
 if(FAILED(INetFwRule_get_ApplicationName(r,&app))||!app||_wcsicmp(app,path))goto done;
 if(FAILED(INetFwRule_get_LocalPorts(r,&ports))||!ports||wcscmp(ports,L"47321"))goto done;
 if(FAILED(INetFwRule_get_RemoteAddresses(r,&addr))||!addr)goto done;
 if(_wcsicmp(addr,remote)&&!(iface&&(!_wcsicmp(addr,L"100.64.0.0/255.192.0.0")||!_wcsicmp(addr,L"100.64.0.0/10"))))goto done;
 if(FAILED(INetFwRule_get_Profiles(r,&p))||p!=profiles||FAILED(INetFwRule_get_Protocol(r,&protocol))||protocol!=6||FAILED(INetFwRule_get_Enabled(r,&enabled))||!enabled)goto done;
 if(FAILED(INetFwRule_get_Direction(r,&dir))||dir!=NET_FW_RULE_DIR_IN||FAILED(INetFwRule_get_Action(r,&action))||action!=NET_FW_ACTION_ALLOW)goto done;
 /* LAN is restricted to Private+LocalSubnet; VPN is restricted to its adapter. */
 if(iface&&(FAILED(INetFwRule_get_Interfaces(r,&v))||!one_interface(&v,iface)))goto done;
 ok=TRUE;
 done:SysFreeString(app);SysFreeString(ports);SysFreeString(addr);VariantClear(&v);return ok;
}
static HRESULT ensure_rule(INetFwRules *rules,const wchar_t *name,const wchar_t *path,const wchar_t *remote,long profiles,const wchar_t *iface){
 INetFwRule *r=NULL;BSTR bn=SysAllocString(name),bp=NULL,br=NULL,port=NULL;VARIANT arr;VariantInit(&arr);HRESULT hr=E_OUTOFMEMORY;
 if(!bn)goto done;
 if(SUCCEEDED(INetFwRules_Item(rules,bn,&r))&&r){BOOL ok=matches(r,path,remote,profiles,iface);INetFwRule_Release(r);r=NULL;if(ok){hr=S_OK;goto done;}}
 hr=object_from_progid(L"HNetCfg.FWRule",L"{AF230D27-BABA-4E42-ACED-F524F22CFCE2}",(void**)&r);if(FAILED(hr))goto done;
 bp=SysAllocString(path);br=SysAllocString(remote);port=SysAllocString(L"47321");if(!bp||!br||!port){hr=E_OUTOFMEMORY;goto done;}
 #define SET(x) do{hr=(x);if(FAILED(hr))goto done;}while(0)
 SET(INetFwRule_put_Name(r,bn));SET(INetFwRule_put_ApplicationName(r,bp));SET(INetFwRule_put_Protocol(r,6));SET(INetFwRule_put_LocalPorts(r,port));SET(INetFwRule_put_RemoteAddresses(r,br));SET(INetFwRule_put_Profiles(r,profiles));SET(INetFwRule_put_Direction(r,NET_FW_RULE_DIR_IN));SET(INetFwRule_put_Action(r,NET_FW_ACTION_ALLOW));SET(INetFwRule_put_Enabled(r,VARIANT_TRUE));
 if(iface){VARIANT v;LONG index=0;VariantInit(&v);arr.vt=VT_ARRAY|VT_VARIANT;arr.parray=SafeArrayCreateVector(VT_VARIANT,0,1);if(!arr.parray){arr.vt=VT_EMPTY;hr=E_OUTOFMEMORY;goto done;}v.vt=VT_BSTR;v.bstrVal=SysAllocString(iface);if(!v.bstrVal){hr=E_OUTOFMEMORY;goto done;}hr=SafeArrayPutElement(arr.parray,&index,&v);VariantClear(&v);if(FAILED(hr))goto done;SET(INetFwRule_put_Interfaces(r,arr));}
 hr=INetFwRules_Add(rules,r);
 done:VariantClear(&arr);SysFreeString(bn);SysFreeString(bp);SysFreeString(br);SysFreeString(port);if(r)INetFwRule_Release(r);return hr;
 #undef SET
}
static void remove_rule(INetFwRules *r,const wchar_t *name){BSTR b=SysAllocString(name);if(b){INetFwRules_Remove(r,b);SysFreeString(b);}}
/* Diagnostics only: explicit application Block rules may override our Allow.
   Do not disable/delete system, administrator or group-policy rules. */
static LONG block_profiles(INetFwRules *rules,const wchar_t *path){
 IUnknown *u=NULL;IEnumVARIANT *e=NULL;IID ei,ri;LONG result=0;
 if(FAILED(IIDFromString(L"{00020404-0000-0000-C000-000000000046}",&ei))||FAILED(IIDFromString(L"{AF230D27-BABA-4E42-ACED-F524F22CFCE2}",&ri)))return 0;
 if(FAILED(INetFwRules_get__NewEnum(rules,&u))||!u)return 0;
 if(SUCCEEDED(IUnknown_QueryInterface(u,&ei,(void**)&e))&&e){
  VARIANT v;VariantInit(&v);ULONG fetched=0;
  while(IEnumVARIANT_Next(e,1,&v,&fetched)==S_OK&&fetched==1){
   INetFwRule *r=NULL;
   if(v.vt==VT_DISPATCH&&v.pdispVal)IDispatch_QueryInterface(v.pdispVal,&ri,(void**)&r);
   else if(v.vt==VT_UNKNOWN&&v.punkVal)IUnknown_QueryInterface(v.punkVal,&ri,(void**)&r);
   if(r){NET_FW_ACTION act;NET_FW_RULE_DIRECTION dir;VARIANT_BOOL en;BSTR app=NULL;long p=0,proto=0;
    if(SUCCEEDED(INetFwRule_get_Action(r,&act))&&act==NET_FW_ACTION_BLOCK&&SUCCEEDED(INetFwRule_get_Direction(r,&dir))&&dir==NET_FW_RULE_DIR_IN&&SUCCEEDED(INetFwRule_get_Enabled(r,&en))&&en&&SUCCEEDED(INetFwRule_get_Protocol(r,&proto))&&(proto==6||proto==NET_FW_IP_PROTOCOL_ANY)&&SUCCEEDED(INetFwRule_get_ApplicationName(r,&app))&&app&&!_wcsicmp(path,app)&&SUCCEEDED(INetFwRule_get_Profiles(r,&p)))result|=p;
    SysFreeString(app);INetFwRule_Release(r);
   }VariantClear(&v);VariantInit(&v);
  }VariantClear(&v);IEnumVARIANT_Release(e);
 }IUnknown_Release(u);return result;
}
int firewall_configure(const wchar_t *path,BOOL remove,FirewallReport *out){
 FirewallReport rep={0};rep.lan_hr=rep.vpn_hr=E_FAIL;INetFwPolicy2 *policy=NULL;INetFwRules *rules=NULL;int rc=20;
 HRESULT hr=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);if(FAILED(hr)){rep.lan_hr=rep.vpn_hr=hr;goto finished;}
 hr=object_from_progid(L"HNetCfg.FwPolicy2",L"{98325047-C671-4174-8D81-DEFCD3F03186}",(void**)&policy);if(FAILED(hr)){rep.lan_hr=rep.vpn_hr=hr;goto cleanup;}
 hr=INetFwPolicy2_get_Rules(policy,&rules);if(FAILED(hr)){rep.lan_hr=rep.vpn_hr=hr;goto cleanup;}
 if(remove){remove_rule(rules,LAN_RULE);remove_rule(rules,VPN_RULE);remove_rule(rules,L"PhamHung Link LAN");remove_rule(rules,L"PhamHung Link Tailscale");rc=0;goto cleanup;}
 long current=0;if(SUCCEEDED(INetFwPolicy2_get_CurrentProfileTypes(policy,&current))){rep.profiles_known=TRUE;rep.public_active=(current&NET_FW_PROFILE2_PUBLIC)!=0;}
 rep.lan_hr=ensure_rule(rules,LAN_RULE,path,L"LocalSubnet",NET_FW_PROFILE2_PRIVATE,NULL);rep.lan_ok=SUCCEEDED(rep.lan_hr);
 wchar_t alias[256]=L"";rep.vpn_present=get_vpn_alias(alias);
 if(rep.vpn_present){rep.vpn_hr=ensure_rule(rules,VPN_RULE,path,L"100.64.0.0/10",NET_FW_PROFILE2_ALL,alias);rep.vpn_ok=SUCCEEDED(rep.vpn_hr);}else rep.vpn_hr=HRESULT_FROM_WIN32(ERROR_NOT_READY);
 rep.block_profiles=block_profiles(rules,path);if(rep.profiles_known)rep.block_profiles&=current;rc=rep.lan_ok?(rep.vpn_ok?0:2):20;
 cleanup:if(rules)INetFwRules_Release(rules);if(policy)INetFwPolicy2_Release(policy);CoUninitialize();
 finished:if(out)*out=rep;return rc;
}
/* Identify the exact connected Ethernet/Wi-Fi adapter, not a global profile switch.
   A network profile may contain multiple connections: tell the admin this changes that profile. */
void firewall_offer_private(HWND owner){
 HRESULT hr=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);if(FAILED(hr)){message(owner,L"Không đọc được cấu hình mạng Windows. Mở Settings > Network & Internet để kiểm tra.");return;}
 INetworkListManager *manager=NULL;IEnumNetworkConnections *en=NULL;IP_ADAPTER_ADDRESSES *a=adapters();int offered=0,changed=0,failed=0;
 CLSID cls;IID iid;hr=CLSIDFromString(L"{DCB00C01-570F-4A9B-8D69-199FDBA5723B}",&cls);
 if(SUCCEEDED(hr))hr=IIDFromString(L"{DCB00000-570F-4A9B-8D69-199FDBA5723B}",&iid);
 if(SUCCEEDED(hr))hr=CoCreateInstance(&cls,NULL,CLSCTX_ALL,&iid,(void**)&manager);
 if(FAILED(hr)||!a||FAILED(INetworkListManager_GetNetworkConnections(manager,&en))){message(owner,L"Không đọc được cấu hình LAN. Mở Windows Settings > Network & Internet > Ethernet hoặc Wi-Fi > Network profile.");goto done;}
 INetworkConnection *c=NULL;ULONG n=0;
 while(IEnumNetworkConnections_Next(en,1,&c,&n)==S_OK&&n==1){
  GUID id;INetwork *net=NULL;NLM_NETWORK_CATEGORY category;
  if(SUCCEEDED(INetworkConnection_GetAdapterId(c,&id))&&SUCCEEDED(INetworkConnection_GetNetwork(c,&net))&&SUCCEEDED(INetwork_GetCategory(net,&category))&&category==NLM_NETWORK_CATEGORY_PUBLIC){
   for(IP_ADAPTER_ADDRESSES *i=a;i;i=i->Next){GUID aid;wchar_t ip[32];
    if((i->IfType!=IF_TYPE_ETHERNET_CSMACD&&i->IfType!=IF_TYPE_IEEE80211)||contains_ts(i->FriendlyName)||contains_ts(i->Description)||!adapter_ip(i,FALSE,ip)||ConvertInterfaceLuidToGuid(&i->Luid,&aid)!=NO_ERROR||memcmp(&id,&aid,sizeof(id)))continue;
    wchar_t prompt[640];swprintf_s(prompt,640,L"Mạng %ls (%ls) đang ở Public.\n\nChỉ chọn YES nếu đây là mạng LAN riêng đáng tin cậy của bạn. Windows sẽ đổi hồ sơ mạng này sang Private, có thể cho phép các dịch vụ chia sẻ khác theo quy tắc Private hiện có.\n\nBạn có muốn đổi không?",i->FriendlyName,ip);offered++;
    if(MessageBoxW(owner,prompt,APP_TITLE,MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES){if(SUCCEEDED(INetwork_SetCategory(net,NLM_NETWORK_CATEGORY_PRIVATE)))changed++;else failed++;}break;
   }
  }if(net)INetwork_Release(net);INetworkConnection_Release(c);c=NULL;
 }
 if(failed)message(owner,L"Windows từ chối đổi một hoặc nhiều hồ sơ mạng. Hãy kiểm tra chính sách quản trị hoặc Windows Settings. Không tắt Firewall.");
 else if(changed)message(owner,L"Đã chuyển mạng LAN được bạn xác nhận sang Private. Đang kiểm tra lại quy tắc kết nối.");
 else if(!offered)message(owner,L"Không tìm thấy LAN Ethernet/Wi-Fi Public phù hợp. Đang kiểm tra lại quy tắc LAN/VPN.");
 done:if(a)HeapFree(GetProcessHeap(),0,a);if(en)IEnumNetworkConnections_Release(en);if(manager)INetworkListManager_Release(manager);CoUninitialize();
}
