// Run from project root with node test/host/dashboard.cjs. No network or device required.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const html=fs.readFileSync('include/dashboard.h','utf8');
const elems={};
for(const [,id] of html.matchAll(/id="([^"]+)"/g)) elems[id]={setAttribute(k,v){this[k]=v},appendChild(){}};
assert.doesNotMatch(html,/localStorage|<select/);
assert.match(html,/RK100-02 · Nhóm 1/);
assert.match(html,/RK110-02 · Nhóm 2/);
const env={document:{getElementById:k=>elems[k],createElementNS:()=>({setAttribute(){}})}};
vm.runInNewContext(html.split('<script>')[1].split('</script>')[0].replace(/poll\(\);\s*$/,''),env);
function update(speed,direction){
    const ports=[speed,direction].map(value=>({value,ok:value===null?0:1,status:value===null?'timeout':'ok',age:0}));
    env.render({ports,tx:'01 03',ip:'test',uptime:1});
}
function check(speed,angle,level){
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

assert.doesNotMatch(html,/Modbus|RS485|UART|\.rx\b|\.tx\b|\.crc\b|\.timeouts\b/);
assert.match(html,/href="\/dev"/);
update(11,345);
env.onMiss();check('—','—',null);assert.equal(elems.online.textContent,'Đang thử lại');
env.onMiss();assert.equal(elems.online.textContent,'Mất kết nối');
update(11,345);check('1.1','345°',1);
new vm.Script(fs.readFileSync('include/developer.h','utf8').split('<script>')[1].split('</script>')[0]);
console.log('PASS: public and developer UI split, retry, offline and recovery');
