/* Bilols AI — qishki bezak. Saytning dizayniga tegmaydi, faqat ustidan qo'shadi:
   1) qalin qor yog'ishi (faqat transform animatsiyasi — telefon qotmaydi, bosishlarga xalaqit bermaydi);
   2) ekran pastida qor asta-sekin yig'iladi (sahifalar orasida ham saqlanadi) — «Qorni tozalash» tugmasi tozalaydi;
   3) avatar va logolar ustida Qorbobo qalpoqchasi (yangi paydo bo'lganlariga ham avtomatik);
   4) «Qorni o'chirish» tugmasi — tanlov saqlanadi, kichik qor parchasi tugmasi bilan qayta yoqiladi.
   Iframe ichida (bosh sahifadagi landing) faqat qalpoqcha qo'yiladi — qor ota sahifadan yog'adi.
   «Harakatni kamaytirish» yoqilgan qurilmada qor yog'maydi, qalpoqcha qoladi. */
(function () {
    if (window.__bilolsSnow) return; window.__bilolsSnow = 1;

    var inFrame = false;
    try { inFrame = window.self !== window.top; } catch (e) { inFrame = true; }
    var reduce = !!(window.matchMedia && matchMedia('(prefers-reduced-motion: reduce)').matches);

    function ls(k, v) {
        try { if (v === undefined) return localStorage.getItem(k); localStorage.setItem(k, v); } catch (e) { return null; }
    }

    /* ---------------- Qalpoqcha ---------------- */
    var HAT_TARGETS = [
        '.avatar', '.sp-ava', '.sh-ava', '.qrx-ava', '.cg-ava', '.me-ava', '.dr-ava', '#tb-me',
        '.pm-mark', '.pd-logo', '.auth-logo', '.auth-logo-mini', '.landing-logo', '.au-logo',
        '.mark', '.brand > .logo', '.auth-card',
        '.lp-brand > img', 'img.logo', '.brand > img', '.top > img', '.top-in > .brand', 'main > header > img', '.au-sd-brand > img', '.ui.brand > img', '.splash-logo', '.au-logo > img'
    ].join(',');
    var HAT_SVG =
        '<svg viewBox="0 0 100 74" xmlns="http://www.w3.org/2000/svg">' +
        '<path d="M10 58 C16 32 36 8 62 8 C80 8 92 20 92 38 C86 30 78 28 72 33 C68 42 70 51 74 58 Z" fill="#d7262c"/>' +
        '<path d="M44 12 C58 8 78 10 88 26 C80 22 70 24 64 30 C60 22 54 16 44 12 Z" fill="#ff5a52" opacity=".55"/>' +
        '<path d="M10 58 C16 32 36 8 62 8 C46 16 34 34 30 58 Z" fill="#a8141b" opacity=".45"/>' +
        '<rect x="2" y="52" width="80" height="18" rx="9" fill="#ffffff"/>' +
        '<rect x="2" y="61" width="80" height="9" rx="4.5" fill="#dfe8f3"/>' +
        '<circle cx="90" cy="40" r="9" fill="#ffffff"/><circle cx="92" cy="43" r="5" fill="#e3ebf5"/>' +
        '</svg>';

    function hatOne(el) {
        if (!el || el.nodeType !== 1 || el.__bsHat) return;
        if (el.tagName === 'A' && el.querySelector('img')) return;   // logosi rasm bo'lsa — qalpoqcha rasmning o'ziga
        if (el.tagName === 'IMG') {   // rasmga bola element qo'shib bo'lmaydi — o'rab olamiz
            el.__bsHat = 1;
            if (el.parentNode && el.parentNode.classList && el.parentNode.classList.contains('bs-imgw')) return;
            var w = document.createElement('span'); w.className = 'bs-imgw';
            el.parentNode.insertBefore(w, el); w.appendChild(el);
            el = w;
        }
        if (el.classList.contains('auth-card')) el.classList.add('bs-big');
        else if (el.offsetWidth >= 72 && el.offsetHeight >= 72) el.classList.add('bs-lg');
        el.__bsHat = 1;
        addHat(el);
    }
    function addHat(el) {
        var cs = getComputedStyle(el);
        if (cs.position === 'static') el.style.position = 'relative';
        if (cs.overflow !== 'visible') el.style.overflow = 'visible';
        var h = document.createElement('span');
        h.className = 'bs-hat'; h.setAttribute('aria-hidden', 'true');
        h.innerHTML = HAT_SVG;
        el.appendChild(h);
    }
    function hatAll(root) {
        try {
            if (root.matches && root.matches(HAT_TARGETS)) hatOne(root);
            var list = (root.querySelectorAll ? root.querySelectorAll(HAT_TARGETS) : []);
            for (var i = 0; i < list.length; i++) hatOne(list[i]);
        } catch (e) {}
    }

    /* ---------------- Qor ---------------- */
    var FLAKE = "url(\"data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke-linecap='round'%3E%3Cg id='a'%3E%3Cpath d='M12 2v20M3.3 7l17.4 10M3.3 17L20.7 7M12 2l-2 2.5M12 2l2 2.5M12 22l-2-2.5M12 22l2-2.5M3.3 7l.4 3.1M3.3 7l2.9-1.2M20.7 17l-.4-3.1M20.7 17l-2.9 1.2M3.3 17l2.9 1.2M3.3 17l.4-3.1M20.7 7l-2.9-1.2M20.7 7l-.4 3.1' stroke='%2378a6d6' stroke-opacity='.55' stroke-width='3.4'/%3E%3Cpath d='M12 2v20M3.3 7l17.4 10M3.3 17L20.7 7M12 2l-2 2.5M12 2l2 2.5M12 22l-2-2.5M12 22l2-2.5M3.3 7l.4 3.1M3.3 7l2.9-1.2M20.7 17l-.4-3.1M20.7 17l-2.9 1.2M3.3 17l2.9 1.2M3.3 17l.4-3.1M20.7 7l-2.9-1.2M20.7 7l-.4 3.1' stroke='white' stroke-width='2'/%3E%3C/g%3E%3C/svg%3E\")";
    var ICON_BROOM = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M19 3 11.5 10.5"/><path d="M9.5 9.5l5 5-2.5 6.5c-3-.5-7-3-9.5-6.5z"/><path d="M6 16.5l2-2M8.5 19l2-2"/></svg>';
    var ICON_FLAKE = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M12 2v20M3.3 7l17.4 10M3.3 17L20.7 7"/></svg>';
    var ICON_OFF = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" aria-hidden="true"><path d="M12 2v20M3.3 7l17.4 10M3.3 17L20.7 7"/><path d="M3 3l18 18" stroke-width="2.6"/></svg>';

    var css =
        '.bs-hat{position:absolute;left:-6%;top:-42%;width:88%;max-width:64px;min-width:16px;pointer-events:none;z-index:3;' +
        'transform:rotate(-16deg);transform-origin:30% 90%;filter:drop-shadow(0 2px 2px rgba(0,0,0,.25));line-height:0}' +
        '.bs-hat svg{display:block;width:100%;height:auto}' +
        '.bs-imgw{position:relative;display:inline-block;line-height:0;vertical-align:middle}' +
        '.bs-imgw>img{display:block}' +
        '.bs-lg>.bs-hat{width:70%;max-width:none;left:-8%;top:-24%}' +
        '.bs-big>.bs-hat{width:42px;max-width:none;left:4px;top:3px}' +
        '#bilols-snow{position:fixed;inset:0;overflow:hidden;pointer-events:none;z-index:2147483000;contain:strict}' +
        '#bilols-snow i{position:absolute;top:-30px;display:block;will-change:transform;animation:bsFall linear infinite}' +
        '#bilols-snow i.d{border-radius:50%;background:radial-gradient(circle,#fff 55%,rgba(150,185,225,.7) 72%,rgba(150,185,225,0) 100%)}' +
        '#bilols-snow i.f{background:' + FLAKE + ' center/contain no-repeat}' +
        '@keyframes bsFall{0%{transform:translate3d(0,0,0) rotate(0)}25%{transform:translate3d(var(--sx),27vh,0) rotate(90deg)}' +
        '50%{transform:translate3d(0,55vh,0) rotate(180deg)}75%{transform:translate3d(calc(var(--sx)*-1),82vh,0) rotate(270deg)}' +
        '100%{transform:translate3d(0,calc(100vh + 40px),0) rotate(360deg)}}' +
        '#bilols-drift{position:fixed;left:0;right:0;bottom:0;height:var(--bs-max);pointer-events:none;z-index:2147482999;' +
        'transform:translate3d(0,calc((1 - var(--bs-lv,0)) * 100%),0);transition:transform 2.8s linear;will-change:transform;-webkit-backface-visibility:hidden;backface-visibility:hidden}' +
        '#bilols-drift svg{position:absolute;left:0;top:-38px;width:100%;height:40px;display:block}' +
        '#bilols-drift .b{position:absolute;inset:0;background:linear-gradient(180deg,#ffffff 0%,#f1f6fc 55%,#dbe7f4 100%);' +
        'box-shadow:inset 0 10px 18px -10px rgba(140,175,215,.7)}' +
        '#bilols-drift.sweep{transition:transform .85s cubic-bezier(.55,.05,.35,1)!important;' +
        'transform:translate3d(calc(100% + 90px),calc((1 - var(--bs-lv,0)) * 100%),0)!important}' +
        '#bilols-drift .bs-broom{position:absolute;left:-78px;bottom:0;width:72px;height:72px;color:#9a6a3a;opacity:0;transition:opacity .15s}' +
        '#bilols-drift.sweep .bs-broom{opacity:1}' +
        '#bilols-drift .bs-broom svg{width:100%;height:100%;transform:rotate(-24deg)}' +
        '#bilols-ctl{position:fixed;left:12px;z-index:2147483001;display:flex;gap:8px;align-items:center;' +
        'bottom:max(var(--bs-ctlmin,88px),calc(var(--bs-lv,0) * var(--bs-max) + 14px));transition:bottom 2.8s linear;font:600 14px/1 system-ui,-apple-system,"Segoe UI",sans-serif}' +
        '#bilols-ctl button{display:inline-flex;align-items:center;gap:7px;min-height:40px;min-width:40px;padding:0 12px;border-radius:999px;cursor:pointer;' +
        'border:1px solid rgba(160,190,225,.55);background:rgba(15,28,52,.94);color:#eaf3ff;box-shadow:0 4px 12px -6px rgba(0,0,0,.6);' +
        'font:inherit;-webkit-tap-highlight-color:transparent;touch-action:manipulation}' +
        '#bilols-ctl button:hover{background:rgba(25,45,82,.92)}' +
        '#bilols-ctl button:focus-visible{outline:3px solid #9cc0ff;outline-offset:2px}' +
        '#bilols-ctl button.ic{padding:0;justify-content:center}' +
        '#bilols-ctl svg{width:18px;height:18px;flex:none}' +
        '#bilols-ctl .clean[hidden]{display:none}' +
        '#bilols-ctl.off button.ic{opacity:.55}' +
        '#bilols-ctl.off button.ic:hover{opacity:1}' +
        'html.bs-paused #bilols-snow i{animation-play-state:paused}' +
        'html.bs-typing #bilols-drift{transition:transform .3s ease-in!important;transform:translate3d(0,100%,0)!important}' +
        'html.bs-typing #bilols-ctl{visibility:hidden}' +
        '@media print{#bilols-snow,#bilols-drift,#bilols-ctl,.bs-hat{display:none!important}}';

    var DUR = 4 * 60 * 1000;  // ekran pastini to'liq qor bosishi uchun vaqt (4 daqiqa)
    var snowBox, drift, ctl, cleanBtn, offBtn, timer;

    function level() {
        var t = Number(ls('bilols_snow_clean') || 0);
        if (!t) { t = Date.now(); ls('bilols_snow_clean', String(t)); }
        return Math.max(0, Math.min(1, (Date.now() - t) / DUR));
    }
    function setLevel() {
        layout();
        var lv = level();
        document.documentElement.style.setProperty('--bs-lv', lv.toFixed(3));
        if (cleanBtn) cleanBtn.hidden = lv < 0.12;
    }
    function maxDrift() {
        var h = window.innerHeight || 800;
        return Math.round(Math.min(h * 0.28, 260));
    }
    var EDIT = 'input:not([type=hidden]):not([type=checkbox]):not([type=radio]):not([type=range]):not([type=file]),textarea,[contenteditable="true"]';
    function isEdit(el) { try { return !!(el && el.matches && el.matches(EDIT)); } catch (e) { return false; } }
    // Pastda yozish maydoni bo'lsa (AI chat), qor uni to'smasin: uyum maydondan pastda qoladi, tugmalar undan yuqorida
    function layout() {
        var h = window.innerHeight || 800, top = h, bottom = h, list = document.querySelectorAll(EDIT);
        for (var i = 0; i < list.length; i++) {
            var el = list[i];
            if (!el.offsetParent && getComputedStyle(el).position !== 'fixed') continue;
            var r = el.getBoundingClientRect();
            if (r.width < 60 || r.height < 14 || r.bottom <= 0 || r.top >= h || r.top < h * 0.5) continue;
            if (r.top < top) { top = r.top; bottom = r.bottom; }
        }
        var md = maxDrift(), ctlMin = 88;
        if (top < h) { md = Math.max(0, Math.min(md, Math.round(h - bottom - 14))); ctlMin = Math.round(h - top + 12); }
        var st = document.documentElement.style;
        st.setProperty('--bs-max', md + 'px');
        st.setProperty('--bs-ctlmin', ctlMin + 'px');
    }

    function makeFlakes() {
        snowBox = document.createElement('div'); snowBox.id = 'bilols-snow'; snowBox.setAttribute('aria-hidden', 'true');
        var w = window.innerWidth || 1024;
        var n = w < 600 ? 48 : (w < 1100 ? 72 : 100);
        var weak = (navigator.hardwareConcurrency || 8) <= 4 || (navigator.deviceMemory || 4) <= 2;
        if (weak) n = Math.round(n * 0.5);   // eski/kuchsiz telefon — qor kamroq, qotmaydi
        var html = '';
        for (var i = 0; i < n; i++) {
            var flake = Math.random() < 0.4;
            var s = flake ? 10 + Math.random() * 12 : 3 + Math.random() * 5;
            var dur = 7 + Math.random() * 11;
            html += '<i class="' + (flake ? 'f' : 'd') + '" style="left:' + (Math.random() * 100).toFixed(2) + '%;width:' + s.toFixed(1) +
                'px;height:' + s.toFixed(1) + 'px;opacity:' + (0.55 + Math.random() * 0.45).toFixed(2) + ';--sx:' + (10 + Math.random() * 34).toFixed(0) +
                'px;animation-duration:' + dur.toFixed(1) + 's;animation-delay:' + (-Math.random() * dur).toFixed(1) + 's"></i>';
        }
        snowBox.innerHTML = html;
        document.body.appendChild(snowBox);
    }
    function makeDrift() {
        drift = document.createElement('div'); drift.id = 'bilols-drift'; drift.setAttribute('aria-hidden', 'true');
        drift.innerHTML = '<svg viewBox="0 0 1200 40" preserveAspectRatio="none"><path d="M0 40 Q40 18 90 24 Q150 4 220 20 Q280 8 340 22 Q410 2 480 19 Q540 8 610 23 Q680 4 750 20 Q810 10 880 24 Q950 2 1020 19 Q1090 8 1150 22 Q1180 16 1200 20 V40 Z" fill="#ffffff"/></svg><div class="b"></div><div class="bs-broom">' + ICON_BROOM + '</div>';
        document.body.appendChild(drift);
    }
    function removeSnow() {
        if (snowBox) { snowBox.remove(); snowBox = null; }
        if (drift) { drift.remove(); drift = null; }
        clearInterval(timer);
    }
    function startSnow() {
        if (reduce) return;
        if (!snowBox) makeFlakes();
        if (!drift) makeDrift();
        setLevel();
        clearInterval(timer);
        timer = setInterval(setLevel, 3000);
    }
    var sweeping = false;
    function clean() {
        if (!drift || sweeping) return;
        sweeping = true; cleanBtn.disabled = true;
        // keyingi kadrda boshlaymiz — brauzer qatlamni tayyorlab ulgursin (eski telefonda «sakrash» bo'lmaydi)
        requestAnimationFrame(function () {
            drift.classList.add('sweep');
            var done = false;
            function end() {
                if (done) return; done = true;
                ls('bilols_snow_clean', String(Date.now()));
                drift.style.transition = 'none';
                drift.classList.remove('sweep');
                setLevel();
                void drift.offsetWidth;
                drift.style.transition = '';
                sweeping = false; cleanBtn.disabled = false;
            }
            drift.addEventListener('transitionend', function te(e) {
                if (e.target === drift && e.propertyName === 'transform') { drift.removeEventListener('transitionend', te); end(); }
            });
            setTimeout(end, 1100);   // transitionend kelmasa ham
        });
    }
    function render(on) {
        ctl.classList.toggle('off', !on);
        offBtn.innerHTML = on ? ICON_OFF : ICON_FLAKE;
        offBtn.setAttribute('aria-label', on ? "Qorni o'chirish" : 'Qorni yoqish');
        offBtn.title = on ? "Qorni o'chirish" : 'Qorni yoqish';
        if (on) startSnow(); else { removeSnow(); cleanBtn.hidden = true; }
    }
    function makeControls() {
        ctl = document.createElement('div'); ctl.id = 'bilols-ctl';
        cleanBtn = document.createElement('button'); cleanBtn.type = 'button'; cleanBtn.className = 'clean';
        cleanBtn.innerHTML = ICON_BROOM + '<span>Qorni tozalash</span>'; cleanBtn.hidden = true;
        cleanBtn.addEventListener('click', clean);
        offBtn = document.createElement('button'); offBtn.type = 'button'; offBtn.className = 'ic';
        offBtn.addEventListener('click', function () {
            var on = ctl.classList.contains('off');
            ls('bilols_snow', on ? '1' : '0');
            render(on);
        });
        ctl.appendChild(cleanBtn); ctl.appendChild(offBtn);
        document.body.appendChild(ctl);
    }

    function start() {
        var st = document.createElement('style'); st.id = 'bilols-snow-css'; st.textContent = css;
        document.head.appendChild(st);
        hatAll(document.body);
        new MutationObserver(function (ms) {
            for (var i = 0; i < ms.length; i++) {
                var t = ms[i].target;
                // textContent bilan bosh harf yangilansa qalpoqcha o'chib ketadi — qaytaramiz
                if (t && t.__bsHat && !t.querySelector(':scope > .bs-hat')) addHat(t);
                var a = ms[i].addedNodes;
                for (var j = 0; j < a.length; j++) if (a[j].nodeType === 1 && a[j].className !== 'bs-hat') hatAll(a[j]);
            }
        }).observe(document.body, { childList: true, subtree: true });

        if (inFrame || reduce) return;
        layout();
        window.addEventListener('resize', layout);
        var root = document.documentElement, tOut;
        document.addEventListener('focusin', function (e) {
            if (isEdit(e.target)) { clearTimeout(tOut); root.classList.add('bs-typing'); }
        });
        document.addEventListener('focusout', function () {
            clearTimeout(tOut);
            tOut = setTimeout(function () { if (!isEdit(document.activeElement)) { root.classList.remove('bs-typing'); layout(); } }, 250);
        });
        makeControls();
        render(ls('bilols_snow') !== '0');
        document.addEventListener('visibilitychange', function () {
            document.documentElement.classList.toggle('bs-paused', document.hidden);
        });
    }
    if (document.body) start(); else document.addEventListener('DOMContentLoaded', start);
})();
