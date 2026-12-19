#include "ui.hpp"
#include "resources.h"
#include <memory>

namespace lab {
INT_PTR CALLBACK providerDialog(HWND dialog, UINT msg, WPARAM wp, LPARAM lp) {
    if(msg==WM_INITDIALOG) {
        SetWindowLongPtrW(dialog,DWLP_USER,lp);
        auto edit=GetDlgItem(dialog,IDC_PROVIDER);
        Edit_LimitText(edit,maxProviderLength);
        SetWindowTextW(edit,reinterpret_cast<W*>(lp)->c_str());
        Edit_SetSel(edit,0,-1);
        return TRUE;
    }
    if(msg!=WM_COMMAND) return FALSE;
    if(LOWORD(wp)==IDCANCEL) {EndDialog(dialog,IDCANCEL);return TRUE;}
    if(LOWORD(wp)!=IDOK) return FALSE;
    wchar_t text[maxProviderLength+1]{};
    GetDlgItemTextW(dialog,IDC_PROVIDER,text,maxProviderLength+1);
    auto provider=customProvider(text);
    if(provider.empty()) {
        SetDlgItemTextW(dialog,IDC_VALIDATION,L"「人間」「Human」「Skydive」以外の AI 名を入力してください。");
        SetFocus(GetDlgItem(dialog,IDC_PROVIDER));
        return TRUE;
    }
    *reinterpret_cast<W*>(GetWindowLongPtrW(dialog,DWLP_USER))=provider;
    EndDialog(dialog,IDOK);
    return TRUE;
}

struct Application {
    HWND hwnd=nullptr;
    Display display;
    VBlank sync;
    UI ui{display};
    std::unique_ptr<Run> run;
    U id;
    W lastCustomProvider;
    bool dirty=true, clipped=false, resizePending=false, diagnostic=false;
    int w=0,h=0;
    std::vector<Frame> samples;
    Calibration probe;
    double probeStart=0;
    bool running() const {return run && run->phase!=Phase::Pause && run->phase!=Phase::Result;}
    void fetchStats() {
        if(run->inTrial) display.stats(run->active.frames,run->cal.period);
        else if(run->phase==Phase::Calibrate) display.stats(run->calibrationFrames,1000./ui.hz);
    }
    void release() {
        if(clipped) {ClipCursor(nullptr);clipped=false;SetCursor(LoadCursor(nullptr,IDC_ARROW));}
    }
    ~Application(){release();}
    void suspend(const U& reason) {
        if(running()) {run->pause(clockMs(),reason);ui.focus=0;dirty=true;}
        if(run && run->phase==Phase::Pause && reason=="resize") {
            run->pauseReason=reason;ui.buttons.clear();ui.focus=0;dirty=true;
        }
        release();
    }
    void confine() {
        if(clipped || !running() || run->mode()!=First || !run->inTrial) return;
        if(GetForegroundWindow()!=hwnd) {suspend("focus");return;}
        RECT r; GetClientRect(hwnd,&r);
        MapWindowPoints(hwnd,nullptr,(POINT*)&r,2);
        if(ClipCursor(&r)) {clipped=true;SetCursor(nullptr);}
        else suspend("cursor");
    }
    void store() {
        release();
        try {
            save(*run,display,root(),id);
            ui.saved=true;
            report(root());
        } catch(const std::exception&) {
            if(ui.saved) ui.notice=L"レポートを更新できませんでした。結果を比較から再試行してください。";
        }
    }
    void browse(const fs::path& file) {
        if((INT_PTR)ShellExecuteW(hwnd,L"open",file.c_str(),nullptr,nullptr,SW_SHOWNORMAL)<=32)
            ui.notice=L"ファイルを開けません。Results フォルダを確認してください。";
    }
    bool copy(const W& text) {
        auto bytes=(text.size()+1)*sizeof(wchar_t);
        auto mem=GlobalAlloc(GMEM_MOVEABLE,bytes);
        if(!mem) return false;
        auto ptr=GlobalLock(mem);
        if(!ptr) {GlobalFree(mem);return false;}
        memcpy(ptr,text.c_str(),bytes);GlobalUnlock(mem);
        if(!OpenClipboard(hwnd)) {GlobalFree(mem);return false;}
        bool ok=EmptyClipboard() && SetClipboardData(CF_UNICODETEXT,mem);
        CloseClipboard();
        if(!ok) GlobalFree(mem);
        return ok;
    }
    void launch() {
        if(ui.c.mode==First && !ui.rawAvailable) {
            ui.notice=L"Raw Input を利用できません。一人称射撃は開始できません。";return;
        }
        try {fs::create_directories(root());} catch(...) {
            ui.notice=L"Results に書き込めません。書き込み可能なフォルダで実行してください。";return;
        }
        auto seed=std::random_device{}();
        id=timestamp()+"-"+keys[ui.c.mode]+"-"+std::to_string(seed);
        run=std::make_unique<Run>(ui.c,seed,clockMs());
        run->clientWidth=display.width;run->clientHeight=display.height;run->pixelScale=display.scale;
        ui.focus=0;ui.saved=false;
    }
    void action(int button,double now) {
        if(!button) return;
        ui.notice.clear();dirty=true;
        if(running()) {
            if(run->phase==Phase::Answer) {
                if(button>=Key && button<Key+10) event(Input::Number,now,button-Key);
                if(button==Skip) event(Input::Unknown,now);
                if(button==Erase) event(Input::Erase,now);
                if(button==Enter) event(Input::Submit,now);
            }
            return;
        }
        auto& c=ui.c;
        if(button>=Test && button<Test+ModeCount) {
            c.mode=(Mode)(button-Test);c.range=(c.mode==Recall ? 3:0);
        }
        if(button>=Profile && button<Profile+4) c.profile=button-Profile;
        if(button>=Range && button<Range+5) c.range=button-Range;
        switch(button) {
            case Human: c.agent=false;break;
            case Agent:
                c.agent=true;c.provider=L"Skydive";
                ui.notice=L"モデル速度と操作速度は Skydive の設定に合わせて記録してください。";break;
            case OtherAgent:
            case EditAgent: {
                auto result=DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_PROVIDER),
                                            hwnd,providerDialog,reinterpret_cast<LPARAM>(&lastCustomProvider));
                if(result==IDOK) {c.agent=true;c.provider=lastCustomProvider;}
                if(result==-1) ui.notice=L"AI 名の設定画面を開けませんでした。";
                break;
            }
            case SubjectDown:c.subject=std::max(1,c.subject-1);break;
            case SubjectUp:c.subject=std::min(99,c.subject+1);break;
            case Model:c.model=1-c.model;break;
            case Operation:c.operation=(c.operation+1)%3;break;
            case RateDown:c.rate=std::max(1,c.rate-((GetKeyState(VK_SHIFT)&0x8000)?10:1));break;
            case RateUp:c.rate=std::min(600,c.rate+((GetKeyState(VK_SHIFT)&0x8000)?10:1));break;
            case Copy:
                ui.notice=copy(ui.instruction()) ? L"指示をコピーしました。測定対象を確認して、操作を任せる AI に貼り付けてください。":L"コピーできませんでした。再試行してください。";
                break;
            case Guide:ui.guide=true;ui.focus=0;break;
            case History:
            case Results:
                try {browse(report(root()));} catch(...) {ui.notice=L"レポートを書き込めません。Results のアクセス権を確認してください。";}
                break;
            case Files:browse(root()/id);break;
            case Back:run.reset();ui.guide=false;ui.focus=0;break;
            case Start:
            case Repeat:launch();break;
            case RetrySave:store();break;
            case Resume:if(run) {run->resume(now);ui.focus=0;} break;
            case Stop:
                if(run && !run->done.empty()) {run->cancel(now);store();}
                else run.reset();
                ui.focus=0;break;
        }
        ui.buttons.clear();
    }
    void event(Input kind,double now,int value=0,Point p={}) {
        if(running()) run->input({now,kind,value,p,(unsigned)GetMessageTime(),GetTickCount()});
    }
    void key(int key,LPARAM info,double now) {
        if((info&(1LL<<30))!=0) return;
        if(key==VK_ESCAPE) {
            if(running()) suspend("pause");
            else if(ui.guide || (run && run->phase==Phase::Result)) action(Back,now);
            return;
        }
        if(!running()) {
            if(key==VK_TAB || key==VK_RIGHT || key==VK_DOWN || key==VK_LEFT || key==VK_UP)
                ui.tab(key==VK_LEFT || key==VK_UP || (GetKeyState(VK_SHIFT)&0x8000));
            if(key==VK_RETURN || key==VK_SPACE) {
                int selected=ui.focus;
                if(!selected && !run && !ui.guide) selected=Start;
                action(selected,now);
            }
            dirty=true;return;
        }
        if(key==VK_SHIFT || key==VK_CONTROL || key==VK_MENU || key==VK_PACKET) return;
        if(digits(run->mode())) {
            if(key==VK_BACK) event(Input::Erase,now);
            if(key==VK_RETURN) event(Input::Submit,now);
            return;
        }
        if(key==VK_LEFT) event(Input::Left,now);
        else if(key==VK_RIGHT) event(Input::Right,now);
        else event(Input::Other,now);
    }
    LRESULT message(UINT msg,WPARAM wp,LPARAM lp) {
        double now=clockMs();
        switch(msg) {
            case WM_CLOSE:
                if(running()) suspend("pause");
                else {
                    if(run && run->phase==Phase::Pause && !run->done.empty()) {run->cancel(now);store();}
                    release();DestroyWindow(hwnd);
                }
                return 0;
            case WM_DESTROY: PostQuitMessage(0);return 0;
            case WM_KILLFOCUS: suspend("focus");return 0;
            case WM_DISPLAYCHANGE:
            case WM_ENTERSIZEMOVE:
                suspend("resize");return 0;
            case WM_DPICHANGED: {
                suspend("resize");
                auto r=(RECT*)lp;
                SetWindowPos(hwnd,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
                return 0;
            }
            case WM_GETMINMAXINFO: ((MINMAXINFO*)lp)->ptMinTrackSize={850,580};return 0;
            case WM_SIZE:
                if(wp==SIZE_MINIMIZED) suspend("focus");
                else {
                    w=LOWORD(lp);h=HIWORD(lp);
                    if(w!=display.width || h!=display.height) {
                        suspend("resize");resizePending=true;
                    }
                }
                dirty=true;return 0;
            case WM_ERASEBKGND:return 1;
            case WM_PAINT:ValidateRect(hwnd,nullptr);dirty=true;return 0;
            case WM_SETCURSOR:
                if(LOWORD(lp)==HTCLIENT) {
                    SetCursor(clipped ? nullptr : LoadCursor(nullptr,ui.hit(ui.mouse) ? IDC_HAND : IDC_ARROW));return TRUE;
                }
                break;
            case WM_MOUSEMOVE: {
                Point p=display.logical(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));
                if(ui.hit(p)!=ui.hit(ui.mouse)) dirty=true;
                ui.mouse=p;
                if(running() && center(run->mode()) && (run->phase==Phase::Wait || run->phase==Phase::Stim)) {
                    if(run->phase==Phase::Wait && dist(p)>38) event(Input::Drift,now,0,p);
                    else event(Input::Pointer,now,0,p);
                }
                return 0;
            }
            case WM_LBUTTONDOWN: {
                Point p=display.logical(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));
                int b=ui.hit(p);
                if(!running() || run->phase==Phase::Answer) {ui.focus=0;action(b,now);}
                else event(Input::Click,now,0,p);
                return 0;
            }
            case WM_KEYDOWN:key((int)wp,lp,now);return 0;
            case WM_CHAR:
                if(running() && digits(run->mode()) && !(lp&(1LL<<30))) {
                    if(wp>='0' && wp<='9') event(Input::Number,now,(int)wp-'0');
                    if(wp>=0xff10 && wp<=0xff19) event(Input::Number,now,(int)wp-0xff10);
                    if(wp=='?' || wp==0xff1f) event(Input::Unknown,now);
                }
                return 0;
            case WM_INPUT:
                if(clipped && running() && run->phase==Phase::Stim) {
                    RAWINPUT raw{};UINT size=sizeof(raw);
                    if(GetRawInputData((HRAWINPUT)lp,RID_INPUT,&raw,&size,sizeof(RAWINPUTHEADER))==sizeof(raw) &&
                       raw.header.dwType==RIM_TYPEMOUSE && !(raw.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE)) {
                        auto& m=raw.data.mouse;
                        if(m.lLastX || m.lLastY) event(Input::Motion,now,0,{(double)m.lLastX,(double)m.lLastY});
                    }
                }
                break;
        }
        return DefWindowProcW(hwnd,msg,wp,lp);
    }

    void diagnosticFrame(double now) {
        if(samples.empty()) probeStart=now;
        if(now-probeStart>320 && !samples.empty()) probe.intervals.push_back(now-samples.back().sent);
        display.stats(samples,probe.period>0 ? probe.period:1000./ui.hz);
        Frame f;
        display.begin();
        display.centered(L"表示タイミングを検査中",320,30,ink,true);
        display.centered(L"試行・入力の記録は行いません。終了後に自動で閉じます。",389,19,dim);
        display.box(rect(350,470,(float)(500*std::min(1.,(now-probeStart)/4500)),5),mint,2);
        display.present(f);
        f.item=(int)samples.size();
        samples.push_back(f);
        if(samples.size()>3 && now-probeStart>450 && probe.period==0) probe.compute();
        display.stats(samples,probe.period>0 ? probe.period:1000./ui.hz);
        if(now-probeStart>4500) {
            fs::create_directories(root());
            auto out=output(root()/("diagnostic-"+timestamp()+".csv"));
            out<<"id,submit_ms,refresh,sync,sync_ms,display_estimate_ms\r\n";
            for(auto& a:samples) out<<a.id<<','<<a.sent<<','<<a.refresh<<','<<a.sync<<','<<value(a.syncTime,false)<<','<<value(a.shown,false)<<"\r\n";
            out.close();PostQuitMessage(0);
        }
    }
    void render() {
        double now=clockMs();
        if(resizePending) {display.resize(w,h);resizePending=false;}
        if(diagnostic) {diagnosticFrame(now);return;}
        if(running()) {
            fetchStats();
            auto previous=run->phase;
            run->advance(now);
            if(previous==Phase::Calibrate && run->cal.stable()) ui.hz=run->cal.hz();
            if(run->phase==Phase::Result) store();
            if(!running()) release();
            else confine();
        }
        auto f=run ? run->frame(now) : Frame{};
        ui.paint(run.get(),f,now);
        bool visible=display.present(f);
        if(running()) {
            run->submit(f);
            fetchStats();
            if(!visible) suspend("occluded");
        }
        dirty=!visible && run && run->phase==Phase::Pause;
    }
    int loop() {
        for(;;) {
            bool paint=!IsIconic(hwnd) && (running() || dirty || diagnostic);
            bool timed=paint && (running() || diagnostic);
            if(timed) sync.start(display.swap.Get());
            else if(sync.active) sync.stop();
            HANDLE handle=timed ? sync.pulse : display.ready;
            DWORD wait=MsgWaitForMultipleObjectsEx(paint ? 1 : 0,&handle,1000,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            if(wait==WAIT_FAILED) throw std::runtime_error("MsgWaitForMultipleObjectsEx");
            MSG msg;
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
                if(msg.message==WM_QUIT) return (int)msg.wParam;
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(paint && wait==WAIT_TIMEOUT) {suspend("stall");dirty=true;}
            if(paint && (wait==WAIT_OBJECT_0 || wait==WAIT_TIMEOUT) && !IsIconic(hwnd)) {
                if(timed && WaitForSingleObject(display.ready,0)==WAIT_TIMEOUT && wait!=WAIT_TIMEOUT) continue;
                render();
            }
        }
    }
    int execute(HINSTANCE instance) {
        WNDCLASSEXW wc{sizeof(wc)};
        wc.hInstance=instance;
        wc.lpfnWndProc=[](HWND window,UINT msg,WPARAM wparam,LPARAM lparam)->LRESULT {
            if(msg==WM_NCCREATE) {
                auto app=(Application*)((CREATESTRUCT*)lparam)->lpCreateParams;
                SetWindowLongPtrW(window,GWLP_USERDATA,(LONG_PTR)app);
                app->hwnd=window;
            }
            auto app=(Application*)GetWindowLongPtrW(window,GWLP_USERDATA);
            return app ? app->message(msg,wparam,lparam) : DefWindowProcW(window,msg,wparam,lparam);
        };
        wc.lpszClassName=L"PulseLabWindow";
        wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(IDI_PULSE_LAB));
        wc.hIconSm=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(IDI_PULSE_LAB),IMAGE_ICON,
                          GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED));
        if(!RegisterClassExW(&wc)) throw std::runtime_error("RegisterClassEx");
        RECT area;SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
        int aw=area.right-area.left, ah=area.bottom-area.top;
        float s=std::min({1.4f,(aw-48)/1200.f,(ah-90)/760.f});
        RECT box{0,0,(LONG)std::round(1200*s),(LONG)std::round(760*s)};
        AdjustWindowRectExForDpi(&box,WS_OVERLAPPEDWINDOW,FALSE,0,GetDpiForSystem());
        int width=box.right-box.left,height=box.bottom-box.top;
        hwnd=CreateWindowExW(0,wc.lpszClassName,L"Pulse Lab  |  反応・認識テスト",WS_OVERLAPPEDWINDOW,
               area.left+(aw-width)/2,area.top+(ah-height)/2,width,height,nullptr,nullptr,instance,this);
        if(!hwnd) throw std::runtime_error("CreateWindowEx");
        display.init(hwnd);
        HDC dc=GetDC(hwnd);
        int rate=GetDeviceCaps(dc,VREFRESH);
        if(rate>=23) ui.hz=rate;
        ReleaseDC(hwnd,dc);
        RAWINPUTDEVICE mouse{1,2,0,hwnd};
        ui.rawAvailable=RegisterRawInputDevices(&mouse,1,sizeof(mouse))!=FALSE;
        ShowWindow(hwnd,diagnostic ? SW_SHOWNOACTIVATE : SW_SHOWNORMAL);
        UpdateWindow(hwnd);
        return loop();
    }
};
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR params,int) {
    using namespace lab;
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    int result=1;
    try {
        Application app;
        app.diagnostic=W(params)==L"--diagnose";
        if(W(params)==L"--report") {report(root());result=0;}
        else result=app.execute(instance);
    } catch(const std::exception& e) {
        W error=L"処理を継続できません。画面と保存先を確認してください。\n\n"+widen(e.what());
        if(W(params).empty()) MessageBoxW(nullptr,error.c_str(),L"Pulse Lab",MB_ICONERROR);
    }
    CoUninitialize();
    return result;
}
