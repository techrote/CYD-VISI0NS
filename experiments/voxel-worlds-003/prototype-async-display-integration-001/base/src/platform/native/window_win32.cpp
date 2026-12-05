#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include "host.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <iomanip>
#include <iostream>

namespace visions::host {
namespace {
struct WindowState {
  App& app;
  std::array<uint16_t,kWidth*kHeight> pixels{};
  RECT image{0,0,kWidth,kHeight};
  uint64_t previous_us=0,accumulator_us=0,last_present_us=0;
  bool mouse_down=false;
  const std::string* smoke_capture=nullptr;
  unsigned timer_count=0,paints=0;
  bool gdi_ok=true,interaction_ok=true;
  bool model_controls_ok=false,fullscreen_restore_ok=false;
  bool fullscreen=false;
  WINDOWPLACEMENT placement{sizeof(WINDOWPLACEMENT)};
  int exit_code=0;
};
void toggleFullscreen(HWND hwnd,WindowState& state) {
  if(!state.fullscreen) {
    MONITORINFO monitor{sizeof(MONITORINFO)};
    if(!GetWindowPlacement(hwnd,&state.placement)||!GetMonitorInfo(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&monitor))return;
    SetWindowLongPtr(hwnd,GWL_STYLE,GetWindowLongPtr(hwnd,GWL_STYLE)&~WS_OVERLAPPEDWINDOW);
    SetWindowPos(hwnd,nullptr,monitor.rcMonitor.left,monitor.rcMonitor.top,
      monitor.rcMonitor.right-monitor.rcMonitor.left,monitor.rcMonitor.bottom-monitor.rcMonitor.top,
      SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_FRAMECHANGED);
    state.fullscreen=true;
  }else{
    SetWindowLongPtr(hwnd,GWL_STYLE,GetWindowLongPtr(hwnd,GWL_STYLE)|WS_OVERLAPPEDWINDOW);
    SetWindowPlacement(hwnd,&state.placement);
    SetWindowPos(hwnd,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_FRAMECHANGED);
    state.fullscreen=false;
  }
}
bool captureClient(HWND hwnd,WindowState& state) {
  RECT client;GetClientRect(hwnd,&client);
  const int width=client.right,height=client.bottom;
  BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
  info.bmiHeader.biWidth=width;info.bmiHeader.biHeight=-height;
  info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
  HDC source=GetDC(hwnd);if(!source)return false;
  HDC memory=CreateCompatibleDC(source);void* pixels=nullptr;
  HBITMAP bitmap=CreateDIBSection(source,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
  if(!memory||!bitmap){if(memory)DeleteDC(memory);if(bitmap)DeleteObject(bitmap);ReleaseDC(hwnd,source);return false;}
  const auto old=SelectObject(memory,bitmap);
  bool ok=BitBlt(memory,0,0,width,height,source,0,0,SRCCOPY)!=FALSE;
  GdiFlush();unsigned probes=0,mismatches=0;
  if(state.image.right-state.image.left!=kWidth||state.image.bottom-state.image.top!=kHeight)ok=false;
  if(ok) {
    const auto* actual=static_cast<const uint32_t*>(pixels);
    for(int y=3;y<kHeight;y+=11)for(int x=3;x<kWidth;x+=11) {
      const uint16_t expected=state.pixels[y*kWidth+x];
      const uint32_t observed=actual[(y+state.image.top)*width+x+state.image.left];
      const int er=(expected>>11)*255/31,eg=((expected>>5)&63)*255/63,eb=(expected&31)*255/31;
      if(std::abs(er-static_cast<int>((observed>>16)&255))>8||std::abs(eg-static_cast<int>((observed>>8)&255))>8||std::abs(eb-static_cast<int>(observed&255))>8)++mismatches;
      ++probes;
    }
    BITMAPFILEHEADER header{};header.bfType=0x4d42;header.bfOffBits=sizeof(header)+sizeof(BITMAPINFOHEADER);
    header.bfSize=header.bfOffBits+static_cast<DWORD>(width*height*4);
    std::ofstream out(*state.smoke_capture,std::ios::binary);
    out.write(reinterpret_cast<const char*>(&header),sizeof(header));
    out.write(reinterpret_cast<const char*>(&info.bmiHeader),sizeof(BITMAPINFOHEADER));
    out.write(static_cast<const char*>(pixels),static_cast<std::streamsize>(width)*height*4);
    ok=out.good()&&probes>100&&mismatches==0&&state.gdi_ok&&state.interaction_ok&&state.paints>=2;
  }
  std::ofstream receipt(*state.smoke_capture+".json");
  receipt<<"{\"schema\":1,\"evidence\":\"native-Windows-GDI-execution\",\"source\":\""<<VISIONS_SOURCE_SHA
    <<"\",\"pass\":"<<(ok?"true":"false")<<",\"paint_calls\":"<<state.paints<<",\"pixel_probes\":"<<probes
    <<",\"mismatches\":"<<mismatches<<",\"channel_tolerance\":8,\"interaction_pass\":"<<(state.interaction_ok?"true":"false")
    <<",\"model_controls_pass\":"<<(state.model_controls_ok?"true":"false")<<",\"fullscreen_restore_pass\":"<<(state.fullscreen_restore_ok?"true":"false")
    <<",\"scene\":\""<<state.app.scene()->info().id<<"\",\"model\":\""<<state.app.modelName()<<"\",\"frame_hash\":\""<<std::hex<<std::setw(16)<<std::setfill('0')
    <<hashBytes(state.pixels.data(),state.pixels.size()*sizeof(uint16_t))<<"\",\"physical_cyd\":\"NOT-RUN\"}\n";
  ok=ok&&receipt.good();
  SelectObject(memory,old);DeleteObject(bitmap);DeleteDC(memory);ReleaseDC(hwnd,source);
  return ok;
}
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
    if(s->smoke_capture) {
      ++s->timer_count;s->app.step();
      if(s->timer_count==3) {
        const size_t next=(s->app.index()+1)%sceneCount();
        SendMessage(hwnd,WM_KEYDOWN,VK_RIGHT,0);SendMessage(hwnd,WM_KEYDOWN,'P',0);
        SendMessage(hwnd,WM_KEYDOWN,'C',0);SendMessage(hwnd,WM_KEYDOWN,VK_SPACE,0);
        s->app.setHud(false);SendMessage(hwnd,WM_KEYDOWN,'H',0);
        s->interaction_ok=s->app.index()==next&&s->app.preset()==1&&s->app.paletteIndex()==1&&s->app.paused()&&s->app.hud();
        const int x=s->image.left,y=s->image.top;
        SendMessage(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x+160,y+120));
        SendMessage(hwnd,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(x+220,y+150));
        SendMessage(hwnd,WM_LBUTTONUP,0,MAKELPARAM(x+220,y+150));
        const auto parameters=s->app.parameters();
        s->interaction_ok=s->interaction_ok&&std::abs(parameters.x-220.0f/319)<0.01f&&std::abs(parameters.y-89.0f/239)<0.01f;
        SendMessage(hwnd,WM_KEYDOWN,'H',0);SendMessage(hwnd,WM_KEYDOWN,VK_SPACE,0);SendMessage(hwnd,WM_KEYDOWN,'R',0);
        s->interaction_ok=s->interaction_ok&&!s->app.hud()&&!s->app.paused()&&s->app.frame()==0;
      }
      if(s->timer_count==4) {
        const int index=findScene("morphogen");
        const bool selected=index>=0&&s->app.select(static_cast<size_t>(index),2);
        s->model_controls_ok=selected;
        if(selected) {
          s->app.setParameters(0.27f,0.81f);
          SendMessage(hwnd,WM_KEYDOWN,'M',0);
          const auto parameters=s->app.parameters();
          s->model_controls_ok=s->app.model()==SceneModel::Float&&s->app.frame()==0&&
            std::abs(parameters.x-0.27f)<0.001f&&std::abs(parameters.y-0.81f)<0.001f;
          SendMessage(hwnd,WM_KEYDOWN,'P',0);SendMessage(hwnd,WM_KEYDOWN,'R',0);
          s->model_controls_ok=s->model_controls_ok&&s->app.model()==SceneModel::Float&&s->app.preset()==0&&s->app.frame()==0;
          SendMessage(hwnd,WM_KEYDOWN,'M',0);
          s->model_controls_ok=s->model_controls_ok&&s->app.model()==SceneModel::Default;
          SendMessage(hwnd,WM_KEYDOWN,'M',0);
          s->model_controls_ok=s->model_controls_ok&&s->app.model()==SceneModel::Float;
        }
        s->interaction_ok=s->interaction_ok&&s->model_controls_ok;
      }
      if(s->timer_count==5) {
        RECT before{},after{};GetClientRect(hwnd,&before);
        SendMessage(hwnd,WM_KEYDOWN,VK_F11,0);
        s->fullscreen_restore_ok=s->fullscreen;
        SendMessage(hwnd,WM_KEYDOWN,VK_F11,0);GetClientRect(hwnd,&after);
        s->fullscreen_restore_ok=s->fullscreen_restore_ok&&!s->fullscreen&&
          before.left==after.left&&before.right==after.right&&before.top==after.top&&before.bottom==after.bottom;
        s->interaction_ok=s->interaction_ok&&s->fullscreen_restore_ok;
      }
      if(s->timer_count==6) {
        const int index=findScene("fluid");
        bool checked=index>=0&&s->app.select(static_cast<size_t>(index),1);
        if(checked) {
          s->app.setParameters(0.31f,0.72f);SendMessage(hwnd,WM_KEYDOWN,'M',0);
          const auto parameters=s->app.parameters();
          checked=s->app.model()==SceneModel::FirstOrder&&s->app.frame()==0&&
            std::abs(parameters.x-0.31f)<0.001f&&std::abs(parameters.y-0.72f)<0.001f;
          SendMessage(hwnd,WM_KEYDOWN,'P',0);SendMessage(hwnd,WM_KEYDOWN,'R',0);
          checked=checked&&s->app.model()==SceneModel::FirstOrder&&s->app.preset()==2&&s->app.frame()==0;
          SendMessage(hwnd,WM_KEYDOWN,'M',0);checked=checked&&s->app.model()==SceneModel::Default;
        }
        s->model_controls_ok=s->model_controls_ok&&checked;
        s->interaction_ok=s->interaction_ok&&checked;
      }
      render(s->app,s->pixels.data());InvalidateRect(hwnd,nullptr,FALSE);UpdateWindow(hwnd);
      if(s->timer_count==7){s->exit_code=captureClient(hwnd,*s)?0:1;DestroyWindow(hwnd);}
      return 0;
    }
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
      case 'M':s->app.action(Action::Model);break;
      case 'S':try {render(s->app,s->pixels.data());writeBMP("visions-screenshot.bmp",s->pixels.data());}catch(const std::exception& e){MessageBoxA(hwnd,e.what(),"Screenshot",MB_ICONERROR);}break;
      case VK_F1:MessageBoxA(hwnd,
        "Left / right: change scene\nP: preset\nC: palette\nSpace: pause or resume\nR: reset the same seed\n"
        "H: show or hide CYD controls\nM: switch MORPHOGEN precision or FLUID dye transport\n"
        "S: save an exact BMP in the current folder\nF11: fullscreen\nEscape: close\n\n"
        "Drag the image to adjust its two named parameters. Click for the CYD controls; hold to pause.\n\n"
        "This is the native preview. Physical CYD performance remains NOT-RUN.",
        "CYD-VISI0NS controls",MB_OK|MB_ICONINFORMATION);break;
      case VK_F11:toggleFullscreen(hwnd,*s);break;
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
    const int copied=StretchDIBits(dc,x,y,w,h,0,0,kWidth,kHeight,s->pixels.data(),reinterpret_cast<BITMAPINFO*>(&bmp),DIB_RGB_COLORS,SRCCOPY);
    s->gdi_ok=s->gdi_ok&&copied!=0&&copied!=static_cast<int>(GDI_ERROR);++s->paints;
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(94,223,205));
    const HFONT font=static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));auto old=SelectObject(dc,font);
    const bool compact=client.right<700;
    char title[256];
    if(compact)std::snprintf(title,sizeof(title),"%s / %s%s",s->app.scene()->info().name,
      s->app.scene()->info().presets[s->app.preset()],s->app.paused()?" / PAUSED":"");
    else std::snprintf(title,sizeof(title),"CYD-VISI0NS   /   %s   /   %s   /   %s   /   %s%s",s->app.scene()->info().name,
      s->app.scene()->info().presets[s->app.preset()],paletteName(s->app.paletteIndex()),s->app.modelName(),s->app.paused()?"   PAUSED":"");
    RECT title_rect{16,14,client.right-16,31};
    DrawTextA(dc,title,-1,&title_rect,DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
    SetTextColor(dc,RGB(156,176,190));char param[256];const auto p=s->app.parameters();
    if(compact)std::snprintf(param,sizeof(param),"%s %.2f  %s %.2f  |  %s",s->app.scene()->info().param_x,p.x,s->app.scene()->info().param_y,p.y,s->app.modelName());
    else std::snprintf(param,sizeof(param),"%s %.2f    %s %.2f    |    320 x 240 RGB565    |    Native preview, physical performance NOT-RUN",s->app.scene()->info().param_x,p.x,s->app.scene()->info().param_y,p.y);
    RECT param_rect{16,34,client.right-16,51};
    DrawTextA(dc,param,-1,&param_rect,DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
    const char* keys=compact?"Arrows Scene  P Preset  C Palette  Space Pause":"LEFT/RIGHT Scene  P Preset  C Palette  SPACE Pause  R Reset  H Controls  M Model  S Screenshot  F11 Fullscreen";
    TextOutA(dc,16,client.bottom-43,keys,static_cast<int>(std::strlen(keys)));
    const char* mouse=compact?"Drag Parameters  M Model  F1 All controls":"Drag in the image to shape both parameters. Click for the CYD controls. Hold to pause. F1 for all controls.";
    TextOutA(dc,16,client.bottom-23,mouse,static_cast<int>(std::strlen(mouse)));
    SelectObject(dc,old);EndPaint(hwnd,&ps);return 0;
   }
   case WM_DESTROY:KillTimer(hwnd,1);PostQuitMessage(0);return 0;
  }
  return DefWindowProc(hwnd,message,wp,lp);
}
}
int window(App& app,const std::string& smoke_capture) {
  SetProcessDPIAware();const HINSTANCE instance=GetModuleHandle(nullptr);
  WNDCLASSA wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.lpszClassName="CYDVISI0NS";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
  if(!RegisterClassA(&wc))throw std::runtime_error("Cannot register preview window");
  WindowState state{app};render(app,state.pixels.data());
  RECT bounds{0,0,1000,880};
  if(!smoke_capture.empty()){state.smoke_capture=&smoke_capture;state.exit_code=1;bounds={0,0,352,360};AdjustWindowRect(&bounds,WS_OVERLAPPEDWINDOW,FALSE);}
  else {
    RECT work{};
    if(SystemParametersInfo(SPI_GETWORKAREA,0,&work,0)){
      bounds.right=std::min<LONG>(bounds.right,std::max<LONG>(352,work.right-work.left-48));
      bounds.bottom=std::min<LONG>(bounds.bottom,std::max<LONG>(360,work.bottom-work.top-48));
    }
  }
  HWND hwnd=CreateWindowA(wc.lpszClassName,"CYD-VISI0NS | Visual laboratory",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,bounds.right-bounds.left,bounds.bottom-bounds.top,nullptr,nullptr,instance,&state);
  if(!hwnd)throw std::runtime_error("Cannot create preview window");
  ShowWindow(hwnd,SW_SHOW);MSG msg;
  while(GetMessage(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessage(&msg);}
  if(state.smoke_capture)std::cout<<"Windows GDI smoke "<<(state.exit_code?"FAIL":"PASS")<<": "<<smoke_capture<<'\n';
  return state.exit_code;
}
} // namespace visions::host
