#pragma once
static const char dashboard[] PROGMEM = R"WIND(<!doctype html>
<html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#103f43"><title>Trạm gió • VUTC</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#eef3f2;color:#15383d;font:15px/1.48 system-ui,-apple-system,sans-serif;font-variant-numeric:tabular-nums}
main{width:min(960px,92%);margin:28px auto}header,.row{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}
header{margin-bottom:22px}.brand svg{flex-shrink:0}.brand{display:flex;align-items:center;gap:13px}h1,h2,p{margin:0}
h1{font-size:25px;letter-spacing:-.7px}.dim,small{color:#4d696e;font-size:13px}h2{font-size:16px;font-weight:600}
#online{padding:6px 12px;border:1px solid #cfdbd9;border-radius:30px;font-size:13px;background:#fff}#online:before{content:"";display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:7px;background:#df8825}#online.on:before{background:#159776}
.grid{display:grid;grid-template-columns:1.35fr 1fr;gap:16px}
section{background:white;border-radius:22px;padding:24px;border:1px solid #dce5e4}
.dark{background:linear-gradient(145deg,#154c50,#0b343b);color:white;border:0;}
.dark small,.dark .sub{color:#b1d4d1}.reading{font-size:clamp(44px,6vw,66px);letter-spacing:-2px;font-weight:650;line-height:1.2}
#bearing{display:flex;align-items:baseline;justify-content:center;gap:12px;margin-bottom:8px}
#name{font-size:18px;color:#a0ecd4}.unit{font-size:21px;letter-spacing:0;font-weight:500}
#dial{display:block;width:min(100%,303px);margin:6px auto 0}
.sub{text-align:center;font-size:14px}.speed{display:flex;flex-direction:column;justify-content:space-between;gap:16px;position:relative;overflow:hidden}
.speed svg{color:#88c8bd}.speed .reading{color:#11665f}
.dev{color:#215653;display:inline-flex;align-items:center;gap:7px;padding:7px 10px;border:1px solid #bbd2ce;border-radius:9px;text-decoration:none;font-weight:600}
.dev:hover{background:#dcebe8}
.speed .reading{font-size:clamp(52px,7vw,78px)}
.speed .value{margin:auto 0}
#force{background:#e9f6f1;border-radius:12px;padding:10px 12px;color:#10534d;gap:4px 12px}
#force b{font-size:16px}#force small{font-size:12px}
footer{font-size:12px;color:#506b70;margin:17px 3px}
@media(max-width:690px){main{margin:15px auto}.grid{grid-template-columns:1fr;gap:12px}section{padding:16px}#dial{max-width:224px}h1{font-size:21px}.brand{gap:9px}#online{padding:4px 9px}}
</style></head>
<body><main>
<header><div class="brand"><svg width="46" height="46" viewBox="0 0 46 46" aria-hidden="true"><rect width="46" height="46" rx="14" fill="#11494a"/><path d="M10 19h13a5 5 0 1 0-5-5M8 24h24a4 4 0 1 0-4-4M13 29h10a4 4 0 1 1-4 4" stroke="#96ebce" fill="none" stroke-width="2.4" stroke-linecap="round"/></svg>
<div><h1>Trạm gió VUTC</h1><p class="dim">Sân thực hành điều khiển phương tiện bay không người lái VUTC</p></div></div>
<div id="online" role="status">Đang kết nối</div></header>
<div class="grid">
<section class="dark"><div class="row"><h2>Hướng gió</h2><small id="dirPort">RK110-02 · Nhóm 2</small></div>
<svg id="dial" viewBox="-150 -150 300 300" aria-label="La bàn hướng gió" role="img">
<circle r="141" fill="none" stroke="#397173"/><circle r="97" fill="#103e45" stroke="#3d7576"/>
<g id="ticks"></g>
<g fill="#b6d8d6" text-anchor="middle" font-size="12" font-weight="600"><text y="-105" fill="#ffb467">B</text><text x="109" y="4">Đ</text><text y="113">N</text><text x="-109" y="4">T</text><text x="78" y="-74">ĐB</text><text x="78" y="82">ĐN</text><text x="-78" y="82">TN</text><text x="-78" y="-74">TB</text></g>
<path d="M-92 0H92 M0 -92V92" stroke="#31666a" stroke-dasharray="3 5"/>
<g id="arrow" visibility="hidden"><path d="M0 -89 L15 0 L-15 0Z" fill="#ffb467"/><path d="M0 79 L15 0 L-15 0Z" fill="#579494"/></g>
<circle r="9" fill="#103e45" stroke="#a0ecd4" stroke-width="4"/></svg>
<div id="bearing"><span class="reading" id="deg">—</span><span id="name"></span></div><p class="sub" id="dirNote">Đang chờ cảm biến</p></section>
<section class="speed"><div class="row"><h2>Tốc độ gió</h2><small id="speedPort">RK100-02 · Nhóm 1</small></div>
<div class="value"><div class="row"><div class="reading"><span id="ms">—</span> <span class="unit">m/s</span></div>
<svg width="69" height="50" viewBox="0 0 75 50" style="height:50px" aria-hidden="true"><path d="M8 16h28a7 7 0 1 0-7-7M2 25h59a8 8 0 1 0-8-8M15 34h28a7 7 0 1 1-7 7" stroke="currentColor" stroke-width="3" stroke-linecap="round" fill="none"/></svg></div>
<p id="speedNote" class="dim">Chưa có dữ liệu</p></div>
<div class="row" id="force"><b id="level">Cấp gió —</b><small>Beaufort · ước tính tức thời</small></div></section>
</div>
<footer class="row"><span id="net">weatherstation.local</span><span id="updated">Cập nhật mỗi giây</span>
<a class="dev" href="/dev" lang="en"><svg width="14" height="16" viewBox="0 0 14 16" fill="none" stroke="currentColor" stroke-width="1.5" aria-hidden="true"><rect x="1" y="7" width="12" height="8" rx="2"/><path d="M4 7V4a3 3 0 0 1 6 0v3M7 10v2"/></svg>Developer</a></footer>
</main><script>
const el=id=>document.getElementById(id), set=(id,s)=>el(id).textContent=s;
for(let i=0;i<72;i++){
 const tick=document.createElementNS('http://www.w3.org/2000/svg','line');
 for(const [k,v] of Object.entries({y1:-134,y2:i%9?-129:-121,stroke:i%9?'#659597':'#cbefeb','stroke-width':i%9?1:2,transform:'rotate('+i*5+')'})) tick.setAttribute(k,v);
 el('ticks').appendChild(tick);
}
const names=['Bắc','Bắc Đông Bắc','Đông Bắc','Đông Đông Bắc','Đông','Đông Đông Nam','Đông Nam','Nam Đông Nam','Nam','Nam Tây Nam','Tây Nam','Tây Tây Nam','Tây','Tây Tây Bắc','Tây Bắc','Bắc Tây Bắc'];
// Lower limits for Beaufort 1–12, in RK100-02 register units (0.1 m/s).
const lowerLimits=[3,16,34,55,80,108,139,172,208,245,285,327];
function beaufort(raw){
 return lowerLimits.filter(limit=>raw>=limit).length;
}
function render(d){
 const ports=d?d.ports:[{},{}];
 const s=ports[0].value, a=ports[1].value;
 const angle=Number.isInteger(a)&&a>=0&&a<=360;
 const speed=Number.isInteger(s)&&s>=0&&s<=450;
 set('online',d?'Web trực tuyến':'Mất kết nối');el('online').className=d?'on':'';
 set('deg',angle?a+'°':'—');set('name',angle?names[Math.round(a/22.5)%16]:'');
 el('arrow').setAttribute('visibility',angle?'visible':'hidden');
 if(angle) el('arrow').setAttribute('transform','rotate('+a+')');
 set('dirNote',!d?'Không liên lạc được với ESP32':angle?'Gió thổi từ '+names[Math.round(a/22.5)%16].toLowerCase():a!=null?'Ngoài dải 0–360°':'Chưa nhận được góc hợp lệ');
 set('ms',speed?(s/10).toFixed(1):'—');
 set('speedNote',speed?(s*0.36).toFixed(1)+' km/h':s!=null?'Ngoài dải 0–45 m/s':'Chưa có dữ liệu');
 set('level',speed?'Cấp '+beaufort(s):'Cấp gió —');
 set('net',d?d.ip+' · MQTT '+(d.mqtt?'đã kết nối':'đang chờ')+' · Wi-Fi '+d.rssi+' dBm · '+Math.floor(d.uptime/60)+' phút':'weatherstation.local');
 set('updated',d?'Cập nhật '+new Date().toLocaleTimeString('vi-VN'):'Đang thử lại…');
}
// Retry once on a transient HTTP error. Never display a previous sample as live.
let missed=0;
function onMiss(){
 render(null);
 if(++missed===1){
  set('online','Đang thử lại');
  set('dirNote','Đang chờ dữ liệu mới');
 }
}
async function poll(){
 const c=new AbortController(), t=setTimeout(()=>c.abort(),3000);
 try{
  const r=await fetch('/api/wind',{cache:'no-store',signal:c.signal});
  if(!r.ok)throw Error();
  render(await r.json());
  missed=0;
 }catch(e){onMiss()}
 finally{clearTimeout(t);setTimeout(poll,missed===1?250:1000)}
}
poll();
</script></body></html>)WIND";
