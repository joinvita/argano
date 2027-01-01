// SPDX-License-Identifier: GPL-3.0-only
// Run the embedded page with simulated status and history responses.
const fs = require('node:fs'), vm = require('node:vm'), assert = require('node:assert/strict');
const html = fs.readFileSync(__dirname+'/../include/web_page.h','utf8');
const script = html.split('<script>')[1].split('</script>')[0];
const elements = {};
function element() {
  return {setAttribute(k,v){this[k]=v},firstChild:{},children:[],append(child){this.children.push(child)},replaceChildren(){this.children=[]},
    click(){this.clicked=true},getContext(){return {clearRect(){},beginPath(){},moveTo(){},lineTo(){},stroke(){}}}};
}
for(const match of html.matchAll(/id="(\w+)"/g))elements[match[1]]=element();
let anchor, blob, failure=false;
const document={getElementById:id=>elements[id],querySelectorAll:()=>[],body:{},
  createElement:tag=>tag==='a'?(anchor=element()):element()};
const csv='id,end_uptime_ms,duration_ms,mode,reps,peak_command_kg,peak_watts,overload_pct,drive_C,bus_errors,fault\n'+
  '7,10000,3000,chain,4,50,0,42,30,1,travel_limit\n';
const status={cooldownS:156,max:100,mode:0,setId:1,reps:0};
const commands=[],storage=new Map(),localStorage={getItem:k=>storage.get(k),setItem:(k,v)=>storage.set(k,v)};
for(const [id,value] of Object.entries({mode:'custom',percent:25,reps:10,gear:5,drag:3,p0:100,p1:110,p2:120,p3:100,p4:80}))
  elements[id].value=String(value);
async function fetch(url,options){
  assert.equal(options.headers['X-Trainer'],'1');
  if(url==='/status')return {json:async()=>({state:'disarmed',...status,zero:1,m:1.2,mps:0,travelLimit:2.35,heat:.5,driveC:30})};
  if(url==='/command'){commands.push(Object.fromEntries(options.body));return {ok:true}}
  if(url==='/reps')return {json:async()=>({setId:1,reps:[[1,.5,.5,98,0,20],[2,.5,.25,49,50,20]]})};
  assert.equal(url,'/history.csv');
  return {ok:!failure,text:async()=>csv,headers:{get:()=> '0'}};
}
(async()=>{
  const context=vm.createContext({document,fetch,localStorage,URLSearchParams,AbortSignal,setTimeout(){},Blob,getComputedStyle:()=>({color:'black'}),
    URL:{createObjectURL(b){blob=b;return 'blob:test'}}});
  await vm.runInContext(script,context);
  assert.equal(elements.m.textContent,'1.20 / 2.35 m');
  assert.equal(elements.heat.textContent,'50%');
  assert.match(elements.cooldown.textContent,/2:36 at rest.*Lighter/);
  status.cooldownS=5;status.learn=1;
  await vm.runInContext('poll()',context);
  assert.match(elements.cooldown.textContent,/0:05/);
  assert.match(elements.state.textContent,/measuring your range/);
  status.cooldownS=0;
  await vm.runInContext('poll()',context);
  assert.equal(elements.cooldown.textContent,'');
  const el=elements;
  el.mode.onchange();assert.equal(el.curve.hidden,false);
  el.exercise.value='Press';el.save.onclick();
  assert.equal(JSON.parse(storage.get('argano.profiles.v1'))[0][1].p2,120);
  el.mode.value='damper';el.mode.onchange();assert.equal(el.damping.hidden,false);
  el.p2.value='55';el.reps.value='0';
  // Reload the page with just the persisted data.
  const second=vm.createContext({document,fetch,localStorage,URLSearchParams,AbortSignal,setTimeout(){},Blob,URL:context.URL,getComputedStyle:()=>({color:'black'})});
  await vm.runInContext(script,second);
  el.saved.value='Press';el.load.onclick();
  assert.equal(el.mode.value,'custom');assert.equal(+el.p2.value,120);assert.equal(+el.reps.value,10);
  assert.match(el.shape.points,/200,40/);assert.equal(commands.length,0);
  status.state='running';status.target=20;status.kg=11;status.mode=8;
  await vm.runInContext('poll()',second);assert.match(el.commanded.textContent,/11 kg.*damper/);
  el.p2.value='55';el.load.onclick();assert.equal(+el.p2.value,55);
  status.state='disarmed';status.mode=0;await vm.runInContext('poll()',second);el.load.onclick();
  el.start.onclick();assert.equal(commands[0].p2,'120');assert.equal(commands[0].mode,'custom');
  el.p2.value='201';el.start.onclick();assert.equal(commands.length,1);
  el.load.onclick();el.remove.onclick();assert.deepEqual(JSON.parse(storage.get('argano.profiles.v1')),[]);
  status.reps=2;await vm.runInContext('poll()',second);
  el.assist.checked=true;await vm.runInContext('repsLoad()',second);
  assert.equal(el.results.children.length,2);
  assert.deepEqual(el.results.children[1].children.map(x=>x.textContent),[2,'0.50 m','0.25',49,'50%','15.0']);
  assert.equal(vm.runInContext('assistedKg(40,15)',second),40);
  assert.equal(vm.runInContext('assistedKg(40,25)',second),36);
  assert.equal(vm.runInContext('assistedKg(40,90)',second),30);
  const simulate=vm.runInContext('simulatePull',second);
  const sample={mode:0,state:'running',setId:1,reps:1,target:40,m:0,mps:.3};
  assert.match(simulate(sample,0),/40.0 kg/);
  sample.m=.2;sample.mps=.02;
  assert.match(simulate(sample,400),/40.0 kg/);
  assert.match(simulate(sample,900),/38.0 kg/);
  for(let t=1400;t<=3900;t+=500)assert.match(simulate(sample,t),/kg/);
  assert.match(simulate(sample,4000),/30.0 kg/);
  assert.match(simulate({...sample,mps:-.3},4100),/40.0 kg/);
  assert.equal(simulate({...sample,letGo:1},4200),'');
  assert.equal(simulate({...sample,mode:2},4300),'');
  status.mode=2;status.setId++;status.reps=0;await vm.runInContext('poll();',second);await vm.runInContext('repsLoad()',second);
  assert.equal(el.results.children.length,0);assert.ok(el.simHead.hidden);assert.equal(commands.length,1);
  await elements.refresh.onclick();
  assert.match(elements.records.children[0].textContent,/chain.*4 reps/);
  assert.match(elements.records.children[0].children[0].textContent,/travel limit/);
  elements.export.onclick();
  assert.equal(anchor.download,'argano-history.csv');assert.ok(anchor.clicked);
  assert.equal(await blob.text(),csv);
  failure=true;await elements.refresh.onclick();assert.ok(elements.export.disabled);
  console.log('Phone profiles, curves, assistance, analytics, history and travel tests passed');
})().catch(e=>{console.error(e);process.exitCode=1});
