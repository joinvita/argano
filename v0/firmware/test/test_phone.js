// SPDX-License-Identifier: GPL-3.0-only
// Run the embedded page with simulated status and history responses.
const fs = require('node:fs'), vm = require('node:vm'), assert = require('node:assert/strict');
const html = fs.readFileSync(__dirname+'/../include/web_page.h','utf8');
const script = html.split('<script>')[1].split('</script>')[0];
const elements = {};
function element() {
  return {firstChild:{},children:[],append(child){this.children.push(child)},replaceChildren(){this.children=[]},
    click(){this.clicked=true},getContext(){return {clearRect(){},beginPath(){},moveTo(){},lineTo(){},stroke(){}}}};
}
for(const match of html.matchAll(/id="(\w+)"/g))elements[match[1]]=element();
let anchor, blob, failure=false;
const document={getElementById:id=>elements[id],querySelectorAll:()=>[],body:{},
  createElement:tag=>tag==='a'?(anchor=element()):element()};
const csv='id,end_uptime_ms,duration_ms,mode,reps,peak_command_kg,peak_watts,overload_pct,drive_C,bus_errors,fault\n'+
  '7,10000,3000,chain,4,50,0,42,30,1,travel_limit\n';
async function fetch(url,options){
  assert.equal(options.headers['X-Trainer'],'1');
  if(url==='/status')return {json:async()=>({state:'disarmed',zero:1,m:1.2,mps:0,travelLimit:2.35,heat:.5,driveC:30})};
  assert.equal(url,'/history.csv');
  return {ok:!failure,text:async()=>csv,headers:{get:()=> '0'}};
}
(async()=>{
  const context=vm.createContext({document,fetch,AbortSignal,setTimeout(){},Blob,getComputedStyle:()=>({color:'black'}),
    URL:{createObjectURL(b){blob=b;return 'blob:test'}}});
  await vm.runInContext(script,context);
  assert.equal(elements.m.textContent,'1.20 / 2.35 m');
  assert.equal(elements.heat.textContent,'50%');
  await elements.refresh.onclick();
  assert.match(elements.records.children[0].textContent,/chain.*4 reps/);
  assert.match(elements.records.children[0].children[0].textContent,/travel limit/);
  elements.export.onclick();
  assert.equal(anchor.download,'argano-history.csv');assert.ok(anchor.clicked);
  assert.equal(await blob.text(),csv);
  failure=true;await elements.refresh.onclick();assert.ok(elements.export.disabled);
  console.log('Phone history and travel tests passed');
})().catch(e=>{console.error(e);process.exitCode=1});
