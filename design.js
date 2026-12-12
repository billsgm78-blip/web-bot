/* =====================================================================
   Bilols AI — SAYT DIZAYNI: ◐ Premium (och, oq — pipdot / Cognivo / Crisply uslubi).
   Boshqa dizaynlar (Neon, Axiom) olib tashlangan; tanlash yo'q.
   Bu fayl faqat ko'rinishni o'zgartiradi.
   ===================================================================== */
(function () {
    var root = document.documentElement;
    try { localStorage.removeItem('bilols_design_live'); } catch (e) {}   // eski tanlov keshi

    /* Premium — och dizayn: saytning tayyor "yorug' rejimi" ustiga quriladi,
       shuning uchun barcha oynalar (hamyon, sozlamalar, yordam...) ham och bo'ladi. */
    var fontAdded = false;
    function addFont() {
        if (fontAdded) return; fontAdded = true;
        var l = document.createElement('link');
        l.rel = 'stylesheet';
        l.href = 'https://fonts.googleapis.com/css2?family=Fraunces:ital,opsz,wght@0,9..144,500;0,9..144,600;0,9..144,700;1,9..144,500&family=Inter+Tight:wght@400;500;600;700&display=swap';
        document.head.appendChild(l);
    }
    function userWantsLight() { try { return localStorage.getItem('bilol_ai_light') === '1'; } catch (e) { return false; } }
    function syncLight() {
        var b = document.body;
        if (!b || root.getAttribute('data-page') === 'sub') return;
        var prem = root.getAttribute('data-design') === 'premium';
        if (prem && !b.classList.contains('theme-light')) b.classList.add('theme-light');
        if (!prem && b.classList.contains('theme-light') && b.hasAttribute('data-pm-light') && !userWantsLight()) b.classList.remove('theme-light');
        if (prem) b.setAttribute('data-pm-light', ''); else b.removeAttribute('data-pm-light');
        var meta = document.querySelector('meta[name="theme-color"]');
        if (meta && prem) meta.setAttribute('content', wantDark() ? '#0b0d12' : '#f6f3ec');
    }
    var watching = false;
    function watchBody() {
        if (watching || !document.body) return; watching = true;
        // sozlamalardagi "yorug' rejim" kodi klassni olib tashlasa — Premium'da qaytaramiz
        new MutationObserver(function () { if (root.getAttribute('data-design') === 'premium') syncLight(); })
            .observe(document.body, { attributes: true, attributeFilter: ['class'] });
        syncLight();
    }

    // ◑ To'q rejim — sahifa chizilishidan oldin (oq "chaqnash" bo'lmasin). Landing (iframe) bunga bog'liq emas.
    // Neon dizayn: to'q rejim odatiy holat; foydalanuvchi yorug'ni tanlasa ('0') — yorug'
    // Ichki sahifalar (maxfiylik, cookie, FAQ...) yorug' uchun chizilgan — ularda faqat foydalanuvchi o'zi tanlasa to'q
    function wantDark() {
        try {
            var v = localStorage.getItem('bilol_ai_dark');
            return root.getAttribute('data-page') === 'sub' ? v === '1' : v !== '0';
        } catch (e) { return root.getAttribute('data-page') !== 'sub'; }
    }
    function applyDark() {
        var on = wantDark();
        if (on) root.setAttribute('data-pm-dark', ''); else root.removeAttribute('data-pm-dark');
        var th = null; try { th = localStorage.getItem('bilol_ai_theme'); } catch (e) {}
        var warm = !on && th === 'tong';                    // 🌅 Tong — iliq och mavzu (theme-toggle.js)
        if (warm) root.setAttribute('data-pm-warm', ''); else root.removeAttribute('data-pm-warm');
        root.setAttribute('data-theme', on ? 'tun' : warm ? 'tong' : 'kun');
        var meta = document.querySelector('meta[name="theme-color"]');
        if (meta) meta.setAttribute('content', on ? '#0b0d12' : warm ? '#f8ecdb' : '#f6f3ec');
    }
    window.BILOLS_SET_DARK = function (on) {
        try { localStorage.setItem('bilol_ai_dark', on ? '1' : '0'); } catch (e) {}
        applyDark();
    };
    function apply() {
        root.setAttribute('data-design', 'premium');
        root.setAttribute('data-nd', '');   // neon dizayn qatlami (neon-skin.css)
        applyDark();
        addFont();
        syncLight();
    }

    // Fon qatlamlari (faqat transform/opacity bilan harakatlanadi — telefonni qiynamaydi)
    function mount() {
        if (!document.body) return;
        watchBody();
        if (document.getElementById('ds-bg')) return;
        var bg = document.createElement('div');
        bg.id = 'ds-bg';
        bg.setAttribute('aria-hidden', 'true');
        var html = '<i class="l1"></i><i class="l2"></i><i class="l3"></i><i class="l4"></i>';
        for (var i = 0; i < 12; i++) html += '<b></b>';
        bg.innerHTML = html;
        document.body.insertBefore(bg, document.body.firstChild);
    }

    window.BILOLS_DESIGN = { current: 'premium', mount: mount };
    apply();
    if (document.body) mount(); else document.addEventListener('DOMContentLoaded', mount);
})();
