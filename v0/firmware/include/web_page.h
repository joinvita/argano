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
</style><div id="state">Connecting</div><div id="kg">0 <small>kg</small></div><div id="commanded"></div><div id="msg" role="alert"></div><div id="cooldown"></div>
<div class="row"><button data-d="-5">-5</button><button data-d="-1">-1</button><button data-d="1">+1</button><button data-d="5">+5</button></div>
<div class="row"><label>Resistance<select id="mode"><option value="standard">Constant<option value="eccentric">Heavier on the way back<option value="chain">Chain<option value="band">Band<option value="reverse-chain">Reverse chain<option value="custom">Custom curve<option value="damper">Damper<option value="row">Rowing</select></label>
<label id="lp" hidden><span id="pn"></span><input id="percent" type="number" min="0" max="100" value="25"></label><label id="lr">Reps (0 = open)<input id="reps" type="number" min="0" max="100" value="0"></label>
<label id="lg" hidden>Gear 1-10<input id="gear" type="number" min="1" max="10" value="5"></label><label id="ld" hidden>Drag 1-10<input id="drag" type="number" min="1" max="10" value="3"></label></div>
<div id="curve" hidden>Load as % of base weight (20–200). First rep measures range at base weight.
<svg id="preview" viewBox="0 0 400 100" preserveAspectRatio="none" aria-label="Resistance across the rep"><polyline id="shape" fill="none" stroke="var(--go)" stroke-width="4"/></svg>
<div class="row"><label>0%<input id="p0" type="number" min="20" max="200" value="100"></label><label>25%<input id="p1" type="number" min="20" max="200" value="110"></label><label>50%<input id="p2" type="number" min="20" max="200" value="120"></label><label>75%<input id="p3" type="number" min="20" max="200" value="130"></label><label>100%<input id="p4" type="number" min="20" max="200" value="140"></label></div></div>
<div id="damping" hidden>10% return tension. Pull faster for more resistance, up to the selected weight at 1 m/s.</div>
<details id="profiles"><summary>Exercise profiles</summary>
<label>Name<input id="exercise" maxlength="40" placeholder="Standing cable row"></label>
<select id="saved" aria-label="Saved profiles"></select><div class="row"><button id="save">Save</button><button id="load">Load</button><button id="remove">Delete</button></div>
<small id="notice" role="status">Saved on this browser. Loading does not start a set.</small></details>
<div class="row"><button id="zero">Find zero</button><button id="reset">Clear fault</button><button id="start" class="go">Start</button></div>
<details id="analysis"><summary>Rep analysis and assistance simulator</summary>
<p>Last 32 reps of this set. Peak outward speed, estimated peak power and speed loss from your fastest rep.</p>
<label><input id="assist" type="checkbox" style="display:inline;width:auto;min-height:auto"> Simulate assistance for constant weight</label>
<p id="virtual"></p><strong id="liveAssist"></strong><table id="stats"><thead><tr><th>Rep</th><th>Range</th><th>m/s</th><th>W</th><th>Loss</th><th id="simHead" hidden>Next kg</th></tr></thead><tbody id="results"></tbody></table></details>
<canvas id="plot" width="976" height="240" aria-label="Rope position, last 20 seconds"></canvas>
<dl><div><dt>Reps</dt><dd id="r">0</dd></div><div><dt>Rope out</dt><dd id="m">-</dd></div><div><dt>Speed</dt><dd id="v">-</dd></div>
<div><dt>Rowing</dt><dd id="w">-</dd></div><div><dt>Motor load</dt><dd id="l">-</dd></div><div><dt>Motor / drive</dt><dd id="t">-</dd></div><div><dt>DC bus</dt><dd id="b">-</dd></div><div><dt>Counts</dt><dd id="c">-</dd></div><div><dt>Bus errors</dt><dd id="e">-</dd></div><div><dt>Overload used (est.)</dt><dd id="heat">-</dd></div></dl>
<details id="history"><summary>Sets and faults</summary>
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
$('mode').onchange=()=>{const v=$('mode').value,r=v=='row';$('lr').hidden=r;$('lp').hidden=r||v=='standard'||v=='custom'||v=='damper';$('curve').hidden=v!='custom';$('damping').hidden=v!='damper';$('pn').textContent=v=='eccentric'?'Extra on return %':v=='reverse-chain'?'Less at the top %':'Extra at the top %';$('lg').hidden=$('ld').hidden=!r};
$('zero').onclick=()=>send({op:'zero'});$('reset').onclick=()=>send({op:'reset'});$('stop').onclick=()=>send({op:'stop'});
const points=['p0','p1','p2','p3','p4'],fields=['mode','percent','reps','gear','drag',...points];
function preview(){
  $('shape').setAttribute('points',points.map((id,i)=>i*100+','+(100-Number($(id).value)/2)).join(' '));
}
points.forEach(id=>$(id).oninput=preview);preview();
function settings(){
  const p={kg:want};
  for(const id of fields)p[id]=id==='mode'?$(id).value:Number($(id).value);
  return p;
}
function valid(p){
  const between=(v,a,b)=>Number.isInteger(v)&&v>=a&&v<=b;
  return p && ['standard','eccentric','chain','band','reverse-chain','row','custom','damper'].includes(p.mode)
    &&Number.isFinite(p.kg)&&p.kg>=0&&p.kg<=100&&between(p.percent,0,100)&&between(p.reps,0,100)
    &&between(p.gear,1,10)&&between(p.drag,1,10)&&points.every(id=>between(p[id],20,200));
}
$('start').onclick=()=>{
  const p=settings();
  if(p.mode!=='custom')for(const id of points)p[id]=100;
  if(!['chain','band','reverse-chain','eccentric'].includes(p.mode))p.percent=0;
  if(p.mode==='row')p.reps=0;else{p.gear=5;p.drag=3}
  if(!valid(p)){ $('notice').textContent='Check settings and curve percentages.';$('profiles').open=true;return }
  mine=Date.now();send({op:'start',...p});
};
const key='argano.profiles.v1',profiles=new Map();
function listProfiles(){
  $('saved').replaceChildren();
  for(const name of profiles.keys()){
    const item=document.createElement('option');item.value=item.textContent=name;$('saved').append(item);
  }
}
try{
  for(const [name,p] of JSON.parse(localStorage.getItem(key)||'[]'))
    if(typeof name==='string'&&name.length<=40&&valid(p))profiles.set(name,p);
  listProfiles();
}catch(e){$('notice').textContent='Browser storage unavailable or invalid.'}
function storeProfile(remove){
  const name=remove?$('saved').value:$('exercise').value.trim(),p=settings();
  if(!name||(!remove&&!valid(p))){$('notice').textContent='Check the name and all settings.';return}
  const next=new Map(profiles);
  if(remove)next.delete(name);else next.set(name,p);
  try{localStorage.setItem(key,JSON.stringify([...next]))}
  catch(e){$('notice').textContent='Could not save in this browser.';return}
  profiles.clear();next.forEach((value,k)=>profiles.set(k,value));listProfiles();
  if(!remove)$('saved').value=name;
  $('notice').textContent=remove?'Profile deleted.':'Profile saved on this browser.';
}
$('save').onclick=()=>storeProfile(false);$('remove').onclick=()=>storeProfile(true);
$('load').onclick=()=>{
  const name=$('saved').value,p=profiles.get(name);
  if(!p||s.state!=='disarmed'||p.kg>s.max){$('notice').textContent='Choose a profile within the current limit while idle.';return}
  for(const id of fields)$(id).value=p[id];
  want=p.kg;$('exercise').value=name;$('mode').onchange();preview();show();
  $('notice').textContent='Loaded. Review settings before starting.';
};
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
  const id=s.setId,k=id+'-'+s.reps;
  if(repKey && !repKey.startsWith(id+'-')){rows=[];repKey='';renderReps()}
  if(!s.reps||s.row){rows=[];repKey='';renderReps();return}
  if(busy||repKey===k)return;
  busy=true;
  try{
    const reply=await fetch('/reps',{headers:H,signal:AbortSignal.timeout(1500)}),data=await reply.json();
    if(data.setId===s.setId&&s.setId===id){rows=data.reps;renderReps();repKey=k}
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
livePreview();if($('analysis').open)repsLoad();
pts.push(Math.max(0,s.m));if(pts.length>100)pts.shift();draw()}catch(e){if(++lost>2){$('liveAssist').textContent=simulatePull(null,0);repKey='';$('cooldown').textContent='';$('state').textContent='No connection';$('msg').textContent='The set carries on until the rope is home. To stop now, press the red button on the machine.'}}setTimeout(poll,200)}
poll()</script></html>)HTML";
