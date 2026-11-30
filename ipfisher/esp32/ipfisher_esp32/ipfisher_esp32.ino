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
#include "pages.h"     // sayt sahifalari shu faylda (ikkalasi bitta papkada turishi kerak)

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

#define HACK_MS    16000  // buzish animatsiyasi (ms) - saytdagi animatsiya bilan bir xil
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
