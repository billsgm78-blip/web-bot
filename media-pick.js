/* Bilols AI — e'lon / start rasmi uchun rasm tanlagich (Control va yordamchi panel).
   Rasm, GIF yoki MP4: tugma, sudrab tashlash yoki Ctrl+V. Rasm tanlangan formatga (gorizontal / vertikal / kvadrat) qirqiladi.
   MediaPick({ title, caption: () => matn, head: 'CEO' | 'HELPER' | '', compact }) →
     { el, get(): Promise<{media, mw, mh, thumb}|null>, clear(), has() } */
(function () {
    if (window.MediaPick) return;
    var CSS = '' +
        '.mp{display:flex;flex-direction:column;gap:12px}' +
        '.mp-drop{position:relative;border:1.5px dashed rgba(127,140,170,.45);border-radius:14px;padding:18px;display:flex;align-items:center;gap:14px;cursor:pointer;transition:border-color .2s,background .2s;background:rgba(127,140,170,.06)}' +
        '.mp-drop:hover,.mp-drop.over{border-color:#6d7cff;background:rgba(109,124,255,.09)}' +
        '.mp-drop:focus-visible{outline:2px solid #6d7cff;outline-offset:2px}' +
        '.mp-ico{flex:none;width:44px;height:44px;border-radius:12px;display:grid;place-items:center;background:linear-gradient(135deg,#6d7cff,#a855f7);color:#fff}' +
        '.mp-t{font-weight:700;font-size:14.5px}' +
        '.mp-s{font-size:12.5px;opacity:.68;margin-top:3px;line-height:1.45}' +
        '.mp-kbd{display:inline-block;padding:1px 6px;border-radius:6px;border:1px solid rgba(127,140,170,.45);font:600 11px/1.5 ui-monospace,monospace}' +
        '.mp-fmt{display:flex;flex-wrap:wrap;gap:6px}' +
        '.mp-fmt button{display:inline-flex;align-items:center;gap:7px;height:34px;padding:0 12px;border-radius:999px;border:1px solid rgba(127,140,170,.35);background:transparent;color:inherit;font-family:inherit;font-weight:600;font-size:12.5px;line-height:1;cursor:pointer;transition:all .18s}' +
        '.mp-fmt button.on{background:#6d7cff;border-color:#6d7cff;color:#fff}' +
        '.mp-fmt button:disabled{opacity:.4;cursor:not-allowed}' +
        '.mp-fmt i{display:inline-block;border:1.6px solid currentColor;border-radius:2px}' +
        '.mp-row{display:flex;gap:16px;align-items:flex-start;flex-wrap:wrap}' +
        '.mp-tg{flex:1 1 260px;max-width:340px;border-radius:16px;padding:14px;background:linear-gradient(160deg,#2b5278 0%,#1e3a5a 100%)}' +
        '.mp-bub{background:#fff;color:#111;border-radius:14px 14px 14px 4px;overflow:hidden;box-shadow:0 2px 10px rgba(0,0,0,.18);animation:mpIn .3s ease}' +
        '.mp-bub img,.mp-bub video{display:block;width:100%;max-height:420px;object-fit:cover;background:#dfe6ee}' +
        '.mp-cap{padding:9px 12px 10px;font-size:13.5px;line-height:1.45;white-space:pre-wrap;word-break:break-word;max-height:220px;overflow:auto}' +
        '.mp-cap b{display:block;margin-bottom:6px}' +
        '.mp-cap em{display:block;margin-top:8px;color:#6b7280;font-size:12.5px}' +
        '.mp-meta{flex:1 1 180px;display:flex;flex-direction:column;gap:8px;font-size:13px}' +
        '.mp-chip{display:inline-flex;align-items:center;gap:6px;padding:5px 10px;border-radius:999px;background:rgba(127,140,170,.12);font-size:12.5px;width:max-content;max-width:100%}' +
        '.mp-x{height:34px;padding:0 14px;border-radius:10px;border:1px solid rgba(239,68,68,.45);background:transparent;color:#ef4444;font-family:inherit;font-weight:600;font-size:13px;cursor:pointer;width:max-content}' +
        '.mp-err{color:#ef4444;font-size:13px}' +
        '.mp-pre{display:inline-flex;align-items:center;gap:10px;height:40px;padding:0 14px 0 6px;border-radius:12px;border:1px solid rgba(127,140,170,.35);background:transparent;color:inherit;font-family:inherit;font-weight:600;font-size:13px;cursor:pointer;width:max-content;transition:all .18s}' +
        '.mp-pre:hover{border-color:#6d7cff}.mp-pre.on{border-color:#6d7cff;background:rgba(109,124,255,.12)}' +
        '.mp-pre video{width:48px;height:28px;border-radius:7px;object-fit:cover;background:#1e3a5a}' +
        '.mp-pre img{width:48px;height:28px;border-radius:7px;object-fit:cover;background:#1e3a5a}' +
        '.sl{display:flex;flex-direction:column;gap:12px}' +
        '.sl-h{display:flex;align-items:baseline;justify-content:space-between;gap:10px;font-weight:700;font-size:15px}' +
        '.sl-h small{font-weight:500;opacity:.65;font-size:12.5px}' +
        '.sl-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:10px}' +
        '.sl-c{position:relative;border-radius:14px;overflow:hidden;border:2px solid rgba(127,140,170,.28);background:rgba(127,140,170,.08);cursor:pointer;text-align:left;padding:0;color:inherit;font-family:inherit;transition:border-color .2s,transform .2s}' +
        '.sl-c:hover{border-color:#6d7cff;transform:translateY(-2px)}' +
        '.sl-c.on{border-color:#22c55e;box-shadow:0 0 0 3px rgba(34,197,94,.18)}' +
        '.sl-c video,.sl-c img{display:block;width:100%;aspect-ratio:16/9;object-fit:contain;background:#0b0e14}' +
        '.sl-c .sl-m{display:flex;align-items:center;justify-content:space-between;gap:6px;padding:7px 9px;font-size:12px}' +
        '.sl-c .sl-b{position:absolute;top:7px;left:7px;padding:3px 8px;border-radius:999px;background:#22c55e;color:#fff;font-size:11.5px;font-weight:700}' +
        '.sl-c .sl-d{flex:none;width:28px;height:28px;border-radius:8px;border:1px solid rgba(239,68,68,.45);background:transparent;color:#ef4444;cursor:pointer;font-size:13px}' +
        '.sl-c.busy{opacity:.55;pointer-events:none}' +
        '.sl-btns{display:flex;flex-wrap:wrap;gap:8px}' +
        '.sl-btns button{height:40px;padding:0 16px;border-radius:11px;border:0;background:#6d7cff;color:#fff;font-family:inherit;font-weight:700;font-size:13.5px;cursor:pointer}' +
        '.sl-btns button.g{background:transparent;border:1px solid rgba(127,140,170,.4);color:inherit}' +
        '.sl-btns button:disabled{opacity:.5;cursor:wait}' +
        '.mp-hide{display:none!important}' +
        '@keyframes mpIn{from{opacity:0;transform:translateY(6px) scale(.98)}to{opacity:1;transform:none}}';
    var st = document.createElement('style'); st.textContent = CSS; document.head.appendChild(st);

    // Video sifatida ochishga urinadi; bo'lmasa (rasm bo'lsa) — <img>
    function mediaEl(src, cls) {
        var v = document.createElement('video');
        v.muted = true; v.autoplay = true; v.loop = true; v.playsInline = true; v.setAttribute('playsinline', ''); v.setAttribute('muted', '');
        if (cls) v.className = cls;
        v.onerror = function () { var im = document.createElement('img'); im.alt = ''; im.src = src; if (cls) im.className = cls; if (v.parentNode) v.parentNode.replaceChild(im, v); };
        v.src = src;
        return v;
    }
    window.MediaPickEl = mediaEl;

    var FMTS = [
        ['orig', 'Asl holicha', 0, '<i style="width:12px;height:10px"></i>'],
        ['h', 'Gorizontal 16:9', 16 / 9, '<i style="width:16px;height:9px"></i>'],
        ['v', 'Vertikal 9:16', 9 / 16, '<i style="width:9px;height:16px"></i>'],
        ['sq', 'Kvadrat 1:1', 1, '<i style="width:12px;height:12px"></i>']
    ];
    var MAX_ANIM = 30 * 1024 * 1024;
    var pickers = [];
    function el(tag, cls, html) { var e = document.createElement(tag); if (cls) e.className = cls; if (html != null) e.innerHTML = html; return e; }
    function esc(s) { return String(s || '').replace(/[&<>]/g, function (c) { return { '&': '&amp;', '<': '&lt;', '>': '&gt;' }[c]; }); }
    function readURL(f) { return new Promise(function (ok, no) { var r = new FileReader(); r.onload = function () { ok(r.result); }; r.onerror = no; r.readAsDataURL(f); }); }
    function loadImg(src) { return new Promise(function (ok, no) { var i = new Image(); i.onload = function () { ok(i); }; i.onerror = function () { no(new Error('Rasm ochilmadi')); }; i.src = src; }); }
    function kb(n) { return n > 1048576 ? (n / 1048576).toFixed(1) + ' MB' : Math.max(1, Math.round(n / 1024)) + ' KB'; }

    // Ctrl+V: ko'rinib turgan oxirgi tanlagichga tushadi (matn maydoniga matn yopishtirilsa — tegilmaydi)
    document.addEventListener('paste', function (e) {
        var items = (e.clipboardData && e.clipboardData.items) || [];
        var file = null;
        for (var i = 0; i < items.length; i++) if (items[i].kind === 'file' && /^(image\/|video\/mp4)/.test(items[i].type)) { file = items[i].getAsFile(); break; }
        if (!file) return;
        for (var k = pickers.length - 1; k >= 0; k--) {
            var p = pickers[k];
            if (p.root.isConnected && p.root.offsetParent !== null) { e.preventDefault(); p.take(file); return; }
        }
    });

    window.MediaPick = function (opt) {
        opt = opt || {};
        var state = { file: null, url: '', anim: false, img: null, fmt: 'orig', size: 0 };
        var root = el('div', 'mp');
        var input = el('input'); input.type = 'file'; input.accept = 'image/jpeg,image/png,image/webp,image/gif,video/mp4'; input.className = 'mp-hide';
        var drop = el('div', 'mp-drop',
            '<div class="mp-ico"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="3" width="18" height="18" rx="3"/><circle cx="8.5" cy="8.5" r="1.8"/><path d="m21 15-5-5L5 21"/></svg></div>' +
            '<div><div class="mp-t">' + esc(opt.title || "Rasm qo'shish") + '</div><div class="mp-s">Bosing, sudrab tashlang yoki <span class="mp-kbd">Ctrl</span> + <span class="mp-kbd">V</span> · JPG, PNG, GIF, MP4 (30 MB gacha)</div></div>');
        drop.tabIndex = 0; drop.setAttribute('role', 'button');
        var fmt = el('div', 'mp-fmt');
        var row = el('div', 'mp-row mp-hide');
        var tg = el('div', 'mp-tg'), bub = el('div', 'mp-bub'); tg.appendChild(bub);
        var meta = el('div', 'mp-meta');
        var err = el('div', 'mp-err mp-hide');
        row.appendChild(tg); row.appendChild(meta);
        root.appendChild(input); root.appendChild(drop);
        var preBtn = null;
        if (opt.preset) {   // tayyor shablon: botdagi /start animatsiyasi
            preBtn = el('button', 'mp-pre', esc(opt.preset.label || 'Start animatsiyasi'));
            preBtn.insertBefore(mediaEl(opt.preset.src), preBtn.firstChild);
            preBtn.type = 'button';
            preBtn.onclick = function () {
                showErr('');
                state.file = { type: 'video/mp4', preset: true }; state.url = opt.preset.src; state.img = null; state.anim = true; state.size = 0; state.fmt = 'orig';
                paintFmt(); render();
            };
            root.appendChild(preBtn);
        }
        root.appendChild(err); root.appendChild(fmt); root.appendChild(row);

        FMTS.forEach(function (f) {
            var b = el('button', f[0] === state.fmt ? 'on' : '', f[3] + esc(f[1])); b.type = 'button'; b.dataset.f = f[0];
            b.onclick = function () { if (b.disabled) return; state.fmt = f[0]; paintFmt(); render(); };
            fmt.appendChild(b);
        });
        function paintFmt() {
            [].forEach.call(fmt.children, function (b) { b.classList.toggle('on', b.dataset.f === state.fmt); b.disabled = state.anim && b.dataset.f !== 'orig'; });
        }

        drop.onclick = function () { input.click(); };
        drop.onkeydown = function (e) { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); input.click(); } };
        input.onchange = function () { if (input.files[0]) take(input.files[0]); input.value = ''; };
        ['dragenter', 'dragover'].forEach(function (t) { drop.addEventListener(t, function (e) { e.preventDefault(); drop.classList.add('over'); }); });
        ['dragleave', 'drop'].forEach(function (t) { drop.addEventListener(t, function (e) { e.preventDefault(); drop.classList.remove('over'); }); });
        drop.addEventListener('drop', function (e) { var f = e.dataTransfer.files && e.dataTransfer.files[0]; if (f) take(f); });

        function showErr(t) { err.textContent = t || ''; err.classList.toggle('mp-hide', !t); }

        async function take(f) {
            showErr('');
            if (!/^(image\/(jpeg|png|webp|gif)|video\/mp4)$/.test(f.type)) { showErr("Faqat rasm (JPG, PNG, WEBP), GIF yoki MP4"); return; }
            var anim = /gif|mp4/.test(f.type);
            if (anim && f.size > MAX_ANIM) { showErr('GIF/video juda katta: ' + kb(f.size) + " (ko'pi bilan 30 MB)"); return; }
            if (!anim && f.size > 25 * 1024 * 1024) { showErr('Rasm juda katta'); return; }
            try {
                var url = await readURL(f);
                state.img = f.type === 'video/mp4' ? null : await loadImg(url);
            } catch (e) { showErr('Faylni ochib bo\'lmadi'); return; }
            state.file = f; state.url = url; state.anim = anim; state.size = f.size;
            if (anim) state.fmt = 'orig';
            else if (state.fmt === 'orig' && opt.defaultFmt) state.fmt = opt.defaultFmt;
            paintFmt(); render();
        }

        function cropBox() {
            var i = state.img, f = FMTS.filter(function (x) { return x[0] === state.fmt; })[0], r = f ? f[2] : 0;
            var sw = i.naturalWidth, sh = i.naturalHeight, sx = 0, sy = 0;
            if (r) { if (sw / sh > r) { var nw = Math.round(sh * r); sx = Math.round((sw - nw) / 2); sw = nw; } else { var nh = Math.round(sw / r); sy = Math.round((sh - nh) / 2); sh = nh; } }
            var k = Math.min(1, 1600 / Math.max(sw, sh));
            return { sx: sx, sy: sy, sw: sw, sh: sh, w: Math.round(sw * k), h: Math.round(sh * k) };
        }
        function canvasURL(maxSide, q) {
            var b = cropBox(), k = maxSide ? Math.min(1, maxSide / Math.max(b.w, b.h)) : 1;
            var c = document.createElement('canvas'); c.width = Math.round(b.w * k); c.height = Math.round(b.h * k);
            var g = c.getContext('2d'); g.fillStyle = '#fff'; g.fillRect(0, 0, c.width, c.height);
            g.drawImage(state.img, b.sx, b.sy, b.sw, b.sh, 0, 0, c.width, c.height);
            return { url: c.toDataURL('image/jpeg', q || 0.88), w: c.width, h: c.height };
        }

        // Matn yozilganda faqat izoh yangilanadi — rasm/video har harfda qayta yuklanmasin (sahifa qotardi)
        var lastKey = '', capEl = null;
        function render() {
            var has = !!state.file;
            row.classList.toggle('mp-hide', !has);
            if (preBtn) preBtn.classList.toggle('on', !!(state.file && state.file.preset));
            if (opt.onChange) { try { opt.onChange(has); } catch (e) { } }
            drop.querySelector('.mp-t').textContent = has ? 'Boshqa rasm tanlash' : (opt.title || "Rasm qo'shish");
            if (!has) { lastKey = ''; capEl = null; return; }
            var key = (state.file.preset ? 'p|' : 'f|') + state.url + '|' + (state.img && !state.anim ? JSON.stringify(cropBox()) : '');
            if (key !== lastKey || !bub.firstChild) {
                bub.innerHTML = ''; capEl = null;
                var media;
                if (state.file.preset) media = mediaEl(state.url);
                else if (state.file.type === 'video/mp4') { media = el('video'); media.src = state.url; media.autoplay = true; media.loop = true; media.muted = true; media.playsInline = true; }
                else { media = el('img'); media.alt = ''; media.src = state.anim ? state.url : canvasURL(700, 0.8).url; }
                bub.appendChild(media);
                lastKey = key;
            }
            var capTxt = typeof opt.caption === 'function' ? opt.caption() : '';
            if (opt.head || capTxt) {
                if (!capEl) { capEl = el('div', 'mp-cap'); bub.appendChild(capEl); }
                capEl.innerHTML = (opt.head ? '<b>📢 ' + esc(opt.head) + ' dan xabar</b>' : '') + esc(capTxt || '…') + (opt.head ? '<em>— ' + esc(opt.head) + ', Bilols AI</em>' : '');
            } else if (capEl) { capEl.remove(); capEl = null; }
            var dims = state.img ? cropBox() : null;
            meta.innerHTML = '';
            var kind = state.file.preset ? '🎬 ' + (opt.preset.label || 'Start animatsiyasi') : state.anim ? (state.file.type === 'video/mp4' ? '🎬 Video (ovozsiz, takrorlanadi)' : '🎞 GIF animatsiya') : '🖼 Rasm';
            meta.appendChild(el('span', 'mp-chip', esc(kind)));
            if (state.size) meta.appendChild(el('span', 'mp-chip', esc((dims ? dims.w + '×' + dims.h + ' · ' : '') + kb(state.size))));
            if (state.file.preset) meta.appendChild(el('div', 'mp-s', "Botdagi /start bosilganda chiqadigan animatsiya yuboriladi (Start rasmi almashtirilgan bo'lsa — o'sha)."));
            if (state.anim && !state.file.preset) meta.appendChild(el('div', 'mp-s', "GIF va video asl o'lchamida yuboriladi."));
            var len = (capTxt || '').length + (opt.head ? 40 : 0);
            if (opt.head && len > 1024) meta.appendChild(el('div', 'mp-s', "Matn uzun (1024 belgidan ko'p) — rasm alohida, matn uning ketidan boradi."));
            var x = el('button', 'mp-x', "✕ Rasmni olib tashlash"); x.type = 'button'; x.onclick = clear;
            meta.appendChild(x);
        }
        function clear() { state.file = null; state.url = ''; state.img = null; state.anim = false; showErr(''); paintFmt(); render(); }

        var api = {
            el: root, take: take, root: root, clear: clear, refresh: render,
            setPreset: function (src) {   // faol start rasmi almashganda — tugma va ko'rinish yangilanadi
                if (!opt.preset || !src) return;
                opt.preset.src = src;
                if (preBtn) { var old = preBtn.querySelector('video,img'); if (old) preBtn.replaceChild(mediaEl(src), old); }
                if (state.file && state.file.preset) { state.url = src; render(); }
            },
            has: function () { return !!state.file; },
            get: async function () {
                if (!state.file) return null;
                if (state.file.preset) return { media: opt.preset.value || 'preset:start', mw: null, mh: null, thumb: '' };
                if (state.anim) {
                    var thumb = '';
                    if (state.img) { try { var c = document.createElement('canvas'), k = Math.min(1, 320 / Math.max(state.img.naturalWidth, state.img.naturalHeight)); c.width = Math.round(state.img.naturalWidth * k); c.height = Math.round(state.img.naturalHeight * k); c.getContext('2d').drawImage(state.img, 0, 0, c.width, c.height); thumb = c.toDataURL('image/jpeg', 0.7); } catch (e) { } }
                    var vw = state.img ? state.img.naturalWidth : 0, vh = state.img ? state.img.naturalHeight : 0;
                    return { media: state.url, mw: vw || null, mh: vh || null, thumb: thumb };
                }
                var full = canvasURL(0, 0.88), sm = canvasURL(320, 0.7);
                return { media: full.url, mw: full.w, mh: full.h, thumb: sm.url };
            }
        };
        pickers.push(api);
        paintFmt();
        return api;
    };

    /* StartLib({ api(action, data) → Promise<json>, base: 'https://…', toast, confirm(title, text) → Promise<bool>, onChange(view) })
       Botdagi /start rasmlari kutubxonasi: 6 tagacha yuklab qo'yiladi, bittasi bosib tanlanadi — botda darhol almashadi. */
    window.StartLib = function (o) {
        var root = el('div', 'sl'), head = el('div', 'sl-h'), grid = el('div', 'sl-grid'), view = null, busy = false;
        var ask = o.confirm || function () { return Promise.resolve(true); }, say = o.toast || function () {};
        function url(key) { return o.base + '/api/welcome/file/' + key + '?t=' + (view && view.at || 0) + '-' + key; }
        function card(key, label, active, canDel) {
            var c = el('button', 'sl-c' + (active ? ' on' : '')); c.type = 'button';
            c.appendChild(mediaEl(url(key)));
            if (active) c.appendChild(el('span', 'sl-b', '✅ Faol'));
            var m = el('div', 'sl-m', '<span>' + esc(label) + '</span>');
            if (canDel) {
                var d = el('button', 'sl-d', '🗑'); d.type = 'button'; d.title = "O'chirish";
                d.onclick = async function (e) {
                    e.stopPropagation();
                    if (!await ask("Rasmni o'chirish", active ? "Bu faol start rasmi. O'chirilsa botda standart animatsiya chiqadi." : "Kutubxonadan o'chiriladi.")) return;
                    act('welcome_del', { id: key }, "🗑 O'chirildi", c);
                };
                m.appendChild(d);
            }
            c.appendChild(m);
            c.onclick = async function () {
                if (active || busy) return;
                if (!await ask('Start rasmini almashtirish', "Botda /start bosgan har bir foydalanuvchi endi shuni ko'radi.")) return;
                act('welcome_use', { id: key }, '✅ Start rasmi almashtirildi — botda darhol', c);
            };
            return c;
        }
        async function act(a, data, okMsg, c) {
            busy = true; if (c) c.classList.add('busy');
            var r = await o.api(a, data); busy = false;
            if (r && r.success) { say(okMsg); paint(r); } else { if (c) c.classList.remove('busy'); say((r && r.error) || 'Xato'); }
            return r;
        }
        function when(t) { try { var d = new Date(t * 1000); return d.toLocaleDateString('uz-UZ', { day: '2-digit', month: '2-digit' }) + ' ' + d.toLocaleTimeString('uz-UZ', { hour: '2-digit', minute: '2-digit' }); } catch (e) { return ''; } }
        function paint(v) {
            view = v || { lib: [] }; grid.innerHTML = '';
            var lib = view.lib || [];
            head.innerHTML = '<span>🖼 Start rasmlari</span><small>' + lib.length + ' / ' + (view.max || 6) + ' · bosing — botda darhol almashadi</small>';
            grid.appendChild(card('default', '🎬 Standart', !view.custom, false));
            lib.forEach(function (x, i) { grid.appendChild(card(x.id, (x.kind === 'animation' ? '🎞 ' : '🖼 ') + (x.by || '') + ' · ' + when(x.at), x.active, true)); });
            if (o.onChange) o.onChange(view);
        }
        var wp = window.MediaPick({ title: "Yangi start rasmi qo'shish", defaultFmt: 'h' });
        var b1 = el('button', '', '➕ Qo\'shish va faol qilish'), b2 = el('button', 'g', "Faqat kutubxonaga qo'shish");
        b1.type = b2.type = 'button';
        async function upload(activate) {
            var md = await wp.get(); if (!md) { say('Avval rasm yoki GIF tanlang'); return; }
            if ((view.lib || []).length >= (view.max || 6)) { say("Kutubxona to'la — avval keraksizini o'chiring"); return; }
            b1.disabled = b2.disabled = true;
            var r = await act('welcome_set', { media: md.media, mw: md.mw, mh: md.mh, thumb: md.thumb, activate: activate },
                activate ? '✅ Qo\'shildi va faol — namunasi botda' : "✅ Kutubxonaga qo'shildi");
            b1.disabled = b2.disabled = false;
            if (r && r.success) wp.clear();
        }
        b1.onclick = function () { upload(true); }; b2.onclick = function () { upload(false); };
        var btns = el('div', 'sl-btns'); btns.appendChild(b1); btns.appendChild(b2);
        root.appendChild(head); root.appendChild(grid); root.appendChild(wp.el); root.appendChild(btns);
        root.appendChild(el('div', 'mp-s', "Rasm uchun Gorizontal 16:9 tavsiya etiladi. Matn va tugmalar o'zgarmaydi — faqat ustidagi rasm almashadi. Ko'pi bilan 6 ta saqlanadi."));
        o.api('welcome_get').then(function (r) { paint(r && r.success !== false ? r : { lib: [] }); });
        return { el: root, reload: function () { return o.api('welcome_get').then(paint); } };
    };
})();
