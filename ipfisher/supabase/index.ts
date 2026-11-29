// ipfisher — hazil sayt uchun Supabase Edge Function.
// Ochiq: GET ?a=list&lat=&lng=&acc= (faqat yaqin atrofdagi nomlar), POST {a:"crack", id} (parol).
// Joylashuvi qo'yilmagan tarmoq hamma joyda chiqadi; joylashuvli tarmoq faqat radius ichida.
// Admin (X-Admin-Pass sarlavhasi): admin_list, add, update, delete.
import { createClient } from "jsr:@supabase/supabase-js@2";

const ADMIN_HASH = "d86714fd9ba6f89897ada4299b575c5665c578b848dcf4736422d6e0d2a33781";
const ALLOWED = /^https:\/\/(ipfisher\.bilolsai\.uz|(www\.)?bilolsai\.uz|[a-z0-9-]+\.vercel\.app)$|^http:\/\/(localhost|127\.0\.0\.1)(:\d+)?$/;
const db = createClient(Deno.env.get("SUPABASE_URL")!, Deno.env.get("SUPABASE_SERVICE_ROLE_KEY")!);

// ikki nuqta orasidagi masofa, metrda
function dist(a: number, b: number, c: number, d: number) {
  const R = 6371000, r = Math.PI / 180;
  const x = Math.sin((c - a) * r / 2) ** 2 + Math.cos(a * r) * Math.cos(c * r) * Math.sin((d - b) * r / 2) ** 2;
  return 2 * R * Math.asin(Math.sqrt(x));
}
const num = (v: unknown) => (v === null || v === undefined || v === "" || !isFinite(Number(v))) ? null : Number(v);

async function sha256(s: string) {
  const b = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(s));
  return [...new Uint8Array(b)].map((x) => x.toString(16).padStart(2, "0")).join("");
}

Deno.serve(async (req) => {
  const origin = req.headers.get("origin") || "";
  const h: Record<string, string> = {
    "Access-Control-Allow-Origin": ALLOWED.test(origin) ? origin : "https://ipfisher.bilolsai.uz",
    "Access-Control-Allow-Methods": "GET,POST,OPTIONS",
    "Access-Control-Allow-Headers": "content-type,x-admin-pass,authorization,apikey",
    "Vary": "Origin",
    "Content-Type": "application/json",
    "Cache-Control": "no-store",
  };
  const out = (data: unknown, status = 200) => new Response(JSON.stringify(data), { status, headers: h });
  if (req.method === "OPTIONS") return new Response(null, { headers: h });

  try {
    const url = new URL(req.url);
    const body = req.method === "POST" ? await req.json().catch(() => ({})) : {};
    const a = String(body.a || url.searchParams.get("a") || "list");

    if (a === "list") {
      const { data, error } = await db.from("ipfisher_networks")
        .select("id,ssid,signal,security,lat,lng,radius_m").order("position").order("id");
      if (error) throw error;
      const lat = num(url.searchParams.get("lat")), lng = num(url.searchParams.get("lng"));
      // GPS xatoligi uchun kichik zaxira (ko'pi bilan 20 m)
      const tol = Math.min(20, Math.max(0, num(url.searchParams.get("acc")) ?? 0) / 2);
      const near = (data || []).filter((n) => {
        if (n.lat === null || n.lng === null) return true;
        if (lat === null || lng === null) return false;
        return dist(lat, lng, n.lat, n.lng) <= n.radius_m + tol;
      }).map(({ id, ssid, signal, security }) => ({ id, ssid, signal, security }));
      return out({ networks: near, located: lat !== null && lng !== null });
    }
    if (a === "crack") {
      const { data, error } = await db.from("ipfisher_networks")
        .select("ssid,password").eq("id", Number(body.id)).maybeSingle();
      if (error) throw error;
      if (!data) return out({ error: "Tarmoq topilmadi" }, 404);
      return out(data);
    }

    // --- admin ---
    const pass = req.headers.get("x-admin-pass") || "";
    if ((await sha256(pass)) !== ADMIN_HASH) return out({ error: "Parol noto'g'ri" }, 401);

    const clean = (n: any) => ({
      ssid: String(n.ssid ?? "").trim().slice(0, 64),
      password: String(n.password ?? "").slice(0, 128),
      signal: Math.min(4, Math.max(1, Number(n.signal) || 3)),
      security: String(n.security ?? "WPA2").slice(0, 16),
      position: Number(n.position) || 0,
      lat: num(n.lat), lng: num(n.lng),
      radius_m: Math.min(2000, Math.max(3, Math.round(Number(n.radius_m) || 15))),
    });

    if (a === "admin_list") {
      const { data, error } = await db.from("ipfisher_networks").select("*").order("position").order("id");
      if (error) throw error;
      return out({ networks: data });
    }
    if (a === "add") {
      const row = clean(body.n || {});
      if (!row.ssid) return out({ error: "Wi-Fi nomi bo'sh" }, 400);
      const { error } = await db.from("ipfisher_networks").insert(row);
      if (error) throw error;
      return out({ ok: true });
    }
    if (a === "update") {
      const row = clean(body.n || {});
      if (!row.ssid) return out({ error: "Wi-Fi nomi bo'sh" }, 400);
      const { error } = await db.from("ipfisher_networks").update(row).eq("id", Number(body.id));
      if (error) throw error;
      return out({ ok: true });
    }
    if (a === "delete") {
      const { error } = await db.from("ipfisher_networks").delete().eq("id", Number(body.id));
      if (error) throw error;
      return out({ ok: true });
    }
    if (a === "login") return out({ ok: true });
    return out({ error: "Noma'lum amal" }, 400);
  } catch (e) {
    return out({ error: String((e as Error).message || e) }, 500);
  }
});
