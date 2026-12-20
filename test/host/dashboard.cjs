// Run from project root with node test/host/dashboard.cjs. No network or device required.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const html=fs.readFileSync('include/dashboard.h','utf8');
const elems={};
for(const [,id] of html.matchAll(/id="([^"]+)"/g)) elems[id]={setAttribute(k,v){this[k]=v},appendChild(c){(this.children??=[]).push(c);return c}};
assert.doesNotMatch(html,/localStorage|<select/);
assert.match(html,/Cảm biến tốc độ gió/);
assert.match(html,/Cảm biến đo hướng gió/);
assert.doesNotMatch(html,/RK100|RK110|La bàn|id="dial"/);
const env={document:{getElementById:k=>elems[k],createElement:()=>({}),createElementNS:()=>({setAttribute(){}})}};
vm.runInNewContext(html.split('<script>')[1].split('</script>')[0].replace(/poll\(\);\s*$/,''),env);
function update(speed,direction){
    const ports=[speed,direction].map(value=>({value,ok:value===null?0:1,status:value===null?'timeout':'ok',age:0}));
    env.render({ports,tx:'01 03',ip:'test',uptime:1});
}
function check(speed,angle,level){
    assert.equal(elems.scale.children.filter(bar=>bar.className==='active').length,level??0);
    assert.equal(elems.ms.textContent,speed);
    assert.equal(elems.deg.textContent,angle);
    assert.equal(elems.level.textContent,level==null?'Cấp gió —':'Cấp '+level);
}
update(null,null);check('—','—',null);
update(11,345);check('1.1','345°',1);assert.equal(elems.speedNote.textContent,'4.0 km/h');
update(null,180);check('—','180°',null);assert.equal(elems.name.textContent,'Nam');
update(34,null);check('3.4','—',3);assert.equal(elems.arrow.visibility,'hidden');
update(0,0);check('0.0','0°',0);assert.equal(elems.name.textContent,'Bắc');
update(451,360);check('—','360°',null);assert.equal(elems.name.textContent,'Bắc');
update(450,361);check('45.0','—',12);
update(-1,-1);check('—','—',null);
const upper=[2,15,33,54,79,107,138,171,207,244,284,326,450];
for(let s=0;s<=450;s++){
    update(s,270);
    check((s/10).toFixed(1),'270°',upper.findIndex(limit=>s<=limit));
    assert.equal(elems.name.textContent,'Tây');
}
env.render(null);check('—','—',null);assert.equal(elems.arrow.visibility,'hidden');
console.log('PASS: fixed UARTs, Beaufort 0–12, individual dropouts, invalid values and offline state');

assert.doesNotMatch(html,/RS485|\.rx\b|\.tx\b|\.crc\b|\.timeouts\b/);
assert.match(html,/href="\/dev"/);
update(11,345);
env.onMiss();check('—','—',null);assert.equal(elems.online.textContent,'Đang thử lại');
env.onMiss();assert.equal(elems.online.textContent,'Mất kết nối');
update(11,345);check('1.1','345°',1);
new vm.Script(fs.readFileSync('include/developer.h','utf8').split('<script>')[1].split('</script>')[0]);
console.log('PASS: public and developer UI split, retry, offline and recovery');

update(0,102);
assert.equal(elems.arrow.visibility,'hidden');
assert.equal(elems.force.textContent,'Lặng gió');
assert.match(elems.speedPort.textContent,/UART1 · Đã kết nối/);
assert.match(elems.dirPort.textContent,/UART2 · Đã kết nối/);
for(const [bearing,rotation,to] of [[0,180,'Nam'],[90,270,'Tây'],[180,0,'Bắc'],[270,90,'Đông'],[360,180,'Nam'],[102,282,'Tây Tây Bắc']]){
    update(48,bearing);
    assert.equal(elems.arrow.transform,'rotate('+rotation+')');
    assert.equal(elems.arrow.visibility,'visible');
    assert.ok(elems.toward.textContent.endsWith(to));
}
update(null,102);assert.equal(elems.speedPort.className,'status bad');assert.equal(elems.dirPort.className,'status good');
update(10,null);assert.equal(elems.speedPort.className,'status good');assert.equal(elems.dirPort.className,'status bad');
env.render(null);assert.match(elems.dirPort.textContent,/Chưa xác định/);
console.log('PASS: UART1/2, flow vs origin, calm, 12 Beaufort segments');
