/* 👤 Profil rasmi — sayt (index.html) va ilova (/app/) uchun umumiy.
   - Rasm tanlanadi, brauzerda 768px gacha kichraytiriladi (trafik kam), serverga yuboriladi.
   - Server rasmni 256×256 WEBP qilib qayta kodlaydi (EXIF/GPS o'chadi).
   - Manzil localStorage'da eslab qolinadi — keyingi ochilishda darhol ko'rinadi.
   Foydalanish:
     BilolsAvatar.init({ api: 'https://...', auth: function () { return { phone, password } } })
     BilolsAvatar.paint(el, name)   — el ichiga rasm yoki ismning bosh harfi
     BilolsAvatar.pick()            — fayl tanlash oynasi → Promise(url)
     BilolsAvatar.remove()          — Promise
     BilolsAvatar.refresh()         — serverdan joriy manzil
     BilolsAvatar.set(url)          — /api/balance javobidagi manzilni berish uchun
*/
(function () {
    'use strict';
    var KEY = 'bilols_avatar';
    var cfg = { api: 'https://bilolsai-api.onrender.com', auth: function () { return null; } };
    var els = [];          // [el, name] — rasm almashganda hammasi yangilanadi
    var busy = false;

    function ls(k, v) {
        try { if (v === undefined) return localStorage.getItem(k) || ''; if (v) localStorage.setItem(k, v); else localStorage.removeItem(k); } catch (e) { return ''; }
    }
    function full(u) { return !u ? '' : /^https?:/.test(u) ? u : cfg.api + u; }
    function current() { return ls(KEY); }

    function paintOne(el, name) {
        if (!el) return;
        var u = full(current());
        var img = el.querySelector(':scope > img.bav-img');
        if (u) {
            if (!img) { img = document.createElement('img'); img.className = 'bav-img'; img.alt = ''; img.decoding = 'async'; el.insertBefore(img, el.firstChild); }
            if (img.getAttribute('src') !== u) img.src = u;
            img.onerror = function () { img.remove(); el.classList.remove('bav-has'); };   // rasm o'chirilgan bo'lsa — bosh harf
            el.classList.add('bav-has');
        } else {
            if (img) img.remove();
            el.classList.remove('bav-has');
        }
        var ini = el.querySelector(':scope > .bav-ini');
        if (!ini) {
            // elementdagi oddiy matnni (bosh harf) .bav-ini ichiga olamiz — rasm bo'lsa yashiriladi
            ini = document.createElement('span'); ini.className = 'bav-ini';
            Array.prototype.slice.call(el.childNodes).forEach(function (n) { if (n.nodeType === 3) ini.appendChild(n); });
            el.appendChild(ini);
        }
        if (name !== undefined) ini.textContent = (String(name || 'B').trim().charAt(0) || 'B').toUpperCase();
    }
    function paintAll() { els = els.filter(function (x) { return x[0].isConnected; }); els.forEach(function (x) { paintOne(x[0]); }); }

    function paint(el, name) {
        if (!el) return;
        if (!els.some(function (x) { return x[0] === el; })) els.push([el, name]);
        paintOne(el, name);
    }

    function set(u) {
        u = u || '';
        if (u === current()) return;
        ls(KEY, u); paintAll();
        try { window.dispatchEvent(new CustomEvent('bilols-avatar', { detail: { url: full(u) } })); } catch (e) {}
    }

    function post(op, extra) {
        var a = cfg.auth();
        if (!a) return Promise.reject(new Error('Avval hisobingizga kiring'));
        return fetch(cfg.api + '/api/avatar/' + op, {
            method: 'POST', headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(Object.assign({}, a, extra || {}))
        }).then(function (r) {
            return r.json().catch(function () { return {}; }).then(function (j) {
                if (!r.ok || !j.success) throw new Error(j.error || (r.status === 403 ? 'Qaytadan kiring' : 'Server xatosi'));
                return j;
            });
        });
    }

    function readAsDataURL(blob) {
        return new Promise(function (ok, no) { var fr = new FileReader(); fr.onload = function () { ok(fr.result); }; fr.onerror = no; fr.readAsDataURL(blob); });
    }

    // Brauzerda kichraytirish. Brauzer ocholmaydigan format (masalan Chrome'da HEIC) — fayl o'zicha yuboriladi, server ochadi.
    function shrink(file) {
        return new Promise(function (ok) {
            var url = URL.createObjectURL(file), im = new Image();
            im.onload = function () {
                try {
                    var m = 768, s = Math.min(1, m / Math.max(im.naturalWidth, im.naturalHeight));
                    var c = document.createElement('canvas');
                    c.width = Math.max(1, Math.round(im.naturalWidth * s)); c.height = Math.max(1, Math.round(im.naturalHeight * s));
                    var g = c.getContext('2d'); g.fillStyle = '#fff'; g.fillRect(0, 0, c.width, c.height);
                    g.drawImage(im, 0, 0, c.width, c.height);
                    URL.revokeObjectURL(url);
                    ok(c.toDataURL('image/jpeg', 0.88));
                } catch (e) { URL.revokeObjectURL(url); ok(null); }
            };
            im.onerror = function () { URL.revokeObjectURL(url); ok(null); };
            im.src = url;
        }).then(function (d) {
            if (d) return d;
            if (file.size > 5 * 1024 * 1024) throw new Error('Rasm juda katta (5 MB gacha)');
            return readAsDataURL(file);
        });
    }

    function upload(file) {
        if (!file) return Promise.reject(new Error('Rasm tanlanmadi'));
        if (busy) return Promise.reject(new Error('Yuklanmoqda…'));
        if (file.type && !/^image\//.test(file.type) && !/\.(heic|heif)$/i.test(file.name || '')) return Promise.reject(new Error('Faqat rasm tanlang'));
        busy = true;
        els.forEach(function (x) { x[0].classList.add('bav-busy'); });
        return shrink(file).then(function (d) { return post('set', { image: d }); })
            .then(function (j) { set(j.avatar || ''); return full(j.avatar); })
            .finally(function () { busy = false; els.forEach(function (x) { x[0].classList.remove('bav-busy'); }); });
    }

    function pick() {
        return new Promise(function (ok, no) {
            var inp = document.createElement('input');
            inp.type = 'file'; inp.accept = 'image/*,.heic,.heif'; inp.style.display = 'none';
            inp.onchange = function () { var f = inp.files && inp.files[0]; inp.remove(); if (!f) return no(new Error('')); upload(f).then(ok, no); };
            document.body.appendChild(inp); inp.click();
        });
    }

    function remove() { return post('delete').then(function () { set(''); }); }
    function refresh() { return post('get').then(function (j) { set(j.avatar || ''); return full(j.avatar); }).catch(function () {}); }

    // Hisobdan chiqilganda — eski rasm keyingi foydalanuvchiga ko'rinmasin
    window.addEventListener('storage', function (e) { if (e.key === KEY) paintAll(); });

    var css = document.createElement('style');
    css.textContent =
        '.bav-has{position:relative;overflow:hidden}' +
        '.bav-has>.bav-ini{visibility:hidden}' +
        '.bav-img{position:absolute;inset:0;z-index:1;width:100%;height:100%;object-fit:cover;border-radius:inherit;display:block}' +
        '.me-ava-edit{cursor:pointer;position:relative}' +
        '.bav-busy{opacity:.55;transition:opacity .2s}' +
        '.bav-busy::after{content:"";position:absolute;inset:25%;border-radius:50%;border:2px solid rgba(255,255,255,.9);border-top-color:transparent;animation:bavSpin .8s linear infinite}' +
        '@keyframes bavSpin{to{transform:rotate(360deg)}}';
    (document.head || document.documentElement).appendChild(css);

    window.BilolsAvatar = {
        init: function (o) { Object.assign(cfg, o || {}); return this; },
        paint: paint, pick: pick, upload: upload, remove: remove, refresh: refresh, set: set,
        url: function () { return full(current()); },
        clear: function () { ls(KEY, ''); paintAll(); }
    };
})();
