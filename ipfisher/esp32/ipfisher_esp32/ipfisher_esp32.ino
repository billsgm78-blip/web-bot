/*
  IP FISHER - ESP32 hazil qurilmasi (o'z Wi-Fi tarmog'i + o'z sayti + 16x2 LCD)
  ---------------------------------------------------------------------------
  - ESP32 "IP_FISHER" nomli Wi-Fi tarqatadi. Telefon ulansa, sayt o'zi ochiladi
    (ochilmasa brauzerda 192.168.4.1 ni yozing).
  - Saytdagi Wi-Fi ro'yxati HAQIQIY: atrofdagi tarmoqlarni ESP32 skanerlaydi.
  - Parollarni ESP32 ning o'z admin sahifasida yozasiz: 192.168.4.1/panel
    (internet kerak emas, ESP32 xotirasida saqlanadi).
  - Telefonda "buzish" boshlanganda LCD da ham animatsiya ketadi.
  - Xohlasangiz: telefon hotspot'i orqali ipfisher.bilolsai.uz paneldagi
    parollarni ham yuklab oladi (panelda "Internetdan yangilash").

  ULANISH (ESP32 DevKit):
    LCD I2C (PCF8574 plata):  GND->GND  VCC->VIN(5V)  SDA->GPIO21  SCL->GPIO22
    Ovoz sensori (KY-037/038): GND->GND  VCC->3V3  DO->GPIO34
    LED:  GPIO2 -> 220 Om rezistor -> LED (+), LED (-) -> GND
    Tugma: platadagi BOOT tugmasi (GPIO0)

  QURILMADAGI BOSHQARUV:
    BOOT qisqa bosish      -> keyingi tarmoq
    BOOT 1 soniya ushlash  -> tanlangan tarmoqni "buzish"
    BOOT 3 soniya ushlash  -> qayta skanerlash
    Qarsak chalish (ovoz)  -> tanlangan tarmoqni "buzish"

  Arduino IDE:
    Board: "ESP32 Dev Module"   (Boards Manager: "esp32" by Espressif)
    Kutubxonalar (Library Manager):
      - LiquidCrystal I2C  (Frank de Brabander)
      - ArduinoJson        (Benoit Blanchon, 7-versiya)
*/

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>

// ======================= SOZLAMALAR =======================
const char* AP_SSID    = "IP_FISHER";   // ESP32 tarqatadigan Wi-Fi nomi
const char* AP_PASS    = "";            // bo'sh = parolsiz (tez ulanadi). Parol kerak bo'lsa kamida 8 belgi
const char* ADMIN_PASS = "ADMIN_PAROLINGIZ"; // <-- 192.168.4.1/panel paroli (ipfisher.bilolsai.uz admin paroli bilan bir xil bo'lsa, internetdan yangilash ham ishlaydi)

// Ixtiyoriy: internetdan yangilash uchun telefon hotspot'i (bo'sh qoldirsangiz o'tkazib yuboriladi)
const char* NET_SSID   = "";
const char* NET_PASS   = "";

const char* API_URL = "https://blwapspmzvcpadoydzwg.supabase.co/functions/v1/ipfisher";

#define LCD_ADDR   0x27   // ekran yonmasa yoki faqat kvadratlar chiqsa 0x3F qilib ko'ring
#define LCD_COLS   16
#define LCD_ROWS   2

#define PIN_BTN    0      // BOOT tugmasi
#define PIN_LED    2
#define PIN_SOUND  34     // ovoz sensori DO
#define SOUND_ACTIVE HIGH // sensor shovqinda LOW bersa, LOW qiling
#define USE_SOUND  true   // ovoz sensori yo'q bo'lsa false qiling

#define HACK_MS    6500   // buzish animatsiyasi (ms) - saytdagi animatsiya bilan bir xil
#define MAX_NETS   30
#define SCAN_EVERY 20000  // fonda qayta skanerlash oralig'i (ms)
// ==========================================================

LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);
Preferences prefs;
WebServer server(80);
DNSServer dns;

struct Net { String ssid; int32_t rssi; bool open; };
Net nets[MAX_NETS];
int netCount = 0;
int sel = 0;

String passJson = "[]";       // [{"s":"nom","p":"parol"}] - ESP32 xotirasida

enum State { ST_LIST, ST_RESULT };
State state = ST_LIST;
String resultText;            // natija ekranidagi parol (uzun bo'lsa aylanadi)
unsigned long scrollT = 0;
int scrollPos = 0;

bool scanning = false, wantScan = true, listDirty = false;
unsigned long lastScan = 0;
String pendingHack = "";      // saytdan kelgan "buzish" so'rovi (LCD uchun)

// ---------------- maxsus belgilar ----------------
byte chFill[5][8];
byte chSkull[8] = {0b01110, 0b11111, 0b10101, 0b11111, 0b01110, 0b01010, 0b00000, 0b00000};
byte chLock[8]  = {0b01110, 0b10001, 0b10001, 0b11111, 0b11011, 0b11011, 0b11111, 0b00000};
byte chWifi[8]  = {0b00000, 0b01110, 0b10001, 0b00100, 0b01010, 0b00000, 0b00100, 0b00000};
#define CH_SKULL 5
#define CH_LOCK  6
#define CH_WIFI  7

void makeChars() {
  for (int n = 0; n < 5; n++) {
    byte row = 0;
    for (int c = 0; c <= n; c++) row |= (0b10000 >> c);
    for (int r = 0; r < 8; r++) chFill[n][r] = row;
    lcd.createChar(n, chFill[n]);
  }
  lcd.createChar(CH_SKULL, chSkull);
  lcd.createChar(CH_LOCK, chLock);
  lcd.createChar(CH_WIFI, chWifi);
}

// ---------------- yordamchilar ----------------
void lcdLine(uint8_t row, const String& text) {
  lcd.setCursor(0, row);
  String t = text;
  if ((int)t.length() > LCD_COLS) t = t.substring(0, LCD_COLS);
  while ((int)t.length() < LCD_COLS) t += ' ';
  lcd.print(t);
}
char hexCh() { return "0123456789ABCDEF"[random(16)]; }
String hexStr(int n) { String s; for (int i = 0; i < n; i++) s += hexCh(); return s; }
int bars(int32_t rssi) {
  if (rssi >= -55) return 4;
  if (rssi >= -67) return 3;
  if (rssi >= -78) return 2;
  return 1;
}

void scanTick();
void serviceNet() {            // uzoq animatsiyalar paytida ham sayt javob bersin
  dns.processNextRequest();
  server.handleClient();
  scanTick();
}
void wait(unsigned long ms) {  // delay() o'rniga - sayt "qotib" qolmaydi
  unsigned long t0 = millis();
  while (millis() - t0 < ms) { serviceNet(); delay(2); }
}

// ---------------- parollar xotirasi ----------------
void loadPasswords() {
  prefs.begin("ipfisher", true);
  passJson = prefs.getString("nets", "[]");
  prefs.end();
}
void savePasswords() {
  prefs.begin("ipfisher", false);
  prefs.putString("nets", passJson);
  prefs.end();
}
String norm(String s) { s.trim(); s.toLowerCase(); return s; }

bool findPassword(const String& ssid, String& out) {
  JsonDocument doc;
  if (deserializeJson(doc, passJson)) return false;
  String a = norm(ssid);
  for (JsonObject n : doc.as<JsonArray>()) {
    if (norm(n["s"].as<String>()) == a) { out = n["p"].as<String>(); return true; }
  }
  return false;
}

// nom bo'yicha qo'shish/yangilash yoki o'chirish (pw == nullptr -> o'chirish)
void setPassword(const String& ssid, const String* pw) {
  JsonDocument doc;
  if (deserializeJson(doc, passJson)) doc.to<JsonArray>();
  JsonArray arr = doc.as<JsonArray>();
  String a = norm(ssid);
  for (size_t i = 0; i < arr.size(); i++) {
    if (norm(arr[i]["s"].as<String>()) == a) { arr.remove(i); break; }
  }
  if (pw) {
    JsonObject o = arr.add<JsonObject>();
    o["s"] = ssid;
    o["p"] = *pw;
  }
  passJson = "";
  serializeJson(doc, passJson);
  savePasswords();
}

// ---------------- skanerlash (fonda) ----------------
void collectScan(int res) {
  int count = 0;
  Net tmp[MAX_NETS];
  for (int i = 0; i < res && count < MAX_NETS; i++) {
    String s = WiFi.SSID(i);
    if (s.length() == 0 || s == AP_SSID) continue;
    bool dup = false;
    for (int j = 0; j < count; j++) if (tmp[j].ssid == s) {
      dup = true;
      if (WiFi.RSSI(i) > tmp[j].rssi) tmp[j].rssi = WiFi.RSSI(i);
      break;
    }
    if (dup) continue;
    tmp[count].ssid = s;
    tmp[count].rssi = WiFi.RSSI(i);
    tmp[count].open = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    count++;
  }
  for (int i = 0; i < count; i++)
    for (int j = i + 1; j < count; j++)
      if (tmp[j].rssi > tmp[i].rssi) { Net t = tmp[i]; tmp[i] = tmp[j]; tmp[j] = t; }
  // tanlangan tarmoq ro'yxatda qolsa, tanlov saqlanadi
  String cur = (netCount && sel < netCount) ? nets[sel].ssid : "";
  for (int i = 0; i < count; i++) nets[i] = tmp[i];
  netCount = count;
  sel = 0;
  for (int i = 0; i < netCount; i++) if (nets[i].ssid == cur) { sel = i; break; }
  listDirty = true;
}

void scanTick() {
  int16_t r = WiFi.scanComplete();
  if (r == WIFI_SCAN_RUNNING) return;
  if (scanning) {
    scanning = false;
    if (r >= 0) collectScan(r);
    WiFi.scanDelete();
    lastScan = millis();
  }
  if (wantScan || millis() - lastScan > SCAN_EVERY) {
    wantScan = false;
    if (WiFi.scanNetworks(true) == WIFI_SCAN_RUNNING) scanning = true;
    else lastScan = millis();
  }
}

// birinchi skan tugashini LCD animatsiyasi bilan kutish
void scanBlocking() {
  wantScan = true;
  scanTick();
  int frame = 0;
  unsigned long t0 = millis();
  lcd.clear();
  lcdLine(0, "SKANERLASH...");
  while ((scanning || wantScan) && millis() - t0 < 15000) {
    lcd.setCursor(0, 1);
    int ch = (frame % 13) + 1;
    lcd.print("CH");
    if (ch < 10) lcd.print('0');
    lcd.print(ch);
    lcd.print(' ');
    lcd.print(hexStr(LCD_COLS - 5));
    digitalWrite(PIN_LED, frame % 2);
    frame++;
    wait(120);
  }
  digitalWrite(PIN_LED, LOW);
  lcdLine(0, String(netCount) + " TA TARMOQ");
  lcdLine(1, netCount ? "TOPILDI!" : "TOPILMADI :(");
  wait(1200);
  state = ST_LIST;
  listDirty = true;
}

// ---------------- internetdan yangilash (ixtiyoriy) ----------------
int syncFromInternet() {     // qaytaradi: yuklangan soni, -1 internet yo'q, -2 parol xato, -3 xato
  if (strlen(NET_SSID) == 0) return -1;
  WiFi.begin(NET_SSID, NET_PASS);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) { dns.processNextRequest(); delay(50); }
  int result = -1;
  if (WiFi.status() == WL_CONNECTED) {
    result = -3;
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    if (http.begin(client, API_URL)) {
      http.addHeader("Content-Type", "application/json");
      http.addHeader("X-Admin-Pass", ADMIN_PASS);
      http.setTimeout(10000);
      int code = http.POST("{\"a\":\"admin_list\"}");
      if (code == 401) result = -2;
      if (code == 200) {
        JsonDocument doc;
        if (!deserializeJson(doc, http.getString())) {
          int cnt = 0;
          for (JsonObject n : doc["networks"].as<JsonArray>()) {
            String pw = n["password"].as<String>();
            setPassword(n["ssid"].as<String>(), &pw);
            cnt++;
          }
          result = cnt;
        }
      }
      http.end();
    }
  }
  WiFi.disconnect(false, false);
  return result;
}

// ---------------- LCD: boshlang'ich ekran ----------------
void intro() {
  lcd.clear();
  for (int i = 0; i < 6; i++) {
    lcdLine(0, hexStr(LCD_COLS));
    lcdLine(1, hexStr(LCD_COLS));
    digitalWrite(PIN_LED, i % 2);
    delay(90);
  }
  digitalWrite(PIN_LED, LOW);
  lcd.clear();
  lcd.setCursor(0, 0); lcd.write(CH_SKULL); lcd.print(" IP FISHER "); lcd.write(CH_SKULL);
  lcdLine(1, "v6.6.6  DARK MOD");
}

// ---------------- LCD: ro'yxat ----------------
void drawList(bool reset) {
  if (netCount == 0) {
    lcdLine(0, "TARMOQ YO'Q");
    lcdLine(1, "3s BOSING=SKAN");
    return;
  }
  if (reset) { scrollPos = 0; scrollT = millis(); }
  Net& n = nets[sel];
  String head = String(sel + 1) + "/" + String(netCount) + " ";
  int room = LCD_COLS - (int)head.length();
  String name = n.ssid;
  if ((int)name.length() > room) {
    String ring = name + "   " + name;
    int p = scrollPos % (name.length() + 3);
    name = ring.substring(p, p + room);
  }
  lcdLine(0, head + name);
  lcd.setCursor(0, 1);
  lcd.write(CH_WIFI);
  int b = bars(n.rssi);
  for (int i = 0; i < 4; i++) lcd.write(i < b ? (uint8_t)4 : (uint8_t)'_');
  String r = " " + String(n.rssi) + "dB ";
  lcd.print(r);
  int used = 1 + 4 + (int)r.length();
  int left = LCD_COLS - used;
  if (n.open) { String o = left >= 5 ? "OCHIQ" : "OP"; lcd.print(o); used += o.length(); }
  else { lcd.write(CH_LOCK); used += 1; if (left >= 4) { lcd.print("WPA"); used += 3; } }
  for (int i = used; i < LCD_COLS; i++) lcd.print(' ');
}

// ---------------- LCD: "buzish" animatsiyasi ----------------
void hack(const String& ssid, bool isOpen) {
  const char* stages[] = {"HANDSHAKE", "DEAUTH", "WPA TAHLIL", "BRUTEFORCE", "LUG'AT HUJUM", "SHIFR OCHISH"};
  lcd.clear();
  lcdLine(0, "NISHON:");
  lcdLine(1, ssid);
  for (int i = 0; i < 6; i++) { digitalWrite(PIN_LED, i % 2); wait(120); }

  unsigned long t0 = millis();
  int lastStage = -1;
  while (millis() - t0 < HACK_MS) {
    float p = (float)(millis() - t0) / HACK_MS;
    int stage = (int)(p * 6);
    if (stage > 5) stage = 5;
    if (stage != lastStage) { lcdLine(0, String(stages[stage])); lastStage = stage; }
    else if (random(4) == 0) lcdLine(0, "0x" + hexStr(4) + " " + hexStr(LCD_COLS - 7));
    else if (random(6) == 0) lcdLine(0, String(stages[stage]));
    int barCols = LCD_COLS - 4;
    int fill = (int)(p * barCols * 5);
    lcd.setCursor(0, 1);
    for (int c = 0; c < barCols; c++) {
      int f = fill - c * 5;
      if (f >= 5) lcd.write((uint8_t)4);
      else if (f > 0) lcd.write((uint8_t)(f - 1));
      else lcd.print(' ');
    }
    String ps = String((int)(p * 100)) + "%";
    while (ps.length() < 4) ps = " " + ps;
    lcd.print(ps);
    digitalWrite(PIN_LED, random(2));
    wait(70);
  }

  String pw;
  bool found = findPassword(ssid, pw);
  for (int i = 0; i < 3; i++) { lcd.noBacklight(); wait(90); lcd.backlight(); wait(90); }
  lcd.clear();
  resultText = "";
  if (found) {
    lcd.setCursor(0, 0); lcd.write(CH_SKULL); lcd.print(" PAROL TOPILDI"); lcd.write(CH_SKULL);
    resultText = pw.length() ? pw : String("(parolsiz)");
    lcdLine(1, resultText);
  } else if (isOpen) {
    lcdLine(0, "OCHIQ TARMOQ!");
    lcdLine(1, "PAROL KERAK EMAS");
  } else {
    lcdLine(0, "XATO: HIMOYA");
    lcdLine(1, "JUDA KUCHLI  X");
  }
  digitalWrite(PIN_LED, found ? HIGH : LOW);
  state = ST_RESULT;
  scrollPos = 0; scrollT = millis();
}

void scrollResult() {
  if ((int)resultText.length() <= LCD_COLS) return;
  if (millis() - scrollT < 450) return;
  scrollT = millis();
  String ring = resultText + "   " + resultText;
  int p = scrollPos++ % (resultText.length() + 3);
  lcdLine(1, ring.substring(p, p + LCD_COLS));
}

// ---------------- tugma / ovoz ----------------
int readButton() {   // 0 yo'q, 1 qisqa, 2 uzun (1 s), 3 juda uzun (3 s)
  if (digitalRead(PIN_BTN) != LOW) return 0;
  unsigned long t0 = millis();
  bool l1 = false, l2 = false;
  while (digitalRead(PIN_BTN) == LOW) {
    unsigned long d = millis() - t0;
    if (d > 1000 && !l1) { l1 = true; digitalWrite(PIN_LED, HIGH); }
    if (d > 3000 && !l2) { l2 = true; lcdLine(1, "QAYTA SKAN..."); }
    serviceNet();
    delay(10);
  }
  digitalWrite(PIN_LED, LOW);
  unsigned long d = millis() - t0;
  if (d < 40) return 0;
  if (d >= 3000) return 3;
  if (d >= 1000) return 2;
  return 1;
}
bool clapped() {
  if (!USE_SOUND) return false;
  static unsigned long last = 0;
  if (digitalRead(PIN_SOUND) == SOUND_ACTIVE && millis() - last > 1500) { last = millis(); return true; }
  return false;
}

// ======================= SAYT (HTML) =======================
const char PAGE_MAIN[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="uz"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover,user-scalable=no">
<meta name="theme-color" content="#000"><title>IP FISHER</title><style>
:root{--r:#ff1a1a;--d:#8a8a8a}*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;height:100%;background:#000;color:#fff;overflow:hidden;font-family:"Courier New",ui-monospace,Menlo,monospace}
body:before{content:"";position:fixed;inset:0;pointer-events:none;z-index:50;background:repeating-linear-gradient(0deg,rgba(255,255,255,.035) 0 1px,transparent 1px 3px)}
body:after{content:"";position:fixed;inset:0;pointer-events:none;z-index:49;background:radial-gradient(ellipse at center,transparent 55%,rgba(120,0,0,.45) 100%);animation:pu 3s infinite}
@keyframes pu{50%{opacity:.55}}
#app{height:100%;display:flex;flex-direction:column;padding:calc(env(safe-area-inset-top) + 10px) 14px calc(env(safe-area-inset-bottom) + 10px)}
header{text-align:center;user-select:none}pre{margin:0;font-size:9px;line-height:9px;text-shadow:0 0 6px var(--r);animation:fk 4s infinite}
@keyframes fk{0%,92%,100%{opacity:1}93%{opacity:.2}95%{opacity:1}97%{opacity:.4}}
h1{margin:6px 0 0;font-size:26px;letter-spacing:6px;position:relative;display:inline-block}
h1:before,h1:after{content:attr(data-t);position:absolute;left:0;top:0;width:100%;overflow:hidden}
h1:before{color:var(--r);left:2px;clip-path:inset(0 0 55% 0);animation:g1 2.5s infinite steps(1)}
h1:after{color:#0ff;left:-2px;clip-path:inset(55% 0 0 0);animation:g2 3s infinite steps(1);opacity:.7}
@keyframes g1{10%{transform:translate(-3px,1px)}20%{transform:none}60%{transform:translate(3px,-1px)}62%{transform:none}}
@keyframes g2{30%{transform:translate(3px,0)}33%{transform:none}80%{transform:translate(-2px,1px)}82%{transform:none}}
.sub{font-size:11px;color:var(--d);letter-spacing:2px;margin-top:2px}.sub b{color:var(--r)}
#term{flex:1;overflow-y:auto;margin:10px 0;padding:10px;border:1px solid #333;background:rgba(10,0,0,.6);font-size:13px;line-height:1.45;white-space:pre-wrap;word-break:break-all}
.r{color:var(--r)}.d{color:var(--d)}.w{color:#fff;font-weight:bold}
.big{width:100%;padding:16px;font:bold 17px "Courier New",monospace;letter-spacing:2px;color:#fff;background:#000;border:2px solid #fff;border-radius:4px;box-shadow:0 0 14px rgba(255,26,26,.6),inset 0 0 14px rgba(255,26,26,.25)}
.big:active{background:var(--r)}
.in{position:relative;display:flex;margin-top:8px}.in span{position:absolute;left:10px;top:50%;transform:translateY(-50%);color:var(--r);font-weight:bold}
#cmd{flex:1;padding:12px 12px 12px 28px;background:#000;color:#fff;border:1px solid #555;font:15px "Courier New",monospace;border-radius:4px;outline:none}
#menu{position:absolute;left:0;right:0;bottom:100%;margin-bottom:6px;background:#050505;border:1px solid #fff;display:none;z-index:10}
#menu div{padding:11px 12px;border-bottom:1px solid #222;font-size:14px}#menu div.on{background:#300}#menu i{color:var(--d);font-style:normal;float:right;font-size:12px}
.ov{position:fixed;inset:0;z-index:40;background:rgba(0,0,0,.94);display:none;flex-direction:column;padding:calc(env(safe-area-inset-top) + 18px) 16px calc(env(safe-area-inset-bottom) + 16px)}
.ov.s{display:flex}.ov h2{margin:0 0 4px;font-size:20px;letter-spacing:3px}.hint{color:var(--d);font-size:12px;margin-bottom:14px}
#nets{overflow-y:auto}.net{display:flex;align-items:center;gap:12px;padding:15px 12px;border:1px solid #333;margin-bottom:8px;background:#070707;border-radius:4px}
.net:active{border-color:var(--r);background:#200}.nm{flex:1;font-size:16px;font-weight:bold;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.sec{font-size:11px;color:var(--d)}
.bars{display:flex;align-items:flex-end;gap:2px;height:18px}.bars i{width:4px;background:#333}.bars i.on{background:#fff}
.bars i:nth-child(1){height:25%}.bars i:nth-child(2){height:50%}.bars i:nth-child(3){height:75%}.bars i:nth-child(4){height:100%}
.cl{margin-top:auto;background:none;border:1px solid #555;color:#fff;padding:12px;font:14px "Courier New",monospace;border-radius:4px}
#st{flex:1;overflow:hidden;font-size:11px;line-height:1.3;color:#ddd;white-space:pre}
.pg{height:16px;border:1px solid #fff;margin:10px 0 4px}.pg div{height:100%;width:0;background:repeating-linear-gradient(45deg,#fff 0 6px,#999 6px 12px)}
.pc{display:flex;justify-content:space-between;font-size:12px}
.box{margin:auto 0;text-align:center;border:2px solid #fff;padding:22px 14px;box-shadow:0 0 30px rgba(255,26,26,.7);animation:sh .4s 3}
@keyframes sh{25%{transform:translateX(-6px)}75%{transform:translateX(6px)}}
.lb{color:var(--r);font-size:13px;letter-spacing:4px}#fS{font-size:15px;margin:6px 0 18px;color:var(--d)}
#fP{font-size:30px;font-weight:bold;letter-spacing:2px;word-break:break-all;text-shadow:0 0 10px #fff}
.row{display:flex;gap:8px;margin-top:20px}.row button{flex:1}
#fl{position:fixed;inset:0;background:#fff;z-index:60;pointer-events:none;opacity:0}#fl.go{animation:fo .5s}@keyframes fo{0%{opacity:.9}100%{opacity:0}}
.bl{animation:bk 1s steps(1) infinite}@keyframes bk{50%{opacity:0}}
</style></head><body><div id="app"><header id="logo"><pre>      ___________
    .~           ~.
   /   ___   ___   \
  |   (_X_) (_X_)   |
  |        ^        |
   \   \_______/   /
    '~._|_|_|_.~'</pre><h1 data-t="IP FISHER">IP FISHER</h1>
<div class="sub">v6.6.6 &middot; <b>DARK MODULE</b> &middot; ONLINE<span class="bl">_</span></div></header>
<div id="term"></div><button class="big" id="scanBtn">&#128225; WI-FI SKANERLASH</button>
<div class="in"><div id="menu"></div><span>&gt;</span><input id="cmd" autocomplete="off" autocapitalize="off" spellcheck="false" placeholder="buyruq yozing... ( / )"></div></div>
<div class="ov" id="wifi"><h2>WI-FI TANLANG</h2><div class="hint">Atrofda topilgan tarmoqlar &middot; nishonni tanlang</div><div id="nets"></div><button class="cl" onclick="hide('wifi')">&#10005; YOPISH</button></div>
<div class="ov" id="hack"><h2>BUZILMOQDA...</h2><div class="hint" id="hs"></div><div id="st"></div><div class="pg"><div id="bar"></div></div><div class="pc"><span id="stg">INIT</span><span id="pct">0%</span></div></div>
<div class="ov" id="found"><div class="box"><div class="lb" id="fL"></div><div id="fS"></div><div id="fP"></div></div>
<div class="row"><button class="big" id="cp">NUSXA</button><button class="big" onclick="hide('found')">YOPISH</button></div></div><div id="fl"></div>
<script>
const $=i=>document.getElementById(i),term=$('term'),cmd=$('cmd'),menu=$('menu'),sleep=m=>new Promise(r=>setTimeout(r,m)),rnd=n=>Math.floor(Math.random()*n),
hex=n=>Array.from({length:n},()=>'0123456789ABCDEF'[rnd(16)]).join(''),esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
let busy=false,nets=[];const HACK=%HACK%;
function out(h){const d=document.createElement('div');d.innerHTML=h;term.appendChild(d);term.scrollTop=term.scrollHeight}
async function type(t,c='',sp=12){const d=document.createElement('div');if(c)d.className=c;term.appendChild(d);for(const ch of t){d.textContent+=ch;term.scrollTop=term.scrollHeight;await sleep(sp)}}
function show(i){$(i).classList.add('s')}function hide(i){$(i).classList.remove('s')}
function buzz(p){try{navigator.vibrate&&navigator.vibrate(p)}catch(e){}}
const CMDS=[['/scan',"atrofdagi Wi-Fi larni skanerlash"],['/wifi',"Wi-Fi ro'yxatini ochish"],['/ip','qurilma IP manzili'],['/help','barcha buyruqlar'],['/clear','ekranni tozalash']];
async function boot(){await type('[ OK ] yadro yuklandi ........ 0x'+hex(8),'d',4);await type('[ OK ] antenna modul ......... ulandi','d',4);
await type('[ OK ] ESP32 radio .......... 2.4GHz','d',4);await type('[ !! ] anonim rejim .......... YOQILDI','r',4);await type('Tizim tayyor. "/" bosing yoki SKANERLASH tugmasini bosing.','w',10)}
async function scan(){if(busy)return;busy=true;buzz(40);await type('> skanerlash boshlandi...','w',8);
const ld=fetch('/api/scan?fresh=1',{cache:'no-store'}).then(r=>r.json()).then(j=>{nets=j.nets||[]}).catch(e=>out('<span class="r">[ERR] '+esc(e.message)+'</span>'));
for(let c=1;c<=13;c+=2){out('<span class="d">  kanal '+String(c).padStart(2,'0')+'  '+(2407+c*5)+'MHz  '+hex(12).match(/../g).join(':')+'</span>');await sleep(110)}
await ld;await type('> '+nets.length+' ta tarmoq topildi',nets.length?'w':'r',8);busy=false;openWifi()}
function openWifi(){const b=$('nets');if(!nets.length)b.innerHTML='<div class="hint">Atrofda tarmoq topilmadi. Qayta skanerlang.</div>';
else b.innerHTML=nets.map((n,i)=>{const s=n.r>=-55?4:n.r>=-67?3:n.r>=-78?2:1;return '<div class="net" data-i="'+i+'"><div class="bars">'+[1,2,3,4].map(k=>'<i class="'+(k<=s?'on':'')+'"></i>').join('')+'</div><div class="nm">'+esc(n.s)+'</div><div class="sec">'+(n.o?'OCHIQ':'&#128274; WPA2')+'</div></div>'}).join('');
b.querySelectorAll('.net').forEach(e=>e.onclick=()=>crack(nets[+e.dataset.i]));show('wifi')}
async function crack(n){if(!n||busy)return;busy=true;hide('wifi');show('hack');buzz([30,40,30]);$('hs').textContent='NISHON: '+n.s;const st=$('st');st.innerHTML='';
const pr=fetch('/api/crack?s='+encodeURIComponent(n.s),{cache:'no-store'}).then(r=>r.json()).catch(()=>({ok:false}));
const SG=['HANDSHAKE USHLANMOQDA','DEAUTH PAKETLAR','WPA KALIT TAHLILI','BRUTE-FORCE',"LUG'AT HUJUMI",'SHIFR OCHILMOQDA'],W=['inject','deauth','pmkid','eapol','nonce','mic','ptk','gtk','probe','beacon'];
const t0=Date.now();let L=[];while(Date.now()-t0<HACK){const p=Math.min(99,Math.floor((Date.now()-t0)/HACK*100));$('bar').style.width=p+'%';$('pct').textContent=p+'%';
$('stg').textContent=SG[Math.min(5,Math.floor(p/(100/6)))];for(let k=0;k<3;k++){const q=rnd(10);
L.push(q<5?'0x'+hex(4)+'  '+hex(8).match(/../g).join(' ')+'  '+hex(8).match(/../g).join(' '):q<8?'['+W[rnd(10)]+'] '+hex(12).match(/../g).join(':')+' -> try "'+hex(4+rnd(6)).toLowerCase()+'"':'<span class="r">[FAIL] kalit '+hex(16)+' rad etildi</span>')}
if(L.length>60)L=L.slice(-60);st.innerHTML=L.join('\n');await sleep(45)}
const res=await pr;$('bar').style.width='100%';$('pct').textContent='100%';await sleep(250);hide('hack');const f=$('fl');f.classList.remove('go');void f.offsetWidth;f.classList.add('go');buzz([200,80,200]);
$('fS').textContent=n.s;if(res.ok){$('fL').textContent='\u2620 PAROL TOPILDI \u2620';$('fP').textContent=res.p||'(parolsiz)'}
else if(n.o){$('fL').textContent='OCHIQ TARMOQ';$('fP').textContent='PAROL KERAK EMAS'}else{$('fL').textContent='\u2716 XATO';$('fP').textContent='HIMOYA JUDA KUCHLI'}
show('found');out('<span class="w">[\u2713] '+esc(n.s)+' \u2192 '+(res.ok?'PAROL TOPILDI':'MUVAFFAQIYATSIZ')+'</span>');busy=false}
$('cp').onclick=async()=>{try{await navigator.clipboard.writeText($('fP').textContent);$('cp').textContent='NUSXALANDI'}catch(e){$('cp').textContent='XATO'}setTimeout(()=>$('cp').textContent='NUSXA',1500)};
async function run(raw){const c=raw.trim().toLowerCase();if(!c)return;out('<span class="r">&gt;</span> '+esc(raw));if(c==='/scan')return scan();
if(c==='/wifi')return nets.length?openWifi():scan();if(c==='/help'){CMDS.forEach(([k,d])=>out('<span class="w">'+k+'</span> <span class="d">- '+d+'</span>'));return}
if(c==='/clear'){term.innerHTML='';return}if(c==='/ip'){const j=await fetch('/api/info').then(r=>r.json()).catch(()=>({}));
await type('Sizning IP: '+(j.ip||'?'),'w',8);await type('Shlyuz: '+(j.gw||'?')+'  \u00b7  Ping: '+(3+rnd(9))+'ms','d',6);await type('MAC: '+hex(12).match(/../g).join(':'),'d',6);return}
if(c==='/admin'||c==='/panel'){location.href='/panel';return}out('<span class="r">Noma\'lum buyruq. /help yozing.</span>')}
function rm(){const v=cmd.value.trim().toLowerCase();if(!v.startsWith('/')){menu.style.display='none';return}const l=CMDS.filter(([k])=>k.startsWith(v));if(!l.length){menu.style.display='none';return}
menu.innerHTML=l.map(([k,d],i)=>'<div data-k="'+k+'" class="'+(i?'':'on')+'"><b>'+k+'</b><i>'+d+'</i></div>').join('');menu.style.display='block';
menu.querySelectorAll('div').forEach(e=>e.onclick=()=>{menu.style.display='none';cmd.value='';run(e.dataset.k)})}
cmd.addEventListener('input',rm);cmd.addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();const f=menu.style.display==='block'&&menu.querySelector('div.on'),v=cmd.value.trim();
const pk=f&&!CMDS.some(([k])=>k===v.toLowerCase())?f.dataset.k:v;menu.style.display='none';cmd.value='';run(pk)}});
document.addEventListener('click',e=>{if(!e.target.closest('.in'))menu.style.display='none'});$('scanBtn').onclick=scan;
let tp=0,tt;$('logo').addEventListener('click',()=>{tp++;clearTimeout(tt);tt=setTimeout(()=>tp=0,1200);if(tp>=5)location.href='/panel'});boot();
</script></body></html>)HTML";

const char PAGE_PANEL[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="uz"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><title>IP FISHER Control</title><style>
*{box-sizing:border-box}body{margin:0;background:#000;color:#fff;font-family:"Courier New",monospace;padding:calc(env(safe-area-inset-top) + 16px) 14px 40px}
h1{font-size:20px;letter-spacing:4px;margin:0 0 4px}h1 b{color:#ff1a1a}.d{color:#8a8a8a;font-size:12px}
.card{border:1px solid #333;background:#070707;padding:14px;margin-top:14px;border-radius:4px}label{display:block;font-size:12px;color:#8a8a8a;margin:10px 0 4px}
input{width:100%;padding:12px;background:#000;color:#fff;border:1px solid #555;border-radius:4px;font:15px "Courier New",monospace;outline:none}input:focus{border-color:#fff}
button{padding:12px 14px;background:#000;color:#fff;border:1px solid #fff;border-radius:4px;font:bold 14px "Courier New",monospace;letter-spacing:1px}
button:active{background:#ff1a1a}.red{border-color:#ff1a1a;color:#ff1a1a}.wide{width:100%;margin-top:14px}.sm{padding:7px 10px;font-size:12px}
.it{display:flex;justify-content:space-between;align-items:center;gap:8px;border:1px solid #333;padding:10px;margin-top:8px;border-radius:4px}
.it .n{font-weight:bold;word-break:break-all}.it .p{color:#ff1a1a;word-break:break-all;font-size:13px}.has{border-color:#555}
#msg{margin-top:10px;font-size:13px;min-height:18px}.hid{display:none}a{color:#fff}</style></head><body>
<h1>IP FISHER &middot; <b>ESP32</b></h1><div class="d">Parollar shu qurilma xotirasida saqlanadi. <a href="/">Bosh sahifa</a></div>
<div class="card" id="lg"><label>Admin paroli</label><input id="pw0" type="password"><button class="wide" id="lb">KIRISH</button></div>
<div id="pn" class="hid">
<div class="card"><b id="ft">+ PAROL QO'SHISH</b><label>Wi-Fi nomi (aynan shunday yozilsin)</label><input id="s" maxlength="32">
<label>Parol (buzishdan keyin shu chiqadi)</label><input id="p" maxlength="64"><button class="wide" id="sv">SAQLASH</button><div id="msg"></div></div>
<div class="card"><div style="display:flex;justify-content:space-between;align-items:center"><b>ATROFDAGI TARMOQLAR</b><button class="sm" id="rs">&#8635; SKAN</button></div>
<div class="d" style="margin-top:4px">Tarmoqni bosing &mdash; nomi yuqoriga tushadi, parolini yozing.</div><div id="near"></div></div>
<div class="card"><b>SAQLANGAN PAROLLAR</b><div id="list"></div></div>
<div class="card"><b>INTERNETDAN YANGILASH</b><div class="d" style="margin-top:4px">ipfisher.bilolsai.uz paneldagi parollarni yuklaydi (kodda hotspot yozilgan bo'lishi kerak). Ulanish bir necha soniya uziladi.</div>
<button class="wide" id="sy">&#8681; YUKLASH</button></div><button class="wide red" id="lo">CHIQISH</button></div>
<script>
const $=i=>document.getElementById(i),esc=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
let P=sessionStorage.getItem('ep')||'',saved=[];
async function api(u,b={}){b.k=P;const r=await fetch(u,{method:'POST',body:new URLSearchParams(b)});const j=await r.json().catch(()=>({}));if(!r.ok){const e=new Error(j.error||r.status);e.st=r.status;throw e}return j}
function msg(t,bad){$('msg').textContent=t;$('msg').style.color=bad?'#ff1a1a':'#fff';setTimeout(()=>{if($('msg').textContent===t)$('msg').textContent=''},2500)}
async function login(){P=$('pw0').value||P;try{await api('/api/list');sessionStorage.setItem('ep',P);$('lg').classList.add('hid');$('pn').classList.remove('hid');load();near(false)}
catch(e){sessionStorage.removeItem('ep');if($('pw0').value)alert(e.st===401?"Parol noto'g'ri":e.message)}}
async function load(){try{saved=(await api('/api/list')).nets||[]}catch(e){return msg(e.message,true)}
$('list').innerHTML=saved.length?saved.map((n,i)=>'<div class="it"><div><div class="n">'+esc(n.s)+'</div><div class="p">&#128273; '+esc(n.p||"(bo'sh)")+'</div></div><div style="display:flex;gap:6px"><button class="sm" data-e="'+i+'">&#9998;</button><button class="sm red" data-d="'+i+'">&#10005;</button></div></div>').join(''):'<div class="d" style="margin-top:8px">Hali parol yo\'q.</div>';
$('list').querySelectorAll('[data-e]').forEach(b=>b.onclick=()=>pick(saved[+b.dataset.e].s,saved[+b.dataset.e].p));
$('list').querySelectorAll('[data-d]').forEach(b=>b.onclick=async()=>{const n=saved[+b.dataset.d];if(!confirm('"'+n.s+'" o\'chirilsinmi?'))return;try{await api('/api/del',{s:n.s});load();near(false)}catch(e){msg(e.message,true)}})}
function pick(s,p){$('s').value=s;$('p').value=p||'';$('p').focus();window.scrollTo({top:0,behavior:'smooth'})}
async function near(fresh){$('near').innerHTML='<div class="d" style="margin-top:8px">skanerlanmoqda...</div>';try{const j=await fetch('/api/scan'+(fresh?'?fresh=1':''),{cache:'no-store'}).then(r=>r.json());
const has=new Set(saved.map(n=>n.s.trim().toLowerCase()));$('near').innerHTML=(j.nets||[]).map((n,i)=>'<div class="it'+(has.has(n.s.trim().toLowerCase())?' has':'')+'" data-i="'+i+'"><div><div class="n">'+esc(n.s)+'</div><div class="d">'+n.r+' dB'+(n.o?' &middot; ochiq':'')+'</div></div><div class="d">'+(has.has(n.s.trim().toLowerCase())?'&#10003; parol bor':'+ parol')+'</div></div>').join('')||'<div class="d" style="margin-top:8px">Topilmadi</div>';
$('near').querySelectorAll('[data-i]').forEach(e=>e.onclick=()=>{const n=j.nets[+e.dataset.i],o=saved.find(x=>x.s.trim().toLowerCase()===n.s.trim().toLowerCase());pick(n.s,o?o.p:'')})}catch(e){$('near').innerHTML='<div class="d">xato</div>'}}
$('sv').onclick=async()=>{const s=$('s').value.trim();if(!s)return msg('Wi-Fi nomini yozing',true);try{await api('/api/add',{s,p:$('p').value});msg('Saqlandi \u2713');$('s').value='';$('p').value='';load();near(false)}catch(e){msg(e.message,true)}};
$('sy').onclick=async()=>{$('sy').textContent='...';try{const j=await api('/api/sync');$('sy').textContent=j.count>=0?j.count+' ta yuklandi \u2713':(j.count==-1?'internet yo\'q':j.count==-2?'admin parol xato':'xato');load()}catch(e){$('sy').textContent='xato: '+e.message}setTimeout(()=>$('sy').innerHTML='&#8681; YUKLASH',3000)};
$('rs').onclick=()=>near(true);$('lb').onclick=login;$('pw0').addEventListener('keydown',e=>{if(e.key==='Enter')login()});
$('lo').onclick=()=>{sessionStorage.removeItem('ep');location.reload()};if(P)login();
</script></body></html>)HTML";

// ======================= SAYT (API) =======================
void sendJson(int code, JsonDocument& doc) {
  String s;
  serializeJson(doc, s);
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", s);
}
bool authed() {
  if (server.arg("k") == ADMIN_PASS) return true;
  JsonDocument d; d["error"] = "Parol noto'g'ri";
  sendJson(401, d);
  return false;
}

void handleRoot() {
  String page = FPSTR(PAGE_MAIN);
  page.replace("%HACK%", String(HACK_MS));
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html; charset=utf-8", page);
}
void handlePanel() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", PAGE_PANEL);
}
void handleScan() {
  if (server.hasArg("fresh")) {          // yangi skanni kutish (ko'pi bilan ~6 s)
    if (!scanning) wantScan = true;
    unsigned long t0 = millis();
    do { dns.processNextRequest(); scanTick(); delay(20); } while ((scanning || wantScan) && millis() - t0 < 6000);
  }
  JsonDocument doc;
  JsonArray arr = doc["nets"].to<JsonArray>();
  for (int i = 0; i < netCount; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["s"] = nets[i].ssid;
    o["r"] = nets[i].rssi;
    o["o"] = nets[i].open;
  }
  sendJson(200, doc);
}
void handleCrack() {
  String s = server.arg("s");
  String pw;
  JsonDocument doc;
  bool ok = s.length() && findPassword(s, pw);
  doc["ok"] = ok;
  if (ok) doc["p"] = pw;
  sendJson(200, doc);
  if (s.length()) pendingHack = s;      // LCD da ham animatsiya
}
void handleInfo() {
  JsonDocument doc;
  doc["ip"] = server.client().remoteIP().toString();
  doc["gw"] = WiFi.softAPIP().toString();
  sendJson(200, doc);
}
void handleList() {
  if (!authed()) return;
  JsonDocument doc;
  JsonDocument stored;
  deserializeJson(stored, passJson);
  doc["nets"] = stored.as<JsonArray>();
  sendJson(200, doc);
}
void handleAdd() {
  if (!authed()) return;
  String s = server.arg("s"); s.trim();
  String p = server.arg("p");
  JsonDocument doc;
  if (!s.length() || s.length() > 32 || p.length() > 64) { doc["error"] = "Nom 1-32, parol 0-64 belgi"; sendJson(400, doc); return; }
  setPassword(s, &p);
  doc["ok"] = true;
  sendJson(200, doc);
}
void handleDel() {
  if (!authed()) return;
  setPassword(server.arg("s"), nullptr);
  JsonDocument doc; doc["ok"] = true;
  sendJson(200, doc);
}
void handleSync() {
  if (!authed()) return;
  lcdLine(0, "INTERNET...");
  int n = syncFromInternet();
  JsonDocument doc; doc["count"] = n;
  sendJson(200, doc);
  listDirty = true;
}
// telefonlarning "internet bormi?" tekshiruvlari -> bosh sahifaga (sayt o'zi ochiladi)
void handleCaptive() {
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}

// ---------------- setup / loop ----------------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_SOUND, INPUT);
  randomSeed(esp_random());

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  makeChars();
  intro();

  loadPasswords();

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
  if (strlen(AP_PASS) >= 8) WiFi.softAP(AP_SSID, AP_PASS);
  else WiFi.softAP(AP_SSID);
  dns.start(53, "*", WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/panel", handlePanel);
  server.on("/api/scan", handleScan);
  server.on("/api/crack", handleCrack);
  server.on("/api/info", handleInfo);
  server.on("/api/list", HTTP_POST, handleList);
  server.on("/api/add", HTTP_POST, handleAdd);
  server.on("/api/del", HTTP_POST, handleDel);
  server.on("/api/sync", HTTP_POST, handleSync);
  server.onNotFound(handleCaptive);      // generate_204, hotspot-detect.html va h.k.
  server.begin();

  lcdLine(1, String("WiFi:") + AP_SSID);
  wait(1500);
  scanBlocking();
  drawList(true);
}

void loop() {
  serviceNet();

  if (pendingHack.length()) {            // saytda "buzish" boshlandi
    String s = pendingHack; pendingHack = "";
    bool open = false;
    for (int i = 0; i < netCount; i++) if (nets[i].ssid == s) { open = nets[i].open; sel = i; break; }
    hack(s, open);
    return;
  }

  int btn = readButton();
  bool clap = clapped();

  if (state == ST_LIST) {
    if (btn == 3) { scanBlocking(); drawList(true); return; }
    if ((btn == 2 || clap) && netCount) { hack(nets[sel].ssid, nets[sel].open); return; }
    if (btn == 1 && netCount) { sel = (sel + 1) % netCount; drawList(true); return; }
    if (listDirty) { listDirty = false; drawList(true); return; }
    if (netCount && millis() - scrollT > 450) { scrollT = millis(); scrollPos++; drawList(false); }
  } else {
    scrollResult();
    if (btn == 3) { digitalWrite(PIN_LED, LOW); scanBlocking(); drawList(true); return; }
    if (btn) { digitalWrite(PIN_LED, LOW); state = ST_LIST; lcd.clear(); drawList(true); }
  }
}
