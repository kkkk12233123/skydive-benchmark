#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <vector>

namespace lab {
constexpr int version = 1;
constexpr double pi = 3.141592653589793;
constexpr double cx = 600, cy = 380, radius = 34, orbit = 208;
constexpr double anticipation = 80, rawSensitivity = .075;
constexpr double missing = -1e12;
enum Mode { Simple, Choice, Flash, Marked, Recall, Static, Moving, Wave, First, ModeCount };
inline constexpr const char* keys[] = {"simple","choice","flash","marked","recall","static","moving","wave","fps"};
inline constexpr const wchar_t* names[] = {L"単純反応",L"選択反応",L"瞬間認識",L"連続認識",L"5 桁再生",L"静止標的",L"移動標的",L"連続射撃",L"一人称射撃"};
inline constexpr const wchar_t* actions[] = {
    L"灰色の円が緑の二重丸になったら、すぐに左クリック。変化しなければ待ちます。",
    L"矢印と同じ方向の ← または → キーを押します。赤い × では何も押しません。",
    L"一瞬だけ出る数字を覚え、回答画面で数字キーを 1 回押します。読めなくても 1 つ選びます。",
    L"5 つの数字のうち、緑の枠が付いた 1 桁だけを覚え、回答画面で数字キーを 1 回押します。",
    L"数字を表示順に 5 桁入力し Enter で確定します。不明な桁は ? で飛ばせます。",
    L"中央の ＋ をクリックし、そこで待ちます。緑の丸が出たら、中心を狙って 1 回クリック。",
    L"中央の ＋ をクリックし、そこで待ちます。動く緑の丸を 1 回クリック。赤い四角は撃ちません。",
    L"次々に現れる緑の丸を 1 回ずつクリック。赤い四角だけのときは撃ちません。",
    L"マウスで視点を動かし、中央の照準に緑の的を合わせて左クリック。相対移動入力が必要です。"
};
inline constexpr const wchar_t* prompts[] = {
    L"灰色の円が緑の二重丸になった瞬間に、マウスを移動せず左クリックを1回だけしてください。灰色のままなら待ってください。",
    L"中央の左矢印で左矢印キー、右矢印で右矢印キーを即座に1回押してください。赤い×では押さずに待ってください。",
    L"一瞬だけ表示される数字を見て、回答画面でその数字キーを1回押してください。読めなくても推測で1つ選びます。",
    L"同じ位置で切り替わる5つの数字の中で緑の枠に囲まれた1桁だけを覚え、回答画面でその数字キーを1回押してください。読めなくても1つ選びます。",
    L"順に出る数字5個を覚え、回答画面で順番に5桁を数字キーで入力し、Enterで確定してください。読めなかった位置は?キーで1桁進めます。",
    L"毎回、中央の＋をクリックしてポインターをそこで止めてください。緑の丸が出たらすぐに丸の中心を1回だけ左クリックしてください。",
    L"毎回、中央の＋をクリックしてポインターをそこで止めてください。移動する緑の丸に素早く1発だけ左クリックしてください。赤い四角は撃ちません。",
    L"次々に出る緑の丸を見つけ次第、1個につき1回だけ左クリックしてください。赤い四角はクリックせず、赤しかなければ次を待ちます。",
    L"視点が毎回リセットされます。マウスを相対的に動かして緑の標的が画面中央の十字に重なった瞬間に左クリックしてください。標的の位置を直接クリックしても当たりません。"
};
inline constexpr const wchar_t* profiles[] = {L"練習",L"短縮",L"標準",L"精密"};
inline constexpr const wchar_t* rateSets[] = {L"全域",L"低速域",L"高速域",L"5 桁/秒",L"単一条件"};
inline constexpr const wchar_t* gameSets[] = {L"全段階",L"低速",L"中速",L"高速"};
inline bool digits(Mode m) { return m >= Flash && m <= Recall; }
inline bool center(Mode m) { return m == Static || m == Moving; }
inline bool ranged(Mode m) { return m == Moving || m == Wave || m == First; }
inline bool goNoGo(Mode m) { return m == Simple || m == Choice || m == Wave; }

struct Config {
    Mode mode = Simple;
    int profile = 1, range = 0, rate = 5, subject = 1;
    bool agent = false;
    int model = 0, operation = 1;
    std::wstring provider = L"Skydive";
    bool skydive() const { return agent && provider == L"Skydive"; }
};
constexpr int maxProviderLength = 24;
inline std::wstring customProvider(std::wstring name) {
    constexpr auto spaces = L" \t\r\n\u3000";
    auto first = name.find_first_not_of(spaces);
    if(first == std::wstring::npos) return {};
    name = name.substr(first, name.find_last_not_of(spaces) - first + 1);
    if(name.size() > maxProviderLength || name == L"人間" || _wcsicmp(name.c_str(), L"human") == 0 ||
       _wcsicmp(name.c_str(), L"Skydive") == 0) return {};
    for(auto ch : name) if(ch < 32 || (ch >= 0x202a && ch <= 0x202e)) return {};
    return name;
}
struct Plan {
    int hold = 0, level = 0, wait = 0, mark = 0, sign = 1;
    bool warm = false, stop = false;
    double angle = 0;
    std::string sequence;
};
struct Point { double x = cx, y = cy; };
inline double dist(Point a, Point b = {}) { return std::hypot(a.x-b.x, a.y-b.y); }
inline double speed(Mode m, int level) {
    if(m == First) return std::array{0.,12.,25.}[level];
    if(m == Moving) return std::array{100.,250.,500.}[level];
    if(m == Wave) return 160.;
    return 0;
}
inline int deadline(Mode m, int level) {
    if(m == Wave) return std::array{1500,1000,600}[level];
    if(m == Recall) return 15000;
    if(digits(m)) return 7000;
    return m == First ? 3000 : (center(m) ? 2000 : 2500);
}
inline std::vector<int> conditions(const Config& c, double hz) {
    std::vector<int> result;
    if(digits(c.mode)) {
        std::vector<int> rates{2,3,4,5,6,8,10,15,20,30,40,60,90,120,144,165,240,360,480};
        if(c.range == 3 || c.range == 4) rates = {c.range == 3 ? 5 : c.rate};
        for(int v : rates) {
            if((c.range == 1 && v>10) || (c.range == 2 && v<10) || v > hz*1.01) continue;
            result.push_back(std::max(1, (int)std::round(hz/v)));
        }
        if(c.range == 0 || c.range == 2) result.push_back(1);
        std::sort(result.begin(),result.end(),std::greater<int>());
        result.erase(std::unique(result.begin(), result.end()),result.end());
    } else if(ranged(c.mode) && !c.range) result={0,1,2};
    else result={ranged(c.mode) ? c.range-1 : 0};
    return result;
}
inline int repetitions(const Config& c) {
    if(goNoGo(c.mode)) return std::array{5,10,40,80}[c.profile];
    if(digits(c.mode) || ranged(c.mode)) return std::array{1,4,16,40}[c.profile];
    return std::array{3,8,32,64}[c.profile];
}
inline int warmups(const Config& c) { return !c.profile ? 0 : c.mode == Wave ? 5 : 2; }
inline int planned(const Config& c,double hz) { return (int)conditions(c,hz).size()*repetitions(c); }

class Generator {
    std::mt19937 rng;
    int pick(int lo,int hi) { return std::uniform_int_distribution<int>(lo,hi)(rng); }
public:
    explicit Generator(uint32_t seed) : rng(seed) {}
    Plan newStimulus(Mode m, Plan p) {
        p.wait = digits(m) ? pick(650,1250) : center(m) ? pick(500,1150) : pick(950,2850);
        if(m == Wave) p.wait = 250;
        p.angle = pick(0,3599)*pi/1800;
        if(m != Choice) p.sign = pick(0,1) ? 1 : -1;
        p.mark = m == Marked ? pick(1,3) : 0;
        p.sequence.clear();
        if(digits(m)) {
            int size = m==Flash ? 1 : 5;
            for(int i=0;i<size;) {
                char d = char('0'+pick(0,9));
                if(i && d == p.sequence.back()) continue;
                p.sequence += d;
                ++i;
            }
        }
        return p;
    }
    std::vector<Plan> make(const Config& c, double hz) {
        auto levels = conditions(c,hz);
        if(levels.empty()) return {};
        std::vector<Plan> plans;
        for(int i=0;i<warmups(c);++i) {
            Plan p;
            p.warm = true;
            if(digits(c.mode)) p.hold = std::max(1,(int)std::round(hz/3));
            if(c.mode == Wave && i==3) p.stop=true;
            p.sign = i%2 ? -1 : 1;
            plans.push_back(newStimulus(c.mode,p));
        }
        // Keep go/no-go proportions fixed. Wave speed stays constant within each block.
        int n = repetitions(c);
        if(goNoGo(c.mode)) {
            std::shuffle(levels.begin(),levels.end(),rng);
            for(int lv : levels) {
                std::vector<Plan> block;
                for(int i=0;i<n;++i) {
                    Plan p;
                    p.level = lv;
                    p.stop = (i%5==4);
                    p.sign = i%5 < 2 ? -1 : 1;
                    block.push_back(newStimulus(c.mode,p));
                }
                std::shuffle(block.begin(),block.end(),rng);
                plans.insert(plans.end(),block.begin(),block.end());
            }
        } else {
            for(int i=0;i<n;++i) {
                std::shuffle(levels.begin(),levels.end(),rng);
                for(int lv : levels) {
                    Plan p;
                    if(digits(c.mode)) p.hold=lv;
                    else p.level=lv;
                    plans.push_back(newStimulus(c.mode,p));
                }
            }
        }
        return plans;
    }
};

inline double quantile(std::vector<double> values, double q) {
    if(values.empty()) return missing;
    std::sort(values.begin(),values.end());
    double pos=q*(values.size()-1);
    size_t i=(size_t)pos;
    return values[i]+(values[std::min(i+1,values.size()-1)]-values[i])*(pos-i);
}
inline double median(const std::vector<double>& values) { return quantile(values,.5); }

enum class Phase { Home, Calibrate, Arm, Wait, Stim, Mask, Answer, Gap, Pause, Result, Guide };
enum class Input { Click, Left, Right, Other, Number, Unknown, Erase, Submit, Motion, Drift, Ready, Pointer };
struct Event {
    double time=0;
    Input type=Input::Other;
    int value=0;
    Point cursor;
    unsigned tick=0, received=0;
};
struct Frame {
    Phase phase=Phase::Wait;
    int item=0;
    double sent=0, shown=missing;
    unsigned id=0, refresh=0, sync=0;
    double syncTime=missing;
    Point target;
    double r=radius;
    bool visible=true;
    double yaw=0, pitch=0;
};
struct Trial {
    Plan p;
    int index=0, attempt=0;
    std::vector<Frame> frames;
    std::vector<Event> inputs;
    std::string response, outcome, invalid;
    double started=0, onset=missing, offset=missing, rt=missing, firstMove=missing, error=missing;
    double rate=missing, worstGap=0, firstInput=missing;
    int slots=0, raw=0, shots=0, verified=0;
    bool exact=false, ok=false;
    Point click, hitCenter;
    double hitRadius=0;
    bool included() const { return !p.warm && invalid.empty(); }
};
inline Point opposite(Point p) { return {2*cx-p.x,2*cy-p.y}; }
inline Frame targetFrame(Mode mode, const Plan& p, double t, double yaw=0, double pitch=0) {
    Frame f; f.phase=Phase::Stim;
    const double v = speed(mode,p.level);
    if(mode == First) {
        // Perspective projection of a world direction onto a 90 degree horizontal field.
        // Reflect the target at +/-25 degrees to keep it in the initial view at all speeds.
        double az = 25 - std::abs(std::remainder(18*std::cos(p.angle)+p.sign*v*t-25.,100.)) - yaw;
        double el = 12*std::sin(p.angle) - pitch;
        double z = std::cos(az*pi/180);
        f.visible = z>.05;
        f.yaw=yaw; f.pitch=pitch;
        if(f.visible) {
            f.target={cx+cx*std::tan(az*pi/180),cy+cx*std::tan(el*pi/180)/z};
            f.r=cx*std::tan(3*pi/180)/z;
        }
    } else if(mode>=Static) {
        double angle = p.angle + p.sign*v*t/orbit;
        f.target={cx + orbit*std::cos(angle),cy + orbit*std::sin(angle)};
    }
    return f;
}
inline bool reactionInput(Mode m,Input type) {
    if(m==Choice) return type==Input::Left || type==Input::Right || type==Input::Other || type==Input::Click;
    return type==Input::Click || (center(m) && type==Input::Drift);
}
inline std::string expected(Mode m,const Plan& p) {
    if(digits(m)) return m==Recall ? p.sequence : p.sequence.substr(p.mark,1);
    if(p.stop) return "hold";
    if(m==Choice) return p.sign==1 ? "right" : "left";
    return "click";
}
inline const char* inputName(Input type) {
    constexpr const char* labels[]={"click","left","right","other","number","unknown","erase","submit","motion","drift","ready","pointer"};
    return labels[(int)type];
}
}
