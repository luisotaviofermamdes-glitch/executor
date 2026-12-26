#include <windows.h>
#include <psapi.h>
#pragma comment(lib,"psapi.lib")
#include <cstdio>
#include <fstream>
#include <sstream>
#include <commdlg.h>
#include <shellapi.h>
#pragma comment(lib,"comdlg32.lib")
#pragma comment(lib,"shell32.lib")
#include <string>
#include <cstdlib>
#include <chrono>
struct Budget { size_t used=0; std::chrono::steady_clock::time_point deadline; };
static void* alloc(void* ud,void* p,size_t old,size_t n){auto& b=*static_cast<Budget*>(ud);if(!p)old=0;if(!n){std::free(p);b.used-=old;return nullptr;}if(n>64*1024*1024 || b.used-old>64*1024*1024-n)return nullptr;void* q=std::realloc(p,n);if(q)b.used=b.used-old+n;return q;}

#include <lua.h>
#include <lualib.h>
#include <Luau/Compiler.h>
static HWND editor, output, monitor;
static HFONT font;
static std::string tabs[3];static int active=0;
static std::string source(){int n=GetWindowTextLengthA(editor);std::string t(n+1,'\0');GetWindowTextA(editor,t.data(),n+1);t.resize(n);return t;}
static HBRUSH dark=CreateSolidBrush(RGB(27,29,38));
static void watchdog(lua_State* L,int gc){if(gc>=0)return;auto* b=static_cast<Budget*>(lua_callbacks(L)->userdata);if(std::chrono::steady_clock::now()>b->deadline)luaL_error(L,"Execution time limit exceeded");}
static void printout(const char* s) {
 SendMessageA(output, EM_SETSEL, -1, -1);
 SendMessageA(output, EM_REPLACESEL, FALSE, (LPARAM)s);
 SendMessageA(output, EM_REPLACESEL, FALSE, (LPARAM)"\r\n");
}
static int printer(lua_State* L) {
 for(int i=1;i<=lua_gettop(L);++i) { const char* s=lua_tostring(L,i); printout(s?s:lua_typename(L,lua_type(L,i))); }
 return 0;
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l) {
 if(m==WM_CTLCOLOREDIT || m==WM_CTLCOLORSTATIC){HDC dc=(HDC)w;SetTextColor(dc,RGB(225,225,240));SetBkColor(dc,RGB(27,29,38));return (LRESULT)dark;}
 if(m==WM_SIZE && editor && output){int width=LOWORD(l),height=HIWORD(l);int split=height*2/3;MoveWindow(editor,150,48,width-162,split-92,TRUE);for(int i=4;i<=8;i++)MoveWindow(GetDlgItem(h,i),12,48+(i-4)*42,126,34,TRUE);for(int i=20;i<=22;i++)MoveWindow(GetDlgItem(h,i),150+(i-20)*110,12,104,30,TRUE);for(int i=1;i<=3;i++)MoveWindow(GetDlgItem(h,i),150+(i-1)*112,split-36,104,30,TRUE);MoveWindow(monitor,150,height-28,width-162,24,TRUE);MoveWindow(output,150,split+6,width-162,height-split-40,TRUE);return 0;}
 if(m==WM_GETMINMAXINFO){auto* p=(MINMAXINFO*)l;p->ptMinTrackSize.x=500;p->ptMinTrackSize.y=400;return 0;}
 if(m==WM_TIMER && monitor){PROCESS_MEMORY_COUNTERS pm{};pm.cb=sizeof(pm);GetProcessMemoryInfo(GetCurrentProcess(),&pm,sizeof(pm));FILETIME c,e,k,u;static ULONGLONG prev=0,last=0;GetProcessTimes(GetCurrentProcess(),&c,&e,&k,&u);ULARGE_INTEGER a,b;a.LowPart=k.dwLowDateTime;a.HighPart=k.dwHighDateTime;b.LowPart=u.dwLowDateTime;b.HighPart=u.dwHighDateTime;ULONGLONG now=GetTickCount64(),total=a.QuadPart+b.QuadPart;double cpu=last&&now>last?double(total-prev)/double(now-last)/100.0:0;prev=total;last=now;char buf[128];std::snprintf(buf,sizeof(buf),"CPU: %.1f%% (one core) | RAM: %.1f MB",cpu,double(pm.WorkingSetSize)/1048576);SetWindowTextA(monitor,buf);return 0;}
 if(m==WM_CREATE) {
 editor=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","print(\"Hello Zeta\")",WS_CHILD|WS_VISIBLE|ES_MULTILINE|WS_VSCROLL,10,10,600,240,h,(HMENU)10,0,0);
 CreateWindowA("BUTTON","Execute",WS_CHILD|WS_VISIBLE,10,260,100,30,h,(HMENU)1,0,0);
 CreateWindowA("BUTTON","Clear",WS_CHILD|WS_VISIBLE,120,260,100,30,h,(HMENU)2,0,0);
 CreateWindowA("BUTTON","Analyze",WS_CHILD|WS_VISIBLE,230,260,100,30,h,(HMENU)3,0,0);
 output=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_READONLY|WS_VSCROLL,10,300,600,140,h,(HMENU)11,0,0);
 monitor=CreateWindowA("STATIC","CPU / RAM",WS_CHILD|WS_VISIBLE,350,260,400,30,h,(HMENU)12,0,0);SetTimer(h,1,1000,nullptr);
 const char* labels[]={"Open script","Save script","Script Hub","Settings","Check updates"};for(int i=0;i<5;i++)CreateWindowA("BUTTON",labels[i],WS_CHILD|WS_VISIBLE,12,48+i*42,126,34,h,(HMENU)(INT_PTR)(4+i),0,0);
 for(int i=0;i<3;i++){std::string label="Script "+std::to_string(i+1);CreateWindowA("BUTTON",label.c_str(),WS_CHILD|WS_VISIBLE,150+i*110,12,104,30,h,(HMENU)(INT_PTR)(20+i),0,0);}
 font=CreateFontA(-17,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,"Consolas");SendMessageA(editor,WM_SETFONT,(WPARAM)font,TRUE);SendMessageA(output,WM_SETFONT,(WPARAM)font,TRUE);for(int i=1;i<=3;i++)SendMessageA(GetDlgItem(h,i),WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);
 return 0;
 }
 if(m==WM_COMMAND && LOWORD(w)>=20 && LOWORD(w)<=22){tabs[active]=source();active=LOWORD(w)-20;SetWindowTextA(editor,tabs[active].c_str());return 0;}
 if(m==WM_COMMAND && (LOWORD(w)==4||LOWORD(w)==5||LOWORD(w)==6)){char path[MAX_PATH]={};OPENFILENAMEA d{};d.lStructSize=sizeof(d);d.hwndOwner=h;d.lpstrFile=path;d.nMaxFile=MAX_PATH;d.lpstrFilter="Luau scripts\0*.lua;*.luau\0All files\0*.*\0";d.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;d.lpstrDefExt="luau";if(LOWORD(w)==5){d.Flags|=OFN_OVERWRITEPROMPT;if(GetSaveFileNameA(&d)){std::ofstream file(path);file<<source();printout(file?"Saved":"Save failed");}}else{d.Flags|=OFN_FILEMUSTEXIST;if(GetOpenFileNameA(&d)){std::ifstream file(path);std::ostringstream buf;buf<<file.rdbuf();if(file)SetWindowTextA(editor,buf.str().c_str());else printout("Open failed");}}return 0;}
 if(m==WM_COMMAND && LOWORD(w)==7){MessageBoxA(h,"Local Luau sandbox: 64 MB VM limit, 3 second timeout. No key.","Settings",MB_OK);return 0;}
 if(m==WM_COMMAND && LOWORD(w)==8){ShellExecuteA(h,"open","https://github.com/luisotaviofermamdes-glitch/executor/actions",nullptr,nullptr,SW_SHOWNORMAL);return 0;}
 if(m==WM_COMMAND && LOWORD(w)==2) {SetWindowTextA(output,"");return 0;}
 if(m==WM_COMMAND && LOWORD(w)==3) {
 int n=GetWindowTextLengthA(editor);std::string src(n+1,'\0');GetWindowTextA(editor,src.data(),n+1);src.resize(n);
 auto bc=Luau::compile(src);
 if(!bc.empty() && bc[0]==0){printout(bc.c_str()+1);return 0;}
 printout("Luau syntax check passed.");
 for(const char* api: {"game","workspace","Instance","LocalPlayer","RemoteEvent","getgenv","hookfunction","loadstring","HttpGet"}) {
 if(src.find(api)!=std::string::npos){std::string msg=std::string("Review unsupported or restricted API: ")+api;printout(msg.c_str());}
 }
 printout("Static heuristic only; no Roblox connection.");return 0;
 }
 if(m==WM_COMMAND && LOWORD(w)==1) {
 int n=GetWindowTextLengthA(editor); std::string src(n+1,'\0');GetWindowTextA(editor,src.data(),n+1);src.resize(n);
 Budget budget{0,std::chrono::steady_clock::now()+std::chrono::seconds(3)};lua_State* L=lua_newstate(alloc,&budget);if(!L)return 0;lua_callbacks(L)->userdata=&budget;lua_callbacks(L)->interrupt=watchdog;luaL_openlibs(L);lua_pushcfunction(L,printer,"print");lua_setglobal(L,"print");luaL_sandbox(L);
 auto bc=Luau::compile(src);int s=luau_load(L,"editor",bc.data(),bc.size(),0);if(!s)s=lua_pcall(L,0,0,0);if(s){const char* e=lua_tostring(L,-1);printout(e?e:"Error");}lua_close(L);return 0;
 }
 if(m==WM_DESTROY){KillTimer(h,1);DeleteObject(font);DeleteObject(dark);PostQuitMessage(0);return 0;}return DefWindowProcA(h,m,w,l);
}
int main(int argc,char** argv){
 if(argc==2){return 0;}
 FreeConsole(); HINSTANCE inst=GetModuleHandleA(nullptr);WNDCLASSA wc{};wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName="ZetaLite";wc.hbrBackground=dark;RegisterClassA(&wc);
 HWND h=CreateWindowA("ZetaLite","ZETA V2 | Local Luau | No Key",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,900,650,0,0,inst,0);if(!h)return 1;MSG msg;while(GetMessageA(&msg,0,0,0)>0){TranslateMessage(&msg);DispatchMessageA(&msg);}return 0;
}
