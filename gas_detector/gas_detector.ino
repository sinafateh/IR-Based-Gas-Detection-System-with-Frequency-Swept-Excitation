// ------------------------------
// Smoke Detector System - ATmega8 (Arduino IDE Compatible)
// Developed for MiniCore core
// ------------------------------

// ---- Pin Definitions ----
#define LED_STROBE 4       // PD4 → Warning LED (Strobe)
#define LED_HEART 12         // PB4 → Heartbeat LED
#define BUZZER 11           // PB3 → Buzzer
#define SENSOR_ANALOG A0    // PC0 → Sensor Analog Output
#define TEST_INPUT A0       // PC2 → Test Voltage Input (Active HIGH, gives 1023)
#define SENSOR_DIGITAL A3   // PC3 → Sensor Digital Output (Active LOW)

// ---- Thresholds ----
const int SEMI_THRESHOLD = 500;
const int FULL_THRESHOLD = 700;

// ---- State Variables ----
bool emergencyMode = false;  // Irreversible emergency mode
unsigned long lastHeart = 0;
unsigned long lastBlink = 0;
bool strobeState = false;

// ------------------------------
void setup() {
  pinMode(LED_STROBE, OUTPUT);
  pinMode(LED_HEART, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(SENSOR_DIGITAL, INPUT);

  digitalWrite(LED_STROBE, LOW);
  digitalWrite(LED_HEART, LOW);
  digitalWrite(BUZZER, LOW);

  // --- Startup Ignore Delay (5 seconds) ---
  for (int i = 0; i < 5; i++) {
    digitalWrite(LED_HEART, HIGH);
    delay(250);
    digitalWrite(LED_HEART, LOW);
    delay(750);
  }
}

// ------------------------------
void loop() {
  int analogValue = analogRead(SENSOR_ANALOG);
  int digitalValue = digitalRead(SENSOR_DIGITAL);
  int testVoltage = analogRead(TEST_INPUT); // دکمه تست → 1023 وقتی فشرده میشه

  bool testPressed = (testVoltage > 900); // اگر دکمه تست فشار داده شود (Active HIGH)

  // --- Simulate emergency with test button ---
  if (testPressed) {
    analogValue = FULL_THRESHOLD + 50;
  }

  // --- Emergency detection (irreversible) ---
  if (!emergencyMode) {
    if (analogValue >= FULL_THRESHOLD || digitalValue == LOW) {
      emergencyMode = true;
    }
  }

  // --- State handling ---
  if (emergencyMode) {
    // 🔴 Emergency Mode
    digitalWrite(BUZZER, HIGH);   // بیزر مستقل و ممتد
    strobePolice(LED_STROBE);     // LED استروب با الگوی پلیسی سریع
  }
  else if (analogValue >= SEMI_THRESHOLD && analogValue < FULL_THRESHOLD) {
    // 🟠 Semi-Emergency Mode
    digitalWrite(BUZZER, LOW);
    blinkLED(LED_STROBE, 400); // چشمک آهسته
  }
  else {
    // 🟢 Normal Mode
    digitalWrite(BUZZER, LOW);
    digitalWrite(LED_STROBE, LOW);
  }

  // 💚 Heartbeat LED
  if (millis() - lastHeart > 1000) {
    digitalWrite(LED_HEART, !digitalRead(LED_HEART));
    lastHeart = millis();
  }
}

// ------------------------------
// چشمک‌زن ساده برای حالت نیمه‌اضطراری
// ------------------------------
void blinkLED(int pin, int intervalMs) {
  static unsigned long lastToggle = 0;
  static bool ledState = false;
  if (millis() - lastToggle > intervalMs) {
    ledState = !ledState;
    digitalWrite(pin, ledState);
    lastToggle = millis();
  }
}

// ------------------------------
// 🚨 Strobe Police Effect (for LED only)
// سه فلاش سریع → مکث کوتاه → تکرار
// ------------------------------
void strobePolice(int pin) {
  static unsigned long lastFlash = 0;
  static int flashStep = 0;
  unsigned long now = millis();

  switch (flashStep) {
    case 0:
      digitalWrite(pin, HIGH);
      lastFlash = now;
      flashStep = 1;
      break;

    case 1:
      if (now - lastFlash >= 60) { // فلاش ۱ خاموش
        digitalWrite(pin, LOW);
        lastFlash = now;
        flashStep = 2;
      }
      break;

    case 2:
      if (now - lastFlash >= 60) { // فلاش ۲ روشن
        digitalWrite(pin, HIGH);
        lastFlash = now;
        flashStep = 3;
      }
      break;

    case 3:
      if (now - lastFlash >= 60) { // فلاش ۲ خاموش
        digitalWrite(pin, LOW);
        lastFlash = now;
        flashStep = 4;
      }
      break;

    case 4:
      if (now - lastFlash >= 60) { // فلاش ۳ روشن
        digitalWrite(pin, HIGH);
        lastFlash = now;
        flashStep = 5;
      }
      break;

    case 5:
      if (now - lastFlash >= 60) { // فلاش ۳ خاموش و مکث بین سری
        digitalWrite(pin, LOW);
        lastFlash = now;
        flashStep = 6;
      }
      break;

    case 6:
      if (now - lastFlash >= 250) { // مکث قبل از تکرار
        flashStep = 0;
      }
      break;
  }
}
