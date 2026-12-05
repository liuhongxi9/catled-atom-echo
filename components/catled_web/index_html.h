#pragma once

// CATLED 小猫灯带 分段控制页面（自包含，不依赖外网资源）
// 控制与状态读取使用 ESPHome 网页服务器自带的接口：
//   GET  /light/<name>                  读取灯状态
//   POST /light/<name>/turn_on          表单：effect=... / brightness=... / r=..&g=..&b=..
//   POST /light/<name>/turn_off
//   GET  /binary_sensor/<name>          开关量
//   GET  /sensor/<name>                 数值
//   GET  /text_sensor/<name>            文本
//   POST /api/play_toggle               翻转播放（等同双触摸）
//   POST /api/play_end                  通知设备歌曲已播完
static const char INDEX_HTML[] = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>CATLED 小猫灯带</title>
<style>
*{box-sizing:border-box}
body{margin:0;padding:16px;background:#111;color:#eee;font-size:20px;font-family:'PingFang SC','Hiragino Sans GB','Microsoft YaHei',sans-serif}
h1{font-size:30px;margin:0 0 14px}
h2{font-size:24px;margin:0 0 12px;color:#64d2ff}
.card{background:#1c1c1e;border:2px solid #333;border-radius:14px;padding:16px;margin-bottom:16px}
.row{display:flex;justify-content:space-between;align-items:center;padding:10px 0;border-bottom:1px solid #2a2a2c}
.row:last-child{border-bottom:none}
.k{color:#9a9aa0}
.v{font-weight:700}
.dot{display:inline-block;width:18px;height:18px;border-radius:50%;background:#555;margin-right:8px;vertical-align:middle}
.dot.on{background:#32d74b;box-shadow:0 0 12px #32d74b}
.pill{display:inline-block;font-size:18px;padding:4px 14px;border-radius:999px;background:#3a3a3c;color:#ccc;vertical-align:middle}
.pill.on{background:#0a84ff;color:#fff}
.grp{color:#9a9aa0;font-size:19px;margin:14px 0 10px}
.g2{display:grid;grid-template-columns:repeat(2,1fr);gap:12px}
.g3{display:grid;grid-template-columns:repeat(3,1fr);gap:12px}
.g4{display:grid;grid-template-columns:repeat(4,1fr);gap:12px}
button{font-size:21px;padding:14px 6px;border-radius:12px;border:2px solid #3a3a3c;background:#2c2c2e;color:#fff;font-weight:600;min-height:56px}
button:active{background:#3f3f42}
button.active{border-color:#0a84ff;background:#164b78;box-shadow:0 0 8px #0a84ff}
.ct i{display:inline-block;width:22px;height:22px;border-radius:50%;margin-right:8px;vertical-align:middle;border:1px solid #666}
input[type=range]{width:100%;height:36px;margin:4px 0 12px}
input[type=text]{width:100%;font-size:18px;padding:12px;border-radius:10px;border:2px solid #3a3a3c;background:#2c2c2e;color:#fff}
.hint{color:#ff9f0a;font-size:17px;margin-top:8px;display:none}
@media (max-width:480px){.g4 button{font-size:18px;padding:12px 2px}.ct i{width:14px;height:14px;margin-right:4px}}
</style>
</head>
<body>
<h1>CATLED 小猫灯带</h1>

<div class="card">
  <div class="g2">
    <button id="allOn">全部打开</button>
    <button id="allOff">全部关闭</button>
  </div>
  <div class="row" style="margin-top:8px"><span class="k">连接状态</span><span class="v" id="net">连接中…</span></div>
</div>

<div id="segs"></div>

<div class="card">
  <h2>场景测试</h2>
  <div class="g4">
    <button data-scene="red"><i class="dot" style="background:#ff3b30"></i>红</button>
    <button data-scene="green"><i class="dot" style="background:#32d74b"></i>绿</button>
    <button data-scene="yellow"><i class="dot" style="background:#ffd60a"></i>黄</button>
    <button data-scene="rainbow"><i class="dot" style="background:linear-gradient(90deg,red,lime,blue)"></i>七彩</button>
  </div>
  <div class="hint" id="sceneHint">提示：自动模式下手动场景会很快被霍尔传感器覆盖（D19）。</div>
</div>

<div class="card">
  <h2>歌曲播放</h2>
  <div class="row"><span class="k">播放状态</span><span class="v"><span class="dot" id="d_playing"></span><span id="v_playing">-</span></span></div>
  <div class="row"><span class="k">歌曲 URL</span></div>
  <input type="text" id="songUrl" placeholder="http://192.168.5.100:8789/song.mp3">
  <div class="g2" style="margin-top:12px">
    <button id="btnUnlock">启用音频</button>
    <button id="btnPlayTest">播放测试</button>
  </div>
  <div class="hint" id="playHint"></div>
  <audio id="song" preload="auto"></audio>
</div>

<div class="card">
  <h2>传感器状态</h2>
  <div class="row"><span class="k">触摸 1</span><span class="v"><span class="dot" id="d_touch1"></span><span id="v_touch1">-</span></span></div>
  <div class="row"><span class="k">触摸 2</span><span class="v"><span class="dot" id="d_touch2"></span><span id="v_touch2">-</span></span></div>
  <div class="row"><span class="k">霍尔 1</span><span class="v"><span class="dot" id="d_hall1"></span><span id="v_hall1">-</span></span></div>
  <div class="row"><span class="k">霍尔 2</span><span class="v"><span class="dot" id="d_hall2"></span><span id="v_hall2">-</span></span></div>
  <div class="row"><span class="k">声音 RMS（宽带）</span><span class="v" id="v_rms">- dB</span></div>
  <div class="row"><span class="k">声音 Peak（宽带）</span><span class="v" id="v_peak">- dB</span></div>
</div>

<div class="card">
  <h2>运行监控</h2>
  <div class="row"><span class="k">当前场景</span><span class="v" id="v_scene">-</span></div>
  <div class="row"><span class="k">人声电平（300-3400Hz）</span><span class="v" id="v_voice_db">- dB</span></div>
  <div class="row"><span class="k">人声归一化</span><span class="v" id="v_voice_norm">-</span></div>
  <div class="row"><span class="k">目标亮度</span><span class="v" id="v_target_bri">-</span></div>
  <div class="row"><span class="k">实际亮度（平滑）</span><span class="v" id="v_smooth_bri">-</span></div>
  <div class="row"><span class="k">运行时长</span><span class="v" id="v_uptime">-</span></div>
  <div class="row"><span class="k">可用内存</span><span class="v" id="v_heap">-</span></div>
  <div class="row"><span class="k">已连 WiFi 设备</span><span class="v" id="v_wifi_clients">-</span></div>
  <div class="grp">累计触发 / 距上次</div>
  <div class="row"><span class="k">触摸 1</span><span class="v"><span id="c_touch1">-</span> 次 ／ <span id="a_touch1">-</span></span></div>
  <div class="row"><span class="k">触摸 2</span><span class="v"><span id="c_touch2">-</span> 次 ／ <span id="a_touch2">-</span></span></div>
  <div class="row"><span class="k">霍尔 1</span><span class="v"><span id="c_hall1">-</span> 次 ／ <span id="a_hall1">-</span></span></div>
  <div class="row"><span class="k">霍尔 2</span><span class="v"><span id="c_hall2">-</span> 次 ／ <span id="a_hall2">-</span></span></div>
</div>

<script>
var SEGS=[
 {id:'Strip 1',n:'灯带 1',leds:15},
 {id:'Strip B',n:'灯带 2',leds:15}];
var FX=[['rainbow','七彩流光'],['twinkle','七彩闪烁'],['scan','七彩扫描']];
var COLORS=[['红色',[255,0,0]],['绿色',[0,255,0]],['蓝色',[0,0,255]],['白色',[255,255,255]],
 ['暖白',[255,180,90]],['黄色',[255,200,0]],['青色',[0,255,200]],['紫色',[160,60,255]]];
var BRI=[[64,'25%'],[128,'50%'],[191,'75%'],[255,'100%']];
// t: b=binary s=sensor t=text ; fmt: pct/sec/kb/cnt/age ; unit 后缀
var SENS=[
 {t:'b',id:'Touch 1',dot:'d_touch1',v:'v_touch1'},
 {t:'b',id:'Touch 2',dot:'d_touch2',v:'v_touch2'},
 {t:'b',id:'Hall 1',dot:'d_hall1',v:'v_hall1'},
 {t:'b',id:'Hall 2',dot:'d_hall2',v:'v_hall2'},
 {t:'s',id:'Sound RMS',v:'v_rms',unit:' dB'},
 {t:'s',id:'Sound Peak',v:'v_peak',unit:' dB'},
 {t:'t',id:'Scene',v:'v_scene'},
 {t:'s',id:'Voice dB',v:'v_voice_db',unit:' dB'},
 {t:'s',id:'Voice Norm',v:'v_voice_norm',fmt:'pct'},
 {t:'s',id:'Target Brightness',v:'v_target_bri',fmt:'pct'},
 {t:'s',id:'Smoothed Brightness',v:'v_smooth_bri',fmt:'pct'},
 {t:'s',id:'Uptime',v:'v_uptime',fmt:'sec'},
 {t:'s',id:'Free Heap',v:'v_heap',fmt:'kb'},
 {t:'s',id:'Wifi Clients',v:'v_wifi_clients',unit:' 台'},
 {t:'s',id:'Touch1 Count',v:'c_touch1',fmt:'cnt'},
 {t:'s',id:'Touch2 Count',v:'c_touch2',fmt:'cnt'},
 {t:'s',id:'Hall1 Count',v:'c_hall1',fmt:'cnt'},
 {t:'s',id:'Hall2 Count',v:'c_hall2',fmt:'cnt'},
 {t:'s',id:'Touch1 Age',v:'a_touch1',fmt:'age'},
 {t:'s',id:'Touch2 Age',v:'a_touch2',fmt:'age'},
 {t:'s',id:'Hall1 Age',v:'a_hall1',fmt:'age'},
 {t:'s',id:'Hall2 Age',v:'a_hall2',fmt:'age'},
 {t:'b',id:'Playing',dot:'d_playing',v:'v_playing'}];
var state={};
var lastPlaying=undefined;

function $(i){return document.getElementById(i)}
function hex(c){function h(x){return ('0'+x.toString(16)).slice(-2)}return '#'+h(c[0])+h(c[1])+h(c[2])}
function fxName(e){for(var i=0;i<FX.length;i++){if(FX[i][0]===e)return FX[i][1]}return e==='None'?'':(e||'')}
function enc(s){return encodeURIComponent(s)}
function get(u){return fetch(u,{cache:'no-store'}).then(function(r){return r.json()})}
function post(u,body){return fetch(u,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:body||''})}

function build(){
 var h='';
 for(var i=0;i<SEGS.length;i++){var s=SEGS[i];
  h+='<div class="card"><h2>'+s.n+' · '+s.leds+' 颗 <span class="pill" id="p_'+s.id+'">-</span></h2>';
  h+='<div class="grp" style="margin-top:0">当前状态：<span class="v" id="c_'+s.id+'">-</span></div>';
  h+='<div class="g2"><button data-a="on" data-i="'+i+'">打开</button><button data-a="off" data-i="'+i+'">关闭</button></div>';
  h+='<div class="grp">灯效</div><div class="g3">';
  for(var k=0;k<FX.length;k++){h+='<button class="fx" data-fx="'+FX[k][0]+'" data-i="'+i+'">'+FX[k][1]+'</button>'}
  h+='</div><div class="grp">颜色</div><div class="g4">';
  for(k=0;k<COLORS.length;k++){h+='<button class="ct" data-c="'+COLORS[k][1].join(',')+'" data-i="'+i+'"><i style="background:'+hex(COLORS[k][1])+'"></i>'+COLORS[k][0]+'</button>'}
  h+='</div><div class="grp">亮度：<span class="v" id="b_'+s.id+'">-</span></div>';
  h+='<input type="range" class="rng" min="1" max="255" value="255" data-i="'+i+'"><div class="g4">';
  for(k=0;k<BRI.length;k++){h+='<button class="br" data-b="'+BRI[k][0]+'" data-i="'+i+'">'+BRI[k][1]+'</button>'}
  h+='</div></div>';
 }
 $('segs').innerHTML=h;
}

function paint(){
 for(var i=0;i<SEGS.length;i++){var id=SEGS[i].id,l=state[id];
  var on=l&&l.state==='ON';
  $('p_'+id).textContent=on?'已打开':'已关闭';
  $('p_'+id).className=on?'pill on':'pill';
  var txt='-';
  if(l){
   var fx=fxName(l.effect);
   if(fx){txt=fx}
   else if(l.color){var best='',bd=1e9;for(var k=0;k<COLORS.length;k++){var c=COLORS[k][1];
    var d=Math.abs(c[0]-l.color.r)+Math.abs(c[1]-l.color.g)+Math.abs(c[2]-l.color.b);if(d<bd){bd=d;best=COLORS[k][0]}}
    txt=bd<60?best:('自定义 '+hex([l.color.r,l.color.g,l.color.b]))}
   $('c_'+id).textContent=txt;
   $('b_'+id).textContent=l.brightness!==undefined?l.brightness+' / 255':'-';
   var cs=document.querySelectorAll('button.fx[data-i="'+i+'"]');
   for(k=0;k<cs.length;k++){cs[k].classList.toggle('active',l.effect===cs[k].getAttribute('data-fx'))}
   var bs=document.querySelectorAll('button.br[data-i="'+i+'"]');
   for(k=0;k<bs.length;k++){bs[k].classList.toggle('active',l.brightness===+bs[k].getAttribute('data-b'))}
  }else{$('c_'+id).textContent='-';$('b_'+id).textContent='-'}
 }
}

function fmtVal(s,d){
 if(s.t==='b'){var on=d&&d.state==='ON';if(s.dot){$(s.dot).className=on?'dot on':'dot'}return on?'触发':'未触发'}
 if(s.t==='t'){return (d&&d.state!==undefined&&d.state!==null)?d.state:'-'}
 if(d&&d.value!==undefined&&d.value!==null){
   var v=d.value;
   if(s.fmt==='pct')return Math.round(v*100)+'%';
   if(s.fmt==='sec')return Math.round(v)+' 秒';
   if(s.fmt==='kb')return Math.round(v/1024)+' KB';
   if(s.fmt==='cnt')return Math.round(v);
   if(s.fmt==='age')return Math.round(v)+' 秒前';
   return v+(s.unit||'');
 }
 return '-';
}
function paintSens(){
 for(var j=0;j<SENS.length;j++){var s=SENS[j],d=state[s.id];
  $(s.v).textContent=fmtVal(s,d);
 }
}

// ---- 播放控制 ----
var song=document.getElementById('song');
function songUrl(){return $('songUrl').value.trim()||localStorage.getItem('songUrl')||'http://192.168.5.100:8789/song.mp3'}
function doPlay(){
 $('playHint').style.display='none';
 song.src=songUrl();
 song.currentTime=0;
 var pr=song.play();
 if(pr&&pr.catch)pr.catch(function(){$('playHint').style.display='';$('playHint').textContent='浏览器拦截了自动播放：请点一次「启用音频」解锁。';});
}
function doStop(){song.pause();try{song.currentTime=0}catch(e){}}
song.addEventListener('ended',function(){post('/api/play_end','').catch(function(){})});

$('songUrl').value=localStorage.getItem('songUrl')||'http://192.168.5.100:8789/song.mp3';
$('songUrl').addEventListener('change',function(){localStorage.setItem('songUrl',$('songUrl').value.trim())});
$('btnUnlock').addEventListener('click',function(){
 $('playHint').style.display='none';
 // 用户手势：解锁浏览器音频
 song.muted=true;var pr=song.play();if(pr&&pr.then)pr.then(function(){song.pause();song.muted=false;$('playHint').style.display='';$('playHint').textContent='音频已解锁，设备触发即可播放。';}).catch(function(){}) ;
});
$('btnPlayTest').addEventListener('click',function(){post('/api/play_toggle','').then(safe).catch(function(){})});

// 设备同时处理的请求有限，偶尔一次读取失败时先重试，不立刻显示“连接中断”
function safe(){
 return refresh().catch(function(){return new Promise(function(res){setTimeout(res,800)}).then(refresh)})
 .catch(function(){$('net').textContent='连接中断'});
}
function refresh(){
 var jobs=[];
 for(var i=0;i<SEGS.length;i++){jobs.push(get('/light/'+enc(SEGS[i].id)))}
 for(var j=0;j<SENS.length;j++){var prefix=SENS[j].t==='b'?'/binary_sensor/':(SENS[j].t==='t'?'/text_sensor/':'/sensor/');jobs.push(get(prefix+enc(SENS[j].id)))}
 return Promise.all(jobs).then(function(a){
  state={};
  for(var i=0;i<SEGS.length;i++){state[SEGS[i].id]=a[i]}
  for(var j=0;j<SENS.length;j++){state[SENS[j].id]=a[SEGS.length+j]}
  $('net').textContent='已连接';
  paint();
  paintSens();
  // 播放边沿检测
  var p=state['Playing']&&state['Playing'].state==='ON';
  if(lastPlaying!==undefined&&p!==lastPlaying){if(p)doPlay();else doStop();}
  lastPlaying=p;
 });
}

function cmd(id,on,body){post('/light/'+enc(id)+'/turn_'+(on?'on':'off'),body).then(safe)}

function setScene(kind){
 for(var k=0;k<SEGS.length;k++){
   var body;
   if(kind==='rainbow')body='effect=rainbow';
   else if(kind==='red')body='effect=None&r=255&g=0&b=0';
   else if(kind==='green')body='effect=None&r=0&g=255&b=0';
   else if(kind==='yellow')body='effect=None&r=255&g=255&b=0';
   cmd(SEGS[k].id,true,body);
 }
 $('sceneHint').style.display='';
}

document.addEventListener('click',function(e){
 var b=e.target.closest('button');if(!b)return;
 var sc=b.getAttribute('data-scene');if(sc){setScene(sc);return}
 var i=b.getAttribute('data-i');
 if(b.id==='allOn'){for(var k=0;k<SEGS.length;k++){cmd(SEGS[k].id,true,'')}return}
 if(b.id==='allOff'){for(k=0;k<SEGS.length;k++){cmd(SEGS[k].id,false,'')}return}
 if(i===null)return;
 var id=SEGS[+i].id,a=b.getAttribute('data-a');
 if(a){cmd(id,a==='on','');return}
 var fx=b.getAttribute('data-fx');if(fx){cmd(id,true,'effect='+fx);return}
 var c=b.getAttribute('data-c');if(c){var p=c.split(',');cmd(id,true,'effect=None&r='+p[0]+'&g='+p[1]+'&b='+p[2]);return}
 var br=b.getAttribute('data-b');if(br){cmd(id,true,'brightness='+br);return}
});

document.addEventListener('input',function(e){
 if(!e.target.classList.contains('rng'))return;
 var id=SEGS[+e.target.getAttribute('data-i')].id;
 $('b_'+id).textContent=e.target.value+' / 255';
});
document.addEventListener('change',function(e){
 if(!e.target.classList.contains('rng'))return;
 var id=SEGS[+e.target.getAttribute('data-i')].id;
 cmd(id,true,'brightness='+e.target.value);
});

build();
safe();
setInterval(safe,1500);
</script>
</body>
</html>
)HTML";
