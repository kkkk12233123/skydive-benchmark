const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const vm = require("node:vm");
const dir = "build/test-fixtures/";
const html=fs.readFileSync(dir+"Report.html","utf8");
const scripts=[...html.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g)].map(m=>m[1]);
const all=fs.readdirSync(dir,{withFileTypes:true}).filter(f=>f.isDirectory()).map(f=>JSON.parse(fs.readFileSync(dir+f.name+"/session.json","utf8")));
const context = vm.createContext({});
vm.runInContext(scripts[0],context);
const {wilson,medianCI,quantile,groups,threshold,stats,records,comparable}=context;
const {provider,providerKey,sameParticipant,aligned,plotSeries,mapRecord,mapScore,referenceFor,advantage}=context;
function render(sessions) {
  const elements={};
  function get(id) {
    if(!elements[id]) elements[id]={
      options:[],selectedIndex:0,checked:true,hidden:true,style:{},
      replaceChildren(...opts){this.options=opts;this.selectedIndex=0;},
      querySelectorAll(){return [];},
      set value(v){this.selectedIndex=this.options.findIndex(o=>o.value===v);},
      get value(){return this.options[this.selectedIndex]?.value;}
    };
    return elements[id];
  }
  get("axis").replaceChildren({value:"auto"},{value:"running"});
  const pc=vm.createContext({document:{getElementById:get},Option:class{constructor(text,value){this.text=text;this.value=value;}}});
  vm.runInContext(scripts[0],pc);
  if(sessions) {
    pc.sessions=sessions.map(s=>JSON.stringify(s));
    vm.runInContext(scripts[1].slice(scripts[1].indexOf("const $=")),pc);
  } else vm.runInContext(scripts[1],pc);
  return elements;
}
test("native exports are complete and preserve trial counts",()=>{
  assert.equal(all.length,18);
  for(const s of all) {
    assert.equal(records(s,true).length,s.planned);
    assert.ok(s.trials.every(t=>t.ok));
    for(const name of ["events","trials","frames"]) {
      const [head,...rows]=fs.readFileSync(dir+s.id+"/"+name+".csv","utf8").trim().split("\r\n");
      assert.ok(rows.length>0);
      if(name==="trials") assert.equal(rows.length,s.trials.length);
      const cols=head.split(",").length;
      assert.ok(rows.every(r=>r.split(",").length===cols));
    }
  }
});
test("Wilson endpoints, quantile interpolation and distribution-free median interval",()=>{
  assert.ok(Math.abs(wilson(5,10)[0]-.23659309)<1e-7);
  assert.ok(wilson(16,16)[0]>.8 && wilson(15,16)[0]<.8);
  assert.equal(wilson(0,0)[0],null);
  assert.equal(quantile([100,200,300,400],.9),370);
  assert.equal(medianCI([1,2,3,4,5])[0],null);
  assert.deepEqual(Array.from(medianCI([1,2,3,4,5,6])),[1,6]);
});
test("strict timing does not exclude early inputs or count warm-ups",()=>{
  const s={trials:[{result:"early",rt:null},{verified:1,ok:1,rt:150},{verified:0,rt:450},{exclude:"focus"},{warm:1}]};
  assert.equal(records(s,true).length,2);
  assert.equal(records(s,false).length,3);
  assert.equal(stats(records(s,true)).acc,.5);
});
test("isolated successes above failed rates cannot raise the threshold",()=>{
  const trials=[12,6,3].flatMap(hold=>Array.from({length:16},(_,i)=>({hold,verified:true,ok:hold!==6 || i>0,rate:60/hold})));
  const s={mode:"flash",profile:2,trials};
  assert.equal(threshold(s,true),5);
  assert.equal(threshold({...s,stopped:true},true),null);
  assert.equal(threshold({...s,trials:trials.slice(0,15)},true),null);
});
test("one-sided binomial tails use a monotone Holm correction",()=>{
  const p=context.chance([{k:1,n:1},{k:2,n:2},{k:0,n:3}]);
  assert.ok(Math.abs(p[0]-.2)<1e-12 && Math.abs(p[1]-.03)<1e-12 && Math.abs(p[2]-1)<1e-12);
  const other=context.chance([{k:1,n:2},{k:1,n:1}]);
  assert.ok(Math.abs(other[0]-.2)<1e-12);
  assert.equal(context.chance([{k:0,n:0}])[0],null);
});
test("paired comparisons require matching task, dimensions, levels and cadence",()=>{
  const a=all.find(s=>s.id==="test-moving-a"),b=all.find(s=>s.id==="test-moving-h");
  assert.equal(groups(a,true).length,3);
  assert.ok(comparable(a,b));
  for(const patch of [{mode:"wave"},{width:900},{hz:120},{stopped:true},{trials:b.trials.filter(t=>t.level!==1)}])
    assert.equal(comparable(a,{...b,...patch}),false);
  const statsA=stats(records(a,true));
  assert.equal(statsA.deadlines[2],1);
});
test("all report pages render from embedded data with no external scripts",()=>{
  assert.equal(scripts.length,2);
  assert.doesNotMatch(html,/<script\s+src=/i);
  const links = html.match(/<link\b[^>]*>/gi);
  assert.equal(links?.length, 1);
  const favicon = links[0].match(/^<link rel="icon" type="image\/png" sizes="32x32" href="data:image\/png;base64,([A-Za-z0-9+/=]+)">$/);
  assert.ok(favicon);
  assert.match(html, /img-src data:;/);

  const icon = fs.readFileSync("src/pulselab.ico");
  const entryCount = icon.readUInt16LE(4);
  const entries = Array.from({length: entryCount}, (_, i) => 6 + 16 * i);
  const size32 = entries.find(offset => icon[offset] === 32 && icon[offset + 1] === 32);
  assert.ok(size32);
  const size = icon.readUInt32LE(size32 + 8);
  const offset = icon.readUInt32LE(size32 + 12);
  assert.deepEqual(Buffer.from(favicon[1], "base64"), icon.subarray(offset, offset + size));
  const elements=render();
  assert.equal(elements.a.options.length,18);
  for(let i=0;i<18;++i) {
    elements.a.selectedIndex=i;elements.a.onchange();
    assert.equal(elements.b.options.length,18); // 17 unique alternatives plus no comparison.
    assert.ok(!elements.b.options.some(o=>o.value===elements.a.value));
    assert.match(elements.charts.innerHTML,/<svg/);
    assert.equal(elements.mesh.innerHTML.match(/<article/g).length,9);
    assert.match(elements.view.innerHTML,/同条件での比較/);
    for(const el of [elements.view,elements.charts,elements.mesh])
      assert.doesNotMatch(el.innerHTML,/NaN|undefined|Infinity|<\/script>/);
    assert.match(elements.view.innerHTML,/&lt;\/script&gt;/);
  }
});

const choice=all.find(s=>s.id==="test-choice-a");
const scored=(id,agent,rt,patch={})=>({...choice,id,agent,provider:agent?"Skydive":"human",
  trials:[{hold:0,level:0,ok:1,verified:1,rt,shots:0,raw:0,slots:0}],planned:1,...patch});

test("old Skydive sessions, custom AI names and literal HTML are distinct and safe",()=>{
  const legacy=scored("2",1,450,{provider:undefined});
  assert.equal(provider(legacy),"Skydive");
  assert.equal(provider(all.find(s=>s.id==="test-wave-a")),"テスト AI");
  assert.equal(providerKey({...legacy,provider:"  CLAUDE "}),"ai:claude");
  assert.ok(!sameParticipant(legacy,{...legacy,operation:2}));
  assert.ok(!sameParticipant(legacy,{...legacy,provider:"Claude"}));
  const custom=scored("3",1,400,{provider:"Other </script><img src=x>"});
  const el=render([custom,legacy,scored("1",0,300)]);
  assert.ok(el.baseline.options.some(o=>o.value===providerKey(custom)));
  assert.ok(!el.a.options[0].text.includes("バランス"));
  assert.doesNotMatch(el.charts.innerHTML+el.view.innerHTML,/<\/script>|<img src=x>/);
  assert.match(el.view.innerHTML,/Other &lt;\/script&gt;/);
});

test("B permits different presets, other tasks and unfinished runs, never A",()=>{
  const human=scored("6",0,315,{profile:2});
  const ai=scored("5",1,494,{profile:1});
  const other=scored("4",0,211,{mode:"simple"});
  const el=render([other,human,ai,{...human},scored("3",1,450,{stopped:1}),scored("2",0,222,{profile:0})]);
  assert.equal(el.a.options.length,5);
  assert.deepEqual(el.b.options.map(o=>o.value),["","5","3","2","4"]);
  assert.equal(el.b.value,ai.id);
  assert.ok(aligned(human,ai) && !comparable(human,ai));
  assert.match(el.status.textContent,/参考比較/);
  assert.match(el.view.innerHTML,/試行数の異なる参考比較/);
  assert.equal(el.charts.innerHTML.match(/class="chart"/g).length,1);
  el.baseline.value="human";el.baseline.onchange();
  assert.match(el.mesh.innerHTML,/▼ 56.8% 長い/);
  el.swap.onclick();
  assert.equal(el.a.value,"5");
  assert.equal(el.b.value,"6");
  assert.ok(el.b.options.every(o=>o.value!=="5"));
  el.b.value="4";el.b.onchange();
  assert.match(el.status.textContent,/測定科目/);
  assert.doesNotMatch(el.view.innerHTML,/時間差 A/);
  assert.equal(el.charts.innerHTML.match(/class="chart"/g).length,2);
  el.a.value="6";el.a.onchange();
  assert.equal(el.b.value,"4");
  el.a.value="4";el.a.onchange();
  assert.ok(el.b.options.every(o=>o.value!=="4"));
  el.b.value="";el.b.onchange();
  assert.ok(el.swap.disabled);
});

test("empty, single, strict fallback and missing condition displays",()=>{
  assert.match(render([]).intro.innerHTML,/まだ記録がありません/);
  const solo=scored("2",1,500);
  solo.trials[0].verified=0;
  const el=render([solo]);
  assert.equal(el.b.options.length,1);
  assert.equal(el.b.value,"");
  assert.match(el.charts.innerHTML,/チェックを外す/);
  assert.match(el.mesh.innerHTML,/表示時刻なし/);
  el.strict.checked=false;el.strict.onchange();
  assert.match(el.charts.innerHTML,/500.0 ms/);
  assert.match(el.mesh.innerHTML,/▼ 40.1% 長い/);
  el.baseline.value="human";el.baseline.onchange();
  assert.match(el.mesh.innerHTML,/基準なし/);
  assert.doesNotMatch(el.mesh.innerHTML,/ scored /);
  const multi={...solo,mode:"marked",trials:[{...solo.trials[0],hold:4,verified:1},{...solo.trials[0],hold:6}]};
  assert.ok(mapScore(multi,true).partial);
  assert.equal(mapScore(multi,false).partial,false);
  assert.equal(mapScore({...solo,mode:"fps"},false).reason,"相対入力なし");
});

test("published anchors work offline without a local cohort and only rescore the map",()=>{
  const ai=scored("4",1,200),trial=ai.trials[0];
  ai.trials.push({...trial,rt:200},{...trial,rt:800},{...trial,rt:100,ok:0},{...trial,rt:10,stop:1});
  const el=render([ai]),markup=el.mesh.innerHTML;
  assert.equal(el.baseline.value,"published");
  assert.equal(markup.match(/rel="noopener noreferrer" href="https:\/\//g).length,9);
  assert.equal(markup.match(/ scored /g).length,1);
  for(const value of ["230.8 ms","357.0 ms","98.9%","96.1%","約 91%","88.8%","58.6%","51.0%","85.7%"])
    assert.ok(markup.includes(value),value);
  assert.match(markup,/400.0 ms.*▼ 12.0% 長い/);
  const details=el.view.innerHTML;
  el.baseline.value="human";el.baseline.onchange();
  assert.match(el.mesh.innerHTML,/200.0 ms.*基準なし/);
  assert.doesNotMatch(el.mesh.innerHTML,/研究平均/);
  assert.equal(el.view.innerHTML,details);
  assert.equal(context.studyScore({...ai,stopped:1},true).reason,"中断記録");
  assert.equal(context.studyScore({...ai,profile:0},true).reason,"練習記録");
});

function published(mode,rows,strict=true) {
  const s=scored("1",1,300,{mode,hz:60});
  return context.studyScore({...s,trials:rows.map(t=>({...s.trials[0],...t}))},strict);
}
test("reaction anchors restrict correct observations to each published window",()=>{
  const rows=[99,100,110,1000,1001].map(rt=>({rt}));
  assert.equal(published("simple",rows).value,555);
  assert.equal(published("choice",rows).value,552.75);
  assert.ok(published("simple",[{rt:1001}]).reason);
});
test("digit references use measured exposures and consume each recalled digit once",()=>{
  assert.equal(published("flash",[{hold:3},{hold:3,rate:30,ok:0},{hold:2,ok:0}]).value,1);
  assert.equal(published("marked",[{hold:6,rate:10},{hold:6,ok:0,verified:0}]).value,1);
  assert.equal(published("marked",[{hold:6,rate:10},{hold:6,ok:0,verified:0}],false).value,.5);
  assert.ok(published("marked",[{hold:12}]).reason);
  const row={hold:12,truth:"12123",response:"32121",ok:0};
  assert.equal(published("recall",[row]).value,1);
  assert.equal(published("recall",[{...row,response:"11111"}, {...row,result:"early"}]).value,.2);
  assert.ok(published("recall",[{hold:12}]).reason);
});
test("shooting proxies limit levels and count timeouts only for deadline-based comparisons",()=>{
  const shot={shots:1,rt:860,level:0},late={...shot,rt:861,ok:0};
  assert.equal(published("static",[shot,late]).value,1);
  assert.ok(published("static",[late]).reason);
  const miss={ok:0,level:1,result:"timeout",rt:null};
  for(const mode of ["wave","moving"]) {
    assert.equal(published(mode,[shot,{...shot,level:1},miss,{...miss,stop:1}]).value,.5);
    assert.ok(published(mode,[shot]).reason);
  }
  assert.ok(published("fps",[shot,{...shot,level:1,raw:4}]).reason);
  assert.ok(published("fps",[{...miss,level:0,raw:5}]).reason);
  assert.equal(published("fps",[{...shot,raw:4},{...miss,level:0},late]).value,.5);
});

test("reaction gaps, cumulative success and ordered conditions retain their semantics",()=>{
  const s=scored("1",0,240),t=s.trials[0];
  s.trials=[{...t,warm:1},{...t,stop:1},t,{...t,ok:0},{...t,verified:0},{...t,exclude:"focus"},t];
  assert.deepEqual(Array.from(plotSeries(s,true).values),[240,null,null,240]);
  assert.deepEqual(Array.from(plotSeries(s,true,true).values),[1,.5,null,2/3]);
  assert.deepEqual(Array.from(plotSeries(s,false,true).values),[1,.5,2/3,.75]);
  const m={...s,mode:"recall",trials:[{...t,hold:2,ok:0},{...t,hold:6},{...t,hold:4,verified:0}]};
  assert.deepEqual(Array.from(plotSeries(m,true).keys),[6,4,2]);
  assert.deepEqual(Array.from(plotSeries(m,true).values),[1,null,0]);
  const el=render([s]);
  el.axis.value="running";el.axis.onchange();
  assert.match(el["plot-title"].textContent,/累積成功率/);
});

test("local human averages weight the latest eligible session of each other person once",()=>{
  const ai=scored("9",1,450);
  const people=[scored("8",0,100,{stopped:true}),scored("7",0,120,{width:20}),scored("6",0,300),
    scored("5",0,200),scored("4",0,400,{subject:2,profile:2}),scored("3",0,200,{profile:0})];
  const calc=s=>mapScore(s,true);
  const ref=referenceFor(ai,[ai,...people],"human",calc);
  assert.equal(ref.n,2);
  assert.equal(ref.mean,350);
  assert.equal(ref.mixed,true);
  assert.equal(referenceFor(people[2],people,"human",calc).mean,400);
  assert.equal(advantage("choice",300,400),25);
  assert.equal(advantage("simple",500,400),-25);
  assert.equal(advantage("wave",.25,.75),-50);
  assert.equal(advantage("recall",.75,.5),25);
  assert.equal(advantage("flash",1,0),100);
  assert.equal(advantage("choice",250,null),null);
});

test("AI baselines exclude same or later observations and follow the selected provider",()=>{
  const ai=scored("20261220-101500-000-choice-11",1,450);
  const history=[scored("20261220-111500-000-choice-11",1,200),ai,{...ai,id:"20261220-101500-000-choice-10"},
    scored("20261220-091500-000-choice-11",1,520),scored("20261220-081500-000-choice-11",1,400),
    scored("20261220-071500-000-choice-11",1,300,{provider:"Claude"})];
  const calc=s=>mapScore(s,true);
  assert.equal(referenceFor(ai,history,"ai:skydive",calc).mean,460);
  assert.equal(referenceFor(ai,history,"ai:claude",calc).mean,300);
  assert.equal(referenceFor(ai,history,"ai:other",calc).mean,null);
  const el=render(history);
  el.a.value=ai.id;el.a.onchange();
  el.baseline.value="ai:skydive";el.baseline.onchange();
  assert.match(el.mesh.innerHTML,/high1[^>]*>.*?▲ 2.2% 短い/);
  el.baseline.value="ai:claude";el.baseline.onchange();
  assert.match(el.mesh.innerHTML,/low3[^>]*>.*?▼ 50.0% 長い/);
  assert.equal(mapRecord(ai,"choice",history),ai);
  const other={...ai,mode:"simple"};
  assert.equal(mapRecord(ai,"simple",[{...other,stopped:1},{...other,operation:0},{...other,provider:"Claude"},other]),other);
});
