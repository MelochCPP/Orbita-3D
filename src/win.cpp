#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <shlobj.h>
#include <chrono>
#include <vector>
#include <algorithm>
#include "renderer.h"
using namespace orbit;
extern "C" {
 __declspec(dllexport) DWORD NvOptimusEnablement=1;
 __declspec(dllexport) DWORD AmdPowerXpressRequestHighPerformance=1;
}
static App app;
static Renderer graphics;
static bool running=true,borderless=false,drag=false,pausedBySystem=false;
static int holding=0;static ULONGLONG nextMove=0;
static RECT restoreRect{};
static POINT mouseDown{};
static wstring dataDir,ini;
static std::vector<unsigned char> waves[9];
static void makeTones(){
 constexpr int notes[][4]={{0},{370},{523,659},{146,98},{523,659,784,1047},{1047,784,523,392},{660},{392,311,262,196},{196,165}};
 for(int j=1;j<=8;j++){
  const int sampleRate=22050;float gap=j==Lost?.13f:.056f,len=j==Step?.06f:j==Thump?.115f:.22f;
  int count=1;while(count<4&&notes[j][count])count++;
  int samples=int((len+(count-1)*gap)*sampleRate);
  auto &bytes=waves[j];bytes.resize(44+2*samples);
  auto wr=[&](int pos,U value,int size=4){memcpy(bytes.data()+pos,&value,size);};
  memcpy(bytes.data(),"RIFF",4);wr(4,36+samples*2);memcpy(bytes.data()+8,"WAVEfmt ",8);
  wr(16,16);wr(20,1,2);wr(22,1,2);wr(24,sampleRate);wr(28,sampleRate*2);wr(32,2,2);wr(34,16,2);
  memcpy(bytes.data()+36,"data",4);wr(40,2*samples);
  for(int i=0;i<samples;i++){
   float total=0;
   for(int k=0;k<count;k++){
    float s=i/float(sampleRate)-gap*k;
    if(s>=0&&s<len)total+=sinf(TAU*s*notes[j][k])*sat(s*160)*expf(-6*s/len);
   }
   wr(44+2*i,U(int(5150*total)),2);
  }
 }
}
static void sound(){
 int id=app.g.signal;app.g.signal=0;
 if(id>0&&id<9&&app.g.audio)PlaySoundW((LPCWSTR)waves[id].data(),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
static wstring gameFolder(){
 wchar_t path[32768]{};DWORD len=GetModuleFileNameW(nullptr,path,32768);
 wstring p(path,len);return p.substr(0,p.find_last_of(L"\\/")+1);
}
static void settings(bool load){
 Game&g=app.g;
 if(load){
  wchar_t dir[MAX_PATH]{};
  if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA|CSIDL_FLAG_CREATE,nullptr,0,dir)))return;
  dataDir=wstring(dir)+L"\\Orbita3D";CreateDirectoryW(dataDir.c_str(),nullptr);ini=dataDir+L"\\orbita.ini";
  g.best=std::clamp(int(GetPrivateProfileIntW(L"game",L"best",0,ini.c_str())),0,99999999);
  int f=GetPrivateProfileIntW(L"game",L"prefs",7,ini.c_str());
  g.ghost=f&2;g.fx=f&4;g.audio=f&1;
  g.dlss=std::clamp(int(GetPrivateProfileIntW(L"game",L"upscaler",0,ini.c_str())),0,5);
 }else if(!ini.empty()){
  static int best=-1,prefs=-1,mode=-1;
  int f=g.audio+2*g.ghost+4*g.fx;
  if(g.best!=best){best=g.best;WritePrivateProfileStringW(L"game",L"best",std::to_wstring(best).c_str(),ini.c_str());}
  if(f!=prefs){prefs=f;WritePrivateProfileStringW(L"game",L"prefs",std::to_wstring(f).c_str(),ini.c_str());}
  if(mode!=g.dlss){mode=g.dlss;WritePrivateProfileStringW(L"game",L"upscaler",std::to_wstring(mode).c_str(),ini.c_str());}
 }
}
static void fullscreen(HWND h){
 if(borderless==app.g.full)return;
 borderless=app.g.full;
 RECT r{};
 if(borderless){
  GetWindowRect(h,&restoreRect);MONITORINFO info{};info.cbSize=sizeof(info);
  GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&info);r=info.rcMonitor;
 }else r=restoreRect;
 SetWindowLongPtrW(h,GWL_STYLE,(borderless?WS_POPUP:WS_OVERLAPPEDWINDOW)|WS_VISIBLE);
 SetWindowPos(h,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED|SWP_SHOWWINDOW);
}
static int button(WPARAM key){
 switch(key){
  case VK_LEFT:case 'A':return Left;case VK_RIGHT:case 'D':return Right;
  case VK_DOWN:case 'S':return Down;case VK_UP:case 'W':return Up;
  case 'X':return RotX;case 'Y':return RotY;case 'Z':return RotZ;
  case 'Q':return CamL;case 'E':return CamR;case 'V':return ZoomKey;
  case VK_SHIFT:return Slow;case VK_SPACE:return Drop;case VK_RETURN:return Enter;
  case VK_ESCAPE:return orbit::Escape;case 'P':return PauseKey;case 'O':return Config;case 'M':return SoundKey;
  case VK_F1:case 'H':return How;case VK_F11:return Full;case 'F':return Pulse;
 }
 return 0;
}
static void action(int code){
 if(code==0)return;
 app.input(code);
 if(code>=Left&&code<=Down){holding=code;nextMove=GetTickCount64()+235;}
}
static void releaseControls(){app.g.slow=false;holding=0;drag=false;}
static LRESULT CALLBACK windowProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_CLOSE:DestroyWindow(h);return 0;
 case WM_DESTROY:running=false;PostQuitMessage(0);return 0;
 case WM_GETMINMAXINFO:{
  auto m=(MINMAXINFO*)lp;m->ptMinTrackSize={440,440};return 0;
 }
 case WM_ERASEBKGND:return 1;
 case WM_DPICHANGED:{
  auto *r=(RECT*)lp;if(!borderless)SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
  return 0;
 }
 case WM_ACTIVATEAPP:
  if(!wp){releaseControls();app.g.pause();pausedBySystem=true;}return 0;
 case WM_ENTERSIZEMOVE:releaseControls();app.g.pause();pausedBySystem=true;return 0;
 case WM_KEYDOWN:if(!(lp&(1u<<30)))action(button(wp));return 0;
 case WM_KEYUP:if(button(wp)==holding)holding=0;if(wp==VK_SHIFT)app.g.slow=false;return 0;
 case WM_SYSKEYDOWN:if(wp==VK_RETURN){if(!(lp&(1u<<30)))action(Full);return 0;}break;
 case WM_LBUTTONDOWN:case WM_MOUSEMOVE:{
  RECT r{};GetClientRect(h,&r);if(!r.right||!r.bottom)return 0;
  int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
  app.mouseX=app.w*x/r.right;app.mouseY=app.h*y/r.bottom;
  int hit=app.pick(app.mouseX,app.mouseY);
  SetCursor(LoadCursorW(nullptr,hit?IDC_HAND:IDC_ARROW));
  if(msg==WM_LBUTTONDOWN){
   SetCapture(h);mouseDown={x,y};drag=!hit&&app.g.modal==Closed&&app.g.phase<=Run;action(hit);
  }else if(drag&&(wp&MK_LBUTTON)){
   int dx=x-mouseDown.x,dy=y-mouseDown.y;
   if(high(abs(dx),abs(dy))>low(42,r.right/10)){
    app.input(abs(dx)>abs(dy)?(dx>0?Right:Left):(dy>0?Down:Up));mouseDown={x,y};
   }
  }
  return 0;
 }
 case WM_CAPTURECHANGED:releaseControls();return 0;
 case WM_LBUTTONUP:releaseControls();ReleaseCapture();return 0;
 }
 return DefWindowProcW(h,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR cmd,int show){
 SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32|LOAD_LIBRARY_SEARCH_USER_DIRS);
 using Dpi=BOOL(WINAPI*)(DPI_AWARENESS_CONTEXT);
 auto dpi=(Dpi)GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetProcessDpiAwarenessContext");
 if(dpi)dpi(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);else SetProcessDPIAware();
 WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.style=CS_HREDRAW|CS_VREDRAW;wc.lpfnWndProc=windowProc;
 wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(100));
 wc.hIconSm=wc.hIcon;wc.lpszClassName=L"Orbita3DNative";RegisterClassExW(&wc);
 RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
 int aw=work.right-work.left,ah=work.bottom-work.top;
 int width=low(1600,aw*90/100),height=low(ah*89/100,width*10/16);
 RECT box{0,0,width,height};AdjustWindowRect(&box,WS_OVERLAPPEDWINDOW,FALSE);
 int ww=box.right-box.left,hh=box.bottom-box.top;
 HWND h=CreateWindowExW(0,wc.lpszClassName,L"Орбита 3D",WS_OVERLAPPEDWINDOW,work.left+(aw-ww)/2,work.top+(ah-hh)/2,ww,hh,nullptr,nullptr,instance,nullptr);
 if(!h)return 1;
 int result=0;
 try{
  settings(true);app.g.rng=GetTickCount()|1;app.g.reset();makeTones();
  graphics.initialize(h,gameFolder(),dataDir,app.g,wcsstr(cmd,L"--native")!=nullptr);
  ShowWindow(h,show);UpdateWindow(h);
  using Clock=std::chrono::steady_clock;
  auto last=Clock::now();
  while(running){
   MSG msg{};while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
    if(msg.message==WM_QUIT){running=false;break;}
    TranslateMessage(&msg);DispatchMessageW(&msg);
   }
   if(!running)break;
   fullscreen(h);
   RECT r{};GetClientRect(h,&r);
   if(IsIconic(h)||r.right<64||r.bottom<64){Sleep(48);last=Clock::now();continue;}
   if(holding&&GetTickCount64()>=nextMove){app.input(holding);nextMove=GetTickCount64()+90;}
   graphics.resize(r.right,r.bottom,app);
   auto now=Clock::now();float dt=std::chrono::duration<float>(now-last).count();last=now;
   if(pausedBySystem||app.newCamera){dt=.016f;pausedBySystem=false;}
   app.render(dt,float(r.right)/r.bottom,false);
   sound();graphics.paint(app);settings(false);
   if(!GetForegroundWindow()||GetForegroundWindow()!=h)Sleep(48);
  }
 }catch(const std::exception&e){
  MessageBoxA(nullptr,e.what(),"Orbita 3D | Direct3D 11",MB_OK|MB_ICONERROR);result=1;
 }
 PlaySoundW(nullptr,nullptr,0);graphics.finish();return result;
}
