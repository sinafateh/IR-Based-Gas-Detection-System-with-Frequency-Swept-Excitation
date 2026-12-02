/*
  Frequency Sweep IR Smoke Detector
  Scans frequencies from 10 kHz to 40 kHz
  Each frequency runs for 1 second
*/

const int irPin = 9;
const int sensorPin = A0;
const int on_ms  = 2;
const int off_ms = 8;

float alpha = 0.3;
float sensitivity = 4.5;
float baseline = 0;
float ema = 0;

void setup() {
  Serial.begin(115200);
  pinMode(irPin, OUTPUT);
  pinMode(sensorPin, INPUT);
  analogReference(INTERNAL);

  // baseline calibration
  long sum = 0;
  for (int i = 0; i < 50; i++) {
    sum += analogRead(sensorPin);
    delay(5);
  }
  baseline = sum / 50.0;
  Serial.println(F("✅ Frequency Sweep Smoke Detector Ready"));
}

void setFrequency(int freq) {
  TCCR1A = _BV(COM1A0);
  TCCR1B = _BV(WGM12) | _BV(CS10);
  OCR1A = (16000000 / (2 * freq));
}

void loop() {
  for (int freq = 10000; freq <= 40000; freq += 5000) {
    setFrequency(freq);
    unsigned long startTime = millis();

    Serial.print(F("\n🔄 Testing frequency: "));
    Serial.print(freq);
    Serial.println(F(" Hz"));

    while (millis() - startTime < 1000) { // 1 second per frequency
      long acc_on = 0, acc_off = 0;
      int n_on = 0, n_off = 0;

      // LED ON
      unsigned long t0 = millis();
      while (millis() - t0 < on_ms) {
        acc_on += analogRead(sensorPin);
        n_on++;
      }

      // LED OFF
      TCCR1A = 0; digitalWrite(irPin, LOW);
      t0 = millis();
      while (millis() - t0 < off_ms) {
        acc_off += analogRead(sensorPin);
        n_off++;
      }

      // back to PWM mode
      TCCR1A = _BV(COM1A0);

      float avg_on  = (float)acc_on  / max(1, n_on);
      float avg_off = (float)acc_off / max(1, n_off);
      float signal  = avg_off - avg_on;

      ema = (1 - alpha) * ema + alpha * signal;

      float delta = ema - baseline;
      if (delta < 0) delta = 0;
      float smokeLevel = constrain(delta * sensitivity, 0, 100);

      Serial.print(F("Freq "));
      Serial.print(freq);
      Serial.print(F(" Hz | Smoke Level: "));
      Serial.print(smokeLevel, 1);
      Serial.println(F("%"));

      delay(50);
    }

    // small pause before next frequency
    TCCR1A = 0;
    digitalWrite(irPin, LOW);
    delay(200);
  }
}
