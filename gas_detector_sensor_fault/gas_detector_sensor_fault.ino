// ------------------------------
// Smoke Detector System - ATmega8 (Final with Real Fault Detection)
// ------------------------------

#define LED_STROBE 4
#define LED_HEART 12
#define BUZZER_ACTIVE 11
#define BUZZER_PASSIVE 2
#define SENSOR_ANALOG A0
#define SENSOR_DIGITAL A3

const int SEMI_THRESHOLD = 500;
const int FULL_THRESHOLD = 700;
const int FAULT_THRESHOLD = 30;  // افزایش برای تشخیص مطمئن‌تر

bool emergencyMode = false;
bool faultMode = false;

unsigned long lastHeart = 0;
unsigned long lastFaultBlink = 0;
int faultStep = 0;
int faultCounter = 0;      // شمارنده تشخیص خطا
float analogFiltered = 0;  // فیلتر نمایی نرم

void setup() {
  pinMode(LED_STROBE, OUTPUT);
  pinMode(LED_HEART, OUTPUT);
  pinMode(BUZZER_ACTIVE, OUTPUT);
  pinMode(BUZZER_PASSIVE, OUTPUT);
  pinMode(SENSOR_DIGITAL, INPUT);

  digitalWrite(LED_STROBE, LOW);
  digitalWrite(LED_HEART, LOW);
  digitalWrite(BUZZER_ACTIVE, LOW);
  noTone(BUZZER_PASSIVE);

  // --- Startup Ignore Delay ---
  for (int i = 0; i < 5; i++) {
    digitalWrite(LED_HEART, HIGH);
    delay(250);
    digitalWrite(LED_HEART, LOW);
    delay(750);
  }
}

// ------------------------------
void loop() {
  // --- خواندن و فیلتر نرم (EMA) ---
  int rawValue = analogRead(SENSOR_ANALOG);
  analogFiltered = 0.8 * analogFiltered + 0.2 * rawValue; // فیلتر نمایی

  int analogValue = (int)analogFiltered;
  int digitalValue = digitalRead(SENSOR_DIGITAL);

  // --- تشخیص Fault مطمئن ---
  if (analogValue < FAULT_THRESHOLD) {
    if (faultCounter < 5) faultCounter++;  // باید چند بار متوالی مقدار پایین دیده بشه
  } else {
    if (faultCounter > 0) faultCounter--;
  }

  if (faultCounter >= 5) {
    faultMode = true;
    emergencyMode = false;
  } else if (faultCounter == 0) {
    faultMode = false;
  }

  // --- Fault فعال ---
  if (faultMode) {
    blinkFaultLED(LED_HEART); // دو چشمک سریع + مکث
    digitalWrite(LED_STROBE, LOW);
    digitalWrite(BUZZER_ACTIVE, LOW);
    noTone(BUZZER_PASSIVE);
    return;
  }

  // --- دکمه تست ---
  bool testPressed = (analogValue > 900);
  if (testPressed) analogValue = FULL_THRESHOLD + 50;

  // --- تشخیص اضطراری ---
  if (!emergencyMode && (analogValue >= FULL_THRESHOLD || digitalValue == LOW)) {
    emergencyMode = true;
  }

  // --- حالت‌ها ---
  if (emergencyMode) {
    digitalWrite(BUZZER_ACTIVE, LOW);
    strobePolice(LED_STROBE);
    toneSweep(BUZZER_PASSIVE);
  }
  else if (analogValue >= SEMI_THRESHOLD && analogValue < FULL_THRESHOLD) {
    blinkLED(LED_STROBE, 400);
    blinkLED(BUZZER_ACTIVE, 400);
    noTone(BUZZER_PASSIVE);
  }
  else {
    digitalWrite(BUZZER_ACTIVE, LOW);
    digitalWrite(LED_STROBE, LOW);
    noTone(BUZZER_PASSIVE);

    if (millis() - lastHeart > 1000) {
      digitalWrite(LED_HEART, !digitalRead(LED_HEART));
      lastHeart = millis();
    }
  }
}

// ------------------------------
// 💡 چشمک Fault (دو بار سریع + مکث)
// ------------------------------
void blinkFaultLED(int pin) {
  unsigned long now = millis();
  switch (faultStep) {
    case 0: digitalWrite(pin, HIGH); faultStep = 1; lastFaultBlink = now; break;
    case 1: if (now - lastFaultBlink >= 100) { digitalWrite(pin, LOW); lastFaultBlink = now; faultStep = 2; } break;
    case 2: if (now - lastFaultBlink >= 100) { digitalWrite(pin, HIGH); lastFaultBlink = now; faultStep = 3; } break;
    case 3: if (now - lastFaultBlink >= 100) { digitalWrite(pin, LOW); lastFaultBlink = now; faultStep = 4; } break;
    case 4: if (now - lastFaultBlink >= 600) { faultStep = 0; } break;
  }
}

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
void strobePolice(int pin) {
  static unsigned long lastFlash = 0;
  static int flashStep = 0;
  unsigned long now = millis();
  switch (flashStep) {
    case 0: digitalWrite(pin, HIGH); lastFlash = now; flashStep = 1; break;
    case 1: if (now - lastFlash >= 60) { digitalWrite(pin, LOW); lastFlash = now; flashStep = 2; } break;
    case 2: if (now - lastFlash >= 60) { digitalWrite(pin, HIGH); lastFlash = now; flashStep = 3; } break;
    case 3: if (now - lastFlash >= 60) { digitalWrite(pin, LOW); lastFlash = now; flashStep = 4; } break;
    case 4: if (now - lastFlash >= 60) { digitalWrite(pin, HIGH); lastFlash = now; flashStep = 5; } break;
    case 5: if (now - lastFlash >= 60) { digitalWrite(pin, LOW); lastFlash = now; flashStep = 6; } break;
    case 6: if (now - lastFlash >= 250) { flashStep = 0; } break;
  }
}

// ------------------------------
void toneSweep(int pin) {
  static unsigned long lastSweep = 0;
  static int freq = 800;
  unsigned long now = millis();
  if (now - lastSweep >= 10) {
    freq += 20;
    if (freq > 1000) freq = 800;
    tone(pin, freq);
    lastSweep = now;
  }
}
