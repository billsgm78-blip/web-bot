/*
  IP FISHER — ESP32 + 16x2 I2C LCD hazil qurilmasi
  ------------------------------------------------
  - Atrofdagi HAQIQIY Wi-Fi tarmoqlarni skanerlaydi va LCD da ko'rsatadi
  - Tanlangan tarmoq uchun "buzish" animatsiyasi (LCD + LED)
  - Parolni ipfisher.bilolsai.uz admin panelidan oladi (Wi-Fi nomi bo'yicha moslab)
  - Internet bo'lmasa, oxirgi yuklangan ro'yxat xotiradan olinadi

  ULANISH (ESP32 DevKit):
    LCD I2C (PCF8574 plata):  GND->GND  VCC->VIN(5V)  SDA->GPIO21  SCL->GPIO22
    Ovoz sensori (KY-037/038): GND->GND  VCC->3V3  DO->GPIO34
    LED:  GPIO2 -> 220 Om rezistor -> LED (+), LED (-) -> GND  (platadagi ko'k LED ham yonadi)
    Tugma: platadagi BOOT tugmasi (GPIO0) — qo'shimcha sim kerak emas

  BOSHQARUV:
    BOOT qisqa bosish      -> keyingi tarmoq
    BOOT 1 soniya ushlash  -> tanlangan tarmoqni "buzish"
    BOOT 3 soniya ushlash  -> qayta skanerlash + paneldan yangilash
    Qarsak chalish (ovoz)  -> tanlangan tarmoqni "buzish"

  Arduino IDE:
    Board: "ESP32 Dev Module"   (Boards Manager: "esp32" by Espressif)
    Kutubxonalar (Library Manager):
      - LiquidCrystal I2C  (Frank de Brabander)
      - ArduinoJson        (Benoit Blanchon, 7-versiya)
*/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>

// ======================= SOZLAMALAR =======================
// Internet uchun Wi-Fi (masalan, telefoningizdagi "Modem rejimi"/hotspot)
const char* NET_SSID   = "iPhone";          // <-- hotspot nomi
const char* NET_PASS   = "12345678";        // <-- hotspot paroli
const char* ADMIN_PASS = "ADMIN_PAROLINGIZ"; // <-- ipfisher admin panel paroli

const char* API_URL = "https://blwapspmzvcpadoydzwg.supabase.co/functions/v1/ipfisher";

#define LCD_ADDR   0x27   // ekran yonmasa yoki faqat kvadratlar chiqsa 0x3F qilib ko'ring
#define LCD_COLS   16
#define LCD_ROWS   2

#define PIN_BTN    0      // BOOT tugmasi
#define PIN_LED    2
#define PIN_SOUND  34     // ovoz sensori DO
#define SOUND_ACTIVE HIGH // sensor shovqinda LOW bersa, LOW qiling
#define USE_SOUND  true   // ovoz sensori yo'q bo'lsa false qiling

#define HACK_MS    6500   // buzish animatsiyasi davomiyligi (ms)
#define MAX_NETS   30
// ==========================================================

LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);
Preferences prefs;

struct Net {
  String ssid;
  int32_t rssi;
  bool open;
};
Net nets[MAX_NETS];
int netCount = 0;
int sel = 0;

// paneldan olingan ro'yxat (JSON matni sifatida xotirada saqlanadi)
String panelJson = "[]";

enum State { ST_LIST, ST_RESULT };
State state = ST_LIST;
String resultText;            // natija ekranidagi parol (uzun bo'lsa aylanadi)

// ---------------- maxsus belgilar ----------------
byte chFill[5][8];  // progress: 1..5 ustun to'la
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

// tugma: 0 = hech narsa, 1 = qisqa, 2 = uzun (1 s), 3 = juda uzun (3 s)
int readButton() {
  if (digitalRead(PIN_BTN) != LOW) return 0;
  unsigned long t0 = millis();
  bool shownLong = false, shownVeryLong = false;
  while (digitalRead(PIN_BTN) == LOW) {
    unsigned long d = millis() - t0;
    if (d > 1000 && !shownLong) { shownLong = true; digitalWrite(PIN_LED, HIGH); }
    if (d > 3000 && !shownVeryLong) { shownVeryLong = true; lcdLine(1, "QAYTA SKAN...   "); }
    delay(10);
  }
  digitalWrite(PIN_LED, LOW);
  unsigned long d = millis() - t0;
  if (d < 40) return 0;          // shovqin
  if (d >= 3000) return 3;
  if (d >= 1000) return 2;
  return 1;
}

bool clapped() {
  if (!USE_SOUND) return false;
  static unsigned long last = 0;
  if (digitalRead(PIN_SOUND) == SOUND_ACTIVE && millis() - last > 1500) {
    last = millis();
    return true;
  }
  return false;
}

// ---------------- boshlang'ich ekran ----------------
void intro() {
  lcd.clear();
  for (int i = 0; i < 6; i++) {          // glitch
    lcdLine(0, hexStr(LCD_COLS));
    lcdLine(1, hexStr(LCD_COLS));
    digitalWrite(PIN_LED, i % 2);
    delay(90);
  }
  digitalWrite(PIN_LED, LOW);
  lcd.clear();
  lcd.setCursor(0, 0); lcd.write(CH_SKULL); lcd.print(" IP FISHER "); lcd.write(CH_SKULL);
  lcdLine(1, "v6.6.6  DARK MOD");
  delay(1500);
}

// ---------------- paneldan ro'yxat olish ----------------
void loadCache() {
  prefs.begin("ipfisher", true);
  panelJson = prefs.getString("nets", "[]");
  prefs.end();
}

bool syncPanel() {
  lcdLine(0, "PANELGA ULANISH");
  WiFi.mode(WIFI_STA);
  WiFi.begin(NET_SSID, NET_PASS);
  unsigned long t0 = millis();
  int dot = 0;
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) {
    lcd.setCursor(0, 1);
    lcd.print("internet");
    for (int i = 0; i < 8; i++) lcd.print(i < dot ? '.' : ' ');
    dot = (dot + 1) % 9;
    delay(250);
  }
  bool ok = false;
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    if (http.begin(client, API_URL)) {
      http.addHeader("Content-Type", "application/json");
      http.addHeader("X-Admin-Pass", ADMIN_PASS);
      http.setTimeout(10000);
      int code = http.POST("{\"a\":\"admin_list\"}");
      if (code == 200) {
        String body = http.getString();
        JsonDocument doc;
        if (!deserializeJson(doc, body)) {
          // faqat nom va parolni saqlaymiz
          JsonDocument slim;
          JsonArray arr = slim.to<JsonArray>();
          for (JsonObject n : doc["networks"].as<JsonArray>()) {
            JsonObject o = arr.add<JsonObject>();
            o["s"] = n["ssid"].as<const char*>();
            o["p"] = n["password"].as<const char*>();
          }
          panelJson = "";
          serializeJson(slim, panelJson);
          prefs.begin("ipfisher", false);
          prefs.putString("nets", panelJson);
          prefs.end();
          ok = true;
        }
      } else if (code == 401) {
        lcdLine(1, "ADMIN PAROL XATO");
        delay(1500);
      }
      http.end();
    }
  }
  WiFi.disconnect(false, false);
  lcdLine(1, ok ? "PANEL: OK" : "OFLAYN REJIM");
  delay(700);
  return ok;
}

// SSID bo'yicha parol qidirish (katta-kichik harf farqi hisobga olinmaydi)
bool findPassword(const String& ssid, String& out) {
  JsonDocument doc;
  if (deserializeJson(doc, panelJson)) return false;
  String a = ssid; a.trim(); a.toLowerCase();
  for (JsonObject n : doc.as<JsonArray>()) {
    String b = n["s"].as<String>(); b.trim(); b.toLowerCase();
    if (a == b) { out = n["p"].as<String>(); return true; }
  }
  return false;
}

// ---------------- skanerlash ----------------
void scan() {
  lcd.clear();
  lcdLine(0, "SKANERLASH...");
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(false, false);
  delay(100);
  WiFi.scanNetworks(true);  // fonda skan, ekranda animatsiya
  int frame = 0;
  int16_t res;
  while ((res = WiFi.scanComplete()) == WIFI_SCAN_RUNNING) {
    lcd.setCursor(0, 1);
    lcd.print("CH");
    lcd.print((frame % 13) + 1 < 10 ? "0" : "");
    lcd.print((frame % 13) + 1);
    lcd.print(" ");
    lcd.print(hexStr(LCD_COLS - 5));
    digitalWrite(PIN_LED, frame % 2);
    frame++;
    delay(120);
  }
  digitalWrite(PIN_LED, LOW);

  netCount = 0;
  if (res > 0) {
    for (int i = 0; i < res && netCount < MAX_NETS; i++) {
      String s = WiFi.SSID(i);
      if (s.length() == 0) continue;            // yashirin tarmoq
      bool dup = false;                          // bir xil nomli (5G/2.4G) takrorlar
      for (int j = 0; j < netCount; j++) if (nets[j].ssid == s) { dup = true; if (WiFi.RSSI(i) > nets[j].rssi) nets[j].rssi = WiFi.RSSI(i); break; }
      if (dup) continue;
      nets[netCount].ssid = s;
      nets[netCount].rssi = WiFi.RSSI(i);
      nets[netCount].open = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
      netCount++;
    }
    // kuchli signal birinchi
    for (int i = 0; i < netCount; i++)
      for (int j = i + 1; j < netCount; j++)
        if (nets[j].rssi > nets[i].rssi) { Net t = nets[i]; nets[i] = nets[j]; nets[j] = t; }
  }
  WiFi.scanDelete();

  lcdLine(0, String(netCount) + " TA TARMOQ");
  lcdLine(1, netCount ? "TOPILDI!" : "TOPILMADI :(");
  delay(1200);
  sel = 0;
  state = ST_LIST;
}

// ---------------- ro'yxat ekrani ----------------
unsigned long scrollT = 0;
int scrollPos = 0;

void drawList(bool reset) {
  if (netCount == 0) {
    lcdLine(0, "TARMOQ YO'Q");
    lcdLine(1, "3s BOSING=SKAN");
    return;
  }
  if (reset) { scrollPos = 0; scrollT = millis(); }
  Net& n = nets[sel];
  // 1-qator: raqam + nom (uzun nom aylanadi)
  String head = String(sel + 1) + "/" + String(netCount) + " ";
  int room = LCD_COLS - head.length();
  String name = n.ssid;
  if ((int)name.length() > room) {
    String ring = name + "   " + name;
    int p = scrollPos % (name.length() + 3);
    name = ring.substring(p, p + room);
  }
  lcdLine(0, head + name);
  // 2-qator: signal + himoya
  lcd.setCursor(0, 1);
  lcd.write(CH_WIFI);
  int b = bars(n.rssi);
  for (int i = 0; i < 4; i++) lcd.write(i < b ? (uint8_t)4 : (uint8_t)'_');
  String r = " " + String(n.rssi) + "dB ";
  lcd.print(r);
  int used = 1 + 4 + r.length();
  int left = LCD_COLS - used;
  if (n.open) { String o = left >= 5 ? "OCHIQ" : "OP"; lcd.print(o); used += o.length(); }
  else { lcd.write(CH_LOCK); used += 1; if (left >= 4) { lcd.print("WPA"); used += 3; } }
  for (int i = used; i < LCD_COLS; i++) lcd.print(' ');
}

// ---------------- "buzish" animatsiyasi ----------------
void hack() {
  if (netCount == 0) return;
  Net& n = nets[sel];
  const char* stages[] = {"HANDSHAKE", "DEAUTH", "WPA TAHLIL", "BRUTEFORCE", "LUG'AT HUJUM", "SHIFR OCHISH"};
  lcd.clear();
  lcdLine(0, "NISHON:");
  lcdLine(1, n.ssid);
  for (int i = 0; i < 6; i++) { digitalWrite(PIN_LED, i % 2); delay(120); }

  unsigned long t0 = millis();
  int lastStage = -1;
  while (millis() - t0 < HACK_MS) {
    float p = (float)(millis() - t0) / HACK_MS;
    int stage = min(5, (int)(p * 6));
    // 1-qator: bosqich nomi yoki tasodifiy hex (galma-galdan)
    if (stage != lastStage) {
      lcdLine(0, String(stages[stage]));
      lastStage = stage;
    } else if (random(4) == 0) {
      lcdLine(0, "0x" + hexStr(4) + " " + hexStr(LCD_COLS - 7));
    } else if (random(6) == 0) {
      lcdLine(0, String(stages[stage]));
    }
    // 2-qator: progress bar (oxirgi 4 ustunda foiz)
    int barCols = LCD_COLS - 4;
    int fill = (int)(p * barCols * 5);
    lcd.setCursor(0, 1);
    for (int c = 0; c < barCols; c++) {
      int f = fill - c * 5;
      if (f >= 5) lcd.write((uint8_t)4);
      else if (f > 0) lcd.write((uint8_t)(f - 1));
      else lcd.print(' ');
    }
    int pct = (int)(p * 100);
    String ps = String(pct) + "%";
    while (ps.length() < 4) ps = " " + ps;
    lcd.print(ps);
    digitalWrite(PIN_LED, random(2));
    delay(70);
  }

  // natija
  String pw;
  bool found = findPassword(n.ssid, pw);
  for (int i = 0; i < 3; i++) {             // "chaqnash"
    lcd.noBacklight(); delay(90);
    lcd.backlight(); delay(90);
  }
  lcd.clear();
  if (found) {
    lcd.setCursor(0, 0); lcd.write(CH_SKULL); lcd.print(" PAROL TOPILDI"); lcd.write(CH_SKULL);
    lcdLine(1, pw.length() ? pw : String("(parolsiz)"));
    resultText = pw;
  } else if (n.open) {
    lcdLine(0, "OCHIQ TARMOQ!");
    lcdLine(1, "PAROL KERAK EMAS");
    resultText = "";
  } else {
    lcdLine(0, "XATO: HIMOYA");
    lcdLine(1, "JUDA KUCHLI  X");
    resultText = "";
  }
  digitalWrite(PIN_LED, found ? HIGH : LOW);
  state = ST_RESULT;
  scrollPos = 0; scrollT = millis();
}


// uzun parolni 2-qatorda aylantirish
void scrollResult() {
  if ((int)resultText.length() <= LCD_COLS) return;
  if (millis() - scrollT < 450) return;
  scrollT = millis();
  String ring = resultText + "   " + resultText;
  int p = scrollPos++ % (resultText.length() + 3);
  lcdLine(1, ring.substring(p, p + LCD_COLS));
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
  loadCache();
  syncPanel();
  scan();
  drawList(true);
}

void loop() {
  int btn = readButton();
  bool clap = clapped();

  if (state == ST_LIST) {
    if (btn == 3) { syncPanel(); scan(); drawList(true); return; }
    if (btn == 2 || clap) { hack(); return; }
    if (btn == 1 && netCount) { sel = (sel + 1) % netCount; drawList(true); return; }
    // uzun nomni aylantirish
    if (netCount && millis() - scrollT > 450) { scrollT = millis(); scrollPos++; drawList(false); }
  } else { // ST_RESULT
    scrollResult();
    if (btn == 3) { digitalWrite(PIN_LED, LOW); syncPanel(); scan(); drawList(true); return; }
    if (btn) { digitalWrite(PIN_LED, LOW); state = ST_LIST; lcd.clear(); drawList(true); }
  }
}
