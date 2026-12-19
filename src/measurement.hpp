#pragma once
#include "protocol.hpp"

namespace lab {
struct Calibration {
    double period=0, p95=0, badFraction=1, displayPeriod=0;
    std::vector<double> intervals;
    double hz() const { return period>0 ? 1000/period : 0; }
    bool stable() const {
        return hz()>=23 && hz()<=650 && badFraction<=.10 &&
            (!displayPeriod || std::abs(period-displayPeriod)<displayPeriod*.05);
    }
    void compute() {
        if(intervals.empty()) return;
        period=median(intervals);
        p95=quantile(intervals,.95);
        int bad=0;
        for(double v : intervals) if(std::abs(v-period)>.4*period) ++bad;
        badFraction=(double)bad/intervals.size();
    }
};
inline void observe(std::vector<Frame>& frames, unsigned id, unsigned refresh, unsigned sync,
                    double syncTime, double period) {
    if(!id || !refresh || !sync || syncTime<=0) return;
    int delta = (int)(refresh-sync);
    if(std::abs((long long)delta)>8) return;
    for(auto it=frames.rbegin();it!=frames.rend();++it) {
        if(it->id < id) break;
        if(it->id != id) continue;
        double t = syncTime + delta*period;
        if(t >= it->sent-std::min(2.,period*.15) && t <= it->sent+period*8) {
            it->shown=t;
            it->refresh=refresh;
            it->sync=sync;
            it->syncTime=syncTime;
        }
        break;
    }
}
inline void score(Trial& tr, Mode m, double period) {
    auto& frames=tr.frames;
    auto& p=tr.p;
    size_t n=frames.size(), first=n, end=n, answer=n;
    std::vector<size_t> transitions;
    for(size_t i=0;i<n;++i) {
        const Frame& f=frames[i];
        if(f.shown!=missing) ++tr.verified;
        if(f.phase==Phase::Stim) {
            if(first==n || frames[i-1].item!=f.item) transitions.push_back(i);
            first=std::min(first,i);
        } else if(first<n && end==n) end=i;
        if(f.phase==Phase::Answer && answer==n) answer=i;
    }
    const Event* input=nullptr;
    for(auto& e : tr.inputs) {
        if(e.type==Input::Motion) ++tr.raw;
        if(e.type==Input::Click) ++tr.shots;
        if(!digits(m) && !input && reactionInput(m,e.type)) input=&e;
    }
    if(first==n) {
        tr.outcome=input ? "early" : "interrupted";
        if(input) {
            tr.firstInput=input->time;
            tr.response=inputName(input->type);
        } else if(tr.invalid.empty()) tr.invalid="incomplete";
        return;
    }
    if(end==n || (digits(m) && answer==n)) {
        tr.outcome="interrupted";
        if(tr.invalid.empty()) tr.invalid="incomplete";
        return;
    }
    transitions.push_back(end);
    tr.exact=std::all_of(transitions.begin(),transitions.end(),[&](size_t i){return frames[i].shown!=missing;});
    if(digits(m) && frames[answer].shown==missing) tr.exact=false;
    auto time=[&](size_t i){return tr.exact ? frames[i].shown : frames[i].sent;};
    tr.onset=time(first);
    tr.offset=time(end);
    auto reject=[&](const char* reason){ if(tr.invalid.empty()) tr.invalid=reason; };
    if(digits(m)) {
        if(transitions.size()!=p.sequence.size()+1) reject("digit_count");
        for(size_t j=1;j<transitions.size();++j) {
            size_t a=transitions[j-1],b=transitions[j];
            double duration=time(b)-time(a);
            if((tr.exact && frames[b].refresh-frames[a].refresh!=(unsigned)p.hold)
              || std::abs(duration-p.hold*period)>std::max(1.5,.45*period)) reject("duration");
        }
        if(tr.offset>tr.onset) tr.rate=1000*p.sequence.size()/(tr.offset-tr.onset);
        if(time(answer)-tr.offset < 130) reject("mask");
    }
    for(size_t i=first+1;i<=end;++i) {
        auto& prev=frames[i-1]; auto& cur=frames[i];
        bool measured=tr.exact && prev.shown!=missing && cur.shown!=missing;
        double dt=measured ? cur.shown-prev.shown : cur.sent-prev.sent;
        tr.worstGap=std::max(tr.worstGap,dt);
        if((m>=Moving || (!tr.exact && digits(m))) &&
            (dt>period*1.65 || dt<period*.35)) reject("cadence");
        if(m>=Moving && measured && cur.refresh-prev.refresh!=1) reject("cadence");
    }
    if(tr.offset<=tr.onset) reject("clock");
    if(center(m)) {
        Point initial{};
        for(const auto& e:tr.inputs) {
            if(e.type==Input::Ready || (e.type==Input::Pointer && e.time<tr.onset)) initial=e.cursor;
            if(e.type==Input::Pointer && e.time>=tr.onset && dist(e.cursor,initial)>=5) {
                tr.firstMove=e.time;break;
            }
        }
    }
    if(digits(m)) {
        for(auto& e:tr.inputs) {
            if(e.type==Input::Number || e.type==Input::Unknown) {
                if(tr.firstInput==missing) tr.firstInput=e.time;
            }
        }
        if(tr.firstInput!=missing) tr.rt=tr.firstInput-time(answer);
        if(tr.rt!=missing && tr.rt<0) {tr.outcome="early"; return;}
        if(tr.response.empty()) {tr.outcome="timeout";return;}
        auto truth=expected(m,p);
        for(size_t i=0;i<tr.response.size() && i<truth.size();++i)
            if(tr.response[i]==truth[i]) ++tr.slots;
        tr.ok=tr.response==truth;
        tr.outcome=tr.ok ? "correct" : "wrong";
        return;
    }
    if(!input) {
        tr.ok=p.stop;
        tr.outcome=tr.ok ? "withheld" : "timeout";
        return;
    }
    tr.response=inputName(input->type);
    tr.firstInput=input->time;
    tr.rt=input->time-tr.onset;
    if(p.stop) { tr.outcome="false_alarm";return; }
    if(tr.rt<anticipation || input->type==Input::Drift) {tr.outcome="early";return;}
    if(tr.rt>deadline(m,p.level)) {tr.outcome="timeout";return;}
    if(m==Choice || m==Simple) {
        tr.ok=tr.response==expected(m,p);
        tr.outcome=tr.ok ? "correct" : "wrong";
        return;
    }
    // Only the last displayed frame at input time is eligible for a hit.
    size_t at=first;
    for(size_t i=first;i<end;++i) {
        double t=time(i);
        if(t==missing) continue;
        if(t>input->time) break;
        at=i;
    }
    if(tr.exact && at+1<end && frames[at+1].shown==missing && m>=Moving) reject("missing_frame");
    auto& f=frames[at];
    tr.click=m==First ? Point{} : input->cursor;
    tr.hitCenter=f.target;
    tr.hitRadius=f.r;
    if(!f.visible) { tr.outcome="miss";return; }
    tr.error=dist(f.target,tr.click);
    tr.ok=tr.error<=f.r;
    tr.outcome=tr.ok ? "hit" : "miss";
    if((m==Moving || m==Wave) && std::abs(opposite(f.target).x-tr.click.x)<=radius &&
         std::abs(opposite(f.target).y-tr.click.y)<=radius) tr.outcome="friendly";
}

struct Run {
    Config config;
    int clientWidth=0,clientHeight=0;
    double pixelScale=0;
    uint32_t seed;
    Generator generator;
    Calibration cal;
    std::vector<Frame> calibrationFrames;
    Phase phase=Phase::Calibrate;
    double since=0, last=0;
    std::vector<Plan> plans;
    std::vector<Trial> done;
    Trial active;
    bool inTrial=false, stopped=false, calibrationError=false;
    int position=0, retry=0, rests=0;
    double yaw=0, pitch=0, origin=0;
    int stimFrames=0;
    bool responded=false;
    std::string typed, pauseReason;
    Run(Config c,uint32_t s,double now) : config(c),seed(s),generator(s),since(now) {}
    Mode mode() const { return config.mode; }
    void change(Phase next,double now) { phase=next; since=now; }
    bool finished() const { return position>=(int)plans.size(); }
    void begin(double now) {
        active=Trial{};
        active.frames.reserve((size_t)(cal.hz()*6));
        active.inputs.reserve(128);
        active.index=position+1;
        active.attempt=retry+1;
        active.p=retry ? generator.newStimulus(mode(),plans[position]) : plans[position];
        active.started=now;
        inTrial=true; typed.clear(); responded=false; stimFrames=0;
        yaw=pitch=0;
        change(center(mode()) ? Phase::Arm : Phase::Wait,now);
    }
    void start(double now) {
        cal.compute();
        std::vector<double> estimates;
        const Frame* prev=nullptr;
        for(const auto& frame:calibrationFrames) {
            if(frame.shown==missing) continue;
            if(prev && frame.refresh>prev->refresh && frame.refresh-prev->refresh<=4)
                estimates.push_back((frame.shown-prev->shown)/(frame.refresh-prev->refresh));
            prev=&frame;
        }
        if(estimates.size()>=12) cal.displayPeriod=median(estimates);
        if(!cal.stable()) {calibrationError=true;change(Phase::Pause,now);pauseReason="calibration";return;}
        plans=generator.make(config,cal.hz());
        if(plans.empty()) {calibrationError=true;change(Phase::Pause,now);pauseReason="rate";return;}
        done.reserve(plans.size()+4);
        begin(now);
    }
    void pause(double now, const std::string& reason) {
        if(phase==Phase::Pause || phase==Phase::Result) return;
        if(inTrial) {
            active.invalid=reason;
            score(active,mode(),cal.period);
            done.push_back(std::move(active));
            ++retry; inTrial=false;
        }
        pauseReason=reason;
        change(Phase::Pause,now);
    }
    void resume(double now) {
        if(phase!=Phase::Pause || pauseReason=="resize" || pauseReason=="rate") return;
        if(plans.empty()) {
            cal={};calibrationFrames.clear();last=0;calibrationError=false;change(Phase::Calibrate,now);
        } else begin(now);
    }
    void cancel(double now) {
        pause(now,"cancel");
        stopped=true;change(Phase::Result,now);
    }
    void complete(double now) {
        score(active,mode(),cal.period);
        bool bad=!active.invalid.empty();
        done.push_back(std::move(active));
        inTrial=false;
        if(bad && retry<2 && mode()!=Wave) { ++retry;begin(now);return; }
        retry=0; ++position;
        if(finished()) {change(Phase::Result,now);return;}
        int count=position-warmups(config);
        if(count>0 && count%40==0 && config.profile>=2) {
            ++rests; pause(now,"rest");
        } else begin(now);
    }
    void input(const Event& e) {
        if(!inTrial) return;
        Mode m=mode();
        if(phase==Phase::Arm) {
            if(e.type==Input::Click && dist(e.cursor)<=38) {
                Event arm=e;arm.type=Input::Ready;
                active.inputs.push_back(arm);change(Phase::Wait,e.time);
            }
            return;
        }
        if(phase==Phase::Gap) {
            if(e.type==Input::Click && !digits(m)) active.inputs.push_back(e);
            return;
        }
        if(e.type==Input::Pointer && center(m)) {
            active.inputs.push_back(e);
            return;
        }
        if(e.type==Input::Motion) {
            if(m==First && phase==Phase::Stim) {
                yaw=std::clamp(yaw+e.cursor.x*rawSensitivity,-85.,85.);
                pitch=std::clamp(pitch+e.cursor.y*rawSensitivity,-50.,50.);
                active.inputs.push_back(e);
                if(active.firstMove==missing) active.firstMove=e.time;
            }
            return;
        }
        if(digits(m)) {
            if(e.type!=Input::Number && e.type!=Input::Unknown && e.type!=Input::Erase && e.type!=Input::Submit) return;
            active.inputs.push_back(e);
            if(phase!=Phase::Answer) return;
            if(e.type==Input::Erase && !typed.empty()) typed.pop_back();
            if((e.type==Input::Number || e.type==Input::Unknown) && typed.size()<5)
                typed+=e.type==Input::Unknown ? '?' : char('0'+e.value);
            if((m==Recall && e.type==Input::Submit && typed.size()==5) || (m!=Recall && !typed.empty())) {
                active.response=typed;
                change(Phase::Gap,e.time);
            }
            return;
        }
        if(!reactionInput(m,e.type)) return;
        active.inputs.push_back(e);
        responded=true;
        if(m!=Wave) change(Phase::Gap,e.time);
    }
    void advance(double now) {
        const double elapsed=now-since;
        if(phase==Phase::Calibrate) {
            if(last>0 && elapsed>350) cal.intervals.push_back(now-last);
            last=now;
            if((elapsed>1800 && cal.intervals.size()>=50) || elapsed>4000) start(now);
            return;
        }
        if(!inTrial) return;
        auto& p=active.p;
        Mode m=mode();
        switch(phase) {
            case Phase::Arm:
                if(elapsed>30000) pause(now,"arm_timeout");
                break;
            case Phase::Wait:
                if(elapsed>=p.wait) {origin=now;change(Phase::Stim,now);}
                break;
            case Phase::Stim:
                if(digits(m)) {
                    if(stimFrames>=p.hold*(int)p.sequence.size()) change(Phase::Mask,now);
                } else if(elapsed>=deadline(m,p.level)) change(Phase::Gap,now);
                break;
            case Phase::Mask:
                if(elapsed>=180) change(Phase::Answer,now);
                break;
            case Phase::Answer:
                if(elapsed>=deadline(m,p.level)) change(Phase::Gap,now);
                break;
            case Phase::Gap:
                if(elapsed>=(m==Wave ? 160 : 550)) complete(now);
                break;
            default:break;
        }
    }
    Frame frame(double now) const {
        Frame f; f.phase=phase;
        if(phase==Phase::Stim) {
            if(digits(mode())) f.item=stimFrames/active.p.hold;
            else f=targetFrame(mode(),active.p,(now-origin)*.001,yaw,pitch);
        }
        return f;
    }
    void submit(Frame f) {
        if(f.phase==Phase::Calibrate) {calibrationFrames.push_back(f);return;}
        if(!inTrial) return;
        if(f.phase==Phase::Stim) ++stimFrames;
        if(f.phase!=Phase::Arm) active.frames.push_back(f);
    }
};
}
