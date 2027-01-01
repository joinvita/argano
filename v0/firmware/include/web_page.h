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
</style><div id="state">Connecting</div><div id="kg">0 <small>kg</small></div><div id="msg" role="alert"></div>
<div class="row"><button data-d="-5">-5</button><button data-d="-1">-1</button><button data-d="1">+1</button><button data-d="5">+5</button></div>
<div class="row"><label>Resistance<select id="mode"><option value="standard">Constant<option value="eccentric">Heavier on the way back<option value="chain">Chain<option value="band">Band<option value="reverse-chain">Reverse chain<option value="row">Rowing</select></label>
<label id="lp" hidden><span id="pn"></span><input id="percent" type="number" min="0" max="100" value="25"></label><label id="lr">Reps (0 = open)<input id="reps" type="number" min="0" max="100" value="0"></label>
<label id="lg" hidden>Gear 1-10<input id="gear" type="number" min="1" max="10" value="5"></label><label id="ld" hidden>Drag 1-10<input id="drag" type="number" min="1" max="10" value="3"></label></div>
<div class="row"><button id="zero">Find zero</button><button id="reset">Clear fault</button><button id="start" class="go">Start</button></div>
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
const on=()=>s.state=='running',show=()=>{$('kg').firstChild.nodeValue=(s.row?s.kg:want)+' '};
document.querySelectorAll('[data-d]').forEach(b=>b.onclick=()=>{mine=Date.now();want=Math.max(0,Math.min(s.max||5,want+ +b.dataset.d));show();if(on()&&!s.row)send({op:'weight',kg:want})});
$('mode').onchange=()=>{const v=$('mode').value,r=v=='row';$('lr').hidden=r;$('lp').hidden=r||v=='standard';$('pn').textContent=v=='eccentric'?'Extra on return %':v=='reverse-chain'?'Less at the top %':'Extra at the top %';$('lg').hidden=$('ld').hidden=!r};
$('zero').onclick=()=>send({op:'zero'});$('reset').onclick=()=>send({op:'reset'});$('stop').onclick=()=>send({op:'stop'});
$('start').onclick=()=>{mine=Date.now();send({op:'start',kg:want,mode:$('mode').value,percent:$('percent').value||0,reps:$('reps').value||0,gear:$('gear').value||0,drag:$('drag').value||0})};
function draw(){const c=$('plot'),g=c.getContext('2d'),top=Math.max(1,...pts);g.clearRect(0,0,c.width,c.height);g.strokeStyle=getComputedStyle(document.body).color;g.lineWidth=4;g.beginPath();pts.forEach((p,i)=>g.lineTo(i/99*c.width,c.height-6-p/top*(c.height-12)));g.stroke()}
async function poll(){try{const r=await fetch('/status',{headers:H,signal:AbortSignal.timeout(1500)});s=await r.json();lost=0;if(on()&&!s.row&&Date.now()-mine>1500)want=s.target;
if(want>s.max&&s.max)want=s.max;show();$('state').textContent=s.letGo?'Handle released, reeling in':s.gate?'Pull the rope out to pick up the new weight':s.learn?'First rep: measuring your range':s.state[0].toUpperCase()+s.state.slice(1);
$('msg').textContent=say(s.problem||s.refused)||(s.eased&&on()?'Motor close to its limit: thermal limit active.':'');$('start').disabled=s.state!='disarmed'||!s.zero;$('zero').disabled=s.state!='disarmed';$('reset').disabled=s.state!='fault';
$('r').textContent=s.reps;$('m').textContent=s.zero?s.m.toFixed(2)+' / '+s.travelLimit.toFixed(2)+' m':'-';$('v').textContent=s.mps.toFixed(2)+' m/s';$('w').textContent=s.row?s.watts+' W, '+s.spm+'/min':'-';$('l').textContent=s.load+' %';$('t').textContent=(s.motorTempFitted?s.motorC:'—')+' / '+s.driveC+' °C';$('b').textContent=s.volts+' V';$('c').textContent=s.counts;$('e').textContent=s.busErrors;$('heat').textContent=Math.round(100*s.heat)+'%';
pts.push(Math.max(0,s.m));if(pts.length>100)pts.shift();draw()}catch(e){if(++lost>2){$('state').textContent='No connection';$('msg').textContent='The set carries on until the rope is home. To stop now, press the red button on the machine.'}}setTimeout(poll,200)}
poll()</script></html>)HTML";
