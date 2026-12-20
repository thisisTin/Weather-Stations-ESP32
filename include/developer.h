#pragma once
static const char developerPage[] = R"DEV(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Developer · VUTC</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#eef3f2;color:#15383d;font:15px/1.5 system-ui,sans-serif;font-variant-numeric:tabular-nums}
main{width:min(850px,92%);margin:5vh auto}header,.bar{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap}
a{color:#17625e}article{padding:24px;background:white;border:1px solid #dce5e4;border-radius:18px;margin:18px 0}
h1,h2,p{margin:0}h1{font-size:23px;letter-spacing:-.5px}h2{font-size:17px}small,.muted{color:#506b70;font-size:13px}
form{max-width:390px;margin:18px auto}form label{display:block;font-weight:600}
input,button{font:inherit;padding:10px 14px;border:1px solid #b4ccca;border-radius:9px}
input,form button{width:100%;margin-top:9px}button{cursor:pointer;background:#124d4d;color:white}button:disabled{opacity:.55}
#msg{color:#983c13;margin-top:10px}.channel{margin-top:16px;padding-top:16px;border-top:1px solid #e1eae8}
pre{font:13px/1.75 ui-monospace,monospace;overflow-wrap:anywhere;white-space:pre-wrap;background:#edf4f3;color:#193f43;padding:12px;border-radius:9px;margin-bottom:5px}
#network{margin-top:20px}.ok{color:#147259}.warn{color:#984818}#live{font-size:13px} [hidden]{display:none!important}
@media(max-width:540px){article{padding:15px}pre{font-size:12px}h1{font-size:20px}}
</style></head>
<body><main><header><h1>VUTC · Developer</h1><a id="back" href="http://weatherstation.local/">Back to dashboard</a></header>
<article>
<form id="login" method="post" action="/login">
<label for="password">Developer password</label><input id="password" type="password" required maxlength="64" autocomplete="current-password">
<button id="unlock">Unlock diagnostics</button><p id="msg" role="alert"></p>
</form>
<div id="panel" hidden>
<div class="bar"><h2>RS485 connections &amp; Modbus RTU diagnostics</h2><button id="lock">Lock</button></div>
<div class="bar"><small id="bus"></small><span id="live" role="status"></span></div>
<div id="channels"></div>
<div id="network"><h2>Connection history</h2><pre id="events"></pre><small>Counts since startup. Sessions expire after 15 minutes.</small></div>
</div></article></main>
<script>
const el=id=>document.getElementById(id);
el('back').href='http://'+location.hostname+'/';
const states={ok:'Receiving data',timeout:'No response',frame:'Invalid frame',crc:'CRC error',exception:'Modbus exception',waiting:'Waiting'};
let token='',timer,expiry;
function clearPage(message=''){
 clearTimeout(timer);clearTimeout(expiry);token='';
 el('bus').textContent='';el('live').textContent='';el('events').textContent='';el('channels').replaceChildren();
 el('panel').hidden=true;el('login').hidden=false;el('msg').textContent=message;
}
function lock(){
 if(token)fetch('/logout',{method:'POST',headers:{Authorization:'Bearer '+token},keepalive:true}).catch(()=>{});
 clearPage();
}
el('lock').onclick=lock;
window.addEventListener('pagehide',lock);
function render(d){
 el('bus').textContent=d.bus;
 const rows=d.ports.map((p,i)=>{
  const row=document.createElement('div');row.className='channel';
  row.innerHTML='<div class="bar"><b></b><strong></strong></div><small></small><pre></pre>';
  row.querySelector('b').textContent='UART'+(i+1)+' · '+(i?'Wind direction':'Wind speed');
  const status=row.querySelector('strong');status.textContent=states[p.status]||'Unknown';
  status.className=p.status==='ok'?'ok':'warn';
  row.querySelector('small').textContent=p.pins;
  row.querySelector('pre').textContent=[
    'TX   '+d.tx,'RX   '+(p.rx||'—'),
    'Valid '+p.ok+'   Timeouts '+p.timeouts+'   CRC errors '+p.crc+'   Other '+p.invalid,
    'Raw value '+(p.value??'—')+'   Last valid response '+(p.age==null?'never':(p.age/1000).toFixed(1)+' s ago')
  ].join('\n');return row;
 });
 el('channels').replaceChildren(...rows);
 el('events').textContent=['Wi-Fi disconnects '+d.wifiDrops+'   Last reason code '+(d.reason||'—'),
 'MQTT disconnects '+d.mqttDrops+'   MQTT '+(d.mqtt?'connected':'disconnected'),
 'Uptime '+d.uptime+' s   Wi-Fi '+d.rssi+' dBm'].join('\n');
 el('live').textContent='Updated '+new Date().toLocaleTimeString('en-GB');
}
async function poll(){
 const session=token;
 try{
  const r=await fetch('/api/dev',{cache:'no-store',headers:{Authorization:'Bearer '+session},signal:AbortSignal.timeout(5500)});
  if(token!==session)return;
  if(r.status===401){clearPage('Session expired. Sign in again.');return}
  if(!r.ok)throw Error();
  const data=await r.json();
  if(token===session)render(data);
 }catch{
  if(token===session){el('live').textContent='Connection interrupted · retrying';el('channels').replaceChildren();el('events').textContent='—'}
 }
 if(token===session&&token)timer=setTimeout(poll,1500);
}
el('login').onsubmit=async event=>{
 event.preventDefault();el('msg').textContent='Checking…';el('unlock').disabled=true;
 const password=el('password').value;el('password').value='';
 try{
  const r=await fetch('/login',{method:'POST',body:password,cache:'no-store'});
  if(!r.ok){clearPage(r.status===429?'Too many attempts. Wait one minute.':'Incorrect password.');return}
  token=await r.text();el('login').hidden=true;el('panel').hidden=false;
  expiry=setTimeout(lock,900000);poll();
 }catch{clearPage('Station unavailable. Try again.')}
 finally{el('unlock').disabled=false}
};
</script></body></html>)DEV";
