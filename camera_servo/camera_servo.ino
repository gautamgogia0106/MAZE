#include <Arduino.h>
#include <Wire.h>
#include <atomic>
#include <Servo.h>
#include <Seeed_Arduino_SSCMA.h>

// Standalone automatic dispenser. Start with an empty, unobstructed gate.
constexpr int CLOSED = 0, OPEN = 180, CAPACITY = 8;
constexpr unsigned long MOVE_MS = 800;
constexpr int MIN_SCORE = 73, NOTHING_SCORE = 55;
const char *labels[] = {"PHI", "PSI", "OMEGA", "NOTHING"};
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
constexpr uint32_t TIMEOUT_MS = 10000, GAP_MS = 100;
unsigned failures = 0;

void connectCamera() {
  // SSCMA begins Wire and sets its clock internally.
  while (!camera.begin(&Wire, -1, I2C_ADDRESS, 2, 400000)) {
    phase.store(OFFLINE);
    delay(2000);
  }
  phase.store(READY);
}

void setup1() {
  while (phase.load() == OFF) delay(1);
  Wire.setSDA(8);
  Wire.setSCL(9);
  connectCamera();
}

// Match SSCMA 1.0.3 invoke(1, true, false): allow repeat results, omit images.
void scan(Frame &frame) {
  constexpr char request[] = "AT+INVOKE=1,0,1\r\n";
  bool acknowledged = false, done = false;
  camera.write(request, sizeof(request) - 1);
  while (!done && millis() - frame.started < TIMEOUT_MS) {
    camera.fetch([&](const char *data, size_t length) {
      JsonDocument msg;
      if (done || deserializeJson(msg, data, length)) return;
      if (strncmp(msg["name"] | "", "INVOKE", 6) || !msg["code"].is<int>()) return;
      int type = msg["type"] | -1;
      if (type != CMD_TYPE_RESPONSE && !(acknowledged && type == CMD_TYPE_EVENT)) return;
      int code = msg["code"];
      if (code || type == CMD_TYPE_EVENT) {
        frame.status = code;
        done = true;
        if (code) return;
        for (JsonArray cls : msg["data"]["classes"].as<JsonArray>()) {
          if (!cls[0].is<int>() || !cls[1].is<int>()) continue;
          frame.score = cls[0];
          frame.target = cls[1];
        }
      } else {
        acknowledged = true;
      }
    });
    if (!done) delay(2);
  }
}

void loop1() {
  if (phase.load() != READY) { delay(1); return; }
  if (failures >= 5) {
    phase.store(OFFLINE);
    Wire.end();
    delay(200);
    connectCamera();
    failures = 0;
  }
  Frame frame = {CMD_ETIMEDOUT, -1, 0, millis(), generation.load()};
  scan(frame);
  failures = frame.status ? failures + 1 : 0;
  // Empty results also break the consecutive NOTHING count.
  incoming = frame;
  phase.store(RESULT, std::memory_order_release);
  delay(GAP_MS);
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
  if (!drops[id]) Serial.println("NO KIT REQUIRED");
  for (int i = 0; i < drops[id]; ++i) {
    commands();
    if (!enabled) break;
    if (!stock) { Serial.println("EMPTY - refill and restart"); break; }
    gate.write(CLOSED);
    delay(MOVE_MS);
    commands();
    if (!enabled) break;
    Serial.printf("DISPENSING KIT %d OF %d\n", i + 1, drops[id]);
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
  if (id < 0 || id > 3) {
    emptyFrames = 0;
    Serial.println("NO VALID CLASS");
    return;
  }
  if (latched) {
    bool clear = id == 3 && frame.score >= NOTHING_SCORE;
    emptyFrames = clear ? emptyFrames + 1 : 0;
    Serial.printf("%s %d%% | REARM %d/3\n", labels[id], frame.score, emptyFrames);
    if (emptyFrames >= 3) {
      latched = false;
      emptyFrames = 0;
      Serial.println("READY FOR NEXT SIGN");
    }
    return;
  }
  if (id == 3 || frame.score < MIN_SCORE) {
    Serial.printf("%s %d%% | NO ACTION\n", labels[id], frame.score);
    return;
  }
  Serial.printf("%s DETECTED - %d%%\n", labels[id], frame.score);
  latched = true;
  dispense(id);
  discardScans();
  Serial.println("WAITING FOR SIGN REMOVAL");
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
  if (frame.generation != generation.load() || millis() - frame.started > TIMEOUT_MS) {
    emptyFrames = 0;
    if (frame.status != 0) processFrame(frame);
    return;
  }
  processFrame(frame);
}
