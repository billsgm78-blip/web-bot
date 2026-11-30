/*
  IP FISHER - ESP32 hazil qurilmasi
  ---------------------------------
  - ESP32 o'zi atrofdagi HAQIQIY Wi-Fi tarmoqlarni skanerlaydi, LCD da 4 ta tugma bilan boshqariladi
  - ESP32 "IP_FISHER" nomli Wi-Fi tarqatadi: telefon ulansa sayt o'zi ochiladi (192.168.4.1)
  - "Buzish" LCD da ham, telefondagi saytda ham ko'rinadi
  - Parol ESP32 bazasida bo'lsa ko'rsatiladi, bo'lmasa "URINISH QIYIN BO'LDI"
  - Parollar: telefonda 192.168.4.1/panel (internet kerak emas)

  ULANISH:
    LCD (orqasidagi I2C plata, 4 ta sim):
      GND -> GND      VCC -> VIN (5V)      SDA -> GPIO21      SCL -> GPIO22

    Tugmalar (bir oyog'i GPIO ga, qarama-qarshi burchakdagi oyog'i GND ga):
      TEPA   -> GPIO32      PAST    -> GPIO33
      ENTER  -> GPIO27      ORQAGA  -> GPIO14
    LED: platadagi ko'k LED (GPIO2) - qo'shimcha sim kerak emas
    Ovoz sensori (ixtiyoriy): DO -> GPIO34, + -> 3V3, G -> GND, keyin USE_SOUND ni true qiling

  TUGMALAR:
    Ro'yxatda:  TEPA/PAST - tarmoq tanlash,  ENTER - buzish,  ORQAGA - menyu
    Buzishda:   ORQAGA - bekor qilish
    Natijada:   istalgan tugma - ro'yxatga qaytish
    Menyuda:    qayta skanerlash, orqa yorug'lik, Wi-Fi nomi, sayt manzili, parollar soni

  EKRAN YONIB, YOZUV KO'RINMASA: I2C platadagi ko'k vintni kichik otvertka bilan buring (kontrast).
  Ekran manzili (0x27 yoki 0x3F) avtomatik aniqlanadi.

  Arduino IDE:
    Board: "ESP32 Dev Module"   (Boards Manager: "esp32" by Espressif Systems)
    Kutubxonalar: "LiquidCrystal I2C" (Frank de Brabander), "ArduinoJson" (Benoit Blanchon, 7-versiya)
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
const char* AP_SSID    = "IP_FISHER";        // ESP32 tarqatadigan Wi-Fi nomi
const char* AP_PASS    = "";                 // bo'sh = parolsiz. Parol kerak bo'lsa kamida 8 belgi
const char* ADMIN_PASS = "ADMIN_PAROLINGIZ"; // <-- 192.168.4.1/panel paroli

// Ixtiyoriy: ipfisher.bilolsai.uz paneldan yangilash uchun telefon hotspot'i (bo'sh = o'chiq)
const char* NET_SSID   = "";
const char* NET_PASS   = "";
const char* API_URL = "https://blwapspmzvcpadoydzwg.supabase.co/functions/v1/ipfisher";

// LCD (I2C plata orqali)
#define LCD_SDA  21
#define LCD_SCL  22
#define LCD_COLS 16
#define LCD_ROWS 2

// Tugmalar (ikkinchi oyog'i GND ga)
#define BTN_UP    32
#define BTN_DOWN  33
#define BTN_OK    27
#define BTN_BACK  14

#define PIN_LED   2
#define PIN_SOUND 34
#define USE_SOUND false       // ovoz sensori ulangan bo'lsa true qiling
#define SOUND_ACTIVE HIGH     // sensor shovqinda LOW bersa, LOW qiling

#define HACK_MS    14000      // buzish davomiyligi (ms) - saytdagi bilan bir xil
#define MAX_NETS   30
#define SCAN_EVERY 20000      // fonda qayta skanerlash oralig'i (ms)
// ==========================================================

// I2C manzil platalarda 0x27 yoki 0x3F bo'ladi - qaysi biri javob bersa, o'sha ishlatiladi
LiquidCrystal_I2C lcd27(0x27, LCD_COLS, LCD_ROWS);
LiquidCrystal_I2C lcd3F(0x3F, LCD_COLS, LCD_ROWS);
LiquidCrystal_I2C* lcdp = &lcd27;
#define lcd (*lcdp)
Preferences prefs;
WebServer server(80);
DNSServer dns;

struct Net { String ssid; int32_t rssi; bool open; };
Net nets[MAX_NETS];
int netCount = 0;
int sel = 0;

String passJson = "[]";       // [{"s":"nom","p":"parol"}] - ESP32 xotirasida
bool backlightOn = true;

enum State { ST_LIST, ST_MENU, ST_INFO, ST_RESULT };
State state = ST_LIST;
int menuSel = 0;
String resultText;
unsigned long scrollT = 0;
int scrollPos = 0;

bool scanning = false, wantScan = true, listDirty = false;
unsigned long lastScan = 0;
String pendingHack = "";      // saytdan kelgan "buzish" so'rovi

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
void serviceNet() {            // animatsiyalar paytida ham sayt javob bersin
  dns.processNextRequest();
  server.handleClient();
  scanTick();
}
void wait(unsigned long ms) {  // delay() o'rniga - sayt "qotib" qolmaydi
  unsigned long t0 = millis();
  while (millis() - t0 < ms) { serviceNet(); delay(2); }
}

// ---------------- tugmalar ----------------
#define B_NONE -1
#define B_UP    0
#define B_DOWN  1
#define B_OK    2
#define B_BACK  3
const uint8_t BTN_PINS[4] = {BTN_UP, BTN_DOWN, BTN_OK, BTN_BACK};
bool btnDown[4] = {false, false, false, false};
unsigned long btnT[4] = {0, 0, 0, 0};
unsigned long btnRep[4] = {0, 0, 0, 0};

int pollButtons() {            // bosilgan tugma (TEPA/PAST ushlab turilsa takrorlanadi)
  unsigned long now = millis();
  for (int i = 0; i < 4; i++) {
    bool pressed = digitalRead(BTN_PINS[i]) == LOW;
    if (pressed && !btnDown[i]) {
      if (now - btnT[i] > 40) { btnDown[i] = true; btnT[i] = now; btnRep[i] = now + 450; return i; }
    } else if (!pressed && btnDown[i]) {
      btnDown[i] = false; btnT[i] = now;
    } else if (pressed && btnDown[i] && (i == B_UP || i == B_DOWN) && now >= btnRep[i]) {
      btnRep[i] = now + 150; return i;
    }
  }
  return B_NONE;
}
bool clapped() {
  if (!USE_SOUND) return false;
  static unsigned long last = 0;
  if (digitalRead(PIN_SOUND) == SOUND_ACTIVE && millis() - last > 1500) { last = millis(); return true; }
  return false;
}

// ---------------- parollar xotirasi ----------------
void loadSettings() {
  prefs.begin("ipfisher", true);
  passJson = prefs.getString("nets", "[]");
  backlightOn = prefs.getBool("light", true);
  prefs.end();
}
void savePasswords() {
  prefs.begin("ipfisher", false);
  prefs.putString("nets", passJson);
  prefs.end();
}
void saveLight() {
  prefs.begin("ipfisher", false);
  prefs.putBool("light", backlightOn);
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
int passwordCount() {
  JsonDocument doc;
  if (deserializeJson(doc, passJson)) return 0;
  return doc.as<JsonArray>().size();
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

void scanBlocking() {           // skan tugashini LCD animatsiyasi bilan kutish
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
int syncFromInternet() {     // yuklangan soni, -1 internet yo'q, -2 parol xato, -3 xato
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

// ---------------- LCD ekranlari ----------------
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
  lcd.setCursor(0, 0); lcd.write((uint8_t)CH_SKULL); lcd.print(" IP FISHER "); lcd.write((uint8_t)CH_SKULL);
  lcdLine(1, "v6.6.6  DARK MOD");
}

void drawList(bool reset) {
  if (netCount == 0) {
    lcdLine(0, "TARMOQ YO'Q");
    lcdLine(1, "ENTER = SKAN");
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
  lcd.write((uint8_t)CH_WIFI);
  int b = bars(n.rssi);
  for (int i = 0; i < 4; i++) lcd.write(i < b ? (uint8_t)4 : (uint8_t)'_');
  String r = " " + String(n.rssi) + "dB ";
  lcd.print(r);
  int used = 1 + 4 + (int)r.length();
  int left = LCD_COLS - used;
  if (n.open) { String o = left >= 5 ? "OCHIQ" : "OP"; lcd.print(o); used += o.length(); }
  else { lcd.write((uint8_t)CH_LOCK); used += 1; if (left >= 4) { lcd.print("WPA"); used += 3; } }
  for (int i = used; i < LCD_COLS; i++) lcd.print(' ');
}

const char* MENU_ITEMS[] = {"Qayta skanerlash", "Orqa yorug'lik", "Wi-Fi nomi", "Sayt manzili", "Parollar soni"};
const int MENU_N = 5;
void drawMenu() {
  lcdLine(0, "MENYU  " + String(menuSel + 1) + "/" + String(MENU_N));
  lcdLine(1, String(">") + MENU_ITEMS[menuSel]);
}
void showInfo(const String& a, const String& b) {
  lcdLine(0, a);
  lcdLine(1, b);
  state = ST_INFO;
}

// ---------------- "buzish" (LCD) ----------------
// qaytaradi: false - ORQAGA bilan bekor qilindi
bool hack(const String& ssid, bool isOpen) {
  const char* stages[] = {"HANDSHAKE", "DEAUTH", "WPA TAHLIL", "BRUTEFORCE", "LUG'AT HUJUM", "SHIFR OCHISH"};
  const char* words[] = {"inject", "pmkid", "eapol", "nonce", "mic", "ptk", "gtk", "probe"};
  lcd.clear();
  lcdLine(0, "NISHON:");
  lcdLine(1, ssid);
  for (int i = 0; i < 6; i++) { digitalWrite(PIN_LED, i % 2); wait(150); }

  unsigned long t0 = millis();
  int lastStage = -1;
  while (millis() - t0 < HACK_MS) {
    if (pollButtons() == B_BACK) {
      digitalWrite(PIN_LED, LOW);
      lcdLine(0, "BEKOR QILINDI");
      lcdLine(1, "");
      wait(900);
      return false;
    }
    float p = (float)(millis() - t0) / HACK_MS;
    int stage = (int)(p * 6);
    if (stage > 5) stage = 5;
    // 1-qator: saytdagidek oqim (bosqich nomi / hex / try / FAIL)
    String line;
    if (stage != lastStage) { line = String(">") + stages[stage]; lastStage = stage; }
    else {
      int q = random(10);
      if (q < 4) line = "0x" + hexStr(4) + " " + hexStr(8);
      else if (q < 8) { String w = words[random(8)]; String t = hexStr(4 + random(4)); t.toLowerCase(); line = w + " try " + t; }
      else line = "FAIL " + hexStr(11);
    }
    lcdLine(0, line);
    // 2-qator: progress bar + foiz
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
    wait(150 + random(80));
  }

  String pw;
  bool found = findPassword(ssid, pw);
  for (int i = 0; i < 3; i++) { lcd.noBacklight(); wait(90); lcd.backlight(); wait(90); }
  if (!backlightOn) lcd.noBacklight();
  lcd.clear();
  resultText = "";
  if (found) {
    lcd.setCursor(0, 0); lcd.write((uint8_t)CH_SKULL); lcd.print(" PAROL TOPILDI"); lcd.write((uint8_t)CH_SKULL);
    resultText = pw.length() ? pw : String("(parolsiz)");
    lcdLine(1, resultText);
  } else if (isOpen) {
    lcdLine(0, "OCHIQ TARMOQ!");
    lcdLine(1, "PAROL KERAK EMAS");
  } else {
    lcdLine(0, "URINISH QIYIN");
    lcdLine(1, "BO'LDI    :(  X");
  }
  digitalWrite(PIN_LED, found ? HIGH : LOW);
  state = ST_RESULT;
  scrollPos = 0; scrollT = millis();
  return true;
}

void scrollResult() {
  if ((int)resultText.length() <= LCD_COLS) return;
  if (millis() - scrollT < 450) return;
  scrollT = millis();
  String ring = resultText + "   " + resultText;
  int p = scrollPos++ % (resultText.length() + 3);
  lcdLine(1, ring.substring(p, p + LCD_COLS));
}

void backToList() {
  digitalWrite(PIN_LED, LOW);
  state = ST_LIST;
  lcd.clear();
  drawList(true);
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
  if (s.length()) pendingHack = s;      // LCD da ham buzish boshlanadi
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
void handleCaptive() {          // telefonlarning "internet bormi?" tekshiruvi -> bosh sahifa
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}

// ======================= setup / loop =======================
void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 4; i++) pinMode(BTN_PINS[i], INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_SOUND, INPUT);
  randomSeed(esp_random());

  loadSettings();

  Wire.begin(LCD_SDA, LCD_SCL);
  Wire.beginTransmission(0x3F);
  if (Wire.endTransmission() == 0) lcdp = &lcd3F;   // aks holda 0x27
  lcd.init();
  if (backlightOn) lcd.backlight(); else lcd.noBacklight();
  makeChars();
  intro();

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
  server.onNotFound(handleCaptive);
  server.begin();

  lcdLine(1, String("WiFi:") + AP_SSID);
  wait(1500);
  scanBlocking();
  drawList(true);
}

void loop() {
  serviceNet();

  if (pendingHack.length()) {            // telefonda "buzish" boshlandi
    String s = pendingHack; pendingHack = "";
    bool open = false;
    for (int i = 0; i < netCount; i++) if (nets[i].ssid == s) { open = nets[i].open; sel = i; break; }
    if (!hack(s, open)) backToList();
    return;
  }

  int b = pollButtons();
  bool clap = clapped();

  switch (state) {
    case ST_LIST:
      if (b == B_UP && netCount)   { sel = (sel - 1 + netCount) % netCount; drawList(true); }
      else if (b == B_DOWN && netCount) { sel = (sel + 1) % netCount; drawList(true); }
      else if (b == B_OK || clap) {
        if (netCount == 0) { scanBlocking(); drawList(true); }
        else if (!hack(nets[sel].ssid, nets[sel].open)) backToList();
      }
      else if (b == B_BACK) { state = ST_MENU; menuSel = 0; drawMenu(); }
      else if (listDirty) { listDirty = false; drawList(true); }
      else if (netCount && millis() - scrollT > 450) { scrollT = millis(); scrollPos++; drawList(false); }
      break;

    case ST_MENU:
      if (b == B_UP)   { menuSel = (menuSel - 1 + MENU_N) % MENU_N; drawMenu(); }
      else if (b == B_DOWN) { menuSel = (menuSel + 1) % MENU_N; drawMenu(); }
      else if (b == B_BACK) backToList();
      else if (b == B_OK) {
        if (menuSel == 0) { scanBlocking(); backToList(); }
        else if (menuSel == 1) {
          backlightOn = !backlightOn; saveLight();
          if (backlightOn) lcd.backlight(); else lcd.noBacklight();
          showInfo("Orqa yorug'lik:", backlightOn ? "YONIQ" : "O'CHIQ");
        }
        else if (menuSel == 2) showInfo("Wi-Fi nomi:", AP_SSID);
        else if (menuSel == 3) showInfo("Sayt manzili:", WiFi.softAPIP().toString());
        else showInfo("Parollar soni:", String(passwordCount()) + " ta");
      }
      break;

    case ST_INFO:
      if (b != B_NONE) { state = ST_MENU; drawMenu(); }
      break;

    case ST_RESULT:
      scrollResult();
      if (b != B_NONE) backToList();
      break;
  }
}
