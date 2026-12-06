#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <oleauto.h>
#include <UIAutomation.h>
#include <wrl/client.h>
#include <commdlg.h>
#include <tlhelp32.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Security.Cryptography.h>
#include <winrt/Windows.Storage.Streams.h>
#include <cstdio>
#include <cstdint>
#include <chrono>
#include <vector>
#include <string>
#include <algorithm>
#include <utility>
#include <cstdlib>
#include "update_policy.h"
#include "../game_update_protocol.h"
#include "../game_update_ipc.h"
using Microsoft::WRL::ComPtr;
// Do not import the entire winrt or Windows namespaces: the SDK also
// declares ABI/COM types with overlapping names. Keep projections explicit.
using OcrEngine = ::winrt::Windows::Media::Ocr::OcrEngine;
using SoftwareBitmap = ::winrt::Windows::Graphics::Imaging::SoftwareBitmap;
using BitmapPixelFormat = ::winrt::Windows::Graphics::Imaging::BitmapPixelFormat;
using BitmapAlphaMode = ::winrt::Windows::Graphics::Imaging::BitmapAlphaMode;
static FILE* g_reportFile=nullptr;
static void report(const std::wstring& s){wprintf(L"%ls\n",s.c_str());fflush(stdout);if(g_reportFile){int n=WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,nullptr,0,nullptr,nullptr);if(n>0){std::vector<char>b(n);WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,b.data(),n,nullptr,nullptr);fwrite(b.data(),1,n-1,g_reportFile);fputc('\n',g_reportFile);fflush(g_reportFile);}}}
static HANDLE g_parent=nullptr;
static GuIpc* g_ipc=nullptr;
static void pulse(unsigned stage){if(g_ipc){InterlockedExchange(&g_ipc->stage,(LONG)stage);InterlockedExchange(&g_ipc->heartbeat,(LONG)GetTickCount());}}
static bool stop_requested(){return g_ipc&&InterlockedCompareExchange(&g_ipc->stop,0,0)!=0;}
static void unmap_ipc(){if(g_ipc){UnmapViewOfFile(g_ipc);g_ipc=nullptr;}}
static HANDLE g_completed_game=nullptr;
static HWND g_completed_window=nullptr;
static bool cancel(){return stop_requested()||!g_parent||WaitForSingleObject(g_parent,0)!=WAIT_TIMEOUT||(GetAsyncKeyState(VK_ESCAPE)&0x8000)!=0;}
static std::wstring title(HWND h){wchar_t x[256]={};GetWindowTextW(h,x,256);return x;}
static std::wstring cls(HWND h){wchar_t x[256]={};GetClassNameW(h,x,256);return x;}
static std::wstring image(DWORD pid){HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);if(!p)return {};wchar_t x[32768];DWORD n=32768;BOOL ok=QueryFullProcessImageNameW(p,0,x,&n);CloseHandle(p);return ok?std::wstring(x,n):L"";}
static std::wstring full(const std::wstring& p){wchar_t b[32768];DWORD n=GetFullPathNameW(p.c_str(),32768,b,nullptr);return n&&n<32768?std::wstring(b,n):L"";}
static bool eq(const std::wstring&a,const std::wstring&b){return !a.empty()&&!b.empty()&&!_wcsicmp(a.c_str(),b.c_str());}
static std::wstring dir(const std::wstring&s){auto p=s.find_last_of(L"\\/");return p==s.npos?L"":s.substr(0,p);}
static std::wstring base(const std::wstring&s){auto p=s.find_last_of(L"\\/");return p==s.npos?s:s.substr(p+1);}
static bool file(const std::wstring&s){DWORD a=GetFileAttributesW(s.c_str());return a!=INVALID_FILE_ATTRIBUTES&&!(a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));}
static bool elevated(HANDLE process){HANDLE token=nullptr;TOKEN_ELEVATION e={};DWORD n=0;if(!OpenProcessToken(process,TOKEN_QUERY,&token))return false;bool ok=GetTokenInformation(token,TokenElevation,&e,sizeof(e),&n)&&e.TokenIsElevated!=0;CloseHandle(token);return ok;}
static policy::ClientFile client_file(const std::wstring& path){DWORD a=GetFileAttributesW(path.c_str());if(a==INVALID_FILE_ATTRIBUTES){DWORD error=GetLastError();report(L"Game client file attributes: Win32 error "+std::to_wstring(error));return error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND?policy::ClientFile::missing:policy::ClientFile::rejected;}return (a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))?policy::ClientFile::rejected:policy::ClientFile::regular;}

static bool local_user(HANDLE h){DWORD a=0,b=0;HANDLE x=nullptr,y=nullptr;BYTE u[1024]={},v[1024]={};DWORD n=0;bool ok=ProcessIdToSessionId(GetCurrentProcessId(),&a)&&ProcessIdToSessionId(GetProcessId(h),&b)&&a==b&&OpenProcessToken(h,TOKEN_QUERY,&x)&&OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&y)&&GetTokenInformation(x,TokenUser,u,sizeof(u),&n)&&GetTokenInformation(y,TokenUser,v,sizeof(v),&n)&&EqualSid(reinterpret_cast<TOKEN_USER*>(u)->User.Sid,reinterpret_cast<TOKEN_USER*>(v)->User.Sid);if(x)CloseHandle(x);if(y)CloseHandle(y);return ok;}
static HANDLE verified(DWORD pid,const std::wstring&path,DWORD access){HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE|access,FALSE,pid);if(!h)return nullptr;wchar_t p[32768];DWORD n=32768;if(!local_user(h)||!QueryFullProcessImageNameW(h,0,p,&n)||!eq(std::wstring(p,n),path)||WaitForSingleObject(h,0)!=WAIT_TIMEOUT){CloseHandle(h);return nullptr;}return h;}
static bool close_image(const std::wstring&path){HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(snap==INVALID_HANDLE_VALUE)return false;PROCESSENTRY32W e={};e.dwSize=sizeof(e);bool ok=Process32FirstW(snap,&e)!=FALSE;if(ok){do{if(!eq(e.szExeFile,base(path)))continue;DWORD a=0,b=0;if(!ProcessIdToSessionId(GetCurrentProcessId(),&a)||!ProcessIdToSessionId(e.th32ProcessID,&b)){ok=false;continue;}if(a!=b)continue;auto im=image(e.th32ProcessID);if(im.empty()){ok=false;continue;}if(!eq(im,path))continue;HANDLE h=verified(e.th32ProcessID,path,PROCESS_TERMINATE);if(!h){ok=false;continue;}if(!TerminateProcess(h,0)&&WaitForSingleObject(h,0)!=WAIT_OBJECT_0)ok=false;if(WaitForSingleObject(h,10000)!=WAIT_OBJECT_0)ok=false;CloseHandle(h);}while(Process32NextW(snap,&e));if(GetLastError()!=ERROR_NO_MORE_FILES)ok=false;}CloseHandle(snap);return ok;}
static bool completion_target(HWND h,const std::wstring&path){if(cancel())return false;DWORD pid=0;GetWindowThreadProcessId(h,&pid);if(!pid||title(h)!=L"Mir4G[1]"||cls(h)!=L"UnrealWindow")return false;HANDLE p=verified(pid,path,PROCESS_TERMINATE);if(!p)return false;DWORD again=0;GetWindowThreadProcessId(h,&again);if(again!=pid){CloseHandle(p);return false;}g_completed_game=p;g_completed_window=h;return true;}
static bool close_completed_game(){if(!g_completed_game)return false;HANDLE h=g_completed_game;DWORD w=WaitForSingleObject(h,0);if(w==WAIT_OBJECT_0)return true;if(w!=WAIT_TIMEOUT||cancel())return false;DWORD pid=0;GetWindowThreadProcessId(g_completed_window,&pid);if(pid==GetProcessId(h)){PostMessageW(g_completed_window,WM_CLOSE,0,0);if(WaitForSingleObject(h,3000)==WAIT_OBJECT_0)return true;}if(cancel())return false;return (TerminateProcess(h,0)||WaitForSingleObject(h,0)==WAIT_OBJECT_0)&&WaitForSingleObject(h,10000)==WAIT_OBJECT_0;}
struct Find {std::wstring path;bool game;std::vector<HWND> result;bool include_hidden=false;};
static BOOL CALLBACK eachwin(HWND h,LPARAM lp){auto& f=*reinterpret_cast<Find*>(lp);if(!f.include_hidden&&!IsWindowVisible(h))return TRUE;DWORD pid=0;GetWindowThreadProcessId(h,&pid);HANDLE p=verified(pid,f.path,0);if(!p)return TRUE;CloseHandle(p);auto c=cls(h);if(f.game?title(h)==L"Mir4G[1]"&&c==L"UnrealWindow":c.find(L"HwndWrapper[Mir4Launcher.exe;")==0&&title(h)==L"WEMADE")f.result.push_back(h);return TRUE;}
static HWND findwin(const std::wstring&p,bool g){Find f{p,g,{}};EnumWindows(eachwin,reinterpret_cast<LPARAM>(&f));return f.result.size()==1?f.result.front():nullptr;}
static bool running(const std::wstring&p){HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(h==INVALID_HANDLE_VALUE)return true;PROCESSENTRY32W e={};e.dwSize=sizeof(e);bool found=false;if(Process32FirstW(h,&e)){do{if(eq(e.szExeFile,base(p))){DWORD a=0,b=0;if(!ProcessIdToSessionId(GetCurrentProcessId(),&a)||!ProcessIdToSessionId(e.th32ProcessID,&b)){found=true;break;}if(a!=b)continue;auto im=image(e.th32ProcessID);if(im.empty()||eq(im,p)){found=true;break;}}}while(Process32NextW(h,&e));}else found=true;CloseHandle(h);return found;}
static std::wstring name(IUIAutomationElement* e){BSTR b=nullptr;std::wstring s;if(SUCCEEDED(e->get_CurrentName(&b))&&b)s.assign(b,SysStringLen(b));SysFreeString(b);return s;}
static bool owned(IUIAutomationElement* e,DWORD pid){int p=0;return SUCCEEDED(e->get_CurrentProcessId(&p))&&p==static_cast<int>(pid);}
static bool usable(IUIAutomationElement* e){BOOL enabled=FALSE,off=TRUE;return SUCCEEDED(e->get_CurrentIsEnabled(&enabled))&&enabled&&SUCCEEDED(e->get_CurrentIsOffscreen(&off))&&!off;}
static ComPtr<IUIAutomationElement> ancestor(IUIAutomationTreeWalker* w,IUIAutomationElement* e,DWORD pid){ComPtr<IUIAutomationElement> p(e);for(int i=0;p&&i<8;++i){if(!owned(p.Get(),pid))break;CONTROLTYPEID t=0;p->get_CurrentControlType(&t);if(t==UIA_ButtonControlTypeId){ComPtr<::IUnknown> u;return usable(p.Get())&&SUCCEEDED(p->GetCurrentPattern(UIA_InvokePatternId,&u))&&u?p:ComPtr<IUIAutomationElement>{};}if(t==UIA_WindowControlTypeId)break;ComPtr<IUIAutomationElement> next;if(FAILED(w->GetParentElement(p.Get(),&next)))break;p=next;}return {};}
struct Scan {std::vector<ComPtr<IUIAutomationElement>> updates,starts;bool busy=false;bool complete=false;};
static void addunique(IUIAutomation* a,std::vector<ComPtr<IUIAutomationElement>>& v,ComPtr<IUIAutomationElement> e){if(!e)return;for(auto& p:v){BOOL same=FALSE;if(SUCCEEDED(a->CompareElements(p.Get(),e.Get(),&same))&&same)return;}v.push_back(e);}
static Scan scan(IUIAutomation* a,HWND h){Scan s;DWORD pid=0;GetWindowThreadProcessId(h,&pid);ComPtr<IUIAutomationElement> root;ComPtr<IUIAutomationTreeWalker> w;if(FAILED(a->ElementFromHandle(h,&root))||!root||FAILED(a->get_RawViewWalker(&w))||!w)return s;struct Node{ComPtr<IUIAutomationElement> e;int depth;};std::vector<Node> todo{{root,0}};unsigned n=0;auto until=GetTickCount64()+10000;while(!todo.empty()&&n++<600&&GetTickCount64()<until&&!cancel()){Node x=todo.back();todo.pop_back();if(!owned(x.e.Get(),pid))continue;auto text=name(x.e.Get());if(policy::downloading(text))s.busy=true;if(policy::update(text))addunique(a,s.updates,ancestor(w.Get(),x.e.Get(),pid));if(policy::slot1(text))addunique(a,s.starts,ancestor(w.Get(),x.e.Get(),pid));if(x.depth>=15)continue;ComPtr<IUIAutomationElement> c;if(FAILED(w->GetFirstChildElement(x.e.Get(),&c)))continue;unsigned siblings=0;while(c&&siblings++<100){todo.push_back({c,x.depth+1});ComPtr<IUIAutomationElement> next;if(FAILED(w->GetNextSiblingElement(c.Get(),&next)))break;c=next;}}s.complete=todo.empty();return s;}
static bool invoke(ComPtr<IUIAutomationElement> e){if(cancel()||!e||!usable(e.Get()))return false;ComPtr<::IUnknown> u;ComPtr<IUIAutomationInvokePattern> p;return SUCCEEDED(e->GetCurrentPattern(UIA_InvokePatternId,&u))&&u&&SUCCEEDED(u.As(&p))&&p&&SUCCEEDED(p->Invoke());}
static bool launch(const std::wstring& p){
    if(cancel())return false;
    if(!elevated(GetCurrentProcess())){report(L"Launcher not started: helper has no administrator token.");return false;}
    if(running(p)){
        HWND h=findwin(p,false);DWORD pid=0;if(h)GetWindowThreadProcessId(h,&pid);
        HANDLE process=pid?verified(pid,p,0):nullptr;
        bool ok=process&&elevated(process);if(process)CloseHandle(process);
        report(ok?L"Reusing verified elevated Launcher.":L"Existing Launcher is not verified/elevated. Close it normally and retry.");return ok;
    }
    std::wstring cmd=L"\""+p+L"\"";auto d=dir(p);STARTUPINFOW si={};si.cb=sizeof(si);PROCESS_INFORMATION pi={};
    // CreateProcessW inherits the already-approved Agent/helper security token.
    // Never disable UAC or acquire privileges from another process.
    if(!CreateProcessW(p.c_str(),cmd.data(),nullptr,nullptr,FALSE,0,nullptr,d.c_str(),&si,&pi)){
        DWORD error=GetLastError();report(L"CreateProcessW Launcher failed: Win32 error "+std::to_wstring(error));return false;
    }
    report(L"Launcher started with approved administrator context; PID="+std::to_wstring(pi.dwProcessId));
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return true;
}
static bool placed(HWND h){RECT r={};return IsWindow(h)&&!IsIconic(h)&&!IsZoomed(h)&&GetWindowRect(h,&r)&&r.left==0&&r.top==0&&r.right-r.left==811&&r.bottom-r.top==475;}
static bool arrange(HWND h){if(IsIconic(h)||IsZoomed(h))ShowWindowAsync(h,SW_RESTORE);if(!SetWindowPos(h,HWND_TOP,0,0,811,475,SWP_SHOWWINDOW|SWP_ASYNCWINDOWPOS))return false;SetForegroundWindow(h);return true;}
static bool topat(HWND h,POINT p){HWND t=WindowFromPoint(p);return t&&GetAncestor(t,GA_ROOT)==h;}
struct Shot {SoftwareBitmap bitmap{nullptr};POINT origin{};int w=0,h=0;std::vector<uint8_t> pixels;};
static Shot capture(HWND h){Shot out;RECT r={};if(!IsWindow(h)||IsIconic(h)||GetForegroundWindow()!=h||!GetClientRect(h,&r))return out;int w=r.right,hg=r.bottom;if(w<300||hg<180||w>2000||hg>1200)return out;POINT o={0,0};if(!ClientToScreen(h,&o))return out;for(int x:{w/5,w/2,w*4/5})for(int y:{hg/5,hg/2,hg*4/5,hg*94/100})if(!topat(h,{o.x+x,o.y+y}))return out;HDC screen=GetDC(nullptr);if(!screen)return out;HDC mem=CreateCompatibleDC(screen);BITMAPINFO bi={};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=w*2;bi.bmiHeader.biHeight=-hg*2;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;void* pixels=nullptr;HBITMAP bmp=mem?CreateDIBSection(screen,&bi,DIB_RGB_COLORS,&pixels,nullptr,0):nullptr;HGDIOBJ old=bmp?SelectObject(mem,bmp):nullptr;bool ok=false;std::vector<uint8_t> data;if(old&&old!=HGDI_ERROR){SetStretchBltMode(mem,COLORONCOLOR);ok=StretchBlt(mem,0,0,w*2,hg*2,screen,o.x,o.y,w,hg,SRCCOPY)!=FALSE;if(ok){auto p=static_cast<uint8_t*>(pixels);data.assign(p,p+static_cast<size_t>(w)*hg*16);for(size_t i=3;i<data.size();i+=4)data[i]=255;}SelectObject(mem,old);}if(bmp)DeleteObject(bmp);if(mem)DeleteDC(mem);ReleaseDC(nullptr,screen);if(!ok||GetForegroundWindow()!=h)return out;auto buffer=::winrt::Windows::Security::Cryptography::CryptographicBuffer::CreateFromByteArray(data);out.bitmap=SoftwareBitmap::CreateCopyFromBuffer(buffer,BitmapPixelFormat::Bgra8,w*2,hg*2,BitmapAlphaMode::Ignore);out.origin=o;out.w=w;out.h=hg;out.pixels=std::move(data);return out;}
static bool patch_layout(const Shot& s,bool prompt){
    if(!prompt||s.w<300||s.h<180||s.pixels.size()!=static_cast<size_t>(s.w)*s.h*16)return false;
    unsigned red=0,blue=0,n=0;
    for(double dx:{-.040,-.034,-.028,.028,.034,.040})for(double dy:{-.020,-.012,0.,.012,.020}){
        auto sample=[&](double cx,bool isBlue){
            int x=static_cast<int>((cx+dx)*s.w*2),y=static_cast<int>((policy::patch_y+dy)*s.h*2);
            if(x<0||y<0||x>=s.w*2||y>=s.h*2)return false;
            size_t k=(static_cast<size_t>(y)*s.w*2+x)*4;
            unsigned b=s.pixels[k],g=s.pixels[k+1],r=s.pixels[k+2];
            return isBlue?policy::blue_button(r,g,b):policy::red_button(r,g,b);
        };
        red+=sample(policy::exit_x,false);blue+=sample(policy::ok_x,true);++n;
    }
    return policy::patch_visual(prompt,red,blue,n);
}
struct Read {bool valid=false,start=false,patch=false;POINT click{},ok{};std::wstring all,bottom;};
static Read read_game_ocr(OcrEngine& e,const Shot&s){
    Read out;if(!s.bitmap||!e)return out;
    auto op=e.RecognizeAsync(s.bitmap);if(op.wait_for(std::chrono::seconds(10))!=::winrt::Windows::Foundation::AsyncStatus::Completed){op.Cancel();return out;}
    auto result=op.GetResults();out.all=std::wstring(result.Text().c_str());
    bool exitSeen=false;unsigned okCount=0;
    for(auto l:result.Lines()){
        auto txt=std::wstring(l.Text().c_str());float left=1e9f,top=1e9f,right=0,bottom=0;
        for(auto word:l.Words()){auto r=word.BoundingRect();left=(std::min)(left,r.X);top=(std::min)(top,r.Y);right=(std::max)(right,r.X+r.Width);bottom=(std::max)(bottom,r.Y+r.Height);}
        if(right<=left||bottom<=top)continue;double cx=(left+right)/4,cy=(top+bottom)/4;
        POINT center={s.origin.x+static_cast<LONG>(cx),s.origin.y+static_cast<LONG>(cy)};
        if(cy>s.h*.70)out.bottom+=txt+L" ";
        if(policy::start(txt)&&cx>s.w*.35&&cx<s.w*.65&&cy>s.h*.60&&cy<s.h*.90){out.start=true;out.click=center;}
        if(policy::exit_button(txt)&&cx>s.w*.25&&cx<s.w*.50&&cy>s.h*.45&&cy<s.h*.85)exitSeen=true;
        if(policy::ok_button(txt)&&cx>s.w*.50&&cx<s.w*.75&&cy>s.h*.45&&cy<s.h*.85){++okCount;out.ok=center;}
        // OCR may combine both button labels into one line. Locate the OK word only.
        if(!policy::ok_button(txt)&&!policy::exit_button(txt)){
            for(auto word:l.Words()){auto r=word.BoundingRect();double wx=(r.X+r.Width/2)/2,wy=(r.Y+r.Height/2)/2;auto wt=std::wstring(word.Text().c_str());
                if(policy::ok_button(wt)&&wx>s.w*.50&&wx<s.w*.75&&wy>s.h*.45&&wy<s.h*.85){++okCount;out.ok={s.origin.x+static_cast<LONG>(wx),s.origin.y+static_cast<LONG>(wy)};}}
            if((policy::norm(txt).find(L"exitgame")!=std::wstring::npos||policy::norm(txt).find(L"退出游戏")!=std::wstring::npos)&&cy>s.h*.45&&cy<s.h*.85)exitSeen=true;
        }
    }
    out.patch=policy::patch_prompt(out.all)&&exitSeen&&okCount==1;
    out.valid=!out.all.empty();return out;
}
static bool shot_current(HWND h,const Shot&s){RECT r={};POINT o={};return placed(h)&&GetForegroundWindow()==h&&GetClientRect(h,&r)&&ClientToScreen(h,&o)&&r.right==s.w&&r.bottom==s.h&&o.x==s.origin.x&&o.y==s.origin.y;}
static bool click(HWND h,POINT p){if(cancel()||GetForegroundWindow()!=h||!topat(h,p))return false;if(!SetCursorPos(p.x,p.y))return false;POINT q={};GetCursorPos(&q);if(q.x!=p.x||q.y!=p.y||GetForegroundWindow()!=h||!topat(h,p)||cancel())return false;INPUT in[2]={};in[0].type=in[1].type=INPUT_MOUSE;in[0].mi.dwFlags=MOUSEEVENTF_LEFTDOWN;in[1].mi.dwFlags=MOUSEEVENTF_LEFTUP;return SendInput(2,in,sizeof(INPUT))==2;}
static int run(const std::wstring& launcher){pulse(GU_LAUNCHER);auto game=dir(dir(launcher))+L"\\Mir4Client\\MirMobile\\Binaries\\Win64\\Mir4G.exe";report(L"Launcher: "+launcher);report(L"Expected game client: "+game);bool launcher_ok=file(launcher)&&eq(base(launcher),L"Mir4Launcher.exe");if(!launcher_ok){report(L"Invalid Launcher executable; choose Mir4Launcher.exe.");return 1;}auto client=client_file(game);if(!policy::startup_allowed(launcher_ok,client)){report(L"Game client path is unsafe or inaccessible.");return 24;}if(client==policy::ClientFile::missing)report(L"Game client not installed yet; allowing official Launcher to install/update it.");HWND existing=findwin(game,true);if(running(game)&&!existing){report(L"Game process exists without a unique verified slot-1 window. Stopped; no new process launched.");return 2;}ComPtr<IUIAutomation> a;if(FAILED(CoCreateInstance(CLSID_CUIAutomation,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&a)))||!a)return 3;ComPtr<IUIAutomation2> a2;if(SUCCEEDED(a.As(&a2))){a2->put_ConnectionTimeout(2000);a2->put_TransactionTimeout(2000);}std::vector<OcrEngine> engines;for(auto tag:{L"en-US",L"zh-Hans"}){try{auto e=OcrEngine::TryCreateFromLanguage(::winrt::Windows::Globalization::Language(tag));if(e)engines.push_back(e);else report(std::wstring(L"OCR unavailable: ")+tag);}catch(...){report(std::wstring(L"OCR unavailable: ")+tag);}}if(engines.empty()){report(L"No Windows OCR language available; stopped before launching.");return 4;}if(cancel())return 15;if(!existing&&!launch(launcher)){report(L"Cannot launch.");return 5;}bool updated=false,started=false,launcher_seen=false;DWORD launcher_last=GetTickCount(),slot_since=0;unsigned stage=GU_LAUNCHER;auto deadline=GetTickCount64()+6ull*60*60*1000;HWND gamewin=nullptr;while(GetTickCount64()<deadline&&!cancel()){pulse(stage);gamewin=findwin(game,true);if(gamewin){if(!started)report(L"Verified slot-1 game already exists; skipping launcher.");break;}HWND h=findwin(launcher,false);if(h){launcher_seen=true;launcher_last=GetTickCount();auto s=scan(a.Get(),h);stage=started?GU_GAME_START:(s.busy||(updated&&s.starts.empty()))?GU_LAUNCHER_DOWNLOAD:GU_LAUNCHER;pulse(stage);switch(policy::launcher_action(s.complete,s.busy,s.updates.size(),s.starts.size(),updated,started)){
case policy::LauncherAction::slot1:if(client_file(game)==policy::ClientFile::rejected){report(L"Game client path became unsafe or inaccessible.");return 24;}if(!invoke(s.starts[0])){report(L"Slot 1 Invoke failed.");return 8;}started=true;slot_since=GetTickCount();stage=GU_GAME_START;pulse(stage);report(L"Game Start 1 invoked (UIA, no mouse; update skipped if unnecessary).");break;
case policy::LauncherAction::update:if(!invoke(s.updates[0])){report(L"Update Invoke failed.");return 7;}updated=true;stage=GU_LAUNCHER_DOWNLOAD;pulse(stage);report(L"Update invoked (UIA, no mouse).");break;
case policy::LauncherAction::ambiguous:report(L"Ambiguous UIA controls; stopped.");return 9;
case policy::LauncherAction::wait:break;
}}if(gu_window_lost(GetTickCount(),launcher_last,launcher_seen,0)||(started&&gu_elapsed(GetTickCount(),slot_since,90000u))){report(L"Launcher window disappeared or game did not open within startup grace; update interrupted.");return 25;}Sleep(2000);}if(!gamewin||cancel())return cancel()?15:10;report(L"Mir4G[1] found. Moving to (0,0), outer size 811x475.");bool pressed=false,confirmed=false;policy::Completion done;stage=GU_GAME_START;pulse(stage);launcher_last=GetTickCount();
    auto lastReadable=GetTickCount64();auto lastArrange=0ull;unsigned stable=0,patchStable=0;auto patchSince=0ull;
    deadline=GetTickCount64()+6ull*60*60*1000;
    while(GetTickCount64()<deadline&&!cancel()){
        pulse(stage);
        if(findwin(launcher,false)){launcher_seen=true;launcher_last=GetTickCount();}
        else if(launcher_seen&&gu_window_lost(GetTickCount(),launcher_last,1,0)){report(L"Launcher window lost during game update; interrupted.");return 25;}
        if(findwin(game,true)!=gamewin){report(L"Game window changed; stopped.");return 12;}
        auto now=GetTickCount64();
        if(!placed(gamewin)&&GetForegroundWindow()==gamewin){
            // Unreal may resize after the last patch. Check terminal screen before rearranging.
            auto finalShot=capture(gamewin);std::wstring text;
            if(finalShot.bitmap)for(auto& e:engines)text+=read_game_ocr(e,finalShot).all+L" ";
            if(policy::strong_ready(text)&&!policy::bad(text)&&!policy::patch_prompt(text)){report(L"Sign-in screen detected before rearrange.");return completion_target(gamewin,game)?0:19;}
        }
        if(!placed(gamewin)||GetForegroundWindow()!=gamewin){
            stable=0;patchStable=0;
            if(now-lastArrange>=3000){lastArrange=now;report(L"Restoring game to (0,0), 811x475; waiting for stable geometry/foreground.");arrange(gamewin);}
            if(now-lastReadable>90000){report(L"Cannot maintain game geometry/foreground; stopped without clicking.");return 16;}
            Sleep(1000);continue;
        }
        if(++stable<3){Sleep(1000);continue;}stable=3;
        auto shot=capture(gamewin);
        if(!shot.bitmap){patchStable=0;done.observe(false,-1,false,false,false);if(GetTickCount64()-lastReadable>90000){report(L"Game image unavailable or covered; stopped.");return 17;}Sleep(1000);continue;}
        Read combined;
        for(auto& e:engines){auto r=read_game_ocr(e,shot);combined.valid|=r.valid;combined.all+=r.all+L" ";combined.bottom+=r.bottom+L" ";if(r.start){combined.start=true;combined.click=r.click;}if(r.patch){combined.patch=true;combined.ok=r.ok;}}
        if(!shot_current(gamewin,shot)){stable=0;patchStable=0;if(GetTickCount64()-lastReadable>90000){report(L"Game geometry changed during capture; stopped.");return 16;}Sleep(1000);continue;}
        if(combined.valid)lastReadable=GetTickCount64();else if(GetTickCount64()-lastReadable>90000){report(L"No readable game image; stopped.");return 17;}
        int p=policy::percent(combined.bottom);bool busy=policy::downloading(combined.bottom),bad=policy::bad(combined.all);if(combined.valid&&busy){stage=GU_GAME_DOWNLOAD;pulse(stage);}
        if(bad){report(L"Error text detected; stopped.");return 13;}
        if(combined.valid&&policy::strong_ready(combined.all)&&!policy::patch_prompt(combined.all)&&!busy){report(L"Sign-in screen confirmed. No more clicks.");return completion_target(gamewin,game)?0:19;}
        bool prompt=policy::patch_prompt(combined.all);
        bool visual=patch_layout(shot,prompt);
        if(!prompt||!visual)patchStable=0;else if(patchStable<3)++patchStable;
        if(!prompt&&!combined.patch)patchSince=0;else if(!patchSince)patchSince=GetTickCount64();
        if(combined.patch||prompt){
            done.observe(false,-1,false,false,false);
            if(GetTickCount64()-patchSince>120000){report(L"Patch prompt did not clear or could not be verified within 120 seconds; stopped.");return 18;}
            if(!confirmed&&(combined.patch||patchStable>=2)){
                POINT target=combined.patch?combined.ok:POINT{shot.origin.x+static_cast<LONG>(shot.w*policy::ok_x),shot.origin.y+static_cast<LONG>(shot.h*policy::patch_y)};
                // A second capture immediately before a geometry-only click must still show the layout.
                if(!combined.patch){
                    auto fresh=capture(gamewin);std::wstring freshText;
                    if(fresh.bitmap)for(auto& e:engines)freshText+=read_game_ocr(e,fresh).all+L" ";
                    if(!shot_current(gamewin,fresh)||!patch_layout(fresh,policy::patch_prompt(freshText))||policy::bad(freshText)){patchStable=0;Sleep(1000);continue;}
                }
                if(!shot_current(gamewin,shot)||!click(gamewin,target)){report(L"Safe patch confirmation click failed.");return 18;}
                confirmed=true;pressed=true;stage=GU_GAME_DOWNLOAD;pulse(stage);report(combined.patch?L"Patch OK clicked (OCR labels).":L"Patch OK clicked (verified patch text + two-button layout).");
            }else if(!confirmed){report(visual?L"Patch prompt seen; confirming button layout again.":L"Patch prompt seen; button labels/layout not verified.");}
            else report(L"Patch confirmation already clicked; waiting for download.");
        }else if(combined.valid&&((p>=0&&busy)||policy::ready(combined.all)||done.seen)){
            if(!pressed){pressed=true;report(L"Later game state detected; skipping earlier Start game action.");}
            if(p>=0)report(L"Game progress: "+std::to_wstring(p)+L"%");
            if(done.observe(!combined.start,p,busy,policy::ready(combined.all),bad)){report(L"Completion criterion reached. Closing verified game and launcher.");return completion_target(gamewin,game)?0:19;}
        }else if(!pressed&&combined.valid&&combined.start){
            if(!shot_current(gamewin,shot)||!click(gamewin,combined.click)){report(L"Safe mouse click failed.");return 14;}pressed=true;report(L"Start game clicked once.");
        }else if(pressed){if(p>=0)report(L"Game progress: "+std::to_wstring(p)+L"%");if(done.observe(combined.valid&&!combined.start&&(p!=100||busy||done.seen),p,busy,policy::ready(combined.all),bad)){report(L"Completion criterion reached. Closing verified game and launcher.");return completion_target(gamewin,game)?0:19;}}
        Sleep(3000);
    }
    report(L"Cancelled or timed out. No further actions.");return 15;}
/* Cancellation cleanup is intentionally separate from the updater: even if
   OCR/UIA stalls, Agent can terminate its own helper then start this path. */
static int cleanup_only(const std::wstring& launcher){
 pulse(GU_STOPPING);if(launcher.size()<3||launcher[1]!=L':'||launcher[2]!=L'\\'||!eq(base(launcher),L"Mir4Launcher.exe"))return 1;
 const auto game=dir(dir(launcher))+L"\\Mir4Client\\MirMobile\\Binaries\\Win64\\Mir4G.exe";
 if(client_file(game)==policy::ClientFile::rejected)return 24;
 bool l=close_image(launcher);bool g=true;
 // Only close slot 1 of this exact installation and user/session. If a client
 // is still starting or cannot be identified, report incomplete cleanup.
 unsigned quiet=0;
 for(int i=0;i<6&&g;++i){pulse(GU_STOPPING);Find targets{game,true,{},true};if(!EnumWindows(eachwin,reinterpret_cast<LPARAM>(&targets))){g=false;break;}
  for(HWND h:targets.result){if(!IsWindow(h))continue;if(!completion_target(h,game)||!close_completed_game()){g=false;break;}CloseHandle(g_completed_game);g_completed_game=nullptr;g_completed_window=nullptr;}
  if(!running(game)&&!running(launcher)){if(++quiet>=2)break;}else quiet=0;Sleep(2000);
 }
 if(!l||!g||quiet<2||running(launcher)||running(game)){report(L"Stop cleanup incomplete: verified Launcher/slot-1 closure could not be confirmed.");return 19;}
 report(L"Update stopped by Master. Launcher and game closed. No further actions.");return 0;
}
int wmain(int argc,wchar_t**argv){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 HANDLE mutex=CreateMutexW(nullptr,TRUE,L"Local\\PhamHungGameUpdate45");DWORD mutexError=GetLastError();if(!mutex||mutexError==ERROR_ALREADY_EXISTS){if(mutex)CloseHandle(mutex);return 2;}
 wchar_t exe[32768]={};DWORD exeLen=GetModuleFileNameW(nullptr,exe,32768);if(exeLen&&exeLen<32768){auto log=dir(exe)+L"\\MIR4-Game-Update.txt";_wfopen_s(&g_reportFile,log.c_str(),argc==5&&wcscmp(argv[4],L"cleanup")==0?L"ab":L"wb");}
 auto early=[&](int code,const wchar_t* message){report(message);report(L"Exit code: "+std::to_wstring(code));if(g_reportFile)fclose(g_reportFile);unmap_ipc();if(g_parent)CloseHandle(g_parent);ReleaseMutex(mutex);CloseHandle(mutex);return code;};
 report(L"MIR4 Game Update V4.5 Official Hotfix 3");
 if(argc!=5||(wcscmp(argv[4],L"update")&&wcscmp(argv[4],L"cleanup")))return early(21,L"Invalid helper arguments.");
 wchar_t *end=nullptr;unsigned long pid=wcstoul(argv[2],&end,10);if(!pid||!end||*end)return early(21,L"Invalid Agent PID argument.");
 g_parent=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_DUP_HANDLE,FALSE,pid);
 if(!g_parent)return early(22,L"Cannot open parent Agent process.");
 if(!local_user(g_parent)||!eq(base(image(pid)),L"PhamHung-Agent.exe"))return early(22,L"Parent Agent identity/session verification failed.");
 if(!elevated(GetCurrentProcess())||!elevated(g_parent))return early(23,L"Administrator token required. Run Agent with its approved administrator privileges.");
 report(L"Agent and helper administrator tokens verified.");
 wchar_t *mapEnd=nullptr;unsigned long long raw=wcstoull(argv[3],&mapEnd,10);HANDLE mapped=nullptr;
 if(!raw||!mapEnd||*mapEnd||!DuplicateHandle(g_parent,reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(raw)),GetCurrentProcess(),&mapped,0,FALSE,DUPLICATE_SAME_ACCESS))return early(21,L"Cannot duplicate Agent status mapping.");
 g_ipc=static_cast<GuIpc*>(MapViewOfFile(mapped,FILE_MAP_ALL_ACCESS,0,0,sizeof(GuIpc)));CloseHandle(mapped);if(!g_ipc)return early(21,L"Cannot map Agent status.");
 bool cleanup=wcscmp(argv[4],L"cleanup")==0;pulse(cleanup?GU_STOPPING:GU_LAUNCHER);
 int rc=1;bool apartment=false;try{if(cleanup){rc=cleanup_only(full(argv[1]));}else{winrt::init_apartment(winrt::apartment_type::multi_threaded);apartment=true;auto path=full(argv[1]);rc=run(path);
 if(rc==0){if(cancel())rc=15;else{// Only close the exact selected installation, only on confirmed completion.
 bool g=close_completed_game(),l=!cancel()&&close_image(path);if(!g||!l||running(path)){report(L"Update finished but verified process cleanup failed.");rc=19;}else report(L"Update finished; game and launcher closed. Waiting for Master in Agent.");}}
 }}catch(const winrt::hresult_error& e){report(L"Windows API error: "+std::wstring(e.message().c_str()));rc=20;}catch(...){report(L"Unexpected error; stopped.");rc=20;}
 if(apartment)winrt::uninit_apartment();if(rc==0)pulse(cleanup?GU_STOPPED:GU_DONE);report(L"Exit code: "+std::to_wstring(rc));if(g_reportFile)fclose(g_reportFile);if(g_completed_game)CloseHandle(g_completed_game);unmap_ipc();ReleaseMutex(mutex);CloseHandle(mutex);CloseHandle(g_parent);return rc;
}
