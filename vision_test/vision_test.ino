#include <Arduino.h>
#include <Wire.h>
#include <Servo.h>
#include <Seeed_Arduino_SSCMA.h>

constexpr int CLOSED = 0, OPEN = 70, CAPACITY = 8;
constexpr unsigned long MOVE_MS = 400;
const char *labels[] = {"PHI", "PSI", "OMEGA", "NOTHING"};
const int drops[] = {2, 1, 0};
SSCMA camera;
Servo gate;
bool ready = false, streaming = false, armed = false;
int previous = -1, stock = CAPACITY, pending = 0;
enum Phase { IDLE, OPENING, CLOSING, HELD_OPEN };
Phase phase = IDLE;
unsigned long moved, lastFrame;

void help() {
  Serial.println("v live view only | a arm ONE identification | s stop and close");
  Serial.println("o hold open | c close | 1 or 2 cycles | r refill counter | ? status");
  Serial.println(ready ? "VICTIM CAMERA READY" : "VICTIM CAMERA UNAVAILABLE: check wiring and reboot");
  Serial.print("Estimated kits: "); Serial.println(stock);
}

void stopVision() {
  streaming = armed = false;
  previous = -1;
}

bool moveGate(int angle) {
  if (!gate.attached()) {
    gate.write(angle);
    gate.attach(14);
  }
  if (!gate.attached()) {
    Serial.println("Servo attach failed");
    pending = 0;
    phase = IDLE;
    return false;
  }
  gate.write(angle);
  moved = millis();
  return true;
}

void dispense(int n) {
  if (n == 0) { Serial.println("No kits requested"); return; }
  if (stock < n) { Serial.println("Insufficient estimated stock"); return; }
  pending = n;
  // Establish the closed position before the first sweep.
  if (moveGate(CLOSED)) phase = CLOSING;
}

void serviceGate() {
  if (millis() - moved < MOVE_MS) return;
  if (phase == OPENING) {
    if (moveGate(CLOSED)) phase = CLOSING;
  } else if (phase == CLOSING) {
    if (!pending) {
      phase = IDLE;
      Serial.println("Close command complete");
    } else if (moveGate(OPEN)) {
      phase = OPENING;
      --pending;
      Serial.print("Release commanded. Estimated kits left: "); Serial.println(--stock);
    }
  }
}

void command(char key) {
  if (key == '\r' || key == '\n' || key == ' ') return;
  if (key == '?') { help(); return; }
  if (key == 's' || key == 'c') {
    stopVision();
    pending = 0;
    if (key == 'c' || gate.attached()) {
      if (moveGate(CLOSED)) phase = CLOSING;
    }
    Serial.println("Stopped");
    return;
  }
  if (phase != IDLE) { Serial.println("Gate busy or open: use c to close"); return; }
  stopVision();
  switch (key) {
    case 'v': case 'a':
      if (!ready) ready = camera.begin(&Wire, -1, 0x62, 2, 400000);
      if (!ready) { help(); return; }
      streaming = true;
      armed = key == 'a';
      Serial.println(armed ? "ARMED for one identification" : "Preview only");
      break;
    case 'o': if (moveGate(OPEN)) phase = HELD_OPEN; break;
    case '1': case '2': dispense(key - '0'); break;
    case 'r': stock = CAPACITY; help(); break;
    default: help();
  }
}

void scanFrame() {
  lastFrame = millis();
  camera.classes().clear();
  int status = camera.invoke(1, true, false);
  if (status != 0) {
    stopVision();
    Serial.print("Inference failed, stopped: "); Serial.println(status);
    return;
  }
  int best = -1, score = 72;
  Serial.print("Frame: ");
  for (const auto &result : camera.classes()) {
    int id = result.target;
    Serial.print(id); Serial.print(" ");
    Serial.print(id >= 0 && id < 4 ? labels[id] : "UNKNOWN");
    Serial.print(" "); Serial.print((int)result.score); Serial.print("%  ");
    if (id >= 0 && id < 3 && result.score > score) {
      best = id;
      score = result.score;
    }
  }
  Serial.println(best < 0 ? "No qualifying sign" : "OK");
  if (Serial.available()) { previous = -1; return; }
  if (best >= 0 && best == previous) {
    Serial.print("VICTIM IDENTIFIED: "); Serial.println(labels[best]);
    if (armed) {
      stopVision();
      dispense(drops[best]);
      return;
    }
  }
  previous = best;
}

void setup() {
  for (int pin = 0; pin <= 3; ++pin) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  Serial.begin(115200);
  // Close before camera setup, even if the camera is disconnected.
  moveGate(CLOSED);
  Wire.setSDA(8);
  Wire.setSCL(9);
  Wire.begin();
  Wire.setClock(400000);
  ready = camera.begin(&Wire, -1, 0x62, 2, 400000);
  help();
}

void loop() {
  while (Serial.available()) command(Serial.read());
  serviceGate();
  if (streaming && millis() - lastFrame >= 100) scanFrame();
}
