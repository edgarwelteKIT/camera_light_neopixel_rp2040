#include <Adafruit_NeoPixel.h>

// ----------- USER SETTINGS -----------
#define LED_PIN      D7        // Change to the pin your ring's DIN is connected to
#define LED_COUNT    24       // Change to your ring's LED count (12/16/24/etc.)
#define BRIGHTNESS   255      // 0..255 (default at boot)
// ------------------------------------

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// Current state
bool ledsOn = false;
uint8_t curR = 255, curG = 255, curB = 255;     // default color = white
uint8_t curBrightness = BRIGHTNESS;             // current brightness 0..255

// Read one line from Serial (ending in \n). Keeps partial lines between loop() calls.
bool readSerialLine(String &outLine) {
  static String buf;
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;         // ignore CR
    if (c == '\n') {                 // end of line
      outLine = buf;
      buf = "";
      return true;
    }
    buf += c;
    // Optional: protect against runaway input
    if (buf.length() > 200) buf = "";
  }
  return false;
}

void applyColorToAll(uint8_t r, uint8_t g, uint8_t b) {
  for (uint16_t i = 0; i < strip.numPixels(); i++) {
    strip.setPixelColor(i, strip.Color(r, g, b));
  }
  strip.show();
}

void turnOffAll() {
  strip.clear();
  strip.show();
}

static inline bool isDigitChar(char c) { return (c >= '0' && c <= '9'); }

// Parses SETRGB(r,g,b) allowing spaces, e.g. "SETRGB( 1, 2,3 )"
bool parseSetRGB(const String &cmd, uint8_t &r, uint8_t &g, uint8_t &b) {
  int lp = cmd.indexOf('(');
  int rp = cmd.lastIndexOf(')');
  if (lp < 0 || rp < 0 || rp <= lp) return false;

  String inside = cmd.substring(lp + 1, rp);
  inside.trim();

  int c1 = inside.indexOf(',');
  if (c1 < 0) return false;
  int c2 = inside.indexOf(',', c1 + 1);
  if (c2 < 0) return false;

  String s1 = inside.substring(0, c1);      s1.trim();
  String s2 = inside.substring(c1 + 1, c2); s2.trim();
  String s3 = inside.substring(c2 + 1);     s3.trim();

  auto toByte = [](const String &s, uint8_t &out) -> bool {
    if (s.length() == 0) return false;
    for (unsigned i = 0; i < s.length(); i++) {
      if (!isDigitChar(s[i])) return false;
    }
    long v = s.toInt();
    if (v < 0 || v > 255) return false;
    out = (uint8_t)v;
    return true;
  };

  return toByte(s1, r) && toByte(s2, g) && toByte(s3, b);
}

// Parses SETBRIGHTNESS(x) allowing spaces, e.g. "SETBRIGHTNESS( 128 )"
bool parseSetBrightness(const String &cmd, uint8_t &b) {
  int lp = cmd.indexOf('(');
  int rp = cmd.lastIndexOf(')');
  if (lp < 0 || rp < 0 || rp <= lp) return false;

  String inside = cmd.substring(lp + 1, rp);
  inside.trim();
  if (inside.length() == 0) return false;

  for (unsigned i = 0; i < inside.length(); i++) {
    if (!isDigitChar(inside[i])) return false;
  }

  long v = inside.toInt();
  if (v < 0 || v > 255) return false;
  b = (uint8_t)v;
  return true;
}

void handleCommand(String line) {
  line.trim();
  if (line.length() == 0) return;

  // Make an uppercase copy for command matching, while preserving original for parsing
  String up = line;
  up.toUpperCase();

  if (up == "ON") {
    ledsOn = true;
    applyColorToAll(curR, curG, curB);
    Serial.println("OK:ON");
    return;
  }

  if (up == "OFF") {
    ledsOn = false;
    turnOffAll();
    Serial.println("OK:OFF");
    return;
  }

  if (up.startsWith("SETRGB")) {
    uint8_t r, g, b;
    if (!parseSetRGB(line, r, g, b)) {
      Serial.println("ERR:BAD_SETRGB");
      return;
    }
    curR = r; curG = g; curB = b;

    if (ledsOn) applyColorToAll(curR, curG, curB);

    Serial.print("OK:SETRGB(");
    Serial.print(curR); Serial.print(",");
    Serial.print(curG); Serial.print(",");
    Serial.print(curB); Serial.println(")");
    return;
  }

  // Accept either SETBRIGHTNESS(x) or BRIGHTNESS(x)
  if (up.startsWith("SETBRIGHTNESS") || up.startsWith("BRIGHTNESS")) {
    uint8_t b;
    if (!parseSetBrightness(line, b)) {
      Serial.println("ERR:BAD_BRIGHTNESS");
      return;
    }

    curBrightness = b;
    strip.setBrightness(curBrightness);

    // If currently on, re-show current color at new brightness.
    // If off, keep LEDs off.
    if (ledsOn) {
      applyColorToAll(curR, curG, curB);
    } else {
      // Optional: keep strip dark (clear already would be dark, but show() ensures brightness takes effect internally)
      strip.show();
    }

    Serial.print("OK:BRIGHTNESS(");
    Serial.print(curBrightness);
    Serial.println(")");
    return;
  }

  Serial.println("ERR:UNKNOWN_CMD");
}

void setup() {
  Serial.begin(115200);

  strip.begin();
  strip.setBrightness(curBrightness);
  turnOffAll();

  // led test
  for (uint16_t i = 0; i < strip.numPixels(); i++) {
    strip.setPixelColor(i, strip.Color(255, 0, 0)); // red
    strip.show();
    delay(50);
  }
  turnOffAll();

  Serial.println("NeoPixel Serial Controller Ready");
  Serial.println("Commands: ON | OFF | SETRGB(r,g,b) | SETBRIGHTNESS(b)");
}

void loop() {
  String line;
  if (readSerialLine(line)) {
    handleCommand(line);
  }
}
