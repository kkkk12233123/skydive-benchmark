#pragma once
#include "display.hpp"
#include "resources.h"
#include <fstream>
#include <iomanip>
#include <sstream>

namespace lab {
inline fs::path folder() {
    wchar_t p[32768];
    if(!GetModuleFileNameW(nullptr,p,32768)) throw std::runtime_error("GetModuleFileNameW");
    return fs::path(p).parent_path();
}
inline U timestamp() {
    SYSTEMTIME t;GetLocalTime(&t);
    char s[48];
    sprintf_s(s,"%04d%02d%02d-%02d%02d%02d-%03d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
    return s;
}
inline U utf8(const W& w) {
    int n=WideCharToMultiByte(CP_UTF8,0,w.c_str(),(int)w.size(),nullptr,0,nullptr,nullptr);
    U s(n,' ');
    WideCharToMultiByte(CP_UTF8,0,w.c_str(),(int)w.size(),s.data(),n,nullptr,nullptr);
    return s;
}
inline U quote(const U& s) {
    U out="\"";
    for(unsigned char c:s) {
        if(c=='"' || c=='\\') out+='\\';
        if(c<' ' || c=='<' || c=='>') {
            char buf[9];sprintf_s(buf,"\\u%04x",c);out+=buf;
        } else out+=c;
    }
    return out+"\"";
}
inline U value(double n,bool json=true) {
    if(n==missing || !std::isfinite(n)) return json ? "null" : "";
    char s[48]; sprintf_s(s,"%.5f",n);
    return s;
}
inline std::ofstream output(const fs::path& p) {
    std::ofstream f;
    f.exceptions(std::ios::badbit|std::ios::failbit);
    f.open(p,std::ios::binary);
    f<<std::fixed<<std::setprecision(5);
    return f;
}
inline fs::path root() {return folder()/L"Results";}
inline U resource() {
    HRSRC r=FindResourceW(nullptr,MAKEINTRESOURCEW(IDR_REPORT_HTML),RT_RCDATA);
    if(!r) throw std::runtime_error("report resource");
    auto data=LockResource(LoadResource(nullptr,r));
    if(!data) throw std::runtime_error("report data");
    return U((const char*)data,SizeofResource(nullptr,r));
}
inline fs::path report(const fs::path& dir) {
    fs::create_directories(dir);
    U html=resource();
    size_t pos=html.find("/*RUNS*/");
    if(pos==U::npos) throw std::runtime_error("report template");
    auto dest=dir/L"Report.html";
    auto f=output(dir/L"Report.pending");
    f.write(html.data(),pos);
    for(auto& item:fs::directory_iterator(dir)) {
        auto path=item.path()/L"session.json";
        if(!item.is_directory() || !fs::is_regular_file(path)) continue;
        std::ifstream in(path,std::ios::binary);
        U data((std::istreambuf_iterator<char>(in)),{});
        // Make saved sessions inert strings. Only JSON.parse reads them in the report.
        if(!data.empty()) f<<quote(data)<<",\n";
    }
    f<<html.substr(pos+8);
    f.close();
    fs::rename(dir/L"Report.pending",dest);
    return dest;
}
inline void save(const Run& run, const Display& d,const fs::path& dir, const U& id) {
    auto path=dir/id;
    fs::create_directories(path);
    auto t=output(path/L"trials.csv"), f=output(path/L"frames.csv"), e=output(path/L"events.csv");
    auto j=output(path/L"session.pending");
    auto& c=run.config;
    t<<"session,mode,subject,agent,profile,index,attempt,warmup,hold_frames,level,speed,deadline_ms,stop,wait_ms,angle_rad,sign,sequence,mark_0based,expected,response,slots,ok,outcome,excluded,dxgi_boundaries,dxgi_count,onset_ms,offset_ms,input_ms,rt_ms,rate_hz,worst_gap_ms,shots,raw_events,click_x,click_y,target_x,target_y,radius,error,first_motion_ms\r\n";
    f<<"index,attempt,phase,item_0based,present_id,sent_ms,refresh,sync_refresh,sync_ms,display_estimate_ms,target_x,target_y,radius,visible,yaw,pitch\r\n";
    e<<"index,attempt,input_ms,type,value,x_or_dx,y_or_dy,win_message_tick,win_receive_tick\r\n";
    j<<"{\"schema\":"<<version<<",\"id\":"<<quote(id)<<",\"mode\":"<<quote(keys[c.mode])
     <<",\"seed\":"<<run.seed<<",\"profile\":"<<c.profile<<",\"agent\":"<<c.agent<<",\"subject\":"<<c.subject
     <<",\"provider\":"<<quote(c.agent ? utf8(c.provider) : "human")
     <<",\"model\":"<<c.model<<",\"operation\":"<<c.operation<<",\"range\":"<<c.range<<",\"rate\":"<<c.rate
     <<",\"stopped\":"<<run.stopped<<",\"width\":"<<(run.clientWidth?run.clientWidth:d.width)
     <<",\"height\":"<<(run.clientHeight?run.clientHeight:d.height)<<",\"scale\":"<<(run.pixelScale?run.pixelScale:d.scale)
     <<",\"gpu\":"<<quote(utf8(d.gpu))<<",\"warp\":"<<d.software<<",\"qpcHz\":"<<frequency()
     <<",\"period\":"<<run.cal.period<<",\"hz\":"<<run.cal.hz()<<",\"p95\":"<<run.cal.p95
     <<",\"displayPeriod\":"<<run.cal.displayPeriod
     <<",\"irregular\":"<<run.cal.badFraction<<",\"planned\":"<<planned(c,run.cal.hz())<<",\"calibration\":[";
    bool comma=false;
    for(auto v:run.cal.intervals) {if(comma) j<<',';j<<v;comma=true;}
    j<<"],\"trials\":[";
    comma=false;
    for(auto& a:run.done) {
        auto& p=a.p;
        if(comma) j<<',';
        comma=true;
        U correct=expected(c.mode,p);
        double motion=a.firstMove!=missing && a.onset!=missing ? a.firstMove-a.onset : missing;
        j<<"{\"i\":"<<a.index<<",\"attempt\":"<<a.attempt<<",\"warm\":"<<p.warm<<",\"hold\":"<<p.hold
         <<",\"level\":"<<p.level<<",\"stop\":"<<p.stop<<",\"wait\":"<<p.wait<<",\"mark\":"<<p.mark
         <<",\"sequence\":"<<quote(p.sequence)<<",\"truth\":"<<quote(correct)<<",\"response\":"<<quote(a.response)
         <<",\"slots\":"<<a.slots<<",\"ok\":"<<a.ok<<",\"result\":"<<quote(a.outcome)<<",\"exclude\":"<<quote(a.invalid)
         <<",\"verified\":"<<a.exact<<",\"rt\":"<<value(a.rt)<<",\"rate\":"<<value(a.rate)<<",\"error\":"<<value(a.error)
         <<",\"gap\":"<<a.worstGap<<",\"motion\":"<<value(motion)<<",\"raw\":"<<a.raw<<",\"shots\":"<<a.shots<<"}";
        t<<id<<','<<keys[c.mode]<<','<<c.subject<<','<<c.agent<<','<<c.profile<<','<<a.index<<','<<a.attempt<<','<<p.warm
         <<','<<p.hold<<','<<p.level<<','<<speed(c.mode,p.level)<<','<<deadline(c.mode,p.level)<<','<<p.stop
         <<','<<p.wait<<','<<p.angle<<','<<p.sign<<','<<p.sequence<<','<<p.mark<<','<<correct<<','<<a.response<<','<<a.slots
         <<','<<a.ok<<','<<a.outcome<<','<<a.invalid<<','<<a.exact<<','<<a.verified<<','<<value(a.onset,false)
         <<','<<value(a.offset,false)<<','<<value(a.firstInput,false)<<','<<value(a.rt,false)<<','<<value(a.rate,false)
         <<','<<a.worstGap<<','<<a.shots<<','<<a.raw<<',';
        if(a.hitRadius>0) t<<a.click.x<<','<<a.click.y<<','<<a.hitCenter.x<<','<<a.hitCenter.y<<','<<a.hitRadius;
        else t<<",,,,";
        t<<','<<value(a.error,false)<<','<<value(motion,false)<<"\r\n";
        for(auto& b:a.frames) {
            constexpr const char* phases[]={"home","calibration","arm","wait","stimulus","mask","answer","gap","pause","result","guide"};
            f<<a.index<<','<<a.attempt<<','<<phases[(int)b.phase]<<','<<b.item<<','<<b.id<<','<<b.sent<<','<<b.refresh
             <<','<<b.sync<<','<<value(b.syncTime,false)<<','<<value(b.shown,false)<<','<<b.target.x<<','<<b.target.y
             <<','<<b.r<<','<<b.visible<<','<<b.yaw<<','<<b.pitch<<"\r\n";
        }
        for(auto& b:a.inputs)
            e<<a.index<<','<<a.attempt<<','<<b.time<<','<<inputName(b.type)<<','<<b.value<<','<<b.cursor.x<<','<<b.cursor.y
             <<','<<b.tick<<','<<b.received<<"\r\n";
    }
    j<<"]}\n";
    f.close(); e.close(); t.close(); j.close();
    fs::rename(path/L"session.pending",path/L"session.json");
}
}
