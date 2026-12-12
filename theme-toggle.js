/* =====================================================================
   Bilols AI — ☀️ Kun · 🌅 Tong · 🌙 Tun: 3 holatli «qor shari» mavzu tugmasi.
   - Holat localStorage'da: bilol_ai_theme = kun | tong | tun (asosiy sayt va landing bir xil o'qiydi).
   - Asosiy saytda design.js bilan ishlaydi: tun → data-pm-dark, tong → data-pm-warm (iliq och mavzu).
   - Har qanday sahifada <div data-theme-toggle></div> qo'yilsa — tugma o'zi chiziladi.
   - Sahna piksel uslubida SVG (rasm yuklanmaydi); harakat faqat transform/opacity — telefonni qiynamaydi.
   ===================================================================== */
(function () {
    if (window.BILOLS_THEME) return;
    var root = document.documentElement, KEY = 'bilol_ai_theme', MODES = ['kun', 'tong', 'tun'];
    var NAMES = { kun: ['Kun', 'День', 'Day'], tong: ['Tong', 'Рассвет', 'Dawn'], tun: ['Tun', 'Ночь', 'Night'] };

    function ls(k, v) { try { if (v === undefined) return localStorage.getItem(k); localStorage.setItem(k, v); } catch (e) { return null; } }
    function get() {
        var v = ls(KEY);
        if (MODES.indexOf(v) >= 0) return v;
        var d = ls('bilol_ai_dark');                        // eski sozlama: '0' — yorug', boshqasi — to'q
        if (d === '0') return 'kun';
        return root.getAttribute('data-page') === 'sub' && d !== '1' ? 'kun' : 'tun';
    }
    function apply(m) {
        root.setAttribute('data-theme', m);
        if (m === 'tong') root.setAttribute('data-pm-warm', ''); else root.removeAttribute('data-pm-warm');
        if (window.BILOLS_SET_DARK) window.BILOLS_SET_DARK(m === 'tun');
        else if (m === 'tun') root.setAttribute('data-pm-dark', ''); else root.removeAttribute('data-pm-dark');
        var meta = document.querySelector('meta[name="theme-color"]');
        if (meta) meta.setAttribute('content', m === 'tun' ? '#0b0d12' : m === 'tong' ? '#f8ecdb' : '#f6f3ec');
        [].forEach.call(document.querySelectorAll('.btt'), function (t) { paint(t, m); });
    }
    function set(m) {
        if (MODES.indexOf(m) < 0) return;
        ls(KEY, m); ls('bilol_ai_dark', m === 'tun' ? '1' : '0');
        apply(m);
        try { document.dispatchEvent(new CustomEvent('bilols-theme', { detail: m })); } catch (e) {}
    }
    window.BILOLS_THEME = { get: get, set: set, modes: MODES };
    apply(get());
    // boshqa oynada (masalan landing iframe ↔ asosiy sahifa) almashsa — shu yerda ham
    addEventListener('storage', function (e) { if (e.key === KEY && MODES.indexOf(e.newValue) >= 0) apply(e.newValue); });

    // ---------------- tugma ----------------
    var CSS = '' +
        '.btt{--h:56px;position:relative;display:inline-block;width:calc(var(--h)*3);height:var(--h);border-radius:999px;flex:none;' +
        'padding:4px;background:linear-gradient(180deg,rgba(255,255,255,.55),rgba(255,255,255,.12));box-shadow:0 10px 26px -12px rgba(0,0,0,.55),inset 0 1px 1px rgba(255,255,255,.7),inset 0 -2px 4px rgba(0,0,0,.18);' +
        '-webkit-tap-highlight-color:transparent;user-select:none;-webkit-user-select:none;touch-action:manipulation}' +
        '.btt.sm{--h:34px;padding:3px}' +
        '.btt .scn{position:absolute;inset:4px;border-radius:999px;overflow:hidden;box-shadow:inset 0 2px 6px rgba(0,0,0,.45)}' +
        '.btt.sm .scn{inset:3px}' +
        '.btt svg.px{position:absolute;inset:0;width:100%;height:100%;shape-rendering:crispEdges;display:block}' +
        '.btt .L{transition:opacity .9s ease}' +
        '.btt .F{transition:fill .9s ease}' +
        '.btt .T{transition:transform 1s cubic-bezier(.45,1.35,.4,1),opacity .8s ease;transform-box:view-box}' +
        '.btt .tw{animation:bttTw 2.4s ease-in-out infinite}' +
        '.btt .tw:nth-child(2n){animation-delay:-1.1s}.btt .tw:nth-child(3n){animation-delay:-.6s}' +
        '@keyframes bttTw{50%{opacity:.25}}' +
        '.btt .cl{animation:bttCl 18s linear infinite}' +
        '@keyframes bttCl{from{transform:translateX(-30px)}to{transform:translateX(96px)}}' +
        /* shisha shar */
        '.btt .orb{position:absolute;top:4px;left:4px;width:calc(var(--h) - 8px);height:calc(var(--h) - 8px);border-radius:50%;pointer-events:none;' +
        'transition:left .7s cubic-bezier(.5,1.55,.45,1);will-change:left,transform;' +
        'background:radial-gradient(circle at 32% 28%,rgba(255,255,255,.75) 0 6%,rgba(255,255,255,.12) 18%,rgba(255,255,255,.04) 48%,rgba(255,255,255,.22) 72%,rgba(255,255,255,.55) 100%);' +
        'box-shadow:inset 0 0 0 1.5px rgba(255,255,255,.65),inset -4px -6px 10px rgba(255,255,255,.18),inset 4px 5px 10px rgba(0,0,0,.18),0 6px 14px -4px rgba(0,0,0,.45);' +
        '-webkit-backdrop-filter:saturate(1.5) brightness(1.12) contrast(1.05);backdrop-filter:saturate(1.5) brightness(1.12) contrast(1.05);overflow:hidden}' +
        '.btt.sm .orb{top:3px;left:3px;width:calc(var(--h) - 6px);height:calc(var(--h) - 6px)}' +
        '.btt .orb::before{content:"";position:absolute;left:14%;top:9%;width:46%;height:26%;border-radius:50%;border-top:2px solid rgba(255,255,255,.85);transform:rotate(-28deg)}' +
        '.btt .orb::after{content:"";position:absolute;inset:0;border-radius:50%;background:radial-gradient(circle at 70% 85%,rgba(255,255,255,.28),transparent 45%)}' +
        '.btt .orb i{position:absolute;top:-8%;width:3px;height:3px;border-radius:50%;background:#fff;opacity:.9;animation:bttSn 2.6s linear infinite}' +
        '.btt.sm .orb i{width:2px;height:2px}' +
        '@keyframes bttSn{to{transform:translate3d(4px,calc(var(--h) * 1.05),0)}}' +
        '.btt[data-m="tong"] .orb{left:calc(50% - (var(--h) - 8px) / 2)}' +
        '.btt[data-m="tun"] .orb{left:calc(100% - var(--h) + 4px)}' +
        '.btt.sm[data-m="tong"] .orb{left:calc(50% - (var(--h) - 6px) / 2)}' +
        '.btt.sm[data-m="tun"] .orb{left:calc(100% - var(--h) + 3px)}' +
        '.btt .orb.go{animation:bttGoo .7s cubic-bezier(.3,.9,.4,1)}' +
        '@keyframes bttGoo{0%{transform:scale(1,1)}25%{transform:scale(1.28,.8)}50%{transform:scale(.9,1.1)}72%{transform:scale(1.06,.95)}100%{transform:scale(1,1)}}' +
        /* bosish joylari */
        '.btt button{position:absolute;top:0;bottom:0;width:33.34%;margin:0;padding:0;border:0;background:transparent;cursor:pointer;border-radius:999px;z-index:2;color:transparent;font-size:0}' +
        '.btt button:nth-of-type(1){left:0}.btt button:nth-of-type(2){left:33.33%}.btt button:nth-of-type(3){right:0}' +
        '.btt button:focus-visible{outline:2px solid #ffb35c;outline-offset:2px}' +
        '.btt-lab{display:flex;justify-content:space-between;width:calc(var(--h,56px)*3);margin-top:6px;font:700 11.5px/1 system-ui,-apple-system,"Segoe UI",sans-serif;letter-spacing:.04em;text-transform:uppercase;opacity:.55}' +
        '.btt-lab span{flex:1;text-align:center;transition:opacity .3s,color .3s}' +
        '.btt-lab span.on{opacity:1;color:#ff8a3d}' +
        '.btt-wrap{display:inline-flex;flex-direction:column;align-items:center}' +
        '@media (prefers-reduced-motion:reduce){.btt *,.btt .orb{animation:none!important;transition:none!important}}';

    // Piksel sahna (84×28): osmon 3 qatlam, quyosh/oy, yulduzlar, uy, archa, qorli yer
    function scene(uid) {
        var g = function (id, a, b, c) { return '<linearGradient id="' + id + uid + '" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="' + a + '"/><stop offset=".6" stop-color="' + b + '"/><stop offset="1" stop-color="' + c + '"/></linearGradient>'; };
        var r = function (x, y, w, h, c, cls) { return '<rect x="' + x + '" y="' + y + '" width="' + w + '" height="' + h + '"' + (c ? ' fill="' + c + '"' : '') + (cls ? ' class="' + cls + '"' : '') + '/>'; };
        var disc = function (c) {   // 7×7 piksel doira
            return r(2, 0, 3, 1, c) + r(1, 1, 5, 1, c) + r(0, 2, 7, 3, c) + r(1, 5, 5, 1, c) + r(2, 6, 3, 1, c);
        };
        var s = '<svg class="px" viewBox="0 0 84 28" preserveAspectRatio="xMidYMid slice" aria-hidden="true"><defs>' +
            g('gk', '#5fb4ff', '#a9dcff', '#e3f4ff') + g('gt', '#6b4fa8', '#e88aa0', '#ffc27a') + g('gn', '#0b1336', '#1d2b66', '#34407e') + '</defs>' +
            '<rect width="84" height="28" fill="url(#gk' + uid + ')" class="L sk-kun"/>' +
            '<rect width="84" height="28" fill="url(#gt' + uid + ')" class="L sk-tong"/>' +
            '<rect width="84" height="28" fill="url(#gn' + uid + ')" class="L sk-tun"/>' +
            // yulduzlar
            '<g class="L st">' + [[30, 3], [38, 6], [47, 2], [55, 8], [62, 4], [71, 3], [77, 9], [26, 9], [50, 11]].map(function (p) { return r(p[0], p[1], 1, 1, '#fff', 'tw'); }).join('') + r(66, 6, 1, 3, '#cfe0ff') + r(65, 7, 3, 1, '#cfe0ff') + '</g>' +
            // bulutlar (kun)
            '<g class="L cls"><g class="cl">' + r(0, 5, 8, 2, '#fff') + r(2, 4, 4, 1, '#fff') + r(40, 9, 9, 2, '#fff') + r(42, 8, 4, 1, '#fff') + '</g></g>' +
            // quyosh
            '<g class="T sun"><g class="F sunc">' + disc('#ffe14d') + '</g></g>' +
            // oy
            '<g class="T moon">' + disc('#f4f1d6') + r(4, 2, 1, 1, '#d8d3b0') + r(2, 4, 2, 1, '#d8d3b0') + '</g>' +
            // tepaliklar
            r(0, 19, 84, 9, '#7aa6d8', 'F h1') + r(30, 17, 30, 2, '#7aa6d8', 'F h1') + r(36, 16, 16, 1, '#7aa6d8', 'F h1') +
            // qorli yer
            r(0, 22, 84, 6, '#f4f8ff', 'F gr') +
            // uy
            r(9, 15, 12, 8, '#e8d2b0', 'F wl') + r(8, 14, 14, 1, '#6b4f9c', 'F rf') + r(9, 13, 12, 1, '#6b4f9c', 'F rf') + r(10, 12, 10, 1, '#6b4f9c', 'F rf') + r(11, 11, 8, 1, '#6b4f9c', 'F rf') + r(12, 10, 6, 1, '#6b4f9c', 'F rf') + r(13, 9, 4, 1, '#6b4f9c', 'F rf') +
            r(10, 12, 3, 1, '#fff') + r(12, 10, 2, 1, '#fff') + r(17, 11, 2, 1, '#fff') +   // tomdagi qor
            r(18, 8, 2, 3, '#a0523d') + r(18, 7, 2, 1, '#fff') +                          // mo'ri
            r(11, 17, 3, 2, '#3a4a6b', 'F wn') + r(17, 17, 3, 2, '#3a4a6b', 'F wn') + r(14, 18, 2, 5, '#5a3a2a') +
            // archa
            r(71, 20, 2, 3, '#6b4423') + r(68, 17, 8, 3, '#2f7a4a', 'F tr') + r(69, 14, 6, 3, '#2f7a4a', 'F tr') + r(70, 11, 4, 3, '#2f7a4a', 'F tr') + r(71, 9, 2, 2, '#2f7a4a', 'F tr') +
            r(68, 17, 3, 1, '#fff') + r(69, 14, 2, 1, '#fff') + r(73, 11, 1, 1, '#fff') + r(71, 9, 1, 1, '#fff') +
            // to'siq
            r(26, 20, 12, 1, '#8a6a4a', 'F fn') + r(27, 19, 1, 3, '#8a6a4a', 'F fn') + r(31, 19, 1, 3, '#8a6a4a', 'F fn') + r(35, 19, 1, 3, '#8a6a4a', 'F fn') +
            '</svg>';
        return s;
    }
    var COL = {   // har holatda ranglar va quyosh/oy joyi
        kun: { sun: 'translate(60px,3px)', sunc: '#ffe14d', moon: 'translate(10px,-12px)', h1: '#8fb8e6', gr: '#f4f8ff', wl: '#efdcbd', rf: '#6b4f9c', wn: '#3a4a6b', tr: '#2f7a4a', fn: '#8a6a4a', sk: [1, 0, 0], st: 0, cls: 1 },
        tong: { sun: 'translate(46px,15px)', sunc: '#ff9a3c', moon: 'translate(10px,-12px)', h1: '#b77aa0', gr: '#ffe6d6', wl: '#f2c79a', rf: '#5a3d8a', wn: '#ffd66b', tr: '#3f6a4f', fn: '#7a4a3a', sk: [0, 1, 0], st: .35, cls: 0 },
        tun: { sun: 'translate(46px,34px)', sunc: '#ff7a2c', moon: 'translate(10px,3px)', h1: '#2c3a72', gr: '#a9b8dc', wl: '#6a6f9a', rf: '#2c2558', wn: '#ffd24a', tr: '#1f4a3a', fn: '#4a3a4a', sk: [0, 0, 1], st: 1, cls: 0 }
    };
    function lang() { var l = (root.lang || 'uz').slice(0, 2); return l === 'ru' ? 1 : l === 'en' ? 2 : 0; }
    function paint(t, m) {
        var c = COL[m], q = function (s) { return t.querySelectorAll(s); };
        var orb = t.querySelector('.orb');
        if (t.getAttribute('data-m') && t.getAttribute('data-m') !== m && orb) { orb.classList.remove('go'); void orb.offsetWidth; orb.classList.add('go'); }
        t.setAttribute('data-m', m);
        ['kun', 'tong', 'tun'].forEach(function (k, i) { [].forEach.call(q('.sk-' + k), function (e) { e.style.opacity = c.sk[i]; }); });
        [].forEach.call(q('.st'), function (e) { e.style.opacity = c.st; });
        [].forEach.call(q('.cls'), function (e) { e.style.opacity = c.cls; });
        [].forEach.call(q('.sun'), function (e) { e.style.transform = c.sun; });
        [].forEach.call(q('.moon'), function (e) { e.style.transform = c.moon; });
        [].forEach.call(q('.sunc rect'), function (e) { e.setAttribute('fill', c.sunc); });
        ['h1', 'gr', 'wl', 'rf', 'wn', 'tr', 'fn'].forEach(function (k) { [].forEach.call(q('.' + k), function (e) { e.setAttribute('fill', c[k]); }); });
        [].forEach.call(t.querySelectorAll('button'), function (b) { b.setAttribute('aria-checked', b.getAttribute('data-v') === m ? 'true' : 'false'); });
        var lab = t.parentNode && t.parentNode.querySelector('.btt-lab');
        if (lab) [].forEach.call(lab.children, function (s, i) { s.classList.toggle('on', MODES[i] === m); s.textContent = NAMES[MODES[i]][lang()]; });
    }
    var uid = 0;
    function build(host) {
        if (host.__btt) return; host.__btt = true;
        var small = host.hasAttribute('data-small'), withLab = host.hasAttribute('data-labels');
        var t = document.createElement('div');
        t.className = 'btt' + (small ? ' sm' : '');
        var hh = parseInt(host.getAttribute('data-h'), 10);
        if (hh > 20 && hh < 120) t.style.setProperty('--h', hh + 'px');
        t.setAttribute('role', 'radiogroup');
        t.setAttribute('aria-label', ['Mavzu', 'Тема', 'Theme'][lang()]);
        var snow = '';
        for (var i = 0; i < 7; i++) snow += '<i style="left:' + (8 + i * 13) + '%;animation-delay:' + (-i * .37).toFixed(2) + 's;animation-duration:' + (2.2 + (i % 3) * .5) + 's"></i>';
        t.innerHTML = '<div class="scn">' + scene('b' + (uid++)) + '</div><span class="orb">' + snow + '</span>' +
            MODES.map(function (m) { return '<button type="button" role="radio" data-v="' + m + '" aria-label="' + NAMES[m][lang()] + '">' + NAMES[m][0] + '</button>'; }).join('');
        [].forEach.call(t.querySelectorAll('button'), function (b) { b.addEventListener('click', function () { set(b.getAttribute('data-v')); }); });
        t.addEventListener('keydown', function (e) {
            var i = MODES.indexOf(get());
            if (e.key === 'ArrowRight' || e.key === 'ArrowDown') i = Math.min(2, i + 1);
            else if (e.key === 'ArrowLeft' || e.key === 'ArrowUp') i = Math.max(0, i - 1);
            else return;
            e.preventDefault(); set(MODES[i]); var b = t.querySelector('[data-v="' + MODES[i] + '"]'); if (b) b.focus();
        });
        // surib almashtirish (barmoq bilan)
        var x0 = null;
        t.addEventListener('pointerdown', function (e) { x0 = e.clientX; });
        t.addEventListener('pointerup', function (e) {
            if (x0 == null) return; var dx = e.clientX - x0; x0 = null;
            if (Math.abs(dx) > 24) { var i = MODES.indexOf(get()) + (dx > 0 ? 1 : -1); set(MODES[Math.max(0, Math.min(2, i))]); e.preventDefault(); }
        });
        host.innerHTML = '';
        if (withLab) {
            var w = document.createElement('div'); w.className = 'btt-wrap';
            var lb = document.createElement('div'); lb.className = 'btt-lab'; lb.innerHTML = '<span></span><span></span><span></span>';
            lb.style.setProperty('--h', (hh > 20 && hh < 120 ? hh : small ? 34 : 56) + 'px');
            w.appendChild(t); w.appendChild(lb); host.appendChild(w);
        } else host.appendChild(t);
        paint(t, get());
    }
    function mountAll() {
        if (!document.getElementById('btt-css')) {
            var st = document.createElement('style'); st.id = 'btt-css'; st.textContent = CSS; document.head.appendChild(st);
        }
        [].forEach.call(document.querySelectorAll('[data-theme-toggle]'), build);
    }
    window.BILOLS_THEME.mount = mountAll;
    if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', mountAll); else mountAll();
    // til almashsa — yozuvlar yangilansin
    new MutationObserver(function () { [].forEach.call(document.querySelectorAll('.btt'), function (t) { paint(t, get()); }); })
        .observe(root, { attributes: true, attributeFilter: ['lang'] });
})();
