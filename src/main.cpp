#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <string>
#include <algorithm>
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"dxgi.lib")
using Microsoft::WRL::ComPtr;
static ComPtr<ID3D11Device> device;
static ComPtr<ID3D11DeviceContext> context;
static ComPtr<IDXGISwapChain> swapChain;
static ComPtr<ID3D11RenderTargetView> target;
static bool running=true;
static void resize(UINT w, UINT h) {
 if(!device || !swapChain || !w || !h) return;
 context->OMSetRenderTargets(0,nullptr,nullptr); target.Reset();
 if(SUCCEEDED(swapChain->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0))) {
  ComPtr<ID3D11Texture2D> back;
  if(SUCCEEDED(swapChain->GetBuffer(0,IID_PPV_ARGS(&back))))
   device->CreateRenderTargetView(back.Get(),nullptr,&target);
 }
}
static LRESULT CALLBACK wndproc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
 switch(msg) {
 case WM_SIZE: resize(LOWORD(lp),HIWORD(lp)); return 0;
 case WM_DESTROY: running=false; PostQuitMessage(0); return 0;
 case WM_KEYDOWN: if(wp==VK_ESCAPE){running=false;DestroyWindow(hwnd);} return 0;
 }
 return DefWindowProcW(hwnd,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE, PWSTR,int show) {
 const wchar_t* cls=L"ApexVelocityWindow";
 WNDCLASSW wc{}; wc.lpfnWndProc=wndproc; wc.hInstance=instance; wc.lpszClassName=cls; wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
 if(!RegisterClassW(&wc)) return 1;
 RECT r{0,0,1280,720}; AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
 HWND hwnd=CreateWindowW(cls,L"APEX VELOCITY | DirectX 11 Prototype",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
 if(!hwnd) return 2;
 DXGI_SWAP_CHAIN_DESC sd{}; sd.BufferCount=2; sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM; sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.OutputWindow=hwnd; sd.SampleDesc.Count=1; sd.Windowed=TRUE; sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
 D3D_FEATURE_LEVEL level{};
 HRESULT hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&sd,&swapChain,&device,&level,&context);
 if(FAILED(hr)) { MessageBoxW(hwnd,L"DirectX 11 initialization failed. Update your graphics driver and try again.",L"Apex Velocity",MB_ICONERROR); DestroyWindow(hwnd); return 3; }
 resize(1280,720);
 ShowWindow(hwnd,show);
 MSG msg{};
 while(running) {
  while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
  if(!running) break;
  if(target) {
   const float t=static_cast<float>(GetTickCount64())*0.00025f;
   float c[4]={0.025f+0.015f*(1.0f+sinf(t)),0.045f,0.085f+0.025f*(1.0f+cosf(t)),1.0f};
   context->OMSetRenderTargets(1,target.GetAddressOf(),nullptr);
   context->ClearRenderTargetView(target.Get(),c);
   swapChain->Present(1,0);
  }
 }
 return static_cast<int>(msg.wParam);
}
