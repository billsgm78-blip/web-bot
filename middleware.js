// Subdomenlar bosh manzilning o'zida ochiladi (manzil satrida qo'shimcha yo'l yo'q):
//   sherzod.bilolsai.uz → yordamchi admin paneli, mahalla.bilolsai.uz → Mahalla, admchat.bilolsai.uz → adminga yozish (chat).
// Middleware fayllardan oldin ishlaydi, shuning uchun index.html o'rniga kerakli sahifa beriladi.
export const config = { matcher: ['/', '/panel', '/mahalla', '/admchat'] };

const HOSTS = {
  'sherzod.': { page: '/sherzod.html', alias: '/panel' },
  'mahalla.': { page: '/mahalla.html', alias: '/mahalla' },
  'admchat.': { page: '/admchat.html', alias: '/admchat' },
};

export default function middleware(request) {
  const url = new URL(request.url);
  const host = (request.headers.get('host') || url.hostname).toLowerCase();
  const key = Object.keys(HOSTS).find((k) => host.startsWith(k));
  if (!key) return;
  const { page, alias } = HOSTS[key];
  if (url.pathname === alias) {
    return new Response(null, { status: 308, headers: { Location: url.origin + '/' + url.search } });
  }
  if (url.pathname !== '/') return;
  return new Response(null, { headers: { 'x-middleware-rewrite': new URL(page, url).toString() } });
}
