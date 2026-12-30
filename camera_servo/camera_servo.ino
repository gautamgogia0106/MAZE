#include <Arduino.h>
#include <Wire.h>
#include <atomic>
#include <Servo.h>
#include <Seeed_Arduino_SSCMA.h>

// Standalone automatic dispenser. Start with an empty, unobstructed gate.
constexpr int CLOSED = 0, OPEN = 180, CAPACITY = 8;
constexpr unsigned long MOVE_MS = 800;
constexpr int MIN_SCORE = 73;
const char *labels[] = {"PHI", "PSI", "OMEGA"};
const int drops[] = {2, 1, 0};
SSCMA camera;
Servo gate;
bool core1_separate_stack = true;
bool enabled = true, latched = false;
int emptyFrames = 0, stock = CAPACITY;
enum Phase { OFF, START, OFFLINE, READY, RESULT };
std::atomic<int> phase{OFF};
std::atomic<unsigned long> generation{0};
struct Frame {
  int status, target, score;
  unsigned long started, generation;
};
Frame incoming;

// Core 1 owns the camera. Never overwrite an unread frame.
void setup1() {
  while (phase.load() == OFF) delay(1);
  Wire.setSDA(8);
  Wire.setSCL(9);
  Wire.begin();
  while (!camera.begin(&Wire)) {
    phase.store(OFFLINE);
    delay(2000);
  }
  phase.store(READY);
}

void loop1() {
  unsigned long epoch = generation.load();
  unsigned long started = millis();
  int status = camera.invoke(1, false, false);
  if (phase.load(std::memory_order_acquire) != READY) return;
  Frame frame = {status, -1, 0, started, epoch};
  if (status == 0) {
    for (const auto &result : camera.classes()) {
      frame.target = result.target;
      frame.score = result.score;
    }
    if (frame.target < 0) return;
  }
  incoming = frame;
  phase.store(RESULT, std::memory_order_release);
}

// Core 0 owns the gate, serial commands and kit counter.
void discardScans() {
  generation.store(generation.load() + 1);
  if (phase.load() == RESULT) phase.store(READY);
  emptyFrames = 0;
}

void commands() {
  while (Serial.available()) {
    int key = Serial.read();
    if (key == 's' || key == 'S') {
      enabled = false;
      discardScans();
      gate.write(CLOSED);
      Serial.println("PAUSED - gate closed");
    } else if (key == 'a' || key == 'A') {
      enabled = true;
      discardScans();
      Serial.println("AUTO");
    } else if (key == '?') {
      Serial.println(enabled ? "AUTO" : "PAUSED");
      Serial.println(phase.load() >= READY ? "CAMERA READY" : "CAMERA NOT READY");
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
    gate.write(CLOSED);
    delay(MOVE_MS);
    commands();
    if (!enabled) break;
    gate.write(OPEN);
    --stock;
    delay(MOVE_MS);
    gate.write(CLOSED);
    delay(MOVE_MS);
  }
  Serial.print("Estimated kits left: "); Serial.println(stock);
}

void processFrame(const Frame &frame) {
  if (frame.status != 0) {
    emptyFrames = 0;
    Serial.print("INFERENCE FAILED - status "); Serial.println(frame.status);
    return;
  }
  int id = frame.target;
  Serial.print("TARGET "); Serial.print(id);
  Serial.print(" SCORE "); Serial.println(frame.score);
  if (latched) {
    bool clear = id == 3 && frame.score >= MIN_SCORE;
    emptyFrames = clear ? emptyFrames + 1 : 0;
    if (emptyFrames >= 3) {
      latched = false;
      emptyFrames = 0;
      Serial.println("READY FOR NEXT SIGN");
    }
    return;
  }
  if (id < 0 || id >= 3 || frame.score < MIN_SCORE) return;
  latched = true;
  dispense(id);
  discardScans();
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
  phase.store(START);
}

void loop() {
  commands();
  int state = phase.load(std::memory_order_acquire);
  static int lastState = OFF;
  int connection = state == RESULT ? READY : state;
  if (connection != lastState) {
    lastState = connection;
    if (connection == READY) Serial.println("CAMERA READY");
    if (connection == OFFLINE) Serial.println("CAMERA UNAVAILABLE - retrying");
  }
  if (!enabled || !gate.attached() || state != RESULT) { delay(1); return; }
  Frame frame = incoming;
  phase.store(READY, std::memory_order_release);
  if (frame.generation != generation.load() || millis() - frame.started > 500UL) {
    emptyFrames = 0;
    if (frame.status != 0) processFrame(frame);
    return;
  }
  processFrame(frame);
}
