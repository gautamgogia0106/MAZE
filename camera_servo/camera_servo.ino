#include <Arduino.h>
#include <Wire.h>
#include <Servo.h>
#include <Seeed_Arduino_SSCMA.h>

// Standalone automatic dispenser. Start with an empty, unobstructed gate.
constexpr int CLOSED = 0, OPEN = 70, CAPACITY = 8;
constexpr unsigned long MOVE_MS = 400;
constexpr int MIN_SCORE = 73;
const char *labels[] = {"PHI", "PSI", "OMEGA"};
const int drops[] = {2, 1, 0};
SSCMA camera;
Servo gate;
bool ready = false, enabled = true, latched = false;
int previous = -1, emptyFrames = 0, stock = CAPACITY;
unsigned long lastFrame = 0;

void commands() {
  while (Serial.available()) {
    int key = Serial.read();
    if (key == 's' || key == 'S') {
      enabled = false;
      previous = -1;
      gate.write(CLOSED);
      Serial.println("PAUSED - gate closed");
    } else if (key == 'a' || key == 'A') {
      enabled = true;
      previous = -1;
      Serial.println("AUTO");
    } else if (key == '?') {
      Serial.println(enabled ? "AUTO" : "PAUSED");
      Serial.println(ready ? "CAMERA READY" : "CAMERA NOT READY");
      Serial.print("Estimated kits left: "); Serial.println(stock);
      Serial.println("s pause and close | a resume | ? status");
    }
  }
}

void dispense(int id) {
  Serial.print("VICTIM IDENTIFIED: "); Serial.println(labels[id]);
  for (int i = 0; i < drops[id]; ++i) {
    commands();
    if (!enabled) break;
    if (!stock) { Serial.println("EMPTY - refill and restart"); break; }
    gate.write(OPEN);
    --stock;
    delay(MOVE_MS);
    gate.write(CLOSED);
    delay(MOVE_MS);
  }
  Serial.print("Estimated kits left: "); Serial.println(stock);
}

void processFrame(int status) {
  if (status != 0) {
    previous = -1;
    emptyFrames = 0;
    Serial.print("INFERENCE FAILED - status "); Serial.println(status);
    return;
  }
  int best = -1, score = -1;
  for (const auto &box : camera.boxes()) {
    int id = box.target;
    if (id >= 0 && id < 3 && box.score > score) {
      best = id;
      score = box.score;
    }
  }
  if (best < 0) {
    previous = -1;
    if (latched && ++emptyFrames >= 3) {
      latched = false;
      Serial.println("READY FOR NEXT SIGN");
    }
    return;
  }
  emptyFrames = 0;
  Serial.print(labels[best]); Serial.print(" "); Serial.print(score); Serial.println("%");
  if (latched || score < MIN_SCORE) { previous = -1; return; }
  if (previous != best) { previous = best; return; }
  previous = -1;
  latched = true;
  dispense(best);
}

void setup() {
  for (int pin = 0; pin <= 3; ++pin) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  Serial.begin(115200);
  gate.write(CLOSED);
  gate.attach(14);
  gate.write(CLOSED);
  Wire.setSDA(8);
  Wire.setSCL(9);
  // SSCMA begins Wire and sets its clock during connection.
}

void loop() {
  commands();
  if (!enabled || !gate.attached()) { delay(10); return; }
  if (!ready) {
    ready = camera.begin(&Wire, -1, 0x62, 2, 100000);
    Serial.println(ready ? "CAMERA READY" : "CAMERA UNAVAILABLE - retrying");
    if (!ready) { delay(1000); return; }
  }
  if (millis() - lastFrame < 250UL) { delay(1); return; }
  lastFrame = millis();
  int status = camera.invoke(1, false, false);
  commands();
  if (enabled) processFrame(status);
  if (status != 0) { ready = false; delay(500); }
}
