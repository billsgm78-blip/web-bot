---
name: farrux
description: Use when Bill types /farrux or asks for site design or animation work — page or section design, fonts, colors, layout, redesign, and GSAP animation (tweens, timelines, scroll animation, pinning, parallax, SplitText, Flip, Draggable, smooth 60fps). One skill that bundles frontend-design and all official GSAP skills.
---

# /farrux — dizayn + animatsiya (hammasi bitta joyda)

Javoblar o'zbek tilida, qisqa. Bill "chiroyli qil", "animatsiya", "skroll", "dizayn" desa — shu skill.

## 1. Avval vazifani aniqlab ol
- Qaysi sahifa (`index.html`, `kks.html`, `admin.html`, `app/` ...) va qaysi qism.
- So'rov noaniq bo'lsa ("chiroyli qil") — o'zing aniq reja tuz (1-3 qator) va shuni bajar, ko'p savol berma.
- Sayt oddiy HTML/CSS/JS (React yo'q). Mavjud uslub, ranglar, qorong'i/yorug' rejim va 3 tilni (uz/ru/en) buzma. Logikaga tegma.

## 2. Kerakli qo'llanmani o'qi (`ref/` papkasi)
Faqat vazifaga keraklisini o'qi, hammasini emas:

| Vazifa | Fayl |
|---|---|
| Dizayn: shrift, rang, joylashuv, yangi sahifa yoki qayta chizish | `ref/frontend-design.md` |
| Oddiy animatsiya: `gsap.to/from`, easing, stagger, reduced-motion | `ref/gsap-core.md` |
| Ketma-ket animatsiya, sahna | `ref/gsap-timeline.md` |
| Skrollga bog'liq: chiqib kelish, pin, parallax, scrub | `ref/gsap-scrolltrigger.md` |
| Plaginlar: SplitText, Flip, Draggable, ScrollSmoother, SVG | `ref/gsap-plugins.md` |
| Yordamchi funksiyalar: clamp, mapRange, random, snap | `ref/gsap-utils.md` |
| Telefonda qotish, FPS, silliqlik | `ref/gsap-performance.md` |

Animatsiya qilsang — doim `gsap-performance.md` ni ham ko'zdan kechir (telefon zaif).

## 3. Saytga GSAP ulash
- CDN orqali, faqat kerakli sahifaga: `https://cdn.jsdelivr.net/npm/gsap@3/dist/gsap.min.js` (+ kerak bo'lsa `ScrollTrigger.min.js`), `defer` bilan.
- `prefers-reduced-motion` ni hurmat qil (`gsap.matchMedia()`).
- Faqat `transform` va `opacity` ni animatsiya qil; `top/left/width` emas.
- Kesh: o'zgargan JS/CSS fayl versiyasini (`?v=N`) oshir.

## 4. Tekshirish
- Playwright bilan telefon (375px) va kompyuter (1440px) skrinshot; konsol xatosi yo'qligini ko'r.
- Gorizontal scroll, ustma-ust tushish, kontrast — qorong'i va yorug' rejimda.
- Service worker keshini chetlab o'tish uchun Playwright'da `serviceWorkers: 'block'`.

## 5. Hisobot
```
🎨 Nima qilindi: <sahifa — o'zgarish>
📱 Telefon / 💻 Kompyuter: <tekshiruv natijasi>
```
Bill so'rasa — `/bilol-oz` bilan main'ga chiqar.

Manbalar: `ref/frontend-design.md` — Anthropic (Apache 2.0); `ref/gsap-*.md` — GreenSock (MIT). Litsenziyalar `ref/` ichida.
