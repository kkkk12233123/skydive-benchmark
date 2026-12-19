#include "../src/storage.hpp"
#include <cassert>
#include <iostream>

using namespace lab;
constexpr double dt=1000./60;
void checkProtocol() {
    assert(customProvider(L"   Claude　")==L"Claude");
    for(auto name:{L"",L" 　",L"Human",L"人間",L"sKyDiVe",L"AI\nname",L"0123456789012345678901234"})
        assert(customProvider(name).empty());
    for(int i=0;i<ModeCount;++i) {
        for(int profile=0; profile<4;++profile) {
            Config c;c.mode=(Mode)i;c.profile=profile;
            Generator g(89);
            auto plans=g.make(c,60);
            assert((int)plans.size()==warmups(c)+planned(c,60));
            int stops=0,left=0;
            for(auto& p:plans) {
                if(p.warm) continue;
                stops+=p.stop;
                left+=!p.stop && p.sign<0;
                if(digits(c.mode)) {
                    assert(p.hold>0 && p.hold<=30);
                    assert(p.sequence.size()==(c.mode==Flash?1:5));
                    assert(std::adjacent_find(p.sequence.begin(),p.sequence.end())==p.sequence.end());
                    if(c.mode==Marked) assert(p.mark>=1 && p.mark<=3);
                }
            }
            if(goNoGo(c.mode)) assert(stops*5==planned(c,60));
            if(c.mode==Choice) assert(left*2+stops==planned(c,60));
        }
    }
    Config c;c.mode=Flash;
    for(double hz:{59.94,75.,119.88,144.,165.,240.,360.}) {
        auto a=conditions(c,hz);
        assert(a.back()==1);
        assert(std::adjacent_find(a.begin(),a.end(),std::less_equal<int>())==a.end());
    }
    c.range=3; assert(conditions(c,59.94)==std::vector<int>{12});
    c.range=4; c.rate=120;assert(conditions(c,60).empty());
    Calibration cal;cal.intervals.assign(90,dt);cal.compute();assert(cal.stable());
    cal.intervals.insert(cal.intervals.end(),30,dt*2);cal.compute();assert(!cal.stable());
    cal.intervals.assign(80,dt);cal.compute();cal.displayPeriod=dt/2;assert(!cal.stable());
    for(int direction:{-1,1}) {
        Plan p;p.sign=direction;p.level=2;
        for(int i=0;i<300;++i) {
            auto a=targetFrame(First,p,i/100.);
            assert(a.visible && std::abs(a.target.x-cx)<300);
        }
    }
}
Frame makeFrame(Phase phase,int item,int i) {
    Frame f;f.phase=phase;f.item=item;f.sent=1000+i*dt;f.shown=f.sent+dt;f.refresh=135+i;f.id=i+1;
    return f;
}
void timingTests() {
    std::vector<Frame> frames{makeFrame(Phase::Wait,0,0)};
    frames[0].shown=missing;
    observe(frames,2,55,55,1000,dt);assert(frames[0].shown==missing);
    observe(frames,1,55,54,1000,dt);assert(std::abs(frames[0].shown-1000-dt)<.001);
    Trial recall;
    recall.p.hold=12;recall.p.sequence="82497";
    for(int i=0;i<60;++i) recall.frames.push_back(makeFrame(Phase::Stim,i/12,i));
    recall.frames.push_back(makeFrame(Phase::Mask,0,60));
    recall.frames.push_back(makeFrame(Phase::Answer,0,72));
    recall.inputs.push_back({2550,Input::Number,8});
    recall.response="82?97";
    auto trial=recall;
    score(trial,Recall,dt);
    assert(trial.exact && trial.invalid.empty() && trial.slots==4 && !trial.ok && std::abs(trial.rate-5)<.00001);
    trial=recall;trial.frames[24].refresh++;score(trial,Recall,dt);
    assert(trial.invalid=="duration");
    trial=recall;trial.frames[12].shown=missing;score(trial,Recall,dt);
    assert(!trial.exact && trial.invalid.empty());
    trial=recall;trial.inputs[0].time=1100;score(trial,Recall,dt);
    assert(!trial.ok && trial.outcome=="early");
    trial=recall;trial.p.mark=2;trial.response="4";score(trial,Marked,dt);
    assert(trial.ok);
    trial=recall;trial.frames[36].shown+=dt;score(trial,Recall,dt);
    assert(trial.invalid=="duration");
    Trial simple;simple.frames={makeFrame(Phase::Stim,0,0),makeFrame(Phase::Gap,0,13)};
    simple.inputs={{1216.6666667,Input::Click}};
    trial=simple;score(trial,Simple,dt);assert(trial.ok && std::abs(trial.rt-200)<.001);
    trial=simple;trial.inputs[0].time=1070;score(trial,Simple,dt);assert(trial.outcome=="early");
    trial=simple;trial.p.stop=true;score(trial,Simple,dt);assert(trial.outcome=="false_alarm");
    trial=simple;trial.inputs.clear();trial.p.stop=true;score(trial,Choice,dt);assert(trial.ok && trial.outcome=="withheld");
    trial=simple;trial.inputs.clear();score(trial,Simple,dt);assert(!trial.ok && trial.outcome=="timeout");
    trial=simple;trial.inputs[0].type=Input::Left;trial.p.sign=1;score(trial,Choice,dt);assert(trial.outcome=="wrong");
    trial=simple;trial.inputs[0].time+=3000;score(trial,Simple,dt);assert(trial.outcome=="timeout");
    Trial moving;
    for(int i=0;i<14;++i) {
        auto f=makeFrame(i<13?Phase::Stim:Phase::Gap,0,i);f.target={100.+50*i,300};
        moving.frames.push_back(f);
    }
    moving.inputs={{1210,Input::Click,0,{650,300}},{1211,Input::Click,0,{700,300}}};
    trial=moving;score(trial,Moving,dt);assert(trial.ok && trial.error==0 && trial.shots==2);
    trial=moving;trial.inputs.front().cursor=opposite({650,300});score(trial,Moving,dt);assert(trial.outcome=="friendly");
    trial=moving;trial.frames[5].shown+=dt;score(trial,Moving,dt);assert(trial.invalid=="cadence");
    trial=moving;
    trial.inputs={{990,Input::Ready,0,{580,380}},{1012,Input::Pointer,0,{581,380}},
                  {1040,Input::Pointer,0,{584,380}},{1100,Input::Pointer,0,{586,380}},{1210,Input::Click,0,{650,300}}};
    score(trial,Moving,dt);assert(trial.firstMove==1100 && trial.ok);
    assert(quantile({210.,220.,260.,300.},.5)==240);
}
void interruptionTests() {
    Config c;c.mode=Marked;Run r(c,19,0);
    r.cal.intervals.assign(60,dt);r.start(500);
    r.pause(510,"focus");assert(r.done.size()==1 && r.done.back().invalid=="focus" && !r.done.back().included());
    r.resume(1000);assert(r.active.attempt==2 && r.position==0);
    r.cancel(1100);assert(r.stopped && r.phase==Phase::Result);
    Run resized(c,11,0);resized.cal.intervals.assign(80,dt);resized.start(500);
    resized.pause(600,"resize");resized.resume(800);assert(resized.phase==Phase::Pause);
    Run broken(c,21,0); broken.cal.intervals.assign(100,1.);broken.start(1000);
    assert(broken.calibrationError && broken.phase==Phase::Pause);
    broken.resume(2000);assert(broken.phase==Phase::Calibrate && broken.cal.intervals.empty());
}

Run simulate(Config c) {
    Run r(c,1791,0);
    r.cal.intervals.assign(120,dt);r.start(1);
    for(unsigned i=1;i<500000 && r.phase!=Phase::Result;++i) {
        double now=i*dt;
        if(r.phase==Phase::Pause) {assert(r.pauseReason=="rest");r.resume(now);}
        r.advance(now);
        if(!r.inTrial) continue;
        Frame f=r.frame(now);
        f.refresh=i;f.id=i;f.sent=now;f.shown=now+dt;
        r.submit(f);
        Plan& p=r.active.p;
        double when=now+2;
        if(f.phase==Phase::Arm) r.input({when,Input::Click});
        if(f.phase==Phase::Answer && now-r.since>=300) {
            for(char d:expected(c.mode,p)) r.input({when++,Input::Number,d-'0'});
            if(c.mode==Recall) r.input({when,Input::Submit});
        }
        if(f.phase==Phase::Stim && c.mode==First) {
            Point delta{std::atan((f.target.x-cx)/cx)*180/pi/rawSensitivity,
                        std::atan((f.target.y-cy)/cx)*180/pi/rawSensitivity};
            r.input({when,Input::Motion,0,delta});
        }
        if(f.phase==Phase::Stim && !digits(c.mode) && !p.stop && !r.responded && now-r.since>(c.agent?500:250)) {
            Input type=c.mode==Choice ? (p.sign>0 ? Input::Right:Input::Left) : Input::Click;
            r.input({when+1,type,0,f.target});
        }
    }
    assert(r.phase==Phase::Result);
    assert(r.done.size()==r.plans.size());
    for(auto& a:r.done) {
        assert(a.exact && a.ok && a.invalid.empty());
        if(c.mode==First) assert(a.raw>0);
    }
    return r;
}
int main() {
    checkProtocol();timingTests();interruptionTests();
    auto dir=folder()/L"test-fixtures";
    Display display;display.width=1200;display.height=760;display.gpu=L"Test </script> & \"GPU\"";
    for(int i=0;i<ModeCount;++i) {
        for(bool agent:{false,true}) {
            Config c;c.mode=(Mode)i;c.agent=agent;c.profile=c.mode==Simple?2:1;
            if(agent && c.mode==Wave) c.provider=L"テスト AI";
            assert(c.skydive()==(agent && c.mode!=Wave));
            auto run=simulate(c);
            save(run,display,dir,"test-"+U(keys[i])+(agent?"-a":"-h"));
        }
    }
    auto r=report(dir);
    assert(fs::file_size(r)>10000);
    std::cout<<"PASS: protocols, calibration, timing, scoring, interruptions, 18 simulated sessions and report export\n";
}
