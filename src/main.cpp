#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <cmath>
#include <algorithm>
#include <array>
#include <fstream>
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"dxgi.lib")
using Microsoft::WRL::ComPtr;
static ComPtr<ID3D11Device> device;
static ComPtr<ID3D11DeviceContext> context;
static ComPtr<IDXGISwapChain> swapChain;
static ComPtr<ID3D11RenderTargetView> target;
enum class Screen { Menu, Race, Garage, Characters, Options };
static Screen screen=Screen::Menu;
static bool running=true;
static float carX=0.0f, speed=0.0f, roadOffset=0.0f;
static bool leftDown=false, rightDown=false, accelDown=false, brakeDown=false, boostDown=false;
static int clientW=1280, clientH=720;
static constexpr int CharacterCount=18, CharacterPrice=250;
static int credits=1000, selectedCharacter=0;
static std::array<bool,CharacterCount> unlocked{};
static void saveProgress(){std::ofstream f("apex_velocity_save.txt",std::ios::trunc);if(!f)return;unsigned int mask=0;for(int i=0;i<CharacterCount;i++)if(unlocked[i])mask|=(1u<<i);f<<credits<<" "<<selectedCharacter<<" "<<mask;}
static void loadProgress(){unlocked.fill(false);unlocked[0]=true;std::ifstream f("apex_velocity_save.txt");if(!f)return;unsigned int mask=1;int c=credits,s=0;if(f>>c>>s>>mask){credits=std::clamp(c,0,9999999);selectedCharacter=std::clamp(s,0,CharacterCount-1);for(int i=0;i<CharacterCount;i++)unlocked[i]=(mask&(1u<<i))!=0;unlocked[0]=true;if(!unlocked[selectedCharacter])selectedCharacter=0;}}
static void clearInput(){leftDown=rightDown=accelDown=brakeDown=boostDown=false;}
static void resize(UINT w,UINT h){
 if(!device||!swapChain||!w||!h)return;
 context->OMSetRenderTargets(0,nullptr,nullptr);target.Reset();
 if(SUCCEEDED(swapChain->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0))){
  ComPtr<ID3D11Texture2D> back;
  if(SUCCEEDED(swapChain->GetBuffer(0,IID_PPV_ARGS(&back))))
   device->CreateRenderTargetView(back.Get(),nullptr,&target);
 }
}
static void fill(HDC dc,int l,int t,int r,int b,COLORREF color,int radius=0){
 HBRUSH brush=CreateSolidBrush(color),old=(HBRUSH)SelectObject(dc,brush);
 HPEN pen=CreatePen(PS_SOLID,1,color),oldPen=(HPEN)SelectObject(dc,pen);
 if(radius)RoundRect(dc,l,t,r,b,radius,radius);else Rectangle(dc,l,t,r,b);
 SelectObject(dc,old);SelectObject(dc,oldPen);DeleteObject(brush);DeleteObject(pen);
}
static void label(HDC dc,const wchar_t*s,int x,int y,int size,COLORREF color,bool bold=false){
 HFONT font=CreateFontW(-size,0,0,0,bold?FW_BOLD:FW_MEDIUM,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 HFONT old=(HFONT)SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);
 TextOutW(dc,x,y,s,(int)wcslen(s));SelectObject(dc,old);DeleteObject(font);
}
static void button(HDC dc,int x,int y,int w,int h,const wchar_t*text,bool primary=false){
 fill(dc,x,y,x+w,y+h,primary?RGB(0,190,255):RGB(24,39,58),10);label(dc,text,x+22,y+13,19,RGB(245,250,255),true);
}
static void drawCar(HDC dc,int cx,int cy,float scale,float phase){
 int w=(int)(150*scale),h=(int)(48*scale),bob=(int)(std::sin(phase)*3.0f);
 POINT body[6]={{cx-w/2,cy+bob},{cx-w/3,cy-h/2+bob},{cx+w/3,cy-h/2+bob},{cx+w/2,cy+bob},{cx+w/2-12,cy+h/2+bob},{cx-w/2+12,cy+h/2+bob}};
 HBRUSH red=CreateSolidBrush(RGB(0,185,245));HPEN edge=CreatePen(PS_SOLID,2,RGB(180,235,255));
 auto ob=(HBRUSH)SelectObject(dc,red);auto op=(HPEN)SelectObject(dc,edge);
 Polygon(dc,body,6);SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(red);DeleteObject(edge);
 fill(dc,cx-(int)(28*scale),cy-(int)(h*.30),cx+(int)(28*scale),cy+(int)(h*.12),RGB(9,22,36),5);
 fill(dc,cx-(int)(w*.34),cy+(int)(h*.30),cx-(int)(w*.18),cy+(int)(h*.57),RGB(5,8,13),4);
 fill(dc,cx+(int)(w*.18),cy+(int)(h*.30),cx+(int)(w*.34),cy+(int)(h*.57),RGB(5,8,13),4);
}
static void drawMenu(HDC dc,float time){
 fill(dc,0,0,clientW,clientH,RGB(7,13,24));
 for(int i=0;i<18;i++){int x=(i*173+(int)(time*22))%(clientW+80)-40,y=70+(i*71)%550;fill(dc,x,y,x+2,y+2,RGB(50,90,120));}
 fill(dc,0,0,clientW,8,RGB(0,190,255));label(dc,L"APEX",72,66,58,RGB(245,250,255),true);
 label(dc,L"VELOCITY",76,126,24,RGB(0,190,255),true);label(dc,L"OWN THE CIRCUIT.",76,190,17,RGB(160,185,205),true);
 label(dc,L"Your racing starts here.",76,224,18,RGB(205,218,232));wchar_t wallet[80];swprintf_s(wallet,L"CREDITS  %d",credits);label(dc,wallet,76,263,17,RGB(255,210,80),true);
 button(dc,76,300,245,54,L"START RACE",true);button(dc,76,370,245,50,L"VEHICLE GARAGE");
 button(dc,76,436,245,50,L"DRIVER CHARACTERS");button(dc,76,502,245,50,L"OPTIONS");button(dc,76,568,245,50,L"EXIT GAME");
 label(dc,L"FORMULA  /  SUPERBIKE",76,610,15,RGB(105,145,170),true);label(dc,L"BUILD  0.1  |  DIRECTX 11",76,642,13,RGB(90,112,135));
 int cx=clientW-360+(int)(std::sin(time*.65f)*18);fill(dc,clientW-640,470,clientW-70,476,RGB(0,125,170));
 drawCar(dc,cx,360,2.15f,time*2.0f);label(dc,L"APEX VELOCITY",clientW-520,520,23,RGB(235,245,255),true);
 label(dc,L"THE NEXT LAP IS YOURS",clientW-520,554,14,RGB(0,190,255),true);
}
static void drawRace(HDC dc,float time){
 fill(dc,0,0,clientW,clientH,RGB(8,17,29));fill(dc,0,0,clientW,250,RGB(14,38,53));fill(dc,0,250,clientW,clientH,RGB(22,52,49));
 POINT road[4]={{clientW/2-110,235},{clientW/2+110,235},{clientW-70,clientH},{70,clientH}};
 HBRUSH asphalt=CreateSolidBrush(RGB(39,45,55));HPEN none=CreatePen(PS_SOLID,1,RGB(39,45,55));
 auto ob=(HBRUSH)SelectObject(dc,asphalt);auto op=(HPEN)SelectObject(dc,none);Polygon(dc,road,4);SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(asphalt);DeleteObject(none);
 const int travelRange=std::max(clientH-240,1);
 for(int i=0;i<9;i++){float wrapped=std::fmod((float)(i*100)+roadOffset,(float)travelRange);int y=260+(int)wrapped;int half=12+(y-240)/4;fill(dc,clientW/2-2-half,y,clientW/2+2+half,y+22,RGB(220,225,230));}
 drawCar(dc,clientW/2+(int)(carX*260.0f),clientH-145,1.65f,time*3.0f);
 fill(dc,28,25,350,116,RGB(10,20,34),12);label(dc,L"APEX VELOCITY  |  TEST LAP",48,39,15,RGB(0,190,255),true);
 wchar_t buf[80];swprintf_s(buf,L"SPEED  %03d KM/H",(int)(speed*2.4f));label(dc,buf,48,69,22,RGB(245,250,255),true);
 fill(dc,clientW-280,30,clientW-40,42,RGB(38,53,68),6);fill(dc,clientW-276,34,clientW-276+(int)(232.0f*std::min(speed/100.0f,1.0f)),38,RGB(0,190,255),3);
 label(dc,L"W / UP  ACCELERATE     A D / ARROWS  STEER",36,clientH-48,14,RGB(225,235,245),true);
 label(dc,L"SPACE  BOOST     S / DOWN  BRAKE     ESC  MENU",36,clientH-25,13,RGB(140,170,190));
}
static void drawCharacters(HDC dc){
 fill(dc,0,0,clientW,clientH,RGB(7,13,24));fill(dc,0,0,clientW,8,RGB(0,190,255));
 label(dc,L"DRIVER ROSTER",48,34,34,RGB(245,250,255),true);
 wchar_t wallet[80];swprintf_s(wallet,L"CREDITS  %d",credits);label(dc,wallet,clientW-250,48,19,RGB(255,210,80),true);
 label(dc,L"Select a driver or spend 250 credits to unlock one.",50,83,15,RGB(160,185,205));
 for(int i=0;i<CharacterCount;i++){int col=i%6,row=i/6,x=48+col*195,y=125+row*155;bool owned=unlocked[i],sel=selectedCharacter==i;
 fill(dc,x,y,x+175,y+132,sel?RGB(0,92,125):(owned?RGB(20,42,58):RGB(27,31,42)),10);
 fill(dc,x+60,y+12,x+115,y+67,owned?RGB(0,185,220):RGB(73,79,91),8);
 fill(dc,x+76,y+22,x+99,y+45,RGB(235,205,165),5);fill(dc,x+70,y+47,x+105,y+66,owned?RGB(30+(i*23)%150,90+(i*17)%100,160):RGB(75,80,90),4);
 wchar_t name[40];swprintf_s(name,L"DRIVER %c",L'A'+i);label(dc,name,x+14,y+76,14,RGB(240,245,250),true);
 label(dc,sel?L"SELECTED":(owned?L"UNLOCKED - SELECT":L"LOCKED - 250 CREDITS"),x+14,y+103,11,sel?RGB(110,235,255):(owned?RGB(125,225,170):RGB(255,190,100)),true);}
 button(dc,48,615,190,48,L"BACK TO MENU",true);
}
static void drawPanel(HDC dc,const wchar_t*heading,const wchar_t*line){
 fill(dc,0,0,clientW,clientH,RGB(7,13,24));fill(dc,0,0,clientW,8,RGB(0,190,255));
 label(dc,L"APEX VELOCITY",70,54,19,RGB(0,190,255),true);label(dc,heading,70,135,42,RGB(245,250,255),true);
 label(dc,line,72,205,18,RGB(175,195,215));button(dc,72,300,220,52,L"BACK TO MENU",true);
}
static void renderOverlay(HWND hwnd,float time){
 HDC dc=GetDC(hwnd);if(!dc)return;
 if(screen==Screen::Menu)drawMenu(dc,time);else if(screen==Screen::Race)drawRace(dc,time);
 else if(screen==Screen::Characters)drawCharacters(dc);else if(screen==Screen::Garage)drawPanel(dc,L"VEHICLE GARAGE",L"Vehicle selection and tuning are coming in the next milestone.");
 else drawPanel(dc,L"OPTIONS",L"Controls: WASD or arrow keys, Space for boost, Escape for menu.");
 ReleaseDC(hwnd,dc);
}
static LRESULT CALLBACK wndproc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_ERASEBKGND:return 1;
 case WM_SIZE:clientW=std::max(1,(int)LOWORD(lp));clientH=std::max(1,(int)HIWORD(lp));resize(clientW,clientH);return 0;
 case WM_KILLFOCUS:clearInput();return 0;
 case WM_DESTROY:running=false;PostQuitMessage(0);return 0;
 case WM_KEYDOWN:
  if(wp==VK_ESCAPE){if(screen==Screen::Race||screen==Screen::Garage||screen==Screen::Options)screen=Screen::Menu;else{running=false;DestroyWindow(hwnd);}}
  if(wp=='A'||wp==VK_LEFT)leftDown=true;if(wp=='D'||wp==VK_RIGHT)rightDown=true;
  if(wp=='W'||wp==VK_UP)accelDown=true;if(wp=='S'||wp==VK_DOWN)brakeDown=true;if(wp==VK_SPACE)boostDown=true;return 0;
 case WM_KEYUP:
  if(wp=='A'||wp==VK_LEFT)leftDown=false;if(wp=='D'||wp==VK_RIGHT)rightDown=false;
  if(wp=='W'||wp==VK_UP)accelDown=false;if(wp=='S'||wp==VK_DOWN)brakeDown=false;if(wp==VK_SPACE)boostDown=false;return 0;
 case WM_LBUTTONDOWN:{
  int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
  if(screen==Screen::Menu){
   if(x>=76&&x<=321&&y>=300&&y<=354){screen=Screen::Race;speed=0;carX=0;roadOffset=0;clearInput();}
   else if(x>=76&&x<=321&&y>=370&&y<=420)screen=Screen::Garage;
   else if(x>=76&&x<=321&&y>=436&&y<=486)screen=Screen::Characters;
   else if(x>=76&&x<=321&&y>=502&&y<=552)screen=Screen::Options;
   else if(x>=76&&x<=321&&y>=568&&y<=618){running=false;DestroyWindow(hwnd);}
  }else if(screen==Screen::Characters){
   if(y>=615&&y<=663&&x>=48&&x<=238)screen=Screen::Menu;
   else if(y>=125&&y<590&&x>=48&&x<48+6*195){int col=(x-48)/195,row=(y-125)/155,index=row*6+col;
    if(index>=0&&index<CharacterCount){if(unlocked[index])selectedCharacter=index;else if(credits>=CharacterPrice){credits-=CharacterPrice;unlocked[index]=true;selectedCharacter=index;}saveProgress();}}
  }else if((screen==Screen::Garage||screen==Screen::Options)&&x>=72&&x<=292&&y>=300&&y<=352)screen=Screen::Menu;
  return 0;
 }
 }
 return DefWindowProcW(hwnd,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
 loadProgress();
 const wchar_t*cls=L"ApexVelocityWindow";WNDCLASSW wc{};wc.lpfnWndProc=wndproc;wc.hInstance=instance;wc.lpszClassName=cls;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
 if(!RegisterClassW(&wc))return 1;
 RECT r{0,0,1280,720};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
 HWND hwnd=CreateWindowW(cls,L"APEX VELOCITY | Racing Prototype",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
 if(!hwnd)return 2;
 DXGI_SWAP_CHAIN_DESC sd{};sd.BufferCount=2;sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.OutputWindow=hwnd;sd.SampleDesc.Count=1;sd.Windowed=TRUE;sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
 D3D_FEATURE_LEVEL level{};HRESULT hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&sd,&swapChain,&device,&level,&context);
 if(FAILED(hr)){MessageBoxW(hwnd,L"DirectX 11 initialization failed. Update your graphics driver and try again.",L"Apex Velocity",MB_ICONERROR);DestroyWindow(hwnd);return 3;}
 resize(1280,720);ShowWindow(hwnd,show);MSG msg{};ULONGLONG previous=GetTickCount64();
 while(running){
  while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}if(!running)break;
  ULONGLONG now=GetTickCount64();float dt=std::min((now-previous)*0.001f,0.05f);previous=now;float time=now*0.001f;
  if(screen==Screen::Race){
   if(accelDown)speed=std::min(100.0f,speed+55.0f*dt);else speed=std::max(0.0f,speed-9.0f*dt);
   if(brakeDown)speed=std::max(0.0f,speed-85.0f*dt);if(boostDown)speed=std::min(125.0f,speed+75.0f*dt);
   if(leftDown)carX=std::max(-1.0f,carX-1.6f*dt);if(rightDown)carX=std::min(1.0f,carX+1.6f*dt);
   roadOffset+=speed*dt*1.7f;if(roadOffset>100000.0f)roadOffset=std::fmod(roadOffset,(float)std::max(clientH-240,1));
  }
  if(target){const float c[4]={0.018f,0.035f,0.060f,1.0f};context->OMSetRenderTargets(1,target.GetAddressOf(),nullptr);context->ClearRenderTargetView(target.Get(),c);swapChain->Present(1,0);renderOverlay(hwnd,time);}
  Sleep(1);
 }
 return (int)msg.wParam;
}
