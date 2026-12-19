#pragma once
#include "storage.hpp"

namespace lab {
enum Control { Guide=1, History, Human, Agent, OtherAgent, EditAgent, SubjectDown, SubjectUp, Model, Operation, RateDown, RateUp,
               Copy, Start, Back, Repeat, Resume, Stop, Results, Files, Skip, Erase, Enter, RetrySave,
               Test=100, Profile=200, Range=300, Key=400 };
struct Button {int id;Rect area;};
struct UI {
    Display& g;
    Config c;
    std::vector<Button> buttons;
    Point mouse{-1,-1};
    int focus=0;
    W notice;
    double hz=60;
    bool guide=false, rawAvailable=true, saved=false;
    explicit UI(Display& display):g(display){}
    int hit(Point p) const {
        for(auto& b:buttons) if(inside(b.area,p)) return b.id;
        return 0;
    }
    void tab(bool reverse) {
        if(buttons.empty()) return;
        int n=(int)buttons.size(),i=0;
        while(i<n && buttons[i].id!=focus) ++i;
        focus=buttons[i==n ? (reverse?n-1:0) : (i+n+(reverse?-1:1))%n].id;
    }
    void button(int id,Rect r,const W& text,bool active=false,bool primary=false,int size=17) {
        buttons.push_back({id,r});
        bool hot=inside(r,mouse);
        unsigned color=primary ? (hot ? 0x90f7d6 : mint) : active ? green : hot ? 0x223649 : well;
        g.box(r,color,8,focus==id ? ink : active ? mint : hot ? blue : 0,focus==id ? 2.f:1.f);
        g.label(text,r,size,primary ? bg : active ? mint : hot ? ink : 0xcad6e5,true,1);
    }
    void brand() {
        g.box(rect(40,24,45,45),mint,12);
        const int xy[][2]={{47,47},{54,47},{59,35},{66,57},{71,45},{78,45}};
        for(int i=1;i<6;++i) g.line(xy[i-1][0],xy[i-1][1],xy[i][0],xy[i][1],bg,3);
        g.label(L"Pulse Lab",rect(99,20,145,49),30,ink,true);
        g.line(255,33,255,61,edge,2);
        g.label(L"反応・認識テスト",rect(276,24,400,45),18,dim);
    }
    W identity() const {
        W s=(c.agent ? c.provider : L"人間")+L"  "+num(c.subject);
        if(c.skydive()) {
            s+=c.model ? L"    最速" : L"    デフォルト";
            s+=std::array<W,3>{L"  /  ゆっくり",L"  /  バランス",L"  /  高速"}[c.operation];
        }
        return s;
    }
    W instruction() const {
        W message=L"Pulse Labのこの課題を最後の結果画面まで操作してください。見える画面だけを使い、コード・ファイル・ツール・録画にはアクセスせず、アプリの外を操作しないでください。測定開始をクリックし、調整中は何もせず待ちます。";
        message+=prompts[c.mode];
        if(digits(c.mode)) message+=L"貼り付けは使えません。キー入力が難しければ回答画面の数字ボタンをクリックしてください。";
        message+=L"練習から本番まで自動で続きます。合図前の先押しや連打はしないでください。休憩画面だけは再開を押し、その他の中断や結果画面では止まってください。";
        return message;
    }
    void diagram(Mode m) {
        const float x=1028,y=200;
        for(int i=-3;i<=3;++i) for(int j=-2;j<=2;++j) g.circle(x+i*27,y+j*26,1.15,edge);
        if(digits(m)) {
            g.label(m==Flash ? L"#  7  #" : L"3  7  2",rect(x-100,y-30,200,60),39,ink,true,1,false,true);
            if(m!=Recall) {
                g.line(x-18,y-28,x+18,y-28,mint,2);g.line(x-18,y+28,x+18,y+28,mint,2);
            }
            for(int i=0;i<5;++i) g.box(rect(x-68+i*28,y+43,23,4),i==2 || m==Recall ? mint : edge,2);
        } else if(m==Choice) {
            for(int sign:{-1,1}) {
                int dx=sign*66;
                g.line(x+sign*15,y,x+dx,y,sign>0 ? mint:dim,4);
                for(int t:{-1,1}) g.line(x+dx,y,x+dx-sign*19,y+t*19,sign>0 ? mint:dim,4);
            }
        } else if(m==Simple) {
            for(int i=1;i<4;++i) g.circle(x,y,17*i,i==1 ? mint : (i==2 ? 0x2a937c : 0x22554c),i==1?0.f:2.f);
            g.cross(x+70,y,6,dim);g.cross(x-70,y,6,dim);
        } else {
            if(m!=Static) for(int i=0;i<6;++i) g.circle(x-72+i*16,y+28-i*6,2+i,0x237b69);
            g.target({x+34,y-12},24);
            g.cross(x+16,y+3,17,ink);
        }
    }
    void home() {
        brand();
        button(Guide,rect(858,24,122,45),L"使い方");
        button(History,rect(992,24,168,45),L"結果を比較  ↗");
        g.line(40,89,1160,89,edge);
        g.label(L"測定項目",rect(40,108,200,32),20,ink,true);
        auto section=[&](float y,const W& text) { g.label(text,rect(42,y,290,24),14,dim,true); };
        section(150,L"反応速度");section(291,L"数字の読み取り");section(481,L"シューティング");
        for(int i=0;i<ModeCount;++i) {
            float y=181.f+49*i+(i>=2 ? 43:0)+(i>=5 ? 43:0);
            Rect r=rect(40,y,288,44);
            buttons.push_back({Test+i,r});
            bool selected=i==c.mode;
            bool hot=inside(r,mouse);
            if(selected || hot || focus==Test+i)
                g.box(r,selected ? green : well,8,focus==Test+i ? ink:0);
            g.label(L"0"+num(i+1),rect(53,y,39,44),16,selected ? mint:dim,true,0,false,true);
            g.label(names[i],rect(96,y,175,44),18,selected ? mint:ink,selected);
            if(selected) g.label(L"›",rect(290,y-3,27,44),29,mint,true);
        }
        g.box(rect(352,110,808,605),panel,16,edge);
        g.label(L"TEST  /  0"+num(c.mode+1),rect(384,131,300,24),15,mint,true,0,false,true);
        g.label(names[c.mode],rect(382,155,480,48),33,ink,true);
        g.label(actions[c.mode],rect(384,206,523,63),18,0xcad6e5,false,0,true);
        diagram(c.mode);
        g.line(384,283,1128,283,edge);
        auto row=[&](float y,const W& label) { g.label(label,rect(384,y,143,42),17,dim,true); };
        row(304,L"測定対象");
        button(Human,rect(532,304,92,42),L"人間",!c.agent);
        button(Agent,rect(632,304,115,42),L"Skydive",c.skydive());
        button(OtherAgent,rect(755,304,128,42),L"その他の AI",c.agent && !c.skydive());
        g.label(L"対象 ID",rect(911,304,70,42),16,dim);
        button(SubjectDown,rect(981,304,43,42),L"−");
        g.label(num(c.subject),rect(1026,304,57,42),18,ink,true,1);
        button(SubjectUp,rect(1085,304,43,42),L"＋");
        row(360,c.skydive() ? L"速度の記録" : c.agent ? L"AI 名" : L"比較条件");
        if(c.skydive()) {
            button(Model,rect(532,360,290,42),c.model ? L"モデル    最速  ▸" : L"モデル    デフォルト  ▸");
            button(Operation,rect(830,360,298,42),W(L"操作    ")+std::array<W,3>{L"ゆっくり",L"バランス",L"高速"}[c.operation]+L"  ▸");
        } else if(c.agent) {
            g.label(c.provider,rect(534,360,455,42),17,ink,true);
            button(EditAgent,rect(997,360,131,42),L"名前を変更");
        } else g.label(L"人が変わるときは対象 ID を変更してください。",rect(532,360,596,42),17,ink);
        row(416,L"試行数");
        for(int i=0;i<4;++i) button(Profile+i,rect(532.f+151*i,416,143,42),profiles[i],i==c.profile);
        if(digits(c.mode)) {
            row(472,L"提示速度");
            for(int i=0;i<5;++i) button(Range+i,rect(532.f+121*i,472,112,42),rateSets[i],i==c.range,false,16);
            if(c.range==4) {
                button(RateDown,rect(532,524,43,38),L"−");
                g.label(num(c.rate)+L" 桁/秒",rect(580,524,133,38),17,ink,true,1);
                button(RateUp,rect(717,524,43,38),L"＋");
                g.label(L"Shift で 10 ずつ変更。更新周期に丸めます",rect(776,524,345,38),15,dim);
            } else {
                g.label(c.mode==Flash ? L"速度は 1 桁の表示時間の逆数です。連続読み取りは「連続認識」で測定します。" :
                       L"更新周期の整数倍で表示します。各試行の提示速度は結果で確認できます。",rect(384,522,744,42),15,dim);
            }
        } else if(ranged(c.mode)) {
            row(472,c.mode==Wave ? L"表示時間" : L"標的の速さ");
            for(int i=0;i<4;++i) {
                W label=gameSets[i];
                if(i>0) label=c.mode==Wave ? num(deadline(c.mode,i-1))+L" ms" :
                    num((int)speed(c.mode,i-1))+(c.mode==First ? L" °/秒" : L" 単位/秒");
                button(Range+i,rect(532.f+151*i,472,143,42),label,i==c.range,false,16);
            }
            W hint=c.mode==First ? L"測定中はポインターをウィンドウ内に固定します。Esc で解除・中断できます。" :
                    c.mode==Wave ? L"標的の速度は一定です。表示時間ごとに連続で出題し、初弾で判定します。" :
                                  L"半径 34、移動距離 208 の共通条件で、2 秒までの初弾を判定します。";
            g.label(hint,rect(384,522,744,42),15,c.mode==First ? gold:dim);
        } else {
            row(472,L"制限時間");
            g.label(dec(deadline(c.mode,0)*.001)+L" 秒",rect(532,472,144,42),19,ink,true);
            g.label(c.mode==Static ? L"半径 34    /    移動距離 208" : L"5 回に 1 回は押さない試行",rect(684,472,444,42),17,dim);
            g.label(L"開始後に画面の更新周期を測り、合図のタイミングをランダムに変えます。",rect(384,522,744,42),15,dim);
        }
        g.line(384,575,1128,575,edge);
        int n=planned(c,hz);
        W trialText=c.profile==0 ? L"練習のみ  " : L"本番  ";
        trialText+=(digits(c.mode) ? L"約 " : L"")+num(n)+L" 回";
        if(warmups(c)) trialText+=L"    ＋    練習 "+num(warmups(c))+L" 回";
        if(digits(c.mode)) trialText+=L"    /    速度ごとに "+num(repetitions(c))+L" 回";
        g.label(trialText,rect(384,584,735,37),17,ink,true);
        button(Copy,rect(384,634,338,55),L"AI 用の指示をコピー",false,false,18);
        button(Start,rect(734,634,394,55),L"測定開始    →",false,true,19);
        g.label(notice.empty() ? L"Esc で中断     /     Tab で移動     /     Enter で決定" : notice,rect(40,721,965,31),15,notice.empty()?dim:gold);
        g.label(L"WINDOWS   /   LOCAL",rect(943,721,215,31),14,dim,true,2,false,true);
    }

    void help() {
        brand();
        button(Back,rect(974,24,186,44),L"戻る");
        g.line(40,89,1160,89,edge);
        g.label(L"同じ条件で、人間と AI を比べる",rect(66,105,1080,70),30,ink,true);
        const W titles[]={L"画面を整える",L"まず人間で実施",L"AI で実施",L"結果を読む",L"安全と保存"};
        const W body[]={
            L"同じモニターで、固定のリフレッシュレートを使い、測定中は画面サイズを変えません。通知・録画は止め、他の窓やオーバーレイを測定領域から外します。",
            L"「練習」で操作を確認後、「標準」以上で測ります。人が変わるときは対象 ID を変更。反応時間は合図から入力をアプリが受け取るまでの推定時間です。",
            L"Skydive はモデルと操作の速度を合わせます。「その他の AI」では名前を入力。指示をコピーして AI に渡し、開始から終了まで人は操作しません。",
            L"「結果を比較」で A と B を選び、グラフと科目別マップを確認します。条件が異なる比較は参考値です。内部 fps や市販ゲームの勝率は推定できません。",
            L"高速で数字が変わります。光刺激が気になる場合は避けてください。Esc で中断。結果は EXE 隣の Results に保存します。Skydive の使用には別途通信・利用枠が必要です。"
        };
        for(int i=0;i<5;++i) {
            float y=192.f+102*i;
            g.box(rect(64,y,1070,88),panel,10);
            g.label(num(i+1),rect(78,y,49,88),22,mint,true,1,false,true);
            g.label(titles[i],rect(143,y,205,88),19,ink,true);
            g.label(body[i],rect(348,y+3,758,82),17,dim,false,0,true);
        }
    }
    void answer(const Run& r) {
        bool many=c.mode==Recall;
        g.centered(many ? L"5 桁を順に入力し、Enter で確定" : c.mode==Marked ? L"緑の枠の数字は？" : L"見えた数字は？",198,28,ink,true);
        if(many) {
            for(int i=0;i<5;++i) {
                auto cell=rect(380.f+i*90,254,80,84);
                g.box(cell,well,10,r.typed.size()==(size_t)i ? mint : edge,2);
                if(i<(int)r.typed.size()) g.label(W(1,r.typed[i]),cell,45,ink,true,1,false,true);
            }
        } else g.centered(L"数字キーを 1 回押すか、下の数字をクリック",285,20,dim);
        for(int i=0;i<=9;++i) {
            auto b=rect(110.f+99*i,382,88,86);
            button(Key+i,b,num(i),false,false,32);
        }
        if(many) {
            button(Skip,rect(230,510,220,60),L"?   不明");
            button(Erase,rect(464,510,220,60),L"1 桁戻す");
            button(Enter,rect(698,510,272,60),L"確定   Enter",false,r.typed.size()==5);
            g.centered(L"不明な桁は ? で進めます。入力の制限時間は 15 秒です。",620,17,dim);
        } else g.centered(L"読めなかったときも 1 つ選びます。制限時間は 7 秒です。",527,17,dim);
    }
    void scene(const Run& r,const Frame& f,double now) {
        if(r.phase==Phase::Calibrate) {
            g.centered(L"画面の更新周期を測定中",332,30,ink,true);
            g.centered(L"画面を切り替えず、そのままお待ちください",396,19,dim);
            g.box(rect(360,466,480,6),well,3);
            g.box(rect(360,466,(float)(480*std::min(1.,(now-r.since)/1800)),6),mint,3);
            return;
        }
        auto& a=r.active;
        auto& p=a.p;
        bool show=f.phase==Phase::Stim;
        bool waiting=f.phase==Phase::Wait;
        g.label(names[c.mode],rect(46,27,280,42),22,ink,true);
        int warm=warmups(c);
        W state=(!c.profile || p.warm) ? L"練習" : L"本番";
        state+=L"    "+num(p.warm ? a.index : a.index-warm)+L" / "+num(p.warm ? warm : (int)r.plans.size()-warm);
        g.label(state,rect(345,27,510,42),19,p.warm ? gold:mint,true,1);
        g.label(L"Esc   中断",rect(918,27,235,42),17,dim,false,2);
        g.box(rect(46,82,1108,3),edge);
        g.box(rect(46,82,1108.f*(a.index-1)/(float)r.plans.size(),3),mint);
        // Optical timing marker. It never reveals a catch trial or the answer itself.
        bool marker=show && !(p.stop && c.mode==Simple) && (!digits(c.mode) || !(f.item%2));
        g.box(rect(44,363,32,32),marker ? ink : bg);
        if(f.phase==Phase::Answer) {answer(r);return;}
        if(f.phase==Phase::Gap) {
            if(c.profile==0 || p.warm) g.centered(L"次の試行へ",380,23,dim);
            return;
        }
        if(f.phase==Phase::Arm) {
            g.circle(cx,cy,38,green);
            g.circle(cx,cy,38,mint,2);
            g.cross(cx,cy,15,mint,3);
            g.centered(L"中央の ＋ をクリック",483,24,ink,true);
        } else if(f.phase==Phase::Mask) {
            g.label(L"8",rect(480,242,240,260),186,dim,true,1,false,true);
            for(int i=0;i<13;++i) {
                g.line(540,300+(i*47)%155,660,300+(i*31)%155,i%2 ? dim:ink,5);
                g.line(540+(i*13)%120,296,540+(i*29)%120,454,dim,4);
            }
        } else if(c.mode==Simple) {
            bool go=show && !p.stop;
            g.circle(cx,cy,88,go ? mint : 0x4b5a6a);
            if(go) g.circle(cx,cy,52,green,9);
        } else if(waiting) {
            g.cross(cx,cy,14,dim,3);
            if(center(c.mode)) g.circle(cx,cy,38,dim,2);
        } else if(show && c.mode==Choice) {
            if(p.stop) {
                g.line(cx-58,cy-58,cx+58,cy+58,coral,20);g.line(cx+58,cy-58,cx-58,cy+58,coral,20);
            } else {
                g.line(cx-91,cy,cx+91,cy,mint,21);
                for(int sign:{-1,1}) g.line(cx+98*p.sign,cy-6*sign,cx+14*p.sign,cy+78*sign,mint,21);
            }
        } else if(show && digits(c.mode)) {
            auto cell=rect(498,260,204,240);
            if(c.mode==Marked && p.mark==f.item) g.box(cell,bg,12,mint,9);
            g.label(W(1,p.sequence[f.item]),rect(480,242,240,260),186,ink,true,1,false,true);
        } else if(show && c.mode>=Static) {
            if(c.mode==First) {
                g.draw->PushAxisAlignedClip(rect(0,100,1200,560),D2D1_ANTIALIAS_MODE_ALIASED);
                for(int k=-10;k<=10;++k) {
                    double x=cx+std::remainder(-f.yaw*10.47,90.)+k*90;
                    double y=cy+std::remainder(-f.pitch*10.47,90.)+k*90;
                    g.line(x,102,x,658,0x1b2835);
                    g.line(0,y,1200,y,0x1b2835);
                }
                if(f.visible) g.target(f.target,f.r);
                g.cross(cx,cy,15,bg,5);g.cross(cx,cy,15,ink,2);
                g.draw->PopAxisAlignedClip();
            } else if(!r.responded) {
                if(!p.stop) g.target(f.target);
                if(c.mode==Moving || c.mode==Wave) g.friendly(opposite(f.target));
            }
        }
        g.label(actions[c.mode],rect(56,671,1088,64),18,dim,false,1,true);
    }
    void paused(const Run& r) {
        brand();
        W title=L"測定を一時停止しました";
        W sub=L"中断した試行は除外されます。再開すると新しい刺激でやり直します。";
        if(r.pauseReason=="rest") { title=L"休憩";sub=L"40 試行が終わりました。準備ができたら再開してください。"; }
        if(r.pauseReason=="focus") title=L"ウィンドウが切り替わりました";
        if(r.pauseReason=="resize") title=L"画面の条件が変わりました";
        if(r.pauseReason=="arm_timeout") title=L"中央のクリックを待っています";
        if(r.pauseReason=="calibration") {title=L"画面の更新周期が不安定です";sub=L"モニターの更新頻度を固定し、高負荷のアプリを閉じてから再測定してください。"; }
        if(r.pauseReason=="rate") {title=L"指定速度を表示できません";sub=L"画面更新の上限を超えています。提示速度を下げてください。";}
        g.centered(title,248,32,ink,true);
        g.centered(sub,327,20,dim);
        if(r.cal.period>0) g.centered(L"更新周期    "+dec(r.cal.hz())+L" Hz     /     不規則な間隔    "+dec(r.cal.badFraction*100)+L" %",382,18,mint);
        button(Stop,rect(305,465,285,56),r.done.empty() ? L"設定に戻る" : L"終了して記録");
        if(r.pauseReason!="rate" && r.pauseReason!="resize")
            button(Resume,rect(610,465,285,56),r.calibrationError ? L"再測定" : L"再開",false,true);
        else if(r.pauseReason=="resize") g.centered(L"画面条件を揃えるため、終了後に新しく測定してください。",565,18,gold);
    }
    void result(const Run& r) {
        brand();
        int n=0,good=0,noGo=0,fp=0,errors=0,rough=0,correctSlots=0;
        std::vector<double> rt;
        for(auto& a:r.done) {
            if(a.p.warm) continue;
            if(!a.invalid.empty()) { ++errors;continue; }
            if(!a.exact && a.onset!=missing) ++rough;
            if(a.p.stop) { ++noGo;fp+=!a.ok;continue; }
            ++n;good+=a.ok;correctSlots+=a.slots;
            if(a.ok && a.rt!=missing) rt.push_back(a.rt);
        }
        g.centered(W(names[c.mode])+(r.stopped? L"   /   中断記録": c.profile ? L"   /   測定完了" : L"   /   練習終了"),144,32,ink,true);
        g.centered(identity()+L"     ·     "+profiles[c.profile]+L"     ·     "+dec(r.cal.hz())+L" Hz",202,18,dim);
        auto metric=[&](int col,W title,W val) {
            auto box=rect(91.f+345*col,262,327,142);
            g.box(box,panel,12,edge);
            g.label(title,rect(box.left,276,327,38),17,dim,true,1);
            g.label(val,rect(box.left,313,327,73),34,col==0 ? mint:ink,true,1);
        };
        metric(0,c.mode==Recall ? L"5 桁完全一致率" : c.mode>=Static ? L"標的命中率" : L"正答率（反応対象）",n ? dec(100.*good/n)+L" %" : L"—");
        metric(1,digits(c.mode) ? (c.mode==Recall ? L"平均正解桁数" : L"正答数 / 出題数") : L"成功した反応の中央値",
            digits(c.mode) ? (c.mode==Recall ? (n ? dec((double)correctSlots/n,2)+L" / 5":L"—") : num(good)+L" / "+num(n)) :
            rt.empty()?L"—":dec(median(rt))+L" ms");
        metric(2,noGo ? L"押してはいけない回の誤反応" : L"有効試行 / 除外数",noGo ? num(fp)+L" / "+num(noGo) : num(n)+L" / "+num(errors));
        g.centered(L"有効 "+num(n+noGo)+L" 回     /     除外 "+num(errors)+L" 回     /     表示時刻を取得できず参考値となった試行 "+num(rough)+L" 回",458,18,rough || errors ? gold:dim);
        g.centered(saved ? L"記録を保存しました。条件別の成績と信頼区間は「結果を比較」で確認できます。" :
                   L"保存に失敗しました。空き容量と書き込み権限を確認し、再保存してください。",515,18,saved?dim:coral);
        button(Back,rect(100,590,205,58),L"設定に戻る");
        button(Repeat,rect(319,590,220,58),L"もう一度");
        button(Files,rect(553,590,221,58),L"記録フォルダ  ↗");
        button(saved ? Results:RetrySave,rect(788,590,305,58),saved ? L"結果を比較  ↗" : L"再保存",false,true);
        if(!notice.empty()) g.centered(notice,697,17,gold);
    }
    void paint(const Run* r,const Frame& f,double now) {
        buttons.clear();g.begin();
        if(!r) { if(guide) help(); else home(); }
        else if(r->phase==Phase::Pause) paused(*r);
        else if(r->phase==Phase::Result) result(*r);
        else scene(*r,f,now);
    }
};
}
