// api/keyfind.js — admin panel «Kalit qidirish»: kalit Vercel o'zgaruvchilarida bormi?
// Panel kalitning o'zini emas, faqat SHA-256 hash'ini yuboradi. Javobda faqat o'zgaruvchi nomlari.
// Ruxsat: admin sessiya tokeni server (Render) orqali tekshiriladi.
import crypto from "crypto";

const RAILWAY_URL = (process.env.RAILWAY_URL || "https://bilolsai-api.onrender.com").replace(/\/$/, "");

export default async function handler(req, res) {
  const o = String(req.headers.origin || "");
  const ok = /^https:\/\/((www\.|control\.)?bilolsai\.uz|web-bot(-[a-z0-9-]+)?\.vercel\.app|[a-z0-9-]+-billsgm78-blips-projects\.vercel\.app)$/.test(o) || /^http:\/\/(localhost|127\.0\.0\.1)(:\d+)?$/.test(o);
  res.setHeader("Access-Control-Allow-Origin", ok ? o : "https://bilolsai.uz");
  res.setHeader("Vary", "Origin");
  res.setHeader("Access-Control-Allow-Methods", "POST,OPTIONS");
  res.setHeader("Access-Control-Allow-Headers", "Content-Type, X-Admin-Token");
  if (req.method === "OPTIONS") return res.status(200).end();
  if (req.method !== "POST") return res.status(405).json({ success: false });
  if (o && !ok) return res.status(403).json({ success: false, error: "Ruxsat yo'q" });

  const token = String(req.headers["x-admin-token"] || "");
  const hash = String((req.body && req.body.hash) || "").toLowerCase();
  if (!token || !/^[0-9a-f]{64}$/.test(hash)) return res.status(400).json({ success: false, error: "Noto'g'ri so'rov" });
  try {
    const r = await fetch(RAILWAY_URL + "/api/admin/ping", {
      method: "POST", headers: { "Content-Type": "application/json", "X-Admin-Token": token }, body: JSON.stringify({ ver: 1 })
    });
    if (r.status !== 200) return res.status(401).json({ success: false, error: "Sessiya tugagan" });
  } catch (e) {
    return res.status(502).json({ success: false, error: "Server bilan bog'lanib bo'lmadi" });
  }
  const want = Buffer.from(hash, "hex");
  const names = [];
  for (const [name, val] of Object.entries(process.env)) {
    if (!val || val.length < 8 || /^(VERCEL|AWS|NX_|NOW_|LAMBDA|_)/.test(name)) continue;
    const parts = [val.trim(), ...val.split(/[\s,;]+/)];
    if (parts.some((p) => p && crypto.timingSafeEqual(crypto.createHash("sha256").update(p).digest(), want))) names.push(name);
  }
  return res.status(200).json({ success: true, names });
}
