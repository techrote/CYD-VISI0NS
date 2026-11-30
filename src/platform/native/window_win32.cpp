#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include "host.h"
#include <array>
#include <cstdio>
#include <cstring>

namespace visions::host {
namespace {
struct WindowState {
  App& app;
  std::array<uint16_t,kWidth*kHeight> pixels{};
  RECT image{0,0,kWidth,kHeight};
  uint64_t previous_us=0,accumulator_us=0,last_present_us=0;
  bool mouse_down=false;
};
void touch(WindowState& s,int mx,int my,bool down) {
  const int w=s.image.right-s.image.left,h=s.image.bottom-s.image.top;
  if(w<1||h<1) return;
  const int x=(mx-s.image.left)*kWidth/w,y=(my-s.image.top)*kHeight/h;
  if(down&&!s.mouse_down&&(x<0||y<0||x>=kWidth||y>=kHeight)) return;
  s.mouse_down=down;
  s.app.input({true,down,x,y,static_cast<uint32_t>(GetTickCount64())});
}
LRESULT CALLBACK proc(HWND hwnd,UINT message,WPARAM wp,LPARAM lp) {
  auto* s=reinterpret_cast<WindowState*>(GetWindowLongPtr(hwnd,GWLP_USERDATA));
  if(message==WM_NCCREATE) {
    s=static_cast<WindowState*>(reinterpret_cast<CREATESTRUCT*>(lp)->lpCreateParams);
    SetWindowLongPtr(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(s));
  }
  if(!s) return DefWindowProc(hwnd,message,wp,lp);
  switch(message) {
   case WM_CREATE: SetTimer(hwnd,1,8,nullptr);s->previous_us=micros();return 0;
   case WM_ERASEBKGND:return 1;
   case WM_TIMER: {
    const uint64_t now=micros();
    s->accumulator_us+=std::min<uint64_t>(now-s->previous_us,100000);s->previous_us=now;
    unsigned updates=0;
    while(s->accumulator_us>=16667&&updates<4) {s->app.step();s->accumulator_us-=16667;++updates;}
    if(updates==4) s->accumulator_us=0;
    if(now-s->last_present_us>=33333) {
      render(s->app,s->pixels.data());s->last_present_us=now;InvalidateRect(hwnd,nullptr,FALSE);
    }
    return 0;
   }
   case WM_KEYDOWN: {
    switch(wp) {
      case VK_LEFT:s->app.action(Action::Previous);break;
      case VK_RIGHT:s->app.action(Action::Next);break;
      case VK_SPACE:s->app.action(Action::Pause);break;
      case 'P':s->app.action(Action::Preset);break;
      case 'C':s->app.action(Action::Palette);break;
      case 'R':s->app.action(Action::Reset);break;
      case 'H':s->app.action(Action::Hud);break;
      case 'S':try {writePPM("visions-screenshot.ppm",s->pixels.data());}catch(const std::exception& e){MessageBoxA(hwnd,e.what(),"Screenshot",MB_ICONERROR);}break;
      case VK_ESCAPE:DestroyWindow(hwnd);break;
    }
    return 0;
   }
   case WM_LBUTTONDOWN:SetCapture(hwnd);touch(*s,GET_X_LPARAM(lp),GET_Y_LPARAM(lp),true);return 0;
   case WM_MOUSEMOVE:if(s->mouse_down)touch(*s,GET_X_LPARAM(lp),GET_Y_LPARAM(lp),true);return 0;
   case WM_LBUTTONUP:touch(*s,GET_X_LPARAM(lp),GET_Y_LPARAM(lp),false);ReleaseCapture();return 0;
   case WM_CAPTURECHANGED:s->mouse_down=false;s->app.cancelInput();return 0;
   case WM_PAINT: {
    PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);RECT client;GetClientRect(hwnd,&client);
    HBRUSH background=CreateSolidBrush(RGB(7,11,17));FillRect(dc,&client,background);DeleteObject(background);
    const int avail_w=std::max(1,static_cast<int>(client.right)-32),avail_h=std::max(1,static_cast<int>(client.bottom)-120);
    const double scale=std::min(avail_w/static_cast<double>(kWidth),avail_h/static_cast<double>(kHeight));
    const int w=std::max(1,static_cast<int>(kWidth*scale)),h=std::max(1,static_cast<int>(kHeight*scale));
    const int x=(client.right-w)/2,y=60;s->image={x,y,x+w,y+h};
    struct Bitmap {BITMAPINFOHEADER header;DWORD masks[3];} bmp{};
    bmp.header.biSize=sizeof(BITMAPINFOHEADER);bmp.header.biWidth=kWidth;bmp.header.biHeight=-kHeight;
    bmp.header.biPlanes=1;bmp.header.biBitCount=16;bmp.header.biCompression=BI_BITFIELDS;
    bmp.masks[0]=0xf800;bmp.masks[1]=0x07e0;bmp.masks[2]=0x001f;
    SetStretchBltMode(dc,COLORONCOLOR);
    StretchDIBits(dc,x,y,w,h,0,0,kWidth,kHeight,s->pixels.data(),reinterpret_cast<BITMAPINFO*>(&bmp),DIB_RGB_COLORS,SRCCOPY);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(94,223,205));
    const HFONT font=static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));auto old=SelectObject(dc,font);
    char title[256];std::snprintf(title,sizeof(title),"CYD-VISI0NS   /   %s   /   %s   /   %s%s",s->app.scene()->info().name,
      s->app.scene()->info().presets[s->app.preset()],paletteName(s->app.paletteIndex()),s->app.paused()?"   PAUSED":"");
    TextOutA(dc,16,14,title,static_cast<int>(std::strlen(title)));
    SetTextColor(dc,RGB(156,176,190));char param[256];const auto p=s->app.parameters();
    std::snprintf(param,sizeof(param),"%s %.2f    %s %.2f    |    320 x 240 RGB565    |    Native preview, physical performance NOT-RUN",s->app.scene()->info().param_x,p.x,s->app.scene()->info().param_y,p.y);
    TextOutA(dc,16,34,param,static_cast<int>(std::strlen(param)));
    const char* keys="LEFT/RIGHT Scene     P Preset     C Palette     SPACE Pause     R Reset     H Controls     S Screenshot";
    TextOutA(dc,16,client.bottom-43,keys,static_cast<int>(std::strlen(keys)));
    const char* mouse="Drag in the image to shape both parameters. Click for the CYD controls. Hold to pause.";
    TextOutA(dc,16,client.bottom-23,mouse,static_cast<int>(std::strlen(mouse)));
    SelectObject(dc,old);EndPaint(hwnd,&ps);return 0;
   }
   case WM_DESTROY:KillTimer(hwnd,1);PostQuitMessage(0);return 0;
  }
  return DefWindowProc(hwnd,message,wp,lp);
}
}
int window(App& app) {
  SetProcessDPIAware();const HINSTANCE instance=GetModuleHandle(nullptr);
  WNDCLASSA wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.lpszClassName="CYDVISI0NS";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
  if(!RegisterClassA(&wc))throw std::runtime_error("Cannot register preview window");
  WindowState state{app};render(app,state.pixels.data());
  HWND hwnd=CreateWindowA(wc.lpszClassName,"CYD-VISI0NS | Visual laboratory",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1000,880,nullptr,nullptr,instance,&state);
  if(!hwnd)throw std::runtime_error("Cannot create preview window");
  ShowWindow(hwnd,SW_SHOW);MSG msg;
  while(GetMessage(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessage(&msg);}
  return 0;
}
} // namespace visions::host
