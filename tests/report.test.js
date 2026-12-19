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
  const elements={};
  function get(id) {
    if(!elements[id]) elements[id]={
      options:[],selectedIndex:0,checked:true,style:{},
      add(o){this.options.push(o);},
      replaceChildren(...opts){this.options=opts;this.selectedIndex=0;},
      get value(){return this.options[this.selectedIndex]?.value;}
    };
    return elements[id];
  }
  const pc=vm.createContext({document:{getElementById:get},Option:class{constructor(text,value){this.text=text;this.value=value;}}});
  scripts.forEach(s=>vm.runInContext(s,pc));
  assert.equal(elements.a.options.length,18);
  for(let i=0;i<18;++i) {
    elements.a.selectedIndex=i;elements.a.onchange();
    assert.match(elements.view.innerHTML,/同条件での比較/);
    assert.doesNotMatch(elements.view.innerHTML,/NaN|undefined|Infinity|<\/script>/);
    assert.match(elements.view.innerHTML,/&lt;\/script&gt;/);
  }
});
