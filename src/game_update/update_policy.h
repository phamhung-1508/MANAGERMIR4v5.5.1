#pragma once
#include <string>
#include <cwctype>
#include <algorithm>
namespace policy {
// The official launcher may install the game client on a fresh machine.
// A missing client is allowed; an existing directory, reparse point or
// inaccessible client path is not silently treated as missing.
enum class ClientFile { regular, missing, rejected };
inline bool startup_allowed(bool launcher_ok, ClientFile client){
    return launcher_ok && client!=ClientFile::rejected;
}

inline std::wstring norm(std::wstring s){std::wstring o;for(wchar_t c:s){if(!iswspace(c)&&c!=L'\x3000')o+=towlower(c);}return o;}
inline bool update(const std::wstring&s){auto n=norm(s);return n==L"update"||n==L"startupdate"||n==L"更新"||n==L"开始更新"||n==L"install"||n==L"安装";}
inline bool slot1(const std::wstring&s){auto n=norm(s);return n==L"1gamestart"||n==L"1号游戏开始"||n==L"1号开始游戏";}
inline bool start(const std::wstring&s){auto n=norm(s);return n==L"startgame"||n==L"开始游戏"||n==L"游戏开始";}
inline bool ok_button(const std::wstring&s){auto n=norm(s);return n==L"ok"||n==L"确定"||n==L"确认";}
inline bool exit_button(const std::wstring&s){auto n=norm(s);return n==L"exitgame"||n==L"退出游戏";}
inline bool patch_prompt(const std::wstring&s){auto n=norm(s);return (n.find(L"additionalpatch")!=n.npos&&n.find(L"doyouwanttoproceed")!=n.npos)||(n.find(L"补丁")!=n.npos&&n.find(L"下载")!=n.npos&&(n.find(L"是否")!=n.npos||n.find(L"继续")!=n.npos));}
inline int percent(const std::wstring&s){int found=-1;for(size_t i=0;i<s.size();++i){if(s[i]!=L'%'&&s[i]!=L'％')continue;size_t e=i;while(e&&iswspace(s[e-1]))--e;size_t b=e;while(b&&s[b-1]>=L'0'&&s[b-1]<=L'9')--b;if(b==e||e-b>3|| (b&&(s[b-1]==L'.'||s[b-1]==L',')))continue;int v=0;for(size_t k=b;k<e;++k)v=v*10+s[k]-L'0';if(v>100)continue;if(found>=0&&found!=v)return -2;found=v;}return found;}
inline bool downloading(const std::wstring&s){auto n=norm(s);return n.find(L"download")!=n.npos||n.find(L"updating")!=n.npos||n.find(L"patching")!=n.npos||n.find(L"下载")!=n.npos||n.find(L"更新中")!=n.npos||n.find(L"正在更新")!=n.npos;}
inline bool bad(const std::wstring&s){auto n=norm(s);return n.find(L"error")!=n.npos||n.find(L"failed")!=n.npos||n.find(L"retry")!=n.npos||n.find(L"错误")!=n.npos||n.find(L"失败")!=n.npos||n.find(L"重试")!=n.npos;}
inline bool ready(const std::wstring&s){auto n=norm(s);return n.find(L"selectserver")!=n.npos||n.find(L"login")!=n.npos||n.find(L"signin")!=n.npos||n.find(L"选择服务器")!=n.npos||n.find(L"登录")!=n.npos||n.find(L"登陆")!=n.npos;}
// Strong terminal screen: distinct account/provider or server selection labels.
inline bool strong_ready(const std::wstring&s){auto n=norm(s);return (n.find(L"signinwith")!=n.npos&&(n.find(L"google")!=n.npos||n.find(L"apple")!=n.npos||n.find(L"facebook")!=n.npos||n.find(L"steam")!=n.npos))||n.find(L"selectserver")!=n.npos||n.find(L"选择服务器")!=n.npos||((n.find(L"登录")!=n.npos||n.find(L"登陆")!=n.npos)&&(n.find(L"google")!=n.npos||n.find(L"apple")!=n.npos||n.find(L"facebook")!=n.npos||n.find(L"steam")!=n.npos||n.find(L"账号")!=n.npos||n.find(L"账户")!=n.npos));}
// Later visible state takes priority. A busy launcher must not be invoked.
enum class LauncherAction { wait, update, slot1, ambiguous };
inline LauncherAction launcher_action(bool complete,bool busy,std::size_t updates,std::size_t starts,bool updated,bool started){
    if(!complete||busy||started)return LauncherAction::wait;
    if(starts>1)return LauncherAction::ambiguous;
    if(starts==1)return LauncherAction::slot1;
    if(updates>1)return LauncherAction::ambiguous;
    return updates==1&&!updated?LauncherAction::update:LauncherAction::wait;
}
// Measured from the supplied patch dialog, relative to the game CLIENT area.
constexpr double exit_x=.433, ok_x=.567, patch_y=.655;
inline bool red_button(unsigned r,unsigned g,unsigned b){return r>=45&&r<=155&&g>=25&&g<=120&&b>=25&&b<=120&&r>=g+12&&r>=b+10;}
inline bool blue_button(unsigned r,unsigned g,unsigned b){return r>=20&&r<=115&&g>=30&&g<=135&&b>=50&&b<=175&&b>=r+18&&b>=g+10;}
inline bool patch_visual(bool prompt,unsigned red,unsigned blue,unsigned samples){return prompt&&samples>=20&&red*100>=samples*65&&blue*100>=samples*65;}
struct Completion {bool seen=false;int streak=0;int mode=0;bool observe(bool valid,int p,bool busy,bool knownReady,bool error){if(!valid||error||p==-2){streak=0;mode=0;return false;}if(p>=0&&p<100){seen=true;streak=0;mode=0;return false;}if(busy||p==100)seen=true;int next=p==100?1:p==-1&&!busy&&(seen||knownReady)?2:0;if(!next){mode=0;streak=0;return false;}if(next!=mode){mode=next;streak=0;}return ++streak>=3;}};
}
