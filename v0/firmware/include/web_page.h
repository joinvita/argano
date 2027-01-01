// SPDX-License-Identifier: GPL-3.0-only
// Written for this project. Loads nothing from the internet: the phone is on the machine's own Wi-Fi.
#pragma once
static const char PAGE[] = R"HTML(<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Argano</title><style>
:root{color-scheme:light dark;--bg:#f3f4f1;--ink:#191c1a;--soft:#59605b;--line:#c9cec9;--go:#0b6b4f;--stop:#b3261e}
@media(prefers-color-scheme:dark){:root{--bg:#141715;--ink:#eef1ee;--soft:#a3aba5;--line:#3a413c;--go:#2f9c78;--stop:#d3423a}}
[hidden]{display:none!important}*{box-sizing:border-box}body{margin:0 auto;max-width:520px;padding:16px 16px 110px;background:var(--bg);color:var(--ink);font:16px/1.4 system-ui,sans-serif}
#kg{font-size:88px;line-height:1;font-weight:700;font-variant-numeric:tabular-nums}#kg small{font-size:24px;font-weight:500}
.row{display:flex;gap:8px;margin:12px 0}.row>*{flex:1;min-width:0}button,select,input{min-height:48px;font:inherit;color:inherit;background:transparent;border:1px solid var(--line);border-radius:8px;padding:0 10px}
button:disabled{opacity:.4}.go{background:var(--go);border-color:var(--go);color:#fff;font-weight:600}
#stop{position:fixed;left:16px;right:16px;bottom:16px;max-width:488px;margin:auto;height:76px;background:var(--stop);border:0;color:#fff;font-size:24px;font-weight:700}
label{display:block;color:var(--soft);font-size:14px}label>*{display:block;width:100%;color:var(--ink);font-size:16px}#msg{min-height:24px;color:var(--stop);font-weight:600}
canvas{width:100%;height:120px;border-bottom:1px solid var(--line)}dl{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin:12px 0}dt{color:var(--soft);font-size:13px}dd{margin:0;font-variant-numeric:tabular-nums}
details{margin-top:20px;border-top:1px solid var(--line);padding-top:12px}summary{cursor:pointer;font-weight:600}
#records{padding-left:0;list-style:none}#records li{padding:10px 0;border-bottom:1px solid var(--line)}
#records small{display:block;color:var(--soft)}#lognote{font-size:14px}
#curve input{padding:0 3px;text-align:center}#curve label{text-align:center}
#profiles input,#saved{width:100%}#saved{margin-top:8px}#profiles button{padding:0 4px}
#stats{font-variant-numeric:tabular-nums;width:100%;text-align:right;font-size:14px}
#stats th{color:var(--soft)}#stats td{padding:5px 0}
#preview{width:100%;height:88px;background:linear-gradient(transparent 49%,var(--line) 50%,transparent 51%)}
#curve input[type=checkbox]{width:auto;display:inline;min-height:auto}
#workout button,#progress button{padding:0 6px}#workout select,#progress select{width:100%}
#workout ol{padding-left:22px}#workout li{margin:8px 0;overflow-wrap:anywhere}
#workout li button{margin-left:6px;min-height:36px}
#progress,#workout,#sport,#coach{font-variant-numeric:tabular-nums}
#coach,#restClock,#sport{font-weight:600;color:var(--go)}#coach.warn{color:var(--stop)}
#trend{width:100%;height:90px}#past{max-height:300px;overflow:auto;overflow-wrap:anywhere}
#storageError{color:var(--stop)}#athlete{max-width:100%}
</style><div id="state">Connecting</div><div id="kg">0 <small>kg</small></div><div id="commanded"></div><div id="msg" role="alert"></div><div id="cooldown"></div>
<div class="row"><button data-d="-5">-5</button><button data-d="-1">-1</button><button data-d="1">+1</button><button data-d="5">+5</button></div>
<div class="row"><label>Resistance<select id="mode"><option value="standard">Constant<option value="eccentric">Heavier on the way back<option value="chain">Chain<option value="band">Band<option value="reverse-chain">Reverse chain<option value="custom">Custom curve<option value="damper">Damper<option value="mountain">Mountain<option value="negative">Lighter return<option value="ski">Ski<option value="sled">Sled pull<option value="row">Rowing</select></label>
<label id="lp" hidden><span id="pn"></span><input id="percent" type="number" min="0" max="100" value="25"></label><label id="lr">Reps (0 = open)<input id="reps" type="number" min="0" max="100" value="0"></label>
<label id="lg" hidden>Gear 1-10<input id="gear" type="number" min="1" max="10" value="5"></label><label id="ld" hidden>Drag 1-10<input id="drag" type="number" min="1" max="10" value="3"></label></div>
<label id="apex" hidden>Peak position (% of range, 20–80)<input id="peak" type="number" min="20" max="80" value="50"></label>
<div id="interval" hidden><label>Outward distance goal in metres (0 = open)<input id="distanceGoal" type="number" min="0" max="10000" value="25"></label>
<label>Interval in seconds (0 = open)<input id="secondsGoal" type="number" min="0" max="3600" value="0"></label>
<small id="sportHint"></small> Goals only give a cue. Use STOP to end the set.</div>
<div id="curve" hidden>Load as % of base weight (20–200). First rep measures range at base weight.
<svg id="preview" viewBox="0 0 400 100" preserveAspectRatio="none" aria-label="Resistance across the rep"><polyline id="shape" fill="none" stroke="var(--go)" stroke-width="4"/><polyline id="backShape" fill="none" stroke="currentColor" stroke-dasharray="6 4" stroke-width="2"/></svg>
<div class="row"><label>0%<input id="p0" type="number" min="20" max="200" value="100"></label><label>25%<input id="p1" type="number" min="20" max="200" value="110"></label><label>50%<input id="p2" type="number" min="20" max="200" value="120"></label><label>75%<input id="p3" type="number" min="20" max="200" value="130"></label><label>100%<input id="p4" type="number" min="20" max="200" value="140"></label></div>
<label><input id="split" type="checkbox"> Independent return curve (dashed)</label>
<div class="row" id="backPoints" hidden><label>0%<input id="q0" type="number" min="20" max="200" value="100"></label><label>25%<input id="q1" type="number" min="20" max="200" value="100"></label><label>50%<input id="q2" type="number" min="20" max="200" value="100"></label><label>75%<input id="q3" type="number" min="20" max="200" value="100"></label><label>100%<input id="q4" type="number" min="20" max="200" value="100"></label></div></div>
<div id="damping" hidden>10% return tension. Pull faster for more resistance, up to the selected weight at 1 m/s.</div>
<div id="sport"></div><div id="coach" role="status"></div><div id="restClock" role="timer"></div><div id="storageError"></div>
<details id="tuning"><summary>Rep detection, velocity and rest</summary>
<div class="row"><label>Minimum travel (cm)<input id="minCm" type="number" min="5" max="100" value="10"></label>
<label>Rest (seconds)<input id="rest" type="number" min="0" max="3600" value="90"></label></div>
<div class="row"><label>Low (m/s)<input id="slow" type="number" min="0" max="5" step=".05" value=".3"></label>
<label>High (m/s)<input id="fast" type="number" min="0" max="5" step=".05" value=".8"></label>
<label>Loss alert %<input id="loss" type="number" min="0" max="100" value="20"></label></div>
<small>Peak outward speed per rep. Set loss or rest to zero to disable that cue.</small></details>
<details id="profiles"><summary>Exercise profiles</summary>
<label>Name<input id="exercise" maxlength="40" placeholder="Standing cable row"></label>
<select id="saved" aria-label="Saved profiles"></select><div class="row"><button id="save">Save</button><button id="load">Load</button><button id="remove">Delete</button></div>
<small id="notice" role="status">Saved on this browser. Loading does not start a set.</small></details>
<div class="row"><button id="zero">Find zero</button><button id="reset">Clear fault</button><button id="start" class="go">Start</button></div>
<details id="workout"><summary id="who">Workout · Default</summary>
<div class="row"><label>Athlete<select id="athlete"></select></label><label>New athlete<input id="newName" maxlength="32"></label><button id="addUser">Add</button></div>
<small>Each athlete has separate exercises, plans and progress on this browser. The machine fault log is shared.</small>
<div class="row"><label>Exercise name<input id="move" maxlength="40"></label><label>Sets<input id="sets" type="number" min="1" max="20" value="3"></label></div>
<button id="append">Add current settings</button><ol id="steps"></ol>
<div class="row"><button id="prepare">Prepare next</button><button id="advance">Mark set done</button><button id="restart">Restart plan</button></div>
<p id="next"></p>
<label>Workout name<input id="planName" maxlength="40"></label>
<div class="row"><select id="plans" aria-label="Workouts"></select><button id="savePlan">Save</button><button id="openPlan">Open</button></div>
<div class="row"><button id="share">Export JSON</button><button id="importPlan">Import JSON</button></div>
<input type="file" id="planFile" accept=".json,application/json" hidden><small id="planNote" role="status"></small></details>
<details id="progress"><summary>Training progress</summary><select id="filter" aria-label="Exercise and mode"></select>
<p id="best"></p><svg id="trend" viewBox="0 0 300 90" aria-label="Peak speed by set, oldest first"><polyline id="series" fill="none" stroke="var(--go)" stroke-width="3"/></svg>
<small>Peak speed by set · oldest first</small><div id="past"></div></details>
<details id="analysis"><summary>Rep analysis and assistance simulator</summary>
<p>Last 32 reps of this set. Peak outward speed, estimated peak power and speed loss from your fastest rep.</p>
<label><input id="assist" type="checkbox" style="display:inline;width:auto;min-height:auto"> Simulate assistance for constant weight</label>
<p id="virtual"></p><strong id="liveAssist"></strong><table id="stats"><thead><tr><th>Rep</th><th>Range</th><th>m/s</th><th>W</th><th>Loss</th><th id="simHead" hidden>Next kg</th></tr></thead><tbody id="results"></tbody></table></details>
<canvas id="plot" width="976" height="240" aria-label="Rope position, last 20 seconds"></canvas>
<dl><div><dt>Reps</dt><dd id="r">0</dd></div><div><dt>Rope out</dt><dd id="m">-</dd></div><div><dt>Speed</dt><dd id="v">-</dd></div>
<div><dt>Rowing</dt><dd id="w">-</dd></div><div><dt>Motor load</dt><dd id="l">-</dd></div><div><dt>Motor / drive</dt><dd id="t">-</dd></div><div><dt>DC bus</dt><dd id="b">-</dd></div><div><dt>Counts</dt><dd id="c">-</dd></div><div><dt>Bus errors</dt><dd id="e">-</dd></div><div><dt>Overload used (est.)</dt><dd id="heat">-</dd></div></dl>
<details id="history"><summary>Shared machine log and faults</summary>
<div class="row"><button id="refresh">Refresh</button><button id="export" disabled>Save CSV</button></div>
<div id="lognote" role="status"></div><ol id="records"></ol></details>
<button id="stop">STOP</button><script>
const $=i=>document.getElementById(i),H={'X-Trainer':'1'};let want=5,s={},pts=[],lost=0,mine=0;
let csv='';
async function historyLoad(){
  $('export').disabled=true;
  try {
    const response=await fetch('/history.csv',{headers:H,cache:'no-store'});
    if(!response.ok)throw Error();
    csv=await response.text();
    const rows=csv.trim().split('\n').slice(1);
    $('records').replaceChildren();
    for(const row of rows){
      const [id,end,duration,mode,reps,kg,watts,heat,temp,errors,fault]=row.split(',');
      const li=document.createElement('li'), info=document.createElement('small');
      li.textContent='#'+id+' · '+(mode==='idle'?'Fault':mode+' · '+Math.round(duration/1000)+' s · '+reps+' reps');
      info.textContent=(fault?fault.replaceAll('_',' ')+' · ':'')+(mode==='rowing'?watts+' W peak':mode==='idle'?'':kg+' kg peak command · ')+
        (mode==='rowing'?' · ':'')+heat+'% overload · '+temp+' °C drive · '+errors+' bus errors';
      li.append(info);$('records').append(li);
    }
    $('lognote').textContent=response.headers.get('X-Storage-Error')==='1'?'Storage error. Export now to keep a copy.':rows.length?'Last 32 records on this machine, newest first.':'No sets or faults yet.';
    $('export').disabled=!rows.length;
  }catch(e){$('lognote').textContent='History unavailable. Refresh to retry.'}
}
$('history').ontoggle=()=>{if($('history').open)historyLoad()};
$('refresh').onclick=historyLoad;
$('export').onclick=()=>{
  const link=document.createElement('a');link.download='argano-history.csv';
  link.href=URL.createObjectURL(new Blob([csv],{type:'text/csv'}));link.click();
  setTimeout(()=>URL.revokeObjectURL(link.href),1000);
};
const words={find_zero_first:'Find zero first.',locked_see_commissioning:'Locked build. Follow COMMISSIONING.md.',stop_loop_open:'Emergency stop is pressed.',enable_circuit_never_on:'Motor enable never came on. Emergency stop pressed, or DI5 wiring.',enable_circuit_stuck_on:'Motor enable does not switch off. Do not use the machine.',drive_not_answering:'The servo drive does not answer.',motor_needs_rest:'The motor is still hot. Pick a lighter weight or wait a few minutes.',rope_moving:'Hold the rope still.',bad_setting:'That setting is out of range.'};
const say=x=>x?(words[x]||x.replaceAll('_',' ')):'';
const send=o=>fetch('/command',{method:'POST',headers:H,body:new URLSearchParams(o)}).catch(()=>{$('msg').textContent='Command not sent.'});
const on=()=>s.state=='running',show=()=>{$('kg').firstChild.nodeValue=(on()&&s.row?s.kg:want)+' '};
document.querySelectorAll('[data-d]').forEach(b=>b.onclick=()=>{mine=Date.now();want=Math.max(0,Math.min(s.max||5,want+ +b.dataset.d));show();if(on()&&!s.row)send({op:'weight',kg:want})});
const modes=['standard','eccentric','chain','band','reverse-chain','row',null,'custom','damper','mountain','negative','ski','sled'];
const adjustable=['chain','band','reverse-chain','eccentric','mountain','negative'];
$('mode').onchange=()=>{
  const v=$('mode').value;
  $('lr').hidden=v==='row';$('lp').hidden=!adjustable.includes(v);
  $('curve').hidden=v!=='custom';$('damping').hidden=v!=='damper';
  $('apex').hidden=v!=='mountain';$('interval').hidden=!['ski','sled'].includes(v);
  $('sportHint').textContent=v==='ski'?'Flywheel pull, capped by the selected weight. It never goes above about 22 kg.':'Selected load outward, 10% on return.';
  $('percent').max=v==='negative'?80:100;
  $('pn').textContent=({eccentric:'Extra on return %',negative:'Less on return (0–80%)',mountain:'Extra at peak %','reverse-chain':'Less at the top %'})[v]||'Extra at the top %';
  $('lg').hidden=$('ld').hidden=!['row','ski'].includes(v);
};
$('zero').onclick=()=>send({op:'zero'});$('reset').onclick=()=>send({op:'reset'});$('stop').onclick=()=>send({op:'stop'});
const points=['p0','p1','p2','p3','p4'],back=['q0','q1','q2','q3','q4'];
const defaults={peak:50,minCm:10,rest:90,slow:.3,fast:.8,loss:20,secondsGoal:0,distanceGoal:25,q0:100,q1:100,q2:100,q3:100,q4:100};
const fields=['mode','percent','reps','gear','drag',...points,...Object.keys(defaults)];
function preview(){
  const coords=ids=>ids.map((id,i)=>i*100+','+(100-Number($(id).value)/2)).join(' ');
  $('shape').setAttribute('points',coords(points));$('backPoints').hidden=!$('split').checked;
  $('backShape').setAttribute('points',$('split').checked?coords(back):'');
}
[...points,...back].forEach(id=>$(id).oninput=preview);$('split').onchange=preview;preview();
function settings(){
  const p={kg:want,split:Number(!!$('split').checked)};
  for(const id of fields)p[id]=id==='mode'?$(id).value:Number($(id).value);
  if(p.mode!=='custom'){p.split=0;for(const id of points)p[id]=100}
  if(!p.split)for(const id of back)p[id]=100;
  if(!adjustable.includes(p.mode))p.percent=0;
  if(p.mode!=='mountain')p.peak=50;
  if(p.mode!=='ski'&&p.mode!=='sled')p.distanceGoal=p.secondsGoal=0;
  if(p.mode==='row')p.reps=0;
  if(p.mode!=='row'&&p.mode!=='ski'){p.gear=5;p.drag=3}
  return p;
}
const between=(v,a,b)=>Number.isInteger(v)&&v>=a&&v<=b;
function valid(p){
  return p && typeof p.mode==='string' && modes.includes(p.mode)
    &&Number.isFinite(p.kg)&&p.kg>=0&&p.kg<=100&&between(p.percent,0,p.mode==='negative'?80:100)&&between(p.reps,0,100)
    &&between(p.gear,1,10)&&between(p.drag,1,10)&&[...points,...back].every(id=>between(p[id],20,200))
    &&between(p.split,0,1)&&between(p.peak,20,80)&&between(p.minCm,5,100)&&between(p.distanceGoal,0,10000)&&between(p.secondsGoal,0,3600)
    &&between(p.rest,0,3600)&&between(p.loss,0,100)&&Number.isFinite(p.slow)&&Number.isFinite(p.fast)
    &&p.slow>=0&&p.slow<p.fast&&p.fast<=5;
}
function apply(p,name){
  if(!valid(p)||s.state!=='disarmed'||p.kg>s.max)return false;
  for(const id of fields)$(id).value=p[id];
  $('split').checked=!!p.split;want=p.kg;$('exercise').value=$('move').value=name;
  $('mode').onchange();preview();show();return true;
}
$('start').onclick=()=>{
  const p=settings();
  if(!valid(p)){ $('notice').textContent='Check mode, rep, velocity and curve settings.';$('profiles').open=true;return }
  mine=Date.now();send({op:'start',...p});
};
function loadData(k,fallback){
  try{return JSON.parse(localStorage.getItem(k)||'null')??fallback}
  catch(e){$('storageError').textContent='Browser storage unavailable or invalid.';return fallback}
}
function saveData(k,value){
  try{localStorage.setItem(k,JSON.stringify(value));return true}
  catch(e){$('storageError').textContent='Storage full or unavailable. Changes were not saved.';return false}
}
function options(id,names){
  const select=$(id),old=select.value;select.replaceChildren();
  for(const name of names){const item=document.createElement('option');item.value=item.textContent=name;select.append(item)}
  select.value=names.includes(old)?old:names[0]||'';
}
const profiles=new Map(),plans=new Map();
let athlete='Default',plan=[],cursor=0,journal=[],session=null,restUntil=0;
function readList(k){
  const values=loadData(k,[]);
  return Array.isArray(values)?values:[];
}
const users=[...new Set(['Default',...readList('argano.users.v1').filter(n=>typeof n==='string'&&n.length<=32)])];
const scoped=kind=>'argano.'+kind+'.v1'+(athlete==='Default'?'':'.'+athlete);
function listProfiles(){options('saved',[...profiles.keys()])}
function switchUser(name){
  if(!users.includes(name)||session||s.state&&s.state!=='disarmed')return false;
  athlete=name;profiles.clear();plans.clear();plan=[];cursor=restUntil=0;
  for(const [label,p] of readList(scoped('profiles')).filter(Array.isArray)){
    const migrated={...defaults,split:0,...p};
    if(typeof label==='string'&&valid(migrated))profiles.set(label,migrated);
  }
  for(const [label,steps] of readList(scoped('plans')).filter(Array.isArray))if(validPlan(steps))plans.set(label,steps);
  journal=readList(scoped('journal')).filter(e=>e&&e.owner===athlete&&Array.isArray(e.rows)&&
    e.rows.every(r=>Array.isArray(r)&&r.length===6&&r.every(Number.isFinite)));
  saveData('argano.active.v1',athlete);
  $('coach').textContent=$('restClock').textContent=$('planNote').textContent='';
  $('notice').textContent='Saved on this browser. Loading does not start a set.';
  options('athlete',users);$('athlete').value=name;$('who').textContent='Workout · '+name;
  $('exercise').value=$('move').value=$('planName').value='';
  listProfiles();showPlan();progress();return true;
}
$('athlete').onchange=()=>{if(!switchUser($('athlete').value))$('athlete').value=athlete};
$('addUser').onclick=()=>{
  const name=$('newName').value.trim();
  if(!name||name.length>32||users.includes(name)||session||s.state!=='disarmed')return;
  if(saveData('argano.users.v1',[...users,name])){users.push(name);switchUser(name);$('newName').value=''}
};
function storeProfile(remove){
  const name=remove?$('saved').value:$('exercise').value.trim(),p=settings();
  if(!name||(!remove&&!valid(p))){$('notice').textContent='Check the name and all settings.';return}
  const next=new Map(profiles);
  if(remove)next.delete(name);else next.set(name,p);
  if(!saveData(scoped('profiles'),[...next]))return;
  profiles.clear();next.forEach((value,k)=>profiles.set(k,value));listProfiles();
  if(!remove)$('saved').value=name;
  $('notice').textContent=remove?'Profile deleted.':'Profile saved on this browser.';
}
$('save').onclick=()=>storeProfile(false);$('remove').onclick=()=>storeProfile(true);
$('load').onclick=()=>{
  const name=$('saved').value;
  $('notice').textContent=apply(profiles.get(name),name)?'Loaded. Review settings before starting.':'Choose an allowed profile while idle.';
};
function validPlan(items){
  return Array.isArray(items)&&items.length>0&&items.length<=50&&items.every(x=>x&&
    typeof x.name==='string'&&x.name.trim()&&x.name.length<=40&&between(x.sets,1,20)&&valid(x.p));
}
function currentStep(){
  let index=cursor;
  for(const item of plan){if(index<item.sets)return {...item,n:index+1};index-=item.sets}
}
function showPlan(){
  options('plans',[...plans.keys()]);$('steps').replaceChildren();
  plan.forEach(({name,sets,p},i)=>{
    const line=document.createElement('li'),remove=document.createElement('button');
    line.textContent=name+' · '+sets+' × '+(p.reps||'open')+' · '+p.mode+' · '+p.kg+' kg · '+p.rest+' s rest';
    remove.textContent='Remove';remove.onclick=()=>{plan.splice(i,1);cursor=0;showPlan()};
    line.append(remove);$('steps').append(line);
  });
  const item=currentStep();
  $('next').textContent=item?item.name+' · set '+item.n+' of '+item.sets:plan.length?'Workout complete':'Add exercises using the settings above.';
  $('prepare').disabled=$('advance').disabled=!item;
}
$('append').onclick=()=>{
  const item={name:$('move').value.trim(),sets:Number($('sets').value),p:settings()};
  if(!validPlan([...plan,item])){$('planNote').textContent='Check exercise name, sets and settings. Maximum 50 exercises.';return}
  plan.push(item);showPlan();
};
$('prepare').onclick=()=>{
  const item=currentStep();
  $('planNote').textContent=item&&apply(item.p,item.name)?'Review the settings and press Start when ready.':'Check the weight limit and wait for idle.';
};
$('advance').onclick=()=>{if(currentStep()&&s.state==='disarmed'){cursor++;showPlan()}};
$('restart').onclick=()=>{cursor=0;showPlan()};
$('savePlan').onclick=()=>{
  const name=$('planName').value.trim();
  if(!name||!validPlan(plan)){$('planNote').textContent='Name the workout and add an exercise.';return}
  const copy=new Map(plans);copy.set(name,plan.slice());
  if(saveData(scoped('plans'),[...copy])){plans.set(name,plan.slice());showPlan();$('plans').value=name;$('planNote').textContent='Workout saved.'}
};
$('openPlan').onclick=()=>{
  const name=$('plans').value;if(!plans.has(name))return;
  plan=plans.get(name).slice();cursor=0;$('planName').value=name;showPlan();
};
function exportPlan(){return JSON.stringify({version:1,name:$('planName').value,exercises:plan},null,2)}
function importPlan(text){
  try{
    if(text.length>100000)return false;
    const value=JSON.parse(text);
    if(value.version!==1||typeof value.name!=='string'||value.name.length>40||!validPlan(value.exercises))return false;
    plan=value.exercises;cursor=0;$('planName').value=value.name;showPlan();return true;
  }catch(e){return false}
}
$('share').onclick=()=>{
  if(!validPlan(plan)){$('planNote').textContent='Add exercises before exporting.';return}
  const a=document.createElement('a');a.download='argano-workout.json';
  a.href=URL.createObjectURL(new Blob([exportPlan()],{type:'application/json'}));a.click();
  setTimeout(()=>URL.revokeObjectURL(a.href),1000);
};
$('importPlan').onclick=()=>$('planFile').click();
$('planFile').onchange=async()=>{
  const file=$('planFile').files[0];if(!file)return;
  try{$('planNote').textContent=file.size<=100000&&importPlan(await file.text())?'Imported for review. Save to keep it.':'Invalid workout file.'}
  catch(e){$('planNote').textContent='Could not read the file.'}
  $('planFile').value='';
};
function progress(){
  const group=x=>x.name+' · '+x.mode;
  options('filter',[...new Set(journal.map(group))]);
  const logs=journal.filter(x=>group(x)===$('filter').value);
  const speeds=logs.map(x=>Math.max(0,...x.rows.map(r=>r[2]))),peak=Math.max(0,...speeds);
  const watts=Math.max(0,...logs.map(x=>Math.max(0,...x.rows.map(r=>r[3]))));
  const delta=speeds.length>1?speeds.at(-1)-speeds.at(-2):0;
  $('best').textContent=logs.length?'Best '+peak.toFixed(2)+' m/s · '+Math.round(watts)+' W'+
    (speeds.length>1?' · Last change '+(delta>=0?'+':'')+delta.toFixed(2)+' m/s':''):'No recorded sets on this browser yet.';
  $('trend').style.display=speeds.length?'':'none';
  $('series').setAttribute('points',speeds.length===1?'5,45 295,45':speeds.map((v,i)=>[5+290*i/Math.max(1,speeds.length-1),85-80*v/Math.max(.01,peak)].join(',')).join(' '));
  $('past').replaceChildren();
  for(const entry of logs.reverse()){
    const details=document.createElement('details'),label=document.createElement('summary');
    label.textContent=new Date(entry.time).toLocaleString()+' · '+entry.reps+' reps · '+entry.kg+' kg'+(entry.distance?' · '+entry.distance+' m · '+clockText(Math.floor(entry.elapsed/1000)):'');
    details.append(label);
    for(const [n,m,v,w,loss,kg] of entry.rows){
      const line=document.createElement('div');
      line.textContent='#'+n+' · '+kg+' kg · '+m+' m · '+v+' m/s · '+w+' W · '+loss+'% loss';details.append(line);
    }
    $('past').append(details);
  }
}
$('filter').onchange=progress;
function velocityCue(row,p){
  const speed=row[2],loss=row[4],alert=p.loss>0&&loss>=p.loss;
  const zone=speed<p.slow?'Below zone':speed>p.fast?'Above zone':'In zone';
  $('coach').className=alert?'warn':'';
  $('coach').textContent='Rep '+row[0]+' · '+speed.toFixed(2)+' m/s · '+zone+(alert?' · Speed loss '+loss+'%':'');
}
function clockText(seconds){return Math.floor(seconds/60)+':'+String(seconds%60).padStart(2,'0')}
function watchSet(now){
  const sport=s.mode===11||s.mode===12;
  $('sport').textContent=sport?(s.mode===11?'Ski':'Sled')+' · '+s.distance+' m'+(s.goal?' / '+s.goal+' m':'')+
    ' · '+clockText(Math.floor(s.elapsed/1000))+(s.secondsGoal?' / '+clockText(s.secondsGoal):'')+
    (s.mode===11?' · '+s.spm+' spm · '+s.watts+' W peak':'')+
    (s.goal&&s.distance>=s.goal?' · Goal reached':'')+(s.secondsGoal&&s.elapsed>=1000*s.secondsGoal?' · Interval complete':''):'';
  if(session&&session.id!==s.setId){saveSession(session);session=null}
  if(on()&&!session){
    const p=settings();
    session={id:s.setId,name:$('move').value.trim()||$('exercise').value.trim()||modes[s.mode],mode:modes[s.mode],
      time:now-(s.elapsed||0),kg:s.target,reps:0,rows:[],p,owner:athlete};
    restUntil=0;$('coach').textContent='';repKey='';
  }
  if(session&&session.id===s.setId){
    session.reps=s.reps;session.distance=s.distance;session.elapsed=s.elapsed;
    if(s.reps&&!s.row)repsLoad();
  }
  if(session&&!on()&&s.state!=='easing'&&s.state!=='arming'){
    if(s.state==='disarmed'&&between(session.p.rest,1,3600))restUntil=now+1000*session.p.rest;
    saveSession(session);session=null;progress();
  }
  const left=Math.ceil((restUntil-now)/1000);
  $('restClock').textContent=left>0?'Set rest '+clockText(left):'';
}
function saveSession(entry){
  if(entry.owner!==athlete)return;
  // After a page reload in mid-set, carry on with the same entry instead of logging the set twice.
  const same=journal.findIndex(x=>x!==entry&&x.id===entry.id&&x.mode===entry.mode&&Math.abs(x.time-entry.time)<5000);
  if(same>=0){
    const old=journal[same],first=entry.rows.length?entry.rows[0][0]:Infinity;
    entry.rows=[...old.rows.filter(r=>r[0]<first),...entry.rows];entry.name=old.name;journal[same]=entry;
  }else if(!journal.includes(entry))journal.push(entry);
  journal=journal.slice(-100);
  if(!saveData(scoped('journal'),journal))return;
  if($('progress').open)progress();
}
// Replay only. This calculation has no command path to the motor.
function assistedKg(base,loss){
  return base*(1-Math.min(.25,Math.max(0,(loss-15)/100)));
}
// The projected load is display-only, even while a real set is running.
let projection;
function simulatePull(sample,now){
  if(!sample||sample.mode!==0||sample.state!=='running'||sample.letGo||sample.gate||sample.eased||sample.problem){
    projection=null;return '';
  }
  const {setId,reps,target,m,mps}=sample;
  if(!projection||projection.id!==setId||projection.rep!==reps||projection.target!==target||
      now-projection.time>600||now<projection.time||mps<-.05)
    projection={id:setId,rep:reps,target,low:m,time:now,slow:0,help:0};
  const p=projection,dt=(now-p.time)/1000;p.time=now;p.low=Math.min(p.low,m);
  if(reps>0&&m-p.low>=.1&&mps>=0&&mps<.1){
    const previous=p.slow;p.slow+=dt;
    p.help=Math.min(.25,p.help+.1*Math.max(0,p.slow-Math.max(.4,previous)));
  }else p.slow=0;
  return 'Simulated pull '+(target*(1-p.help)).toFixed(1)+' kg';
}
function livePreview(){
  $('liveAssist').textContent=simulatePull($('analysis').open&&$('assist').checked?s:null,Date.now());
}
let repKey='',busy=false,rows=[];
function renderReps(){
  const sim=$('assist').checked&&s.mode===0;
  $('virtual').textContent=!$('assist').checked?'':sim?'Simulation only. A stalled pull gets gradual relief. Next kg projects a fresh rep from speed loss above 15%. Both cap relief at 25% and leave actual load unchanged.':'Choose Constant for simulated assistance.';
  $('simHead').hidden=!sim;$('results').replaceChildren();
  for(const [rep,m,v,w,loss,base] of rows){
    const tr=document.createElement('tr'),values=[rep,m.toFixed(2)+' m',v.toFixed(2),Math.round(w),Math.round(loss)+'%'];
    if(sim)values.push(assistedKg(base,loss).toFixed(1));
    for(const value of values){const td=document.createElement('td');td.textContent=value;tr.append(td)}
    $('results').append(tr);
  }
}
$('assist').onchange=()=>{renderReps();livePreview()};
async function repsLoad(){
  const entry=session,id=s.setId,k=id+'-'+s.reps;
  if(repKey && !repKey.startsWith(id+'-')){rows=[];repKey='';renderReps()}
  if(!s.reps||s.row){rows=[];repKey='';renderReps();return}
  if(busy||repKey===k)return;
  busy=true;
  try{
    const reply=await fetch('/reps',{headers:H,signal:AbortSignal.timeout(1500)}),data=await reply.json();
    if(data.setId===s.setId&&s.setId===id){
      rows=data.reps;renderReps();repKey=k;
      if(entry&&entry.id===id&&entry.owner===athlete&&rows.length){
        const last=entry.rows.length?entry.rows[entry.rows.length-1][0]:0;
        entry.rows.push(...rows.filter(row=>row[0]>last));
        entry.reps=rows[rows.length-1][0];
        velocityCue(rows[rows.length-1],entry.p);saveSession(entry);
      }
    }
  }catch(e){$('virtual').textContent='Rep details unavailable.'}finally{busy=false}
}
$('analysis').ontoggle=()=>{if($('analysis').open)repsLoad()};
function draw(){const c=$('plot'),g=c.getContext('2d'),top=Math.max(1,...pts);g.clearRect(0,0,c.width,c.height);g.strokeStyle=getComputedStyle(document.body).color;g.lineWidth=4;g.beginPath();pts.forEach((p,i)=>g.lineTo(i/99*c.width,c.height-6-p/top*(c.height-12)));g.stroke()}
async function poll(){try{const r=await fetch('/status',{headers:H,signal:AbortSignal.timeout(1500)});s=await r.json();lost=0;if(on()&&!s.row&&Date.now()-mine>1500)want=s.target;
if(want>s.max&&s.max)want=s.max;show();$('state').textContent=s.letGo?'Handle released, reeling in':s.gate?'Pull the rope out to pick up the new weight':s.learn?'First rep: measuring your range':s.state[0].toUpperCase()+s.state.slice(1);
$('commanded').textContent=on()&&!s.row?'Commanded '+s.kg+' kg · '+(s.mode===8?'damper maximum':s.mode===7?'custom base':'base weight')+' shown above':'';
const rest=s.cooldownS;
$('cooldown').textContent=rest&&!s.problem?'Heavy sets need about '+Math.floor(rest/60)+':'+String(rest%60).padStart(2,'0')+' at rest. Lighter sets are available.':'';
$('msg').textContent=say(s.problem||s.refused)||(s.eased&&on()?'Motor close to its limit: thermal limit active.':'');$('start').disabled=s.state!='disarmed'||!s.zero;$('zero').disabled=s.state!='disarmed';$('reset').disabled=s.state!='fault';
$('r').textContent=s.reps;$('m').textContent=s.zero?s.m.toFixed(2)+' / '+s.travelLimit.toFixed(2)+' m':'-';$('v').textContent=s.mps.toFixed(2)+' m/s';$('w').textContent=s.row?s.watts+' W, '+s.spm+'/min':'-';$('l').textContent=s.load+' %';$('t').textContent=(s.motorTempFitted?s.motorC:'—')+' / '+s.driveC+' °C';$('b').textContent=s.volts+' V';$('c').textContent=s.counts;$('e').textContent=s.busErrors;$('heat').textContent=Math.round(100*s.heat)+'%';
watchSet(Date.now());livePreview();if($('analysis').open)repsLoad();
pts.push(Math.max(0,s.m));if(pts.length>100)pts.shift();draw()}catch(e){if(++lost>2){$('liveAssist').textContent=simulatePull(null,0);repKey='';$('cooldown').textContent='';$('state').textContent='No connection';$('msg').textContent='The set carries on until the rope is home. To stop now, press the red button on the machine.'}}setTimeout(poll,200)}
switchUser(loadData('argano.active.v1','Default'))||switchUser('Default');poll()</script></html>)HTML";
