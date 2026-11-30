// IP FISHER - sayt sahifalari (HTML/JS).
// Alohida faylda turadi: Arduino IDE .ino ichidagi JavaScript'ni C++ deb o'qib xato beradi.
#pragma once
#include <Arduino.h>

const char PAGE_MAIN[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="uz"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover,user-scalable=no">
<meta name="theme-color" content="#000"><title>IP FISHER</title><style>
:root{--r:#ff1a1a;--d:#8a8a8a}*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;height:100%;background:#000;color:#fff;overflow:hidden;font-family:"Courier New",ui-monospace,Menlo,monospace}
body:before{content:"";position:fixed;inset:0;pointer-events:none;z-index:50;background:repeating-linear-gradient(0deg,rgba(255,255,255,.035) 0 1px,transparent 1px 3px)}
body:after{content:"";position:fixed;inset:0;pointer-events:none;z-index:49;background:radial-gradient(ellipse at center,transparent 55%,rgba(120,0,0,.45) 100%);animation:pu 3s infinite}
@keyframes pu{50%{opacity:.55}}
#app{height:100%;display:flex;flex-direction:column;padding:calc(env(safe-area-inset-top) + 10px) 14px calc(env(safe-area-inset-bottom) + 10px)}
header{text-align:center;user-select:none}pre{margin:0;font-size:9px;line-height:9px;text-shadow:0 0 6px var(--r);animation:fk 4s infinite}
@keyframes fk{0%,92%,100%{opacity:1}93%{opacity:.2}95%{opacity:1}97%{opacity:.4}}
h1{margin:6px 0 0;font-size:26px;letter-spacing:6px;position:relative;display:inline-block}
h1:before,h1:after{content:attr(data-t);position:absolute;left:0;top:0;width:100%;overflow:hidden}
h1:before{color:var(--r);left:2px;clip-path:inset(0 0 55% 0);animation:g1 2.5s infinite steps(1)}
h1:after{color:#0ff;left:-2px;clip-path:inset(55% 0 0 0);animation:g2 3s infinite steps(1);opacity:.7}
@keyframes g1{10%{transform:translate(-3px,1px)}20%{transform:none}60%{transform:translate(3px,-1px)}62%{transform:none}}
@keyframes g2{30%{transform:translate(3px,0)}33%{transform:none}80%{transform:translate(-2px,1px)}82%{transform:none}}
.sub{font-size:11px;color:var(--d);letter-spacing:2px;margin-top:2px}.sub b{color:var(--r)}
#term{flex:1;overflow-y:auto;margin:10px 0;padding:10px;border:1px solid #333;background:rgba(10,0,0,.6);font-size:13px;line-height:1.45;white-space:pre-wrap;word-break:break-all}
.r{color:var(--r)}.d{color:var(--d)}.w{color:#fff;font-weight:bold}
.big{width:100%;padding:16px;font:bold 17px "Courier New",monospace;letter-spacing:2px;color:#fff;background:#000;border:2px solid #fff;border-radius:4px;box-shadow:0 0 14px rgba(255,26,26,.6),inset 0 0 14px rgba(255,26,26,.25)}
.big:active{background:var(--r)}
.in{position:relative;display:flex;margin-top:8px}.in span{position:absolute;left:10px;top:50%;transform:translateY(-50%);color:var(--r);font-weight:bold}
#cmd{flex:1;padding:12px 12px 12px 28px;background:#000;color:#fff;border:1px solid #555;font:15px "Courier New",monospace;border-radius:4px;outline:none}
#menu{position:absolute;left:0;right:0;bottom:100%;margin-bottom:6px;background:#050505;border:1px solid #fff;display:none;z-index:10}
#menu div{padding:11px 12px;border-bottom:1px solid #222;font-size:14px}#menu div.on{background:#300}#menu i{color:var(--d);font-style:normal;float:right;font-size:12px}
.ov{position:fixed;inset:0;z-index:40;background:rgba(0,0,0,.94);display:none;flex-direction:column;padding:calc(env(safe-area-inset-top) + 18px) 16px calc(env(safe-area-inset-bottom) + 16px)}
.ov.s{display:flex}.ov h2{margin:0 0 4px;font-size:20px;letter-spacing:3px}.hint{color:var(--d);font-size:12px;margin-bottom:14px}
#nets{overflow-y:auto}.net{display:flex;align-items:center;gap:12px;padding:15px 12px;border:1px solid #333;margin-bottom:8px;background:#070707;border-radius:4px}
.net:active{border-color:var(--r);background:#200}.nm{flex:1;font-size:16px;font-weight:bold;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.sec{font-size:11px;color:var(--d)}
.bars{display:flex;align-items:flex-end;gap:2px;height:18px}.bars i{width:4px;background:#333}.bars i.on{background:#fff}
.bars i:nth-child(1){height:25%}.bars i:nth-child(2){height:50%}.bars i:nth-child(3){height:75%}.bars i:nth-child(4){height:100%}
.cl{margin-top:auto;background:none;border:1px solid #555;color:#fff;padding:12px;font:14px "Courier New",monospace;border-radius:4px}
#st{flex:1;overflow:hidden;font-size:12px;line-height:1.45;color:#ddd;white-space:pre-wrap;word-break:break-all}#st .w{color:#fff;font-weight:bold}
.pg{height:16px;border:1px solid #fff;margin:10px 0 4px}.pg div{height:100%;width:0;background:repeating-linear-gradient(45deg,#fff 0 6px,#999 6px 12px)}
.pc{display:flex;justify-content:space-between;font-size:12px}
.box{margin:auto 0;text-align:center;border:2px solid #fff;padding:22px 14px;box-shadow:0 0 30px rgba(255,26,26,.7);animation:sh .4s 3}
@keyframes sh{25%{transform:translateX(-6px)}75%{transform:translateX(6px)}}
.lb{color:var(--r);font-size:13px;letter-spacing:4px}#fS{font-size:15px;margin:6px 0 18px;color:var(--d)}
#fP{font-size:30px;font-weight:bold;letter-spacing:2px;word-break:break-all;text-shadow:0 0 10px #fff}
.row{display:flex;gap:8px;margin-top:20px}.row button{flex:1}
#fl{position:fixed;inset:0;background:#fff;z-index:60;pointer-events:none;opacity:0}#fl.go{animation:fo .5s}@keyframes fo{0%{opacity:.9}100%{opacity:0}}
.bl{animation:bk 1s steps(1) infinite}@keyframes bk{50%{opacity:0}}
</style></head><body><div id="app"><header id="logo"><pre>      ___________
    .~           ~.
   /   ___   ___   \
  |   (_X_) (_X_)   |
  |        ^        |
   \   \_______/   /
    '~._|_|_|_.~'</pre><h1 data-t="IP FISHER">IP FISHER</h1>
<div class="sub">v6.6.6 &middot; <b>DARK MODULE</b> &middot; ONLINE<span class="bl">_</span></div></header>
<div id="term"></div><button class="big" id="scanBtn">&#128225; WI-FI SKANERLASH</button>
<div class="in"><div id="menu"></div><span>&gt;</span><input id="cmd" autocomplete="off" autocapitalize="off" spellcheck="false" placeholder="buyruq yozing... ( / )"></div></div>
<div class="ov" id="wifi"><h2>WI-FI TANLANG</h2><div class="hint">Atrofda topilgan tarmoqlar &middot; nishonni tanlang</div><div id="nets"></div><button class="cl" onclick="hide('wifi')">&#10005; YOPISH</button></div>
<div class="ov" id="hack"><h2>BUZILMOQDA...</h2><div class="hint" id="hs"></div><div id="st"></div><div class="pg"><div id="bar"></div></div><div class="pc"><span id="stg">INIT</span><span id="pct">0%</span></div></div>
<div class="ov" id="found"><div class="box"><div class="lb" id="fL"></div><div id="fS"></div><div id="fP"></div></div>
<div class="row"><button class="big" id="cp">NUSXA</button><button class="big" onclick="hide('found')">YOPISH</button></div></div><div id="fl"></div>
<script>
const $=i=>document.getElementById(i),term=$('term'),cmd=$('cmd'),menu=$('menu'),sleep=m=>new Promise(r=>setTimeout(r,m)),rnd=n=>Math.floor(Math.random()*n),
hex=n=>Array.from({length:n},()=>'0123456789ABCDEF'[rnd(16)]).join(''),esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
let busy=false,nets=[];const HACK=%HACK%;
function out(h){const d=document.createElement('div');d.innerHTML=h;term.appendChild(d);term.scrollTop=term.scrollHeight}
async function type(t,c='',sp=12){const d=document.createElement('div');if(c)d.className=c;term.appendChild(d);for(const ch of t){d.textContent+=ch;term.scrollTop=term.scrollHeight;await sleep(sp)}}
function show(i){$(i).classList.add('s')}function hide(i){$(i).classList.remove('s')}
function buzz(p){try{navigator.vibrate&&navigator.vibrate(p)}catch(e){}}
const CMDS=[['/scan',"atrofdagi Wi-Fi larni skanerlash"],['/wifi',"Wi-Fi ro'yxatini ochish"],['/ip','qurilma IP manzili'],['/help','barcha buyruqlar'],['/clear','ekranni tozalash']];
async function boot(){await type('[ OK ] yadro yuklandi ........ 0x'+hex(8),'d',4);await type('[ OK ] antenna modul ......... ulandi','d',4);
await type('[ OK ] ESP32 radio .......... 2.4GHz','d',4);await type('[ !! ] anonim rejim .......... YOQILDI','r',4);await type('Tizim tayyor. "/" bosing yoki SKANERLASH tugmasini bosing.','w',10)}
async function scan(){if(busy)return;busy=true;buzz(40);await type('> skanerlash boshlandi...','w',8);
const ld=fetch('/api/scan?fresh=1',{cache:'no-store'}).then(r=>r.json()).then(j=>{nets=j.nets||[]}).catch(e=>out('<span class="r">[ERR] '+esc(e.message)+'</span>'));
for(let c=1;c<=13;c+=2){out('<span class="d">  kanal '+String(c).padStart(2,'0')+'  '+(2407+c*5)+'MHz  '+hex(12).match(/../g).join(':')+'</span>');await sleep(110)}
await ld;await type('> '+nets.length+' ta tarmoq topildi',nets.length?'w':'r',8);busy=false;openWifi()}
function openWifi(){const b=$('nets');if(!nets.length)b.innerHTML='<div class="hint">Atrofda tarmoq topilmadi. Qayta skanerlang.</div>';
else b.innerHTML=nets.map((n,i)=>{const s=n.r>=-55?4:n.r>=-67?3:n.r>=-78?2:1;return '<div class="net" data-i="'+i+'"><div class="bars">'+[1,2,3,4].map(k=>'<i class="'+(k<=s?'on':'')+'"></i>').join('')+'</div><div class="nm">'+esc(n.s)+'</div><div class="sec">'+(n.o?'OCHIQ':'&#128274; WPA2')+'</div></div>'}).join('');
b.querySelectorAll('.net').forEach(e=>e.onclick=()=>crack(nets[+e.dataset.i]));show('wifi')}
async function hackAnim(ssid, st, stgEl, T) {
  const t0 = Date.now(), mac = () => hex(12).match(/../g).join(':'), bs = mac(), ch = 1 + rnd(11), E = esc(ssid);
  let L = [];
  const draw = () => { if (L.length > 80) L = L.slice(-80); st.innerHTML = L.join('\n'); st.scrollTop = st.scrollHeight; };
  let goal = 0, pv = 0;
  const tick = setInterval(() => { pv += (goal - pv) * 0.06; const p = Math.min(99, Math.floor(pv)); $('bar').style.width = p + '%'; $('pct').textContent = p + '%'; }, 100);
  const S = [
    ['TARMOQ KARTASI', 'airmon-ng start wlan0', ['[+] monitor rejim yoqildi: wlan0mon']],
    ['NISHON QIDIRISH', 'airodump-ng --bssid ' + bs + ' -c ' + ch + ' wlan0mon', ['[*] nishon: "' + E + '"  CH ' + ch, '[*] ulangan qurilmalar qidirilmoqda...', '[+] ' + (2 + rnd(4)) + ' ta qurilma topildi']],
    ['DEAUTH PAKETLAR', 'aireplay-ng --deauth 64 -a ' + bs + ' wlan0mon', ['[>] deauth paketlar yuborilmoqda... 64/64', '<span class="w">[+] WPA HANDSHAKE USHLANDI!</span>']],
    ['HASH AJRATISH', 'hcxpcapngtool -o hash.22000 capture.cap', ['[+] PMKID: ' + hex(32).toLowerCase(), '[+] 1 ta hash saqlandi']],
    ['BRUTE-FORCE', 'hashcat -m 22000 hash.22000 -a 3 ?d?d?d?d?d?d?d?d', 0],
    ["LUG'AT HUJUMI", 'hashcat -m 22000 hash.22000 rockyou.txt', 0],
    ['SHIFR OCHILMOQDA', 'hashcat --show hash.22000', ['<span class="w">[+] KALIT TOPILDI</span>', '[*] parol shifrdan chiqarilmoqda...']]
  ];
  const W = ['inject', 'pmkid', 'eapol', 'nonce', 'mic', 'ptk', 'gtk'];
  for (let si = 0; si < S.length; si++) {
    const [stg, cmd, outs] = S[si];
    stgEl.textContent = stg; goal = (si + 1) / S.length * 100;
    L.push('<span class="r">root@ipfisher:~#</span> '); const i = L.length - 1;
    for (const c of cmd) { L[i] += esc(c); draw(); await sleep(14 + rnd(16)); }
    await sleep(250);
    if (outs) for (const o of outs) { L.push(o); draw(); await sleep(280 + rnd(220)); }
    else {
      const e = Date.now() + 1500 + rnd(400);
      L.push('[*] tezlik: ' + (180 + rnd(400)) + ' kH/s  \u00b7  GPU#1 ' + (60 + rnd(30)) + '\u00b0C');
      while (Date.now() < e) {
        const q = rnd(10);
        L.push(q < 6 ? '[' + W[rnd(W.length)] + '] try "' + hex(6 + rnd(5)).toLowerCase() + '" ... X' : q < 9 ? '0x' + hex(4) + '  ' + hex(8).match(/../g).join(' ') + '  ' + hex(8).match(/../g).join(' ') : '<span class="r">[FAIL] kalit ' + hex(16) + ' rad etildi</span>');
        draw(); await sleep(90 + rnd(60));
      }
      L.push('[*] ' + (40 + rnd(55)) + '% ... davom etmoqda'); draw();
    }
    await sleep(200);
  }
  while (Date.now() - t0 < T) await sleep(50);
  clearInterval(tick); $('bar').style.width = '100%'; $('pct').textContent = '100%';
}
async function crack(n){if(!n||busy)return;busy=true;hide('wifi');show('hack');buzz([30,40,30]);$('hs').textContent='NISHON: '+n.s;const st=$('st');st.innerHTML='';
const pr=fetch('/api/crack?s='+encodeURIComponent(n.s),{cache:'no-store'}).then(r=>r.json()).catch(()=>({ok:false}));
await hackAnim(n.s,st,$('stg'),HACK);
const res=await pr;$('bar').style.width='100%';$('pct').textContent='100%';await sleep(250);hide('hack');const f=$('fl');f.classList.remove('go');void f.offsetWidth;f.classList.add('go');buzz([200,80,200]);
$('fS').textContent=n.s;if(res.ok){$('fL').textContent='\u2620 PAROL TOPILDI \u2620';$('fP').textContent=res.p||'(parolsiz)'}
else if(n.o){$('fL').textContent='OCHIQ TARMOQ';$('fP').textContent='PAROL KERAK EMAS'}else{$('fL').textContent='\u2716 XATO';$('fP').textContent='HIMOYA JUDA KUCHLI'}
show('found');out('<span class="w">[\u2713] '+esc(n.s)+' \u2192 '+(res.ok?'PAROL TOPILDI':'MUVAFFAQIYATSIZ')+'</span>');busy=false}
$('cp').onclick=async()=>{try{await navigator.clipboard.writeText($('fP').textContent);$('cp').textContent='NUSXALANDI'}catch(e){$('cp').textContent='XATO'}setTimeout(()=>$('cp').textContent='NUSXA',1500)};
async function run(raw){const c=raw.trim().toLowerCase();if(!c)return;out('<span class="r">&gt;</span> '+esc(raw));if(c==='/scan')return scan();
if(c==='/wifi')return nets.length?openWifi():scan();if(c==='/help'){CMDS.forEach(([k,d])=>out('<span class="w">'+k+'</span> <span class="d">- '+d+'</span>'));return}
if(c==='/clear'){term.innerHTML='';return}if(c==='/ip'){const j=await fetch('/api/info').then(r=>r.json()).catch(()=>({}));
await type('Sizning IP: '+(j.ip||'?'),'w',8);await type('Shlyuz: '+(j.gw||'?')+'  \u00b7  Ping: '+(3+rnd(9))+'ms','d',6);await type('MAC: '+hex(12).match(/../g).join(':'),'d',6);return}
if(c==='/admin'||c==='/panel'){location.href='/panel';return}out('<span class="r">Noma\'lum buyruq. /help yozing.</span>')}
function rm(){const v=cmd.value.trim().toLowerCase();if(!v.startsWith('/')){menu.style.display='none';return}const l=CMDS.filter(([k])=>k.startsWith(v));if(!l.length){menu.style.display='none';return}
menu.innerHTML=l.map(([k,d],i)=>'<div data-k="'+k+'" class="'+(i?'':'on')+'"><b>'+k+'</b><i>'+d+'</i></div>').join('');menu.style.display='block';
menu.querySelectorAll('div').forEach(e=>e.onclick=()=>{menu.style.display='none';cmd.value='';run(e.dataset.k)})}
cmd.addEventListener('input',rm);cmd.addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();const f=menu.style.display==='block'&&menu.querySelector('div.on'),v=cmd.value.trim();
const pk=f&&!CMDS.some(([k])=>k===v.toLowerCase())?f.dataset.k:v;menu.style.display='none';cmd.value='';run(pk)}});
document.addEventListener('click',e=>{if(!e.target.closest('.in'))menu.style.display='none'});$('scanBtn').onclick=scan;
let tp=0,tt;$('logo').addEventListener('click',()=>{tp++;clearTimeout(tt);tt=setTimeout(()=>tp=0,1200);if(tp>=5)location.href='/panel'});boot();
</script></body></html>)HTML";

const char PAGE_PANEL[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="uz"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><title>IP FISHER Control</title><style>
*{box-sizing:border-box}body{margin:0;background:#000;color:#fff;font-family:"Courier New",monospace;padding:calc(env(safe-area-inset-top) + 16px) 14px 40px}
h1{font-size:20px;letter-spacing:4px;margin:0 0 4px}h1 b{color:#ff1a1a}.d{color:#8a8a8a;font-size:12px}
.card{border:1px solid #333;background:#070707;padding:14px;margin-top:14px;border-radius:4px}label{display:block;font-size:12px;color:#8a8a8a;margin:10px 0 4px}
input{width:100%;padding:12px;background:#000;color:#fff;border:1px solid #555;border-radius:4px;font:15px "Courier New",monospace;outline:none}input:focus{border-color:#fff}
button{padding:12px 14px;background:#000;color:#fff;border:1px solid #fff;border-radius:4px;font:bold 14px "Courier New",monospace;letter-spacing:1px}
button:active{background:#ff1a1a}.red{border-color:#ff1a1a;color:#ff1a1a}.wide{width:100%;margin-top:14px}.sm{padding:7px 10px;font-size:12px}
.it{display:flex;justify-content:space-between;align-items:center;gap:8px;border:1px solid #333;padding:10px;margin-top:8px;border-radius:4px}
.it .n{font-weight:bold;word-break:break-all}.it .p{color:#ff1a1a;word-break:break-all;font-size:13px}.has{border-color:#555}
#msg{margin-top:10px;font-size:13px;min-height:18px}.hid{display:none}a{color:#fff}</style></head><body>
<h1>IP FISHER &middot; <b>ESP32</b></h1><div class="d">Parollar shu qurilma xotirasida saqlanadi. <a href="/">Bosh sahifa</a></div>
<div class="card" id="lg"><label>Admin paroli</label><input id="pw0" type="password"><button class="wide" id="lb">KIRISH</button></div>
<div id="pn" class="hid">
<div class="card"><b id="ft">+ PAROL QO'SHISH</b><label>Wi-Fi nomi (aynan shunday yozilsin)</label><input id="s" maxlength="32">
<label>Parol (buzishdan keyin shu chiqadi)</label><input id="p" maxlength="64"><button class="wide" id="sv">SAQLASH</button><div id="msg"></div></div>
<div class="card"><div style="display:flex;justify-content:space-between;align-items:center"><b>ATROFDAGI TARMOQLAR</b><button class="sm" id="rs">&#8635; SKAN</button></div>
<div class="d" style="margin-top:4px">Tarmoqni bosing &mdash; nomi yuqoriga tushadi, parolini yozing.</div><div id="near"></div></div>
<div class="card"><b>SAQLANGAN PAROLLAR</b><div id="list"></div></div>
<div class="card"><b>INTERNETDAN YANGILASH</b><div class="d" style="margin-top:4px">ipfisher.bilolsai.uz paneldagi parollarni yuklaydi (kodda hotspot yozilgan bo'lishi kerak). Ulanish bir necha soniya uziladi.</div>
<button class="wide" id="sy">&#8681; YUKLASH</button></div><button class="wide red" id="lo">CHIQISH</button></div>
<script>
const $=i=>document.getElementById(i),esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
let P=sessionStorage.getItem('ep')||'',saved=[];
async function api(u,b={}){b.k=P;const r=await fetch(u,{method:'POST',body:new URLSearchParams(b)});const j=await r.json().catch(()=>({}));if(!r.ok){const e=new Error(j.error||r.status);e.st=r.status;throw e}return j}
function msg(t,bad){$('msg').textContent=t;$('msg').style.color=bad?'#ff1a1a':'#fff';setTimeout(()=>{if($('msg').textContent===t)$('msg').textContent=''},2500)}
async function login(){P=$('pw0').value||P;try{await api('/api/list');sessionStorage.setItem('ep',P);$('lg').classList.add('hid');$('pn').classList.remove('hid');load();near(false)}
catch(e){sessionStorage.removeItem('ep');if($('pw0').value)alert(e.st===401?"Parol noto'g'ri":e.message)}}
async function load(){try{saved=(await api('/api/list')).nets||[]}catch(e){return msg(e.message,true)}
$('list').innerHTML=saved.length?saved.map((n,i)=>'<div class="it"><div><div class="n">'+esc(n.s)+'</div><div class="p">&#128273; '+esc(n.p||"(bo'sh)")+'</div></div><div style="display:flex;gap:6px"><button class="sm" data-e="'+i+'">&#9998;</button><button class="sm red" data-d="'+i+'">&#10005;</button></div></div>').join(''):'<div class="d" style="margin-top:8px">Hali parol yo\'q.</div>';
$('list').querySelectorAll('[data-e]').forEach(b=>b.onclick=()=>pick(saved[+b.dataset.e].s,saved[+b.dataset.e].p));
$('list').querySelectorAll('[data-d]').forEach(b=>b.onclick=async()=>{const n=saved[+b.dataset.d];if(!confirm('"'+n.s+'" o\'chirilsinmi?'))return;try{await api('/api/del',{s:n.s});load();near(false)}catch(e){msg(e.message,true)}})}
function pick(s,p){$('s').value=s;$('p').value=p||'';$('p').focus();window.scrollTo({top:0,behavior:'smooth'})}
async function near(fresh){$('near').innerHTML='<div class="d" style="margin-top:8px">skanerlanmoqda...</div>';try{const j=await fetch('/api/scan'+(fresh?'?fresh=1':''),{cache:'no-store'}).then(r=>r.json());
const has=new Set(saved.map(n=>n.s.trim().toLowerCase()));$('near').innerHTML=(j.nets||[]).map((n,i)=>'<div class="it'+(has.has(n.s.trim().toLowerCase())?' has':'')+'" data-i="'+i+'"><div><div class="n">'+esc(n.s)+'</div><div class="d">'+n.r+' dB'+(n.o?' &middot; ochiq':'')+'</div></div><div class="d">'+(has.has(n.s.trim().toLowerCase())?'&#10003; parol bor':'+ parol')+'</div></div>').join('')||'<div class="d" style="margin-top:8px">Topilmadi</div>';
$('near').querySelectorAll('[data-i]').forEach(e=>e.onclick=()=>{const n=j.nets[+e.dataset.i],o=saved.find(x=>x.s.trim().toLowerCase()===n.s.trim().toLowerCase());pick(n.s,o?o.p:'')})}catch(e){$('near').innerHTML='<div class="d">xato</div>'}}
$('sv').onclick=async()=>{const s=$('s').value.trim();if(!s)return msg('Wi-Fi nomini yozing',true);try{await api('/api/add',{s,p:$('p').value});msg('Saqlandi \u2713');$('s').value='';$('p').value='';load();near(false)}catch(e){msg(e.message,true)}};
$('sy').onclick=async()=>{$('sy').textContent='...';try{const j=await api('/api/sync');$('sy').textContent=j.count>=0?j.count+' ta yuklandi \u2713':(j.count==-1?'internet yo\'q':j.count==-2?'admin parol xato':'xato');load()}catch(e){$('sy').textContent='xato: '+e.message}setTimeout(()=>$('sy').innerHTML='&#8681; YUKLASH',3000)};
$('rs').onclick=()=>near(true);$('lb').onclick=login;$('pw0').addEventListener('keydown',e=>{if(e.key==='Enter')login()});
$('lo').onclick=()=>{sessionStorage.removeItem('ep');location.reload()};if(P)login();
</script></body></html>)HTML";
