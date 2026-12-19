#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <shellapi.h>
#include <filesystem>
#include <map>
#include <stdexcept>
#include <atomic>
#include <thread>
#include "measurement.hpp"

namespace lab {
using Microsoft::WRL::ComPtr;
using W = std::wstring;
using U = std::string;
namespace fs = std::filesystem;
using Rect = D2D1_RECT_F;
constexpr unsigned bg=0x0b1118, panel=0x111b26, well=0x172433, edge=0x29394a;
constexpr unsigned ink=0xF2F6FA, dim=0xa6b6c8, mint=0x57ebbe, green=0x12372f;
constexpr unsigned blue=0x8fbaff, coral=0xff887c, gold=0xffce82;
inline Rect rect(float x,float y,float w,float h) {return {x,y,x+w,y+h};}
inline bool inside(Rect r,Point p) {return p.x>=r.left && p.x<=r.right && p.y>=r.top && p.y<=r.bottom;}
inline W num(int n) { return std::to_wstring(n); }
inline W dec(double d,int places=1) {
    wchar_t buf[64];
    swprintf_s(buf,L"%.*f",places,d);
    return buf;
}
inline W widen(const U& s) {return W(s.begin(),s.end());}
inline long long frequency() {
    static const long long f=[](){ LARGE_INTEGER v; QueryPerformanceFrequency(&v); return v.QuadPart; }();
    return f;
}
inline double ms(long long ticks) {return ticks*1000./frequency();}
inline double clockMs() { LARGE_INTEGER v; QueryPerformanceCounter(&v);return ms(v.QuadPart); }
inline void check(HRESULT hr,const char* what) {
    if(FAILED(hr)) {
        char buf[160];
        sprintf_s(buf,"%s (0x%08lX)",what,(unsigned long)hr);
        throw std::runtime_error(buf);
    }
}
// The latency handle limits queue depth. It may signal repeatedly inside one refresh.
// Wait for the active monitor on a separate thread so input dispatch stays responsive.
struct VBlank {
    HANDLE pulse=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    std::atomic<bool> active=false;
    std::thread worker;
    void start(IDXGISwapChain2* swap) {
        if(active) return;
        ComPtr<IDXGIOutput> output;
        check(swap->GetContainingOutput(&output),"GetContainingOutput");
        if(!pulse) throw std::runtime_error("CreateEvent");
        ResetEvent(pulse);
        active=true;
        worker=std::thread([this,output]() {
            while(active) {
                double before=clockMs();
                HRESULT hr=output->WaitForVBlank();
                if(FAILED(hr) || clockMs()-before<.4) Sleep(1);
                SetEvent(pulse);
            }
        });
    }
    void stop() {
        active=false;
        if(worker.joinable()) worker.join();
    }
    ~VBlank() {stop();if(pulse) CloseHandle(pulse);}
};
struct Display {
    ComPtr<ID3D11Device> device;
    ComPtr<IDXGISwapChain2> swap;
    ComPtr<ID2D1Factory> factory;
    ComPtr<ID2D1RenderTarget> draw;
    ComPtr<IDWriteFactory> writer;
    ComPtr<ID2D1SolidColorBrush> brush;
    std::map<int,ComPtr<IDWriteTextFormat>> fonts;
    HANDLE ready=nullptr;
    int width=0,height=0;
    float scale=1,dx=0,dy=0;
    bool software=false;
    W gpu;
    ~Display() {if(ready) CloseHandle(ready);}
    void init(HWND hwnd) {
        HRESULT hr=D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                            nullptr,0,D3D11_SDK_VERSION,&device,nullptr,nullptr);
        if(FAILED(hr)) {
            software=true;
            check(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                         nullptr,0,D3D11_SDK_VERSION,&device,nullptr,nullptr),"D3D11CreateDevice");
        }
        ComPtr<IDXGIDevice> dxgi;
        check(device.As(&dxgi),"IDXGIDevice");
        ComPtr<IDXGIAdapter> adapter;
        check(dxgi->GetAdapter(&adapter),"GetAdapter");
        DXGI_ADAPTER_DESC desc{};
        if(SUCCEEDED(adapter->GetDesc(&desc))) gpu=desc.Description;
        ComPtr<IDXGIFactory2> f;
        check(adapter->GetParent(IID_PPV_ARGS(&f)),"IDXGIFactory2");
        DXGI_SWAP_CHAIN_DESC1 sd{};
        sd.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
        sd.SampleDesc.Count=1;
        sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.BufferCount=2;
        sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        sd.Flags=DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
        ComPtr<IDXGISwapChain1> sc;
        check(f->CreateSwapChainForHwnd(device.Get(),hwnd,&sd,nullptr,nullptr,&sc),"CreateSwapChainForHwnd");
        check(f->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER),"MakeWindowAssociation");
        check(sc.As(&swap),"IDXGISwapChain2");
        check(swap->SetMaximumFrameLatency(1),"SetMaximumFrameLatency");
        ready=swap->GetFrameLatencyWaitableObject();
        if(!ready) throw std::runtime_error("GetFrameLatencyWaitableObject");
        check(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf()),"D2D1CreateFactory");
        check(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),
                  reinterpret_cast<IUnknown**>(writer.GetAddressOf())),"DWriteCreateFactory");
        RECT r; GetClientRect(hwnd,&r);
        resize(r.right,r.bottom);
    }
    void resize(int w,int h) {
        if(!swap || w<=0 || h<=0 || (w==width && h==height)) return;
        if(draw) {
            brush.Reset();draw.Reset();
            check(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT),"ResizeBuffers");
        }
        width=w;height=h;
        scale=std::min(w/1200.f,h/760.f);
        dx=.5f*(w-1200*scale);dy=.5f*(h-760*scale);
        ComPtr<IDXGISurface> surface;
        check(swap->GetBuffer(0,IID_PPV_ARGS(&surface)),"GetBuffer");
        auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
                      D2D1::PixelFormat(DXGI_FORMAT_UNKNOWN,D2D1_ALPHA_MODE_IGNORE),96,96);
        check(factory->CreateDxgiSurfaceRenderTarget(surface.Get(),&props,&draw),"CreateDxgiSurfaceRenderTarget");
        check(draw->CreateSolidColorBrush(D2D1::ColorF(ink),&brush),"CreateSolidColorBrush");
        draw->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    }
    Point logical(int x,int y) const {return {(x-dx)/scale,(y-dy)/scale};}
    void begin() {
        draw->BeginDraw();
        draw->SetTransform(D2D1::Matrix3x2F(scale,0,0,scale,dx,dy));
        draw->Clear(D2D1::ColorF(bg));
    }
    bool present(Frame& frame) {
        check(draw->EndDraw(),"EndDraw");
        frame.sent=clockMs();
        HRESULT hr=swap->Present(1,0);
        check(hr,"Present");
        if(hr==DXGI_STATUS_OCCLUDED) return false;
        swap->GetLastPresentCount(&frame.id);
        return true;
    }
    void stats(std::vector<Frame>& history,double period) {
        DXGI_FRAME_STATISTICS stat{};
        if(swap->GetFrameStatistics(&stat)==S_OK)
            observe(history,stat.PresentCount,stat.PresentRefreshCount,stat.SyncRefreshCount,ms(stat.SyncQPCTime.QuadPart),period);
    }
    auto color(unsigned c) {brush->SetColor(D2D1::ColorF(c));return brush.Get();}
    void box(Rect r,unsigned c,float corners=0,unsigned outline=0,float stroke=1) {
        auto rr=D2D1::RoundedRect(r,corners,corners);
        draw->FillRoundedRectangle(rr,color(c));
        if(outline) draw->DrawRoundedRectangle(rr,color(outline),stroke);
    }
    void line(double x,double y,double a,double b,unsigned c,float weight=1) {
        draw->DrawLine({(float)x,(float)y},{(float)a,(float)b},color(c),weight);
    }
    void circle(double x,double y,double r,unsigned c,float stroke=0) {
        auto e=D2D1::Ellipse({(float)x,(float)y},(float)r,(float)r);
        if(stroke) draw->DrawEllipse(e,color(c),stroke); else draw->FillEllipse(e,color(c));
    }
    void cross(double x,double y,int size,unsigned c,float w=2) {
        line(x-size,y,x+size,y,c,w);line(x,y-size,x,y+size,c,w);
    }
    void label(const W& s,Rect r,int size=17,unsigned c=ink,bool bold=false,int align=0,bool wrap=false,bool mono=false) {
        int id=size*100+bold*10+mono;
        auto& format=fonts[id];
        if(!format) {
            check(writer->CreateTextFormat(mono ? L"Consolas" : L"Yu Gothic UI",nullptr,
                  bold ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,
                  DWRITE_FONT_STRETCH_NORMAL,(float)size,L"ja-JP",&format),"CreateTextFormat");
            format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        format->SetTextAlignment(align==1 ? DWRITE_TEXT_ALIGNMENT_CENTER : align==2 ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING);
        format->SetWordWrapping(wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
        draw->DrawText(s.c_str(),(UINT32)s.size(),format.Get(),r,color(c),D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    void centered(const W& s,float y,int size,unsigned c=ink,bool bold=false,float lineHeight=56) {
        label(s,rect(20,y-lineHeight*.5f,1160,lineHeight),size,c,bold,1);
    }
    void target(Point p,double r=radius) {
        circle(p.x,p.y,r,mint);
        circle(p.x,p.y,r*.62,green,2);
        circle(p.x,p.y,r*.17,green);
    }
    void friendly(Point p) {
        box(rect((float)p.x-34,(float)p.y-34,68,68),coral,5);
        line(p.x-14,p.y-14,p.x+14,p.y+14,bg,5);line(p.x+14,p.y-14,p.x-14,p.y+14,bg,5);
    }
};
}
