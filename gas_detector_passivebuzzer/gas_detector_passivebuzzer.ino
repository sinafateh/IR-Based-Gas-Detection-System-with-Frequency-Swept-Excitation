// ------------------------------
// Smoke Detector System - ATmega8 (Arduino IDE Compatible)
// Developed for MiniCore core
// ------------------------------

// ---- Pin Definitions ----
#define LED_STROBE 4        // PD4 → Warning LED (Strobe)
#define LED_HEART 12        // PB4 → Heartbeat LED
#define BUZZER_ACTIVE 11    // PB3 → Active buzzer (ON/OFF type)
#define BUZZER_PASSIVE 2    // PD2 → Passive buzzer (PWM sweep)
#define SENSOR_ANALOG A0    // PC0 → Sensor Analog Output
#define TEST_INPUT A0       // same pin (Active HIGH via test button)
#define SENSOR_DIGITAL A3   // PC3 → Sensor Digital Output (Active LOW)

// ---- Thresholds ----
const int SEMI_THRESHOLD = 500;
const int FULL_THRESHOLD = 700;

// ---- State Variables ----
bool emergencyMode = false;  // Irreversible emergency mode
unsigned long lastHeart = 0;

// ------------------------------
void setup() {
  pinMode(LED_STROBE, OUTPUT);
  pinMode(LED_HEART, OUTPUT);
  pinMode(BUZZER_ACTIVE, OUTPUT);
  pinMode(BUZZER_PASSIVE, OUTPUT);
  pinMode(SENSOR_DIGITAL, INPUT);

  digitalWrite(LED_STROBE, LOW);
  digitalWrite(LED_HEART, LOW);
  digitalWrite(BUZZER_ACTIVE, LOW);
  digitalWrite(BUZZER_PASSIVE, LOW);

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

  // دکمه تست روی همان پایه A0
  bool testPressed = (analogValue > 900);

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
    digitalWrite(BUZZER_ACTIVE, LOW);   // بیزر اکتیو خاموش
    strobePolice(LED_STROBE);           // LED استروب پلیسی
    toneSweep(BUZZER_PASSIVE);          // بیزر پسیو با PWM sweep
  }
  else if (analogValue >= SEMI_THRESHOLD && analogValue < FULL_THRESHOLD) {
    // 🟠 Semi-Emergency Mode
    blinkLED(LED_STROBE, 400);          // LED چشمک‌آهسته
    blinkLED(BUZZER_ACTIVE, 400);       // بیزر اکتیو هماهنگ با LED
    noTone(BUZZER_PASSIVE);             // بیزر پسیو خاموش
  }
  else {
    // 🟢 Normal Mode
    digitalWrite(BUZZER_ACTIVE, LOW);
    digitalWrite(LED_STROBE, LOW);
    noTone(BUZZER_PASSIVE);
  }

  // 💚 Heartbeat LED
  if (millis() - lastHeart > 1000) {
    digitalWrite(LED_HEART, !digitalRead(LED_HEART));
    lastHeart = millis();
  }
}

// ------------------------------
// چشمک‌زن ساده (برای LED یا بیزر نیمه‌اضطراری)
// ------------------------------
void blinkLED(int pin, int intervalMs) {
  static unsigned long lastToggle[20];
  static bool ledState[20];
  int idx = pin;
  if (millis() - lastToggle[idx] > intervalMs) {
    ledState[idx] = !ledState[idx];
    digitalWrite(pin, ledState[idx]);
    lastToggle[idx] = millis();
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
      if (now - lastFlash >= 60) { digitalWrite(pin, LOW); lastFlash = now; flashStep = 2; }
      break;
    case 2:
      if (now - lastFlash >= 60) { digitalWrite(pin, HIGH); lastFlash = now; flashStep = 3; }
      break;
    case 3:
      if (now - lastFlash >= 60) { digitalWrite(pin, LOW); lastFlash = now; flashStep = 4; }
      break;
    case 4:
      if (now - lastFlash >= 60) { digitalWrite(pin, HIGH); lastFlash = now; flashStep = 5; }
      break;
    case 5:
      if (now - lastFlash >= 60) { digitalWrite(pin, LOW); lastFlash = now; flashStep = 6; }
      break;
    case 6:
      if (now - lastFlash >= 250) { flashStep = 0; }
      break;
  }
}

// ------------------------------
// 🎵 PWM Sweep for Passive Buzzer (800→1000Hz in 100ms)
// ------------------------------
void toneSweep(int pin) {
  static unsigned long lastSweep = 0;
  static int freq = 800;
  unsigned long now = millis();

  if (now - lastSweep >= 10) {  // تغییر فرکانس هر 10ms
    freq += 20;
    if (freq > 1000) freq = 800;
    tone(pin, freq);
    lastSweep = now;
  }
}
