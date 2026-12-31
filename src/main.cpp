#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <cmath>
#include <string>
#include <algorithm>
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"dxgi.lib")
using Microsoft::WRL::ComPtr;

static ComPtr<ID3D11Device> device;
static ComPtr<ID3D11DeviceContext> context;
static ComPtr<IDXGISwapChain> swapChain;
static ComPtr<ID3D11RenderTargetView> target;
enum class Screen { Menu, Race, Garage, Options };
static Screen screen=Screen::Menu;
static bool running=true;
static float carX=0.0f, speed=0.0f, roadOffset=0.0f;
static bool leftDown=false, rightDown=false, accelDown=false, brakeDown=false, boostDown=false;
static int clientW=1280, clientH=720;

static void resize(UINT w, UINT h) {
 if(!device || !swapChain || !w || !h) return;
 context->OMSetRenderTargets(0,nullptr,nullptr); target.Reset();
 if(SUCCEEDED(swapChain->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0))) {
  ComPtr<ID3D11Texture2D> back;
  if(SUCCEEDED(swapChain->GetBuffer(0,IID_PPV_ARGS(&back))))
   device->CreateRenderTargetView(back.Get(),nullptr,&target);
 }
}
static void fill(HDC dc,int l,int t,int r,int b,COLORREF color,int radius=0) {
 HBRUSH brush=CreateSolidBrush(color); HBRUSH old=(HBRUSH)SelectObject(dc,brush);
 HPEN pen=CreatePen(PS_SOLID,1,color); HPEN oldPen=(HPEN)SelectObject(dc,pen);
 if(radius) RoundRect(dc,l,t,r,b,radius,radius); else Rectangle(dc,l,t,r,b);
 SelectObject(dc,old); SelectObject(dc,oldPen); DeleteObject(brush); DeleteObject(pen);
}
static void label(HDC dc,const wchar_t* s,int x,int y,int size,COLORREF color,bool bold=false) {
 HFONT font=CreateFontW(-size,0,0,0,bold?FW_BOLD:FW_MEDIUM,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
  OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 HFONT old=(HFONT)SelectObject(dc,font); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,color);
 TextOutW(dc,x,y,s,(int)wcslen(s)); SelectObject(dc,old); DeleteObject(font);
}
static void button(HDC dc,int x,int y,int w,int h,const wchar_t* text,bool primary=false) {
 fill(dc,x,y,x+w,y+h,primary?RGB(0,190,255):RGB(24,39,58),10);
 label(dc,text,x+22,y+13,19,RGB(245,250,255),true);
}
static void drawCar(HDC dc,int cx,int cy,float scale,float phase) {
 int w=(int)(150*scale), h=(int)(48*scale);
 int bob=(int)(std::sin(phase)*3.0f);
 POINT body[8]={{cx-w/2,cy+bob},{cx-w/3,cy-h/2+bob},{cx+w/3,cy-h/2+bob},{cx+w/2,cy+bob},
                {cx+w/2-12,cy+h/2+bob},{cx-w/2+12,cy+h/2+bob},{cx-w/2,cy+bob},{cx-w/2,cy+bob}};
 HBRUSH red=CreateSolidBrush(RGB(0,185,245)); HPEN edge=CreatePen(PS_SOLID,2,RGB(180,235,255));
 auto ob=(HBRUSH)SelectObject(dc,red); auto op=(HPEN)SelectObject(dc,edge);
 Polygon(dc,body,6); SelectObject(dc,ob); SelectObject(dc,op); DeleteObject(red); DeleteObject(edge);
 fill(dc,cx-(int)(28*scale),cy-(int)(h*.30),cx+(int)(28*scale),cy+(int)(h*.12),RGB(9,22,36),5);
 fill(dc,cx-(int)(w*.34),cy+(int)(h*.30),cx-(int)(w*.18),cy+(int)(h*.57),RGB(5,8,13),4);
 fill(dc,cx+(int)(w*.18),cy+(int)(h*.30),cx+(int)(w*.34),cy+(int)(h*.57),RGB(5,8,13),4);
}
static void drawMenu(HDC dc,float time) {
 fill(dc,0,0,clientW,clientH,RGB(7,13,24));
 for(int i=0;i<18;i++) {
  int x=(i*173+(int)(time*22))%(clientW+80)-40;
  int y=70+(i*71)%550;
  fill(dc,x,y,x+2,y+2,RGB(50,90,120));
 }
 fill(dc,0,0,clientW,8,RGB(0,190,255));
 label(dc,L"APEX",72,66,58,RGB(245,250,255),true);
 label(dc,L"VELOCITY",76,126,24,RGB(0,190,255),true);
 label(dc,L"OWN THE CIRCUIT.",76,190,17,RGB(160,185,205),true);
 label(dc,L"Your racing starts here.",76,224,18,RGB(205,218,232));
 button(dc,76,300,245,54,L"START RACE",true);
 button(dc,76,370,245,50,L"VEHICLE GARAGE");
 button(dc,76,436,245,50,L"OPTIONS");
 button(dc,76,502,245,50,L"EXIT GAME");
 label(dc,L"FORMULA  /  SUPERBIKE",76,610,15,RGB(105,145,170),true);
 label(dc,L"BUILD  0.1  |  DIRECTX 11",76,642,13,RGB(90,112,135));
 // Animated hero vehicle and illuminated circuit lane.
 int cx=clientW-360+(int)(std::sin(time*.65f)*18);
 fill(dc,clientW-640,470,clientW-70,476,RGB(0,125,170));
 drawCar(dc,cx,360,2.15f,time*2.0f);
 label(dc,L"APEX VELOCITY",clientW-520,520,23,RGB(235,245,255),true);
 label(dc,L"THE NEXT LAP IS YOURS",clientW-520,554,14,RGB(0,190,255),true);
}
static void drawRace(HDC dc,float time) {
 fill(dc,0,0,clientW,clientH,RGB(8,17,29));
 // Distant horizon and track surface.
 fill(dc,0,0,clientW,250,RGB(14,38,53));
 fill(dc,0,250,clientW,clientH,RGB(22,52,49));
 POINT road[4]={{clientW/2-110,235},{clientW/2+110,235},{clientW-70,clientH},{70,clientH}};
 HBRUSH asphalt=CreateSolidBrush(RGB(39,45,55)); HPEN none=CreatePen(PS_SOLID,1,RGB(39,45,55));
 auto ob=(HBRUSH)SelectObject(dc,asphalt); auto op=(HPEN)SelectObject(dc,none); Polygon(dc,road,4);
 SelectObject(dc,ob); SelectObject(dc,op); DeleteObject(asphalt); DeleteObject(none);
 for(int i=0;i<9;i++) {
  int y=260+(int)((i*100+roadOffset)%(clientH-240));
  int half=12+(y-240)/4;
  fill(dc,clientW/2-2-half,y,clientW/2+2+half,y+22,RGB(220,225,230));
 }
 // Player vehicle responds to steering and speed.
 int cx=clientW/2+(int)(carX*260.0f);
 drawCar(dc,cx,clientH-145,1.65f,time*3.0f);
 fill(dc,28,25,350,116,RGB(10,20,34),12);
 label(dc,L"APEX VELOCITY  |  TEST LAP",48,39,15,RGB(0,190,255),true);
 wchar_t buf[80]; swprintf_s(buf,L"SPEED  %03d KM/H",(int)(speed*2.4f));
 label(dc,buf,48,69,22,RGB(245,250,255),true);
 fill(dc,clientW-280,30,clientW-40,42,RGB(38,53,68),6);
 fill(dc,clientW-276,34,clientW-276+(int)(232.0f*std::min(speed/100.0f,1.0f)),38,RGB(0,190,255),3);
 label(dc,L"W / UP  ACCELERATE     A D / ARROWS  STEER",36,clientH-48,14,RGB(225,235,245),true);
 label(dc,L"SPACE  BOOST     S / DOWN  BRAKE     ESC  MENU",36,clientH-25,13,RGB(140,170,190));
}
static void drawPanel(HDC dc,const wchar_t* heading,const wchar_t* line) {
 fill(dc,0,0,clientW,clientH,RGB(7,13,24)); fill(dc,0,0,clientW,8,RGB(0,190,255));
 label(dc,L"APEX VELOCITY",70,54,19,RGB(0,190,255),true);
 label(dc,heading,70,135,42,RGB(245,250,255),true);
 label(dc,line,72,205,18,RGB(175,195,215));
 button(dc,72,300,220,52,L"BACK TO MENU",true);
}
static void renderOverlay(HWND hwnd,float time) {
 HDC dc=GetDC(hwnd); if(!dc) return;
 if(screen==Screen::Menu) drawMenu(dc,time);
 else if(screen==Screen::Race) drawRace(dc,time);
 else if(screen==Screen::Garage) drawPanel(dc,L"VEHICLE GARAGE",L"Vehicle selection and tuning are coming in the next milestone.");
 else drawPanel(dc,L"OPTIONS",L"Controls: WASD or arrow keys, Space for boost, Escape for menu.");
 ReleaseDC(hwnd,dc);
}
static LRESULT CALLBACK wndproc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
 switch(msg) {
 case WM_SIZE: clientW=LOWORD(lp); clientH=HIWORD(lp); resize(clientW,clientH); return 0;
 case WM_DESTROY: running=false; PostQuitMessage(0); return 0;
 case WM_KEYDOWN:
  if(wp==VK_ESCAPE) { if(screen==Screen::Race || screen==Screen::Garage || screen==Screen::Options) screen=Screen::Menu; else {running=false;DestroyWindow(hwnd);} }
  if(wp=='A'||wp==VK_LEFT) leftDown=true;
  if(wp=='D'||wp==VK_RIGHT) rightDown=true;
  if(wp=='W'||wp==VK_UP) accelDown=true;
  if(wp=='S'||wp==VK_DOWN) brakeDown=true;
  if(wp==VK_SPACE) boostDown=true;
  return 0;
 case WM_KEYUP:
  if(wp=='A'||wp==VK_LEFT) leftDown=false;
  if(wp=='D'||wp==VK_RIGHT) rightDown=false;
  if(wp=='W'||wp==VK_UP) accelDown=false;
  if(wp=='S'||wp==VK_DOWN) brakeDown=false;
  if(wp==VK_SPACE) boostDown=false;
  return 0;
 case WM_LBUTTONDOWN: {
  int x=GET_X_LPARAM(lp), y=GET_Y_LPARAM(lp);
  if(screen==Screen::Menu) {
   if(x>=76&&x<=321&&y>=300&&y<=354) {screen=Screen::Race;speed=0;carX=0;}
   else if(x>=76&&x<=321&&y>=370&&y<=420) screen=Screen::Garage;
   else if(x>=76&&x<=321&&y>=436&&y<=486) screen=Screen::Options;
   else if(x>=76&&x<=321&&y>=502&&y<=552) {running=false;DestroyWindow(hwnd);}
  } else if((screen==Screen::Garage||screen==Screen::Options)&&x>=72&&x<=292&&y>=300&&y<=352) screen=Screen::Menu;
  return 0;
 }
 }
 return DefWindowProcW(hwnd,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
 const wchar_t* cls=L"ApexVelocityWindow";
 WNDCLASSW wc{}; wc.lpfnWndProc=wndproc; wc.hInstance=instance; wc.lpszClassName=cls; wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
 if(!RegisterClassW(&wc)) return 1;
 RECT r{0,0,1280,720}; AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
 HWND hwnd=CreateWindowW(cls,L"APEX VELOCITY | Racing Prototype",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
 if(!hwnd) return 2;
 DXGI_SWAP_CHAIN_DESC sd{}; sd.BufferCount=2; sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM; sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.OutputWindow=hwnd; sd.SampleDesc.Count=1; sd.Windowed=TRUE; sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
 D3D_FEATURE_LEVEL level{};
 HRESULT hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&sd,&swapChain,&device,&level,&context);
 if(FAILED(hr)) { MessageBoxW(hwnd,L"DirectX 11 initialization failed. Update your graphics driver and try again.",L"Apex Velocity",MB_ICONERROR); DestroyWindow(hwnd); return 3; }
 resize(1280,720); ShowWindow(hwnd,show);
 MSG msg{}; ULONGLONG previous=GetTickCount64();
 while(running) {
  while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
  if(!running) break;
  ULONGLONG now=GetTickCount64(); float dt=std::min((now-previous)*0.001f,0.05f); previous=now;
  float time=now*0.001f;
  if(screen==Screen::Race) {
   if(accelDown) speed=std::min(100.0f,speed+55.0f*dt);
   else speed=std::max(0.0f,speed-9.0f*dt);
   if(brakeDown) speed=std::max(0.0f,speed-85.0f*dt);
   if(boostDown) speed=std::min(125.0f,speed+75.0f*dt);
   if(leftDown) carX=std::max(-1.0f,carX-1.6f*dt);
   if(rightDown) carX=std::min(1.0f,carX+1.6f*dt);
   roadOffset+=speed*dt*1.7f;
  }
  if(target) {
   float c[4]={0.018f,0.035f,0.060f,1.0f};
   context->OMSetRenderTargets(1,target.GetAddressOf(),nullptr);
   context->ClearRenderTargetView(target.Get(),c);
   swapChain->Present(1,0);
   renderOverlay(hwnd,time);
  }
 }
 return static_cast<int>(msg.wParam);
}
