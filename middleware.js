// sherzod.bilolsai.uz — bosh manzilning o'zida yordamchi admin paneli ochiladi (manzil o'zgarmaydi, /panel yo'q).
// Middleware fayllardan oldin ishlaydi, shuning uchun index.html o'rniga sherzod.html beriladi.
export const config = { matcher: ['/', '/panel'] };

export default function middleware(request) {
  const url = new URL(request.url);
  const host = (request.headers.get('host') || url.hostname).toLowerCase();
  if (!host.startsWith('sherzod.')) return;
  if (url.pathname === '/panel') {
    return new Response(null, { status: 308, headers: { Location: url.origin + '/' } });
  }
  return new Response(null, { headers: { 'x-middleware-rewrite': new URL('/sherzod.html', url).toString() } });
}
