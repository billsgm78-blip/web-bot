/* Bilols AI — sayt xatolarini admin botga yuboradi (joyi, qatori va stack bilan). */
(function () {
  if (window.__bilErr) return; window.__bilErr = 1;
  var API = 'https://bilolsai-api.onrender.com/api/client-error', sent = {}, n = 0;
  var page = (location.hostname.replace('bilolsai.uz', '').replace(/\.$/, '') ? location.hostname.split('.')[0] + ' · ' : '') + (location.pathname || '/');
  function send(o) {
    try {
      if (n >= 8) return;
      var k = (o.msg || '') + '|' + (o.src || '') + '|' + (o.line || '');
      if (sent[k]) return; sent[k] = 1; n++;
      o.src = String(o.src || '').split('#')[0].slice(0, 200);
      o.page = page; o.url = location.href.split('#')[0].slice(0, 200);
      var body = JSON.stringify(o).slice(0, 5800);
      if (navigator.sendBeacon) navigator.sendBeacon(API, new Blob([body], { type: 'text/plain' }));
      else fetch(API, { method: 'POST', body: body, keepalive: true, mode: 'no-cors' });
    } catch (e) {}
  }
  window.__bilReport = send;
  window.addEventListener('error', function (e) {
    var t = e.target;
    if (t && t !== window && (t.src || t.href)) {   // yuklanmagan skript / rasm / stil
      var u = t.src || t.href;
      if (/^(chrome|moz|safari)-extension:/.test(u)) return;
      send({ kind: 'Fayl yuklanmadi', msg: (t.tagName || '').toLowerCase() + ' yuklanmadi', src: u });
      return;
    }
    if (!e.message || e.message === 'Script error.') return;
    send({ kind: (e.error && e.error.name) || 'JS xato', msg: e.message, src: e.filename || '', line: e.lineno, col: e.colno,
           stack: e.error && e.error.stack ? String(e.error.stack).slice(0, 1200) : '' });
  }, true);
  window.addEventListener('unhandledrejection', function (e) {
    var r = e.reason || {};
    var msg = r.message || String(r);
    if (/AbortError|Load failed|Failed to fetch|NetworkError/i.test(msg)) return;  // internet uzilishi — xato emas
    send({ kind: 'Promise xato', msg: msg.slice(0, 300), stack: r.stack ? String(r.stack).slice(0, 1200) : '' });
  });
})();
