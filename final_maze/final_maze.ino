#include <Arduino.h>
#include <Wire.h>
#include <atomic>
#include <MPU6050_light.h>
#include <Adafruit_TCS34725.h>
#include <EEPROM.h>
#include <math.h>

#include <Seeed_Arduino_SSCMA.h>
#include <Servo.h>
#include <Adafruit_NeoPixel.h>

// Enable only after deploying and verifying the class mapping in docs/victim-vision.md.
constexpr bool VICTIM_VISION_ENABLED = true;
// Pixel 0 is dedicated to victim identification. Pixels 1 onward show status.
constexpr int STRIP_DATA_PIN = 15;
constexpr int STRIP_PIXEL_COUNT = 8;
constexpr uint8_t STRIP_BRIGHTNESS = 48;
static_assert(STRIP_PIXEL_COUNT >= 2, "Use at least two pixels for separate indicators");

Adafruit_NeoPixel statusStrip(STRIP_PIXEL_COUNT, STRIP_DATA_PIN, NEO_GRB + NEO_KHZ800);
constexpr int VICTIM_MIN_SCORE = 73;  // Integer confidence > 72.
constexpr int NOTHING_SCORE = 55;
constexpr float VICTIM_MAX_WALL_CM = 12.5f;
constexpr unsigned long VISION_MAX_AGE_MS = 500;
constexpr unsigned long VICTIM_HALF_BLINK_MS = 500;
constexpr int VICTIM_BLINK_COUNT = 5;
constexpr int VICTIM_CLEAR_FRAMES = 3;
constexpr int VICTIM_CLASS_COUNT = 3;

// Test unloaded first. Calibrate one kit per sweep before running the maze.
constexpr bool KIT_DISPENSER_ENABLED = true;
constexpr int KIT_SERVO_PIN = 14;
constexpr int KIT_CLOSED_ANGLE = 0;  // Startup and return after each drop.
constexpr int KIT_RELEASE_ANGLE = 180;
constexpr unsigned long KIT_SERVO_SETTLE_MS = 800;
constexpr int KITS_LOADED_AT_START = 8;
static_assert(KITS_LOADED_AT_START >= 0 && KITS_LOADED_AT_START <= 8,
              "The 2026 rules permit at most eight kits");

Servo kitGate;
int kitsRemaining = KITS_LOADED_AT_START;
SSCMA victimVision;
// One producer and one consumer. Only core 1 accesses Wire and SSCMA.
// Release/acquire publishes the entire result before core 0 can read it.
bool core1_separate_stack = true;
enum VisionPhase { VISION_OFF, VISION_START, VISION_OFFLINE, VISION_IDLE, VISION_RESULT };
std::atomic<int> visionPhase{VISION_OFF};
std::atomic<unsigned long> visionGeneration{0};
struct VisionFrame {
  int status;
  int target;
  int confidence;
  unsigned long started;
  unsigned long generation;
};
VisionFrame visionFrame;
bool victimSignalLatched = false;
int clearVictimFrames = 0;



// ==========================================
// GAUTAM - ROBOCUP RESCUE MAZE
// RASPBERRY PI PICO
// ==========================================

enum TileType {
  INVALID_TILE,
  WHITE_TILE,
  BLACK_TILE,
  BLUE_TILE
};

struct ColorProfile {
  float clear;
  float bluePercent;
  bool saved;
};

struct SavedCalibration {
  uint32_t magic;
  uint16_t version;
  uint16_t blackClearMax;
  uint16_t blueClearMin;
  uint16_t blueClearMax;
  uint16_t bluePercentMin10;
  uint16_t bluePercentMax10;
  uint32_t checksum;
};

// Explicit prototypes for Arduino IDE
TileType readTile();
uint32_t calibrationChecksum(const SavedCalibration &data);
bool validSavedCalibration(const SavedCalibration &data);
void captureColorProfile(const char *name, ColorProfile &profile);

// ==========================================
// MOTOR PINS
// ==========================================

// PWM polarity matches the motor leads on the tested robot.
#define L1 0
#define L2 1
#define R1 2
#define R2 3

// ==========================================
// I2C PINS
// MPU6050 + TCS34725
// ==========================================

constexpr int GROVE_SDA = 8;
constexpr int GROVE_SCL = 9;
constexpr int MPU_SDA = 6;
constexpr int MPU_SCL = 7;
constexpr int TCS_SDA = 10;
constexpr int TCS_SCL = 11;

// ==========================================
// ULTRASONIC PINS
// ==========================================

#define FRONT_TRIG 16
#define FRONT_ECHO 17

#define LEFT_TRIG 20
#define LEFT_ECHO 21

#ifndef LED_BUILTIN
#define LED_BUILTIN 25
#endif

// ==========================================
// SENSOR OBJECTS
// ==========================================


MPU6050 mpu(Wire1);

Adafruit_TCS34725 tcs(
  TCS34725_INTEGRATIONTIME_50MS,
  TCS34725_GAIN_4X
);

// GP6/GP7 and GP10/GP11 share I2C1. Select one pin pair at a time.
void selectMazeI2C1(int sda, int scl) {
  Wire1.end();
  Wire1.setSDA(sda);
  Wire1.setSCL(scl);
  Wire1.begin();
  Wire1.setClock(100000);
}

// Read status and all four channels in one checked, auto-incrementing
// transaction. getRawData() does not report missing or partial transfers.
bool readMazeColor(uint16_t *r, uint16_t *g, uint16_t *b, uint16_t *c) {
  static unsigned long lastSample = 0;
  while (millis() - lastSample < 52UL) delay(1);
  lastSample = millis();
  uint8_t data[9] = {};
  selectMazeI2C1(TCS_SDA, TCS_SCL);
  Wire1.beginTransmission(TCS34725_ADDRESS);
  Wire1.write(TCS34725_COMMAND_BIT | 0x20 | TCS34725_STATUS);
  bool ok = Wire1.endTransmission(false) == 0 &&
            Wire1.requestFrom(TCS34725_ADDRESS, sizeof(data)) == sizeof(data);
  if (ok) {
    for (auto &value : data) value = Wire1.read();
  }
  selectMazeI2C1(MPU_SDA, MPU_SCL);
  if (!ok || !(data[0] & TCS34725_STATUS_AVALID)) return false;
  *c = data[1] | (data[2] << 8);
  *r = data[3] | (data[4] << 8);
  *g = data[5] | (data[6] << 8);
  *b = data[7] | (data[8] << 8);
  return *c > 0 && *c < 0xffff && *b <= *c;
}

// ==========================================
// MOTOR SETTINGS
// ==========================================

int baseSpeed = 195;
const int maneuverSpeed = 100;
const int maxDrivePWM = 210;
int turnSpeed = 120;

// ==========================================
// ULTRASONIC SETTINGS
// ==========================================

float targetWall = 10.0;
const float frontStop = 8.0f;
const float frontSlowZone = 30.0f;
float leftOpening = 30.0;
float wallFoundDistance = 25.0;

// ==========================================
// WALL FOLLOWING SETTINGS
// ==========================================

float wallKp = 4.0;
float wallKd = 1.5;

float previousWallError = 0;

// ==========================================
// MPU HEADING SETTINGS
// ==========================================

float headingKp = 2.0;
float headingKd = 0.5;
float wallHeadingKp = 0.5;

float targetHeading = 0;
float previousHeadingError = 0;

// Change to -1 if MPU Z decreases
// during a physical left turn.
const int LEFT_GYRO_SIGN = 1;

// ==========================================
// TURN SETTINGS
// ==========================================

// Gyro angle at motor cutoff. Set each side using its settled angle on the course.
const float LEFT_TURN_CUTOFF_DEG = 82.0f;
const float RIGHT_TURN_CUTOFF_DEG = 84.0f;
const float BLACK_TILE_TURN_ANGLE = 86.0f;

// Travel time at maneuverSpeed from the confirmed opening to the pivot point.
const unsigned long LEFT_OPENING_ALIGN_MS = 750UL;
const unsigned long searchTimeout = 5000;
const unsigned long turnCooldown = 500;

unsigned long lastTurnTime = 0;
bool postTurnFrontCheck = false;
unsigned long ignoreLeftUntil = 0;

// ==========================================
// COLOR THRESHOLDS
// Updated during calibration
// ==========================================

int BLACK_CLEAR_MAX = 500;

int BLUE_CLEAR_MIN = 650;
int BLUE_CLEAR_MAX = 1200;

float BLUE_PERCENT_MIN = 55.0;
float BLUE_PERCENT_MAX = 75.0;

// ==========================================
// EEPROM SETTINGS
// ==========================================

const uint32_t CALIBRATION_MAGIC = 0x54435331UL;
const uint16_t CALIBRATION_VERSION = 1;
const int EEPROM_BYTES = 256;

// ==========================================
// CALIBRATION CHECKSUM
// ==========================================

uint32_t calibrationChecksum(const SavedCalibration &data) {
  return 0x63E7D2A1UL ^ data.magic ^
    ((uint32_t)data.version << 16 | data.blackClearMax) ^
    ((uint32_t)data.blueClearMin << 16 | data.blueClearMax) ^
    ((uint32_t)data.bluePercentMin10 << 16 |
     data.bluePercentMax10);
}

bool validSavedCalibration(const SavedCalibration &data) {
  return data.magic == CALIBRATION_MAGIC &&
    data.version == CALIBRATION_VERSION &&
    data.checksum == calibrationChecksum(data) &&
    data.blackClearMax > 0 &&
    data.blackClearMax < data.blueClearMin &&
    data.blueClearMin < data.blueClearMax &&
    data.bluePercentMin10 > 0 &&
    data.bluePercentMin10 < data.bluePercentMax10 &&
    data.bluePercentMax10 <= 1000;
}

// ==========================================
// LOAD COLOR CALIBRATION
// ==========================================

bool loadColorCalibration() {
  SavedCalibration data = {};

  EEPROM.get(0, data);

  if (!validSavedCalibration(data)) {
    Serial.println("No valid saved color calibration; calibration required.");
    return false;
  }

  BLACK_CLEAR_MAX = data.blackClearMax;
  BLUE_CLEAR_MIN = data.blueClearMin;
  BLUE_CLEAR_MAX = data.blueClearMax;
  BLUE_PERCENT_MIN = data.bluePercentMin10 / 10.0f;
  BLUE_PERCENT_MAX = data.bluePercentMax10 / 10.0f;

  Serial.println("Saved color calibration loaded from flash.");
  return true;
}

// ==========================================
// SAVE COLOR CALIBRATION
// ==========================================

bool saveColorCalibration() {
  SavedCalibration data = {};

  data.magic = CALIBRATION_MAGIC;
  data.version = CALIBRATION_VERSION;
  data.blackClearMax = BLACK_CLEAR_MAX;
  data.blueClearMin = BLUE_CLEAR_MIN;
  data.blueClearMax = BLUE_CLEAR_MAX;

  data.bluePercentMin10 =
    (uint16_t)roundf(BLUE_PERCENT_MIN * 10.0f);

  data.bluePercentMax10 =
    (uint16_t)roundf(BLUE_PERCENT_MAX * 10.0f);

  data.checksum = calibrationChecksum(data);

  if (!validSavedCalibration(data)) {
    Serial.println(
      "Calculated thresholds are invalid; recapture all three colors."
    );
    return false;
  }

  EEPROM.put(0, data);

  return EEPROM.commit();
}

// ==========================================
// COLOR DETECTION SETTINGS
// ==========================================

const int COLOR_CONFIRM_COUNT = 2;
const int BLACK_CLEAR_CONFIRM = 5;

// ==========================================
// COLOR STATE
// ==========================================

int blueCount = 0;
int blackCount = 0;

bool blueHandled = false;
int blueClearCount = 0;
int blackWhiteCount = 0;

// ==========================================
// BLACK TILE ESCAPE SETTINGS
// ==========================================

const unsigned long BLACK_REVERSE_MIN = 500;
const unsigned long BLACK_REVERSE_MAX = 1200;

// ==========================================
// VARIABLE SPEED MOTOR CONTROL
// Same motor polarity as the movement test
// ==========================================

// Shared EEPROM layout for the three standalone navigation sketches.
// Bytes 0..63 are reserved for tile calibration. Never save course heading.
constexpr int GYRO_SLOT = 64;
struct GyroRecord {
  uint32_t version;
  uint32_t address;
  float bias[3];
  uint32_t check;

  uint32_t checksum() const {
    uint32_t hash = 2166136261u;
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(this);
    for (size_t i = 0; i < offsetof(GyroRecord, check); ++i)
      hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
  }
  bool valid(uint8_t device) const {
    if (version != 0x47595201u || address != device || check != checksum()) return false;
    for (float value : bias)
      if (!isfinite(value) || fabsf(value) > 25.0f) return false;
    return true;
  }
};
static_assert(GYRO_SLOT + sizeof(GyroRecord) <= EEPROM_BYTES, "Gyro record exceeds EEPROM");
bool frontSonarWaiting = false;
bool gyroPending = false;

// Read a complete MPU frame. The default MPU6050_light configuration uses
// 65.5 counts per degree/second and 16384 counts per g.
bool measureGyro(float *bias) {
  constexpr int samples = 500;
  float mean[3] = {}, variation[3] = {};
  for (int n = 1; n <= samples; ++n) {
    Wire1.beginTransmission(mpu.getAddress());
    Wire1.write(0x3B);
    if (Wire1.endTransmission(false) != 0 ||
        Wire1.requestFrom(mpu.getAddress(), 14) != 14) return false;
    int16_t frame[7];
    for (int i = 0; i < 7; ++i) {
      int high = Wire1.read();
      frame[i] = int16_t((high << 8) | Wire1.read());
    }
    float gravity2 = 0;
    for (int axis = 0; axis < 3; ++axis) {
      float accel = frame[axis] / 16384.0f;
      gravity2 += accel * accel;
      float rate = frame[axis + 4] / 65.5f;
      if (fabsf(rate) > 25.0f) return false;
      float delta = rate - mean[axis];
      mean[axis] += delta / n;
      variation[axis] += delta * (rate - mean[axis]);
    }
    if (gravity2 < 0.64f || gravity2 > 1.44f) return false;
    delay(1);
  }
  for (int axis = 0; axis < 3; ++axis) {
    if (variation[axis] > samples * 0.5f * 0.5f) return false;
    bias[axis] = mean[axis];
  }
  return true;
}

void prepareGyro(bool force) {
  stopMotors();
  setStatusColor(160, 0, 255);
  GyroRecord data = {};
  EEPROM.get(GYRO_SLOT, data);
  if (!force && data.valid(mpu.getAddress())) {
    Serial.println("GYRO LOADED");
  } else {
    Serial.println("GYRO CALIBRATION - KEEP STILL");
    // Only a manual request needs time for the wheels to stop.
    if (force) delay(300);
    unsigned long lastGyroWarning = millis() - 2000UL;
    while (!measureGyro(data.bias)) {
      setStatusColor(255, 255, 0);
      if (millis() - lastGyroWarning >= 2000UL) {
        lastGyroWarning = millis();
        Serial.println("GYRO RETRY - KEEP STILL AND CHECK MPU GP6/GP7. MOTORS STOPPED");
      }
      delay(400);
      setStatusColor(160, 0, 255);
    }
    data.version = 0x47595201u;
    data.address = mpu.getAddress();
    data.check = data.checksum();
    EEPROM.put(GYRO_SLOT, data);
    bool saved = EEPROM.commit();
    Serial.println(saved ? "GYRO SAVED" : "GYRO SAVE FAILED - USING RAM ONLY");
    if (saved && force) {
      setStatusColor(255, 255, 255);
      delay(150);
      setStatusColor(160, 0, 255);
    }
  }
  mpu.setGyroOffsets(data.bias[0], data.bias[1], data.bias[2]);
  updateMPU();
  gyroPending = false;
  Serial.println("MPU READY - SEND g TO RECALIBRATE");
}

void recalibrateGyro() {
  prepareGyro(true);
  startStraightHeading();
  postTurnFrontCheck = true;
  lastTurnTime = millis();
  ignoreLeftUntil = lastTurnTime;
  if (frontSonarWaiting) showNavigationRecovery();
  else clearNavigationRecovery();
}

static_assert(sizeof(SavedCalibration) <= GYRO_SLOT, "Color and gyro settings overlap");

// Latch requests here; only the top-level loop starts the calibration menu.
// This lets nested moves unwind instead of resuming an old turn after saving.
bool calibrationPending = false;
bool calibrationActive = false;

bool pollCalibration() {
  if (calibrationActive) return false;  // The menu owns the serial input.
  if (calibrationPending || gyroPending) return true;
  while (Serial.available()) {
    int key = Serial.read();
    if (key == 'g' || key == 'G') {
      gyroPending = true;
      stopMotors();
      Serial.println("GYRO REQUESTED - KEEP STILL");
      return true;
    }
    if (key == 'c' || key == 'C') {
      calibrationPending = true;
      stopMotors();
      Serial.println("CALIBRATION REQUESTED - STOPPED. Wait for the color menu.");
      return true;
    }
  }
  return false;
}

void setMotors(int leftSpeed, int rightSpeed) {
  // A stop command never polls, so pollCalibration can safely call stopMotors.
  if ((leftSpeed || rightSpeed) && pollCalibration()) return;
  leftSpeed = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  // LEFT MOTOR
  if (leftSpeed > 0) {
    analogWrite(L2, 0);
    analogWrite(L1, leftSpeed);
  }
  else if (leftSpeed < 0) {
    analogWrite(L1, 0);
    analogWrite(L2, -leftSpeed);
  }
  else {
    analogWrite(L2, 0);
    analogWrite(L1, 0);
  }

  // RIGHT MOTOR
  if (rightSpeed > 0) {
    analogWrite(R2, 0);
    analogWrite(R1, rightSpeed);
  }
  else if (rightSpeed < 0) {
    analogWrite(R1, 0);
    analogWrite(R2, -rightSpeed);
  }
  else {
    analogWrite(R2, 0);
    analogWrite(R1, 0);
  }
}

// ==========================================
// YOUR TESTED MOVEMENT FUNCTIONS
// ==========================================

void forward() {
  analogWrite(L2, 0);
  analogWrite(L1, baseSpeed);

  analogWrite(R2, 0);
  analogWrite(R1, baseSpeed);
}

void backward() {
  analogWrite(L1, 0);
  analogWrite(L2, maneuverSpeed);

  analogWrite(R1, 0);
  analogWrite(R2, maneuverSpeed);
}

void left() {
  // Your tested LEFT turn
  analogWrite(L2, 0);
  analogWrite(L1, turnSpeed);

  analogWrite(R1, 0);
  analogWrite(R2, turnSpeed);
}

void right() {
  // Your tested RIGHT turn
  analogWrite(L1, 0);
  analogWrite(L2, turnSpeed);

  analogWrite(R2, 0);
  analogWrite(R1, turnSpeed);
}

void stopMotors() {
  setMotors(0, 0);
}

// ==========================================
// ULTRASONIC FUNCTIONS
// ==========================================

constexpr float NO_ECHO = -1.0f;
constexpr unsigned long SONAR_RETRY_DELAY_MS = 35;


bool saveFlash = false;
unsigned long saveTime = 0;

void setStatusColor(uint8_t red, uint8_t green, uint8_t blue) {
  saveFlash = red == 255 && green == 255 && blue == 255;
  // Keep pixel 0 reserved for the victim signal.
  statusStrip.clear();
  statusStrip.fill(statusStrip.Color(red, green, blue), 1);
  statusStrip.show();
}

void showNavigationRecovery() {
  setStatusColor(255, 255, 0);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
}

void clearNavigationRecovery() {
  setStatusColor(0, 255, 0);
  digitalWrite(LED_BUILTIN, LOW);
}

float readDistance(int trig, int echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);

  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);

  unsigned long duration =
    pulseIn(echo, HIGH, 25000);

  if (duration == 0) {
    return NO_ECHO;
  }

  // A short echo can indicate a very close obstacle. Keep its reading.
  return duration * 0.0343f / 2.0f;
}

float readFront() {
  float distance = readDistance(FRONT_TRIG, FRONT_ECHO);
  if (distance == NO_ECHO) {
    stopMotors();
    delay(SONAR_RETRY_DELAY_MS);
    distance = readDistance(FRONT_TRIG, FRONT_ECHO);
  }

  // At a corner, confirm clearance before moving or choosing another turn.
  if (postTurnFrontCheck && distance != NO_ECHO) {
    stopMotors();
    delay(SONAR_RETRY_DELAY_MS);
    float confirmation = readDistance(FRONT_TRIG, FRONT_ECHO);
    if (confirmation != NO_ECHO &&
        (distance < frontStop) == (confirmation < frontStop)) {
      postTurnFrontCheck = false;
      distance = min(distance, confirmation);
    } else {
      distance = NO_ECHO;
    }
  }

  if (distance == NO_ECHO && !frontSonarWaiting) {
    frontSonarWaiting = true;
    showNavigationRecovery();
    Serial.println("FRONT SONAR UNKNOWN; RETRYING AUTOMATICALLY");
  } else if (distance != NO_ECHO && frontSonarWaiting) {
    frontSonarWaiting = false;
    clearNavigationRecovery();
    startStraightHeading();
    Serial.println("FRONT SONAR RECOVERED");
  }
  return distance;
}

float readLeft() {
  float distance = readDistance(LEFT_TRIG, LEFT_ECHO);
  if (distance == NO_ECHO) {
    delay(SONAR_RETRY_DELAY_MS);
    distance = readDistance(LEFT_TRIG, LEFT_ECHO);
  }
  return distance;
}

// ==========================================
// MPU FUNCTIONS
// ==========================================

void updateMPU() {
  mpu.update();
}

void startStraightHeading() {
  updateMPU();

  targetHeading = mpu.getAngleZ();

  previousHeadingError = 0;
  previousWallError = 0;
}

// ==========================================
// MPU CONTROLLED FORWARD MOVEMENT
// ==========================================


void setVictimPixel(bool lit) {
  statusStrip.setPixelColor(0, lit ? statusStrip.Color(255, 0, 0) : 0);
  statusStrip.show();
}

void setup1() {
  while (visionPhase.load() == VISION_OFF) delay(1);
  Wire.setSDA(GROVE_SDA);
  Wire.setSCL(GROVE_SCL);
  Wire.begin();
  while (!victimVision.begin(&Wire)) {
    visionPhase.store(VISION_OFFLINE);
    delay(2000);
  }
  visionPhase.store(VISION_IDLE);
}

void loop1() {
  static unsigned failures = 0;
  if (visionPhase.load() != VISION_IDLE) { delay(1); return; }
  if (failures >= 5) {
    visionPhase.store(VISION_OFFLINE);
    Wire.end();
    delay(200);
    setup1();
    failures = 0;
  }
  victimVision.classes().clear();
  unsigned long generation = visionGeneration.load();
  unsigned long started = millis();
  // SSCMA 1.0.3 sends AT+INVOKE=1,0,1 for repeated results without images.
  int status = victimVision.invoke(1, true, false);
  failures = status ? failures + 1 : 0;
  if (visionPhase.load(std::memory_order_acquire) != VISION_IDLE) return;

  VisionFrame frame = {status, -1, 0, started, generation};
  if (status == 0) {
    // Match the supplied loop: the last returned class supplies both values.
    for (const auto &result : victimVision.classes()) {
      frame.target = result.target;
      frame.confidence = result.score;
    }
    // An empty result must reset the consecutive NOTHING count.
  }
  visionFrame = frame;
  visionPhase.store(VISION_RESULT, std::memory_order_release);
  delay(100);
}

void cancelVisionCheck() {
  // Only core 0 advances the generation. Reject in-flight and queued scans.
  visionGeneration.store(visionGeneration.load() + 1);
  if (visionPhase.load() == VISION_RESULT) visionPhase.store(VISION_IDLE);
}

void reportVisionStatus() {
  static int previous = VISION_OFF;
  int phase = visionPhase.load();
  if (phase == VISION_RESULT) phase = VISION_IDLE;
  if (phase == previous) return;
  previous = phase;
  if (phase == VISION_IDLE) Serial.println("VICTIM CAMERA READY");
  if (phase == VISION_OFFLINE) Serial.println("VICTIM CAMERA UNAVAILABLE - RETRYING");
}

void dispenseVictimKits(int victimClass) {
  if (!KIT_DISPENSER_ENABLED || !kitGate.attached()) {
    return;
  }

  const int kitsByClass[] = {2, 1, 0};
  int count = min(kitsByClass[victimClass], kitsRemaining);
  for (int i = 0; i < count; i++) {
    // Finish a started sweep, but never begin another with calibration pending.
    if (pollCalibration()) return;
    kitGate.write(KIT_CLOSED_ANGLE);
    delay(KIT_SERVO_SETTLE_MS);
    updateMPU();
    if (pollCalibration()) return;
    kitGate.write(KIT_RELEASE_ANGLE);
    delay(KIT_SERVO_SETTLE_MS);
    updateMPU();
    kitGate.write(KIT_CLOSED_ANGLE);
    delay(KIT_SERVO_SETTLE_MS);
    updateMPU();
    kitsRemaining--;
    if (pollCalibration()) return;
  }
}

bool waitForVictimBlink(unsigned long duration) {
  unsigned long start = millis();
  while (millis() - start < duration) {
    if (pollCalibration()) return false;
    delay(1);
  }
  return true;
}

void signalVictim(int victimClass) {
  const char *labels[] = {
    "PHI", "PSI", "OMEGA"
  };
  Serial.print("VICTIM IDENTIFIED: ");
  Serial.println(labels[victimClass]);

  setStatusColor(0, 0, 0);
  for (int i = 0; i < VICTIM_BLINK_COUNT; i++) {
    setVictimPixel(true);
    bool completed = waitForVictimBlink(VICTIM_HALF_BLINK_MS);
    setVictimPixel(false);
    if (!completed) return;
    unsigned long offStarted = millis();
    updateMPU();
    unsigned long elapsed = millis() - offStarted;
    if (elapsed < VICTIM_HALF_BLINK_MS) {
      if (!waitForVictimBlink(VICTIM_HALF_BLINK_MS - elapsed)) return;
    }
  }
  dispenseVictimKits(victimClass);
  if (pollCalibration()) return;
  startStraightHeading();
  setStatusColor(0, 255, 0);
}

bool checkVictim(float leftDistance) {
  if (visionPhase.load(std::memory_order_acquire) != VISION_RESULT) return false;
  const VisionFrame frame = visionFrame;
  visionPhase.store(VISION_IDLE, std::memory_order_release);
  if (frame.status != 0) {
    Serial.print("VICTIM CAMERA INFERENCE FAILED - STATUS ");
    Serial.println(frame.status);
    clearVictimFrames = 0;
    return false;
  }
  if (frame.generation != visionGeneration.load() ||
      millis() - frame.started > VISION_MAX_AGE_MS) {
    clearVictimFrames = 0;
    return false;
  }
  if (victimSignalLatched) {
    // The four-class model labels a blank wall as NOTHING (ID 3).
    bool clear = frame.target == 3 && frame.confidence >= NOTHING_SCORE;
    clearVictimFrames = clear ? clearVictimFrames + 1 : 0;
    Serial.printf("REARM %d/3\n", clearVictimFrames);
    if (clearVictimFrames >= VICTIM_CLEAR_FRAMES) {
      Serial.println("READY FOR NEXT SIGN");
      victimSignalLatched = false;
      clearVictimFrames = 0;
    }
    return false;
  }
  Serial.print("VICTIM TARGET ");
  Serial.print(frame.target);
  Serial.print(" SCORE ");
  Serial.println(frame.confidence);
  if (frame.target < 0 || frame.target >= VICTIM_CLASS_COUNT ||
      frame.confidence < VICTIM_MIN_SCORE || leftDistance == NO_ECHO ||
      leftDistance > VICTIM_MAX_WALL_CM) return false;
  stopMotors();
  if (pollCalibration()) return true;
  victimSignalLatched = true;
  signalVictim(frame.target);
  cancelVisionCheck();
  return true;
}

int speedForFrontDistance(float frontDistance) {
  float clearance = constrain((frontDistance - frontStop) / frontSlowZone, 0.0f, 1.0f);
  return maneuverSpeed + (baseSpeed - maneuverSpeed) * clearance;
}

void forwardMPU(int driveSpeed) {
  updateMPU();

  float error =
    LEFT_GYRO_SIGN *
    (targetHeading - mpu.getAngleZ());

  float derivative =
    error - previousHeadingError;

  float correction =
    headingKp * error +
    headingKd * derivative;

  previousHeadingError = error;

  correction = constrain(
    correction, -35.0f, 35.0f
  );

  int leftSpeed = driveSpeed + correction;
  int rightSpeed = driveSpeed - correction;

  leftSpeed = constrain(leftSpeed, 60, maxDrivePWM);
  rightSpeed = constrain(rightSpeed, 60, maxDrivePWM);

  setMotors(leftSpeed, rightSpeed);
}

// ==========================================
// GYRO CONTROLLED TURNS
// ==========================================

// A calibration pause keeps the unfinished angle and the original motor-time limit.
bool turnPaused = false, pausedLeft = false, turnFault = false;
float pausedDegrees = 0;
unsigned long turnBudget = 4000UL;

bool gyroTurn(float cutoffDegrees, bool leftTurn) {
  cancelVisionCheck();
  if (!turnPaused) turnBudget = 4000UL;
  if (pollCalibration()) {
    pausedLeft = leftTurn;
    pausedDegrees = cutoffDegrees;
    turnPaused = true;
    return false;
  }
  turnPaused = false;
  setStatusColor(160, 0, 255);
  updateMPU();

  float startAngle = mpu.getAngleZ();
  unsigned long startTime = millis();

  if (leftTurn) {
    left();
    Serial.println("TURN LEFT");
  }
  else {
    right();
    Serial.println("TURN RIGHT");
  }

  int direction = leftTurn
    ? LEFT_GYRO_SIGN
    : -LEFT_GYRO_SIGN;

  bool completed = false;

  bool interrupted = false;
  while (millis() - startTime < turnBudget) {
    if (pollCalibration()) {
      interrupted = true;
      break;
    }
    updateMPU();

    float turned =
      direction * (mpu.getAngleZ() - startAngle);

    if (turned >= cutoffDegrees) {
      completed = true;
      break;
    }

    delay(3);
  }

  stopMotors();
  const unsigned long settleStart = millis();
  const unsigned long used = settleStart - startTime;
  while (millis() - settleStart < 150UL) {
    updateMPU();
    delay(5);
  }

  lastTurnTime = millis();
  postTurnFrontCheck = true;
  startStraightHeading();
  Serial.print("SETTLED TURN DEGREES: ");
  const float settled = direction * (mpu.getAngleZ() - startAngle);
  Serial.println(settled);
  if (!completed && interrupted && used < turnBudget && isfinite(settled)) {
    // Include wheel coast before recording how much turn is still needed.
    if (settled >= cutoffDegrees) {
      completed = true;
    } else {
      turnBudget -= used;
      pausedDegrees = cutoffDegrees - settled;
      pausedLeft = leftTurn;
      turnPaused = true;
      return false;
    }
  }
  if (!completed) {
    turnFault = true;
    showNavigationRecovery();
    Serial.println("TURN TIMEOUT - STOPPED. Check wheels and gyro before restart.");
    return false;
  }
  if (frontSonarWaiting) showNavigationRecovery();
  else clearNavigationRecovery();
  return true;
}

bool turnLeft() {
  return gyroTurn(LEFT_TURN_CUTOFF_DEG, true);
}

bool turnRight() {
  return gyroTurn(RIGHT_TURN_CUTOFF_DEG, false);
}

// ==========================================
// COLOR SENSOR READING
// ==========================================

bool beginColorSensor() {
  selectMazeI2C1(TCS_SDA, TCS_SCL);
  bool ready = tcs.begin(TCS34725_ADDRESS, &Wire1);
  selectMazeI2C1(MPU_SDA, MPU_SCL);
  return ready;
}

// No drive commands while recovering. Require three fresh valid frames.
// Callers discard the interrupted decision and check the floor again.
void recoverColorSensor() {
  stopMotors();
  showNavigationRecovery();
  blueCount = blackCount = blueClearCount = blackWhiteCount = 0;
  unsigned long lastWarning = millis() - 2000UL;
  int good = 0;
  while (good < 3) {
    // Accept g even when the color menu is open or c is already queued.
    while (Serial.available()) {
      int key = Serial.read();
      if (key == 'g' || key == 'G') gyroPending = true;
      if ((key == 'c' || key == 'C') && !calibrationActive) calibrationPending = true;
    }
    if (gyroPending) {
      // Both color read paths restore Wire1 to the MPU before returning.
      prepareGyro(true);
      startStraightHeading();
      showNavigationRecovery();
      good = 0;
      lastWarning = millis() - 2000UL;
    }
    if (millis() - lastWarning >= 2000UL) {
      lastWarning = millis();
      Serial.println("COLOR SENSOR FAULT - STOPPED; RETRYING GP10/GP11. Send g for gyro.");
      if (calibrationPending) Serial.println("COLOR MENU QUEUED - waiting for 3 good readings");
    }
    updateMPU();
    if (!good) {
      delay(250);
      if (!beginColorSensor()) continue;
    }
    uint16_t r, g, b, c;
    good = readMazeColor(&r, &g, &b, &c) ? good + 1 : 0;
  }
  Serial.println("COLOR SENSOR RECOVERED");
  if (!frontSonarWaiting) clearNavigationRecovery();
}

TileType readTile() {
  uint16_t r, g, b, c;
  if (!readMazeColor(&r, &g, &b, &c)) {
    recoverColorSensor();
    return INVALID_TILE;
  }

  float bluePercent = 0;

  if (c > 0) {
    bluePercent = (b * 100.0) / c;
  }

  TileType tile = WHITE_TILE;

  if (
    c >= BLUE_CLEAR_MIN &&
    c <= BLUE_CLEAR_MAX &&
    bluePercent >= BLUE_PERCENT_MIN &&
    bluePercent <= BLUE_PERCENT_MAX
  ) {
    tile = BLUE_TILE;
  }
  else if (c <= BLACK_CLEAR_MAX) {
    tile = BLACK_TILE;
  }
  else {
    tile = WHITE_TILE;
  }

  Serial.print("R: ");
  Serial.print(r);

  Serial.print(" G: ");
  Serial.print(g);

  Serial.print(" B: ");
  Serial.print(b);

  Serial.print(" C: ");
  Serial.print(c);

  Serial.print(" Blue%: ");
  Serial.print(bluePercent, 1);

  if (tile == BLUE_TILE) {
    Serial.println(" -> BLUE TILE");
  }
  else if (tile == BLACK_TILE) {
    Serial.println(" -> BLACK TILE");
  }
  else {
    Serial.println(" -> WHITE TILE");
  }

  return tile;
}

// ==========================================
// BLUE TILE ACTION
// STOP 5 SEC + BLINK LED
// Resume through the main floor and wall checks.
// ==========================================

void handleBlueTile() {
  // checkColor already stopped the motors on both samples.

  Serial.println("BLUE TILE DETECTED");
  Serial.println("WAITING 5 SECONDS");
  setStatusColor(0, 0, 255);

  unsigned long startTime = millis();

  while (millis() - startTime < 5000UL) {
    pollCalibration();  // Queue c/g without shortening the five-second stop.
    digitalWrite(LED_BUILTIN, ((millis() - startTime) / 250UL) % 2 == 0);
    updateMPU();
    delay(1);
  }
  digitalWrite(LED_BUILTIN, LOW);
  if (pollCalibration()) return;
  if (frontSonarWaiting) showNavigationRecovery();
  else clearNavigationRecovery();
  startStraightHeading();
  // Return stopped. Normal navigation checks the floor and sonar before driving.

  previousWallError = 0;
  previousHeadingError = 0;

  Serial.println("RESUMING LEFT WALL FOLLOWING");
}

// ==========================================
// BLACK TILE ACTION
// REVERSE + TWO RIGHT TURNS
// ==========================================

constexpr unsigned long BLACK_EXTRA_REVERSE_MS = 600;
bool blackRetreatWaiting = false;
bool blackTurnActive = false;
bool retreatPaused = false;
unsigned long retreatUsed = 0;
int blackTurnsCompleted = 0;

void finishBlackUTurn() {
  blackTurnActive = true;
  while (blackTurnsCompleted < 2) {
    if (pollCalibration()) return;
    delay(200);
    const float degrees = turnPaused ? pausedDegrees : BLACK_TILE_TURN_ANGLE;
    if (!gyroTurn(degrees, false)) return;
    ++blackTurnsCompleted;
  }
  blackTurnActive = false;
  stopMotors();
  startStraightHeading();
  if (!frontSonarWaiting) clearNavigationRecovery();
  Serial.println("BLACK U TURN COMPLETE; RESUMING NAVIGATION");
}

void continueBlackRetreat();

bool serviceBlackRecovery() {
  if (retreatPaused) {
    // Recheck the floor after calibration. Do not reverse blindly.
    TileType tile = readTile();
    if (pollCalibration()) return true;
    retreatPaused = false;
    if (tile == BLACK_TILE) {
      setStatusColor(255, 0, 0);
      continueBlackRetreat();
    } else {
      blackRetreatWaiting = true;
      blackWhiteCount = 0;
      showNavigationRecovery();
    }
    return true;
  }
  if (blackRetreatWaiting) {
    blackWhiteCount = readTile() == WHITE_TILE ? blackWhiteCount + 1 : 0;
    if (blackWhiteCount >= BLACK_CLEAR_CONFIRM) {
      blackRetreatWaiting = false;
      blackWhiteCount = 0;
      finishBlackUTurn();
    }
    return true;
  }
  if (blackTurnActive) {
    finishBlackUTurn();
    return true;
  }
  if (turnPaused) {
    gyroTurn(pausedDegrees, pausedLeft);
    return true;
  }
  return false;
}

void handleBlackTile() {
  stopMotors();

  Serial.println("BLACK TILE DETECTED");

  setStatusColor(255, 0, 0);
  blackTurnsCompleted = 0;
  blackWhiteCount = 0;

  delay(150);

  retreatUsed = 0;
  continueBlackRetreat();
}

void continueBlackRetreat() {
  Serial.println("REVERSING OFF BLACK TILE");

  unsigned long reverseStart = millis();
  int reverseClearCount = 0;
  bool retreatConfirmed = false;

  while (
    retreatUsed + (millis() - reverseStart) < BLACK_REVERSE_MAX + BLACK_EXTRA_REVERSE_MS
  ) {
    updateMPU();

    if (pollCalibration()) {
      retreatUsed += millis() - reverseStart;
      retreatPaused = true;
      return;
    }
    backward();

    TileType tile = readTile();
    if (tile == INVALID_TILE) {
      // A fault interrupts the retreat. Never restart a blind reverse.
      // Wait stopped for confirmed white, just as at the retreat limit.
      break;
    }

    if (tile == WHITE_TILE) {
      reverseClearCount++;
    }
    else {
      reverseClearCount = 0;
    }

    if (
      retreatUsed + (millis() - reverseStart) >= BLACK_REVERSE_MIN &&
      reverseClearCount >= BLACK_CLEAR_CONFIRM
    ) {
      retreatConfirmed = true;
      break;
    }
  }

  stopMotors();
  if (!retreatConfirmed) {
    blackRetreatWaiting = true;
    showNavigationRecovery();
    Serial.println("BLACK TILE: RETREAT LIMIT; CHECKING FOR WHITE FLOOR");
    return;
  }
  finishBlackUTurn();
}

// ==========================================
// COLOR DETECTION + ACTIONS
// ==========================================

bool checkColor() {
  TileType tile = readTile();
  if (pollCalibration()) return true;
  if (tile == INVALID_TILE) return true;

  if (tile == BLACK_TILE) {
    stopMotors();
    setStatusColor(255, 0, 0);
    blueCount = blueClearCount = 0;
    if (++blackCount >= COLOR_CONFIRM_COUNT) {
      blackCount = 0;
      blueHandled = false;
      handleBlackTile();
    }
    return true;
  }

  if (blackCount) {
    if (frontSonarWaiting) showNavigationRecovery();
    else clearNavigationRecovery();
  }
  blackCount = 0;
  if (tile == BLUE_TILE) {
    blueClearCount = 0;
    if (!blueHandled) {
      // Hold until the next fresh floor sample, including during alignment.
      stopMotors();
      if (++blueCount < COLOR_CONFIRM_COUNT) {
        Serial.println("BLUE CANDIDATE - STOPPED FOR CONFIRMATION");
        return true;
      }
      blueHandled = true;
      blueCount = 0;
      handleBlueTile();
      return true;
    }
  } else {
    blueCount = 0;
    if (blueHandled && ++blueClearCount >= 3) {
      blueHandled = false;
      blueClearCount = 0;
    }
  }
  return false;
}

// ==========================================
// LEFT WALL FOLLOWING
// ==========================================

void followLeftWall(float leftDist, int driveSpeed) {
  updateMPU();

  float wallError =
    leftDist - targetWall;

  float wallDerivative =
    wallError - previousWallError;

  float wallCorrection =
    wallKp * wallError +
    wallKd * wallDerivative;

  previousWallError = wallError;

  float headingError =
    LEFT_GYRO_SIGN *
    (targetHeading - mpu.getAngleZ());

  float headingCorrection =
    wallHeadingKp * headingError;

  float totalCorrection =
    wallCorrection + headingCorrection;

  totalCorrection = constrain(
    totalCorrection, -40.0f, 40.0f
  );

  int leftSpeed = driveSpeed + totalCorrection;
  int rightSpeed = driveSpeed - totalCorrection;

  leftSpeed = constrain(leftSpeed, 60, maxDrivePWM);
  rightSpeed = constrain(rightSpeed, 60, maxDrivePWM);

  setMotors(leftSpeed, rightSpeed);
}


// TIMED FORWARD MOVEMENT
// ==========================================

bool moveForward(unsigned long duration) {
  unsigned long startTime = millis();

  while (millis() - startTime < duration) {
    if (pollCalibration()) return false;
    updateMPU();

    if (checkColor()) {
      stopMotors();
      return false;
    }

    float front = readFront();

    if (front < frontStop) {
      stopMotors();
      return false;
    }

    forwardMPU(maneuverSpeed);

    delay(5);
  }

  stopMotors();

  return true;
}

// ==========================================
// SEARCH FOR NEW LEFT WALL
// ==========================================

void findLeftWall() {
  Serial.println("SEARCHING FOR LEFT WALL");

  startStraightHeading();

  unsigned long startTime = millis();
  int wallConfirmations = 0;

  while (millis() - startTime < searchTimeout) {
    if (pollCalibration()) return;
    updateMPU();

    if (checkColor()) {
      stopMotors();
      return;
    }

    float front = readFront();
    if (front < frontStop) {
      stopMotors();
      return;
    }

    delay(35);
    float leftDist = readLeft();

    if (leftDist != NO_ECHO && leftDist <= wallFoundDistance) {
      wallConfirmations++;
    }
    else {
      wallConfirmations = 0;
    }

    if (wallConfirmations >= 2) {
      stopMotors();
      Serial.println("LEFT WALL FOUND");
      return;
    }

    forwardMPU(maneuverSpeed);
  }

  stopMotors();

  ignoreLeftUntil = millis() + 700;
}

// ==========================================
// LEFT OPENING MANEUVER
// ==========================================

bool confirmLeftOpening(float firstReading) {
  if (firstReading <= leftOpening) {
    return false;
  }

  stopMotors();
  delay(SONAR_RETRY_DELAY_MS);
  // A missing or short second echo cancels this turn. The next loop retries.
  return readDistance(LEFT_TRIG, LEFT_ECHO) > leftOpening;
}

void takeLeftOpening() {
  Serial.println("LEFT OPENING DETECTED");

  if (!moveForward(LEFT_OPENING_ALIGN_MS)) {
    return;
  }

  delay(80);

  if (!turnLeft()) {
    return;
  }

  findLeftWall();
}

// ==========================================
// COLOR CALIBRATION PROFILES
// ==========================================

ColorProfile whiteProfile = {};
ColorProfile blueProfile = {};
ColorProfile blackProfile = {};

// ==========================================
// CAPTURE COLOR PROFILE
// ==========================================

void captureColorProfile(
  const char *name,
  ColorProfile &profile
) {
  stopMotors();

  profile = {};

  const int samples = 20;

  float clearSum = 0;
  float bluePercentSum = 0;

  Serial.print("Keep the sensor over ");
  Serial.print(name);
  Serial.println(" for about 1 second...");

  for (int i = 0; i < samples; i++) {
    uint16_t r, g, b, c;

    if (!readMazeColor(&r, &g, &b, &c)) {
      recoverColorSensor();
      setStatusColor(160, 0, 255);
      Serial.println(
        "Invalid color reading. Check sensor position and capture this color again."
      );
      return;
    }

    clearSum += c;
    bluePercentSum += 100.0f * b / c;

    updateMPU();
  }

  profile.clear = clearSum / samples;
  profile.bluePercent = bluePercentSum / samples;
  profile.saved = true;

  Serial.print(name);

  Serial.print("  C:");
  Serial.print(profile.clear, 0);

  Serial.print("  Blue%:");
  Serial.println(profile.bluePercent, 1);
}

// ==========================================
// CALCULATE COLOR THRESHOLDS
// ==========================================

bool calculateColorThresholds(
  int &blackMax,
  int &blueMin,
  int &blueMax,
  float &bluePctMin,
  float &bluePctMax
) {
  if (
    !whiteProfile.saved ||
    !blueProfile.saved ||
    !blackProfile.saved
  ) {
    Serial.println(
      "Capture WHITE, BLUE, and BLACK first."
    );
    return false;
  }

  float otherBlueMax = fmaxf(
    whiteProfile.bluePercent,
    blackProfile.bluePercent
  );

  const float darkerFloorClear = fminf(blueProfile.clear, whiteProfile.clear);
  if (!(
    blackProfile.clear < darkerFloorClear &&
    blueProfile.bluePercent > otherBlueMax
  )) {
    Serial.println(
      "BLACK must have the lowest C reading and BLUE must have the highest Blue%."
    );

    Serial.println(
      "Check lighting and sensor height, then capture again."
    );

    return false;
  }

  const float blackFloorGap = darkerFloorClear - blackProfile.clear;
  // Brightness guards against outliers. Blue% distinguishes blue from white.
  const float blueClearHeadroom = fmaxf(
    1.0f, 0.65f * fabsf(whiteProfile.clear - blueProfile.clear)
  );

  float bluePercentGap =
    blueProfile.bluePercent - otherBlueMax;

  blackMax = (int)roundf(
    blackProfile.clear + 0.35f * blackFloorGap
  );

  blueMin = (int)roundf(
    blackProfile.clear + 0.65f * blackFloorGap
  );

  blueMax = (int)roundf(
    fminf(65535.0f, blueProfile.clear + blueClearHeadroom)
  );

  bluePctMin =
    otherBlueMax + 0.50f * bluePercentGap;

  bluePctMax = fminf(
    100.0f,
    blueProfile.bluePercent + 0.50f * bluePercentGap
  );

  return true;
}

// ==========================================
// PRINT COLOR THRESHOLDS
// ==========================================

void printColorThresholds(
  int blackMax,
  int blueMin,
  int blueMax,
  float bluePctMin,
  float bluePctMax
) {
  Serial.println("Calculated color thresholds:");

  Serial.print("BLACK_CLEAR_MAX = ");
  Serial.println(blackMax);

  Serial.print("BLUE_CLEAR_MIN = ");
  Serial.println(blueMin);

  Serial.print("BLUE_CLEAR_MAX = ");
  Serial.println(blueMax);

  Serial.print("BLUE_PERCENT_MIN = ");
  Serial.println(bluePctMin, 1);

  Serial.print("BLUE_PERCENT_MAX = ");
  Serial.println(bluePctMax, 1);
}

// ==========================================
// COLOR CALIBRATION MODE
// ==========================================

void runColorCalibration() {
  stopMotors();
  calibrationActive = true;
  calibrationPending = false;
  // Keep any interrupted retreat or turn pending across calibration.
  frontSonarWaiting = false;
  digitalWrite(LED_BUILTIN, LOW);
  setStatusColor(160, 0, 255);

  whiteProfile = {};
  blueProfile = {};
  blackProfile = {};

  Serial.println();
  Serial.println("COLOR CALIBRATION - ROBOT STOPPED");

  Serial.println(
    "b = capture BLUE, w = capture WHITE, k = capture BLACK"
  );

  Serial.println(
    "s = SAVE TO FLASH AND START THE ROBOT"
  );

  Serial.println(
    "p = preview thresholds, r = clear current samples"
  );

  Serial.println(
    "Capture each tile at the normal sensor height and lighting."
  );

  Serial.println(
    "After all three captures, put the robot on the WHITE starting tile before sending s."
  );

  unsigned long lastReminder = millis();

  while (true) {
    updateMPU();

    if (
      Serial &&
      millis() - lastReminder >= 5000UL
    ) {
      Serial.println(
        "WAITING: b=BLUE, w=WHITE, k=BLACK, s=save and start"
      );

      lastReminder = millis();
    }

    if (!Serial.available()) {
      delay(5);
      continue;
    }

    char command = (char)Serial.read();

    if (command >= 'A' && command <= 'Z') {
      command += 'a' - 'A';
    }

    if (
      command == '\r' ||
      command == '\n' ||
      command == ' ' ||
      command == '\t'
    ) {
      continue;
    }

    if (command == 'g') {
      prepareGyro(true);
      Serial.println("COLOR MENU - STILL STOPPED");
      continue;
    }
    if (command == 'c') {
      Serial.println("Already stopped. Send w, b, k, then p to preview and s to save.");
    }
    else if (command == 'w') {
      captureColorProfile("WHITE", whiteProfile);
    }

    else if (command == 'b') {
      captureColorProfile("BLUE", blueProfile);
    }

    else if (command == 'k') {
      captureColorProfile("BLACK", blackProfile);
    }

    else if (command == 'r') {
      whiteProfile = {};
      blueProfile = {};
      blackProfile = {};

      Serial.println(
        "Samples cleared. Capture b, w, and k again."
      );
    }

    else if (command == 'p' || command == 's') {
      int blackMax;
      int blueMin;
      int blueMax;

      float bluePctMin;
      float bluePctMax;

      if (!calculateColorThresholds(
        blackMax,
        blueMin,
        blueMax,
        bluePctMin,
        bluePctMax
      )) {
        continue;
      }

      printColorThresholds(
        blackMax,
        blueMin,
        blueMax,
        bluePctMin,
        bluePctMax
      );

      if (command == 'p') {
        continue;
      }

      int previousBlackMax = BLACK_CLEAR_MAX;
      int previousBlueMin = BLUE_CLEAR_MIN;
      int previousBlueMax = BLUE_CLEAR_MAX;

      float previousBluePctMin = BLUE_PERCENT_MIN;
      float previousBluePctMax = BLUE_PERCENT_MAX;

      BLACK_CLEAR_MAX = blackMax;
      BLUE_CLEAR_MIN = blueMin;
      BLUE_CLEAR_MAX = blueMax;
      BLUE_PERCENT_MIN = bluePctMin;
      BLUE_PERCENT_MAX = bluePctMax;

      if (!saveColorCalibration()) {
        BLACK_CLEAR_MAX = previousBlackMax;
        BLUE_CLEAR_MIN = previousBlueMin;
        BLUE_CLEAR_MAX = previousBlueMax;
        BLUE_PERCENT_MIN = previousBluePctMin;
        BLUE_PERCENT_MAX = previousBluePctMax;

        Serial.println(
          "SAVE FAILED - ROBOT STILL STOPPED. Correct the samples if needed, then send s to retry."
        );

        continue;
      }

      Serial.println(
        "CALIBRATION SAVED TO PICO FLASH"
      );

      break;
    }

    else {
      Serial.println(
        "Use b, w, k to capture colors, then s to save and start."
      );
    }
  }

  blueCount = 0;
  blackCount = 0;
  blueHandled = false;

  blueClearCount = 0;
  blackWhiteCount = 0;
  calibrationActive = false;
  postTurnFrontCheck = true;  // Recheck clearance after the robot was moved.
  lastTurnTime = millis();
  ignoreLeftUntil = lastTurnTime;

  startStraightHeading();
  stopMotors();

  // Show the save confirmation without delaying the first floor check.
  saveTime = millis();
  setStatusColor(255, 255, 255);
  Serial.println(
    "CALIBRATION COMPLETE - STARTING MAZE NAVIGATION"
  );
}

// ==========================================
// SETUP
// ==========================================

void printMazeI2CStatus(byte status) {
  Serial.print(status);
  switch (status) {
    case 0: Serial.println(" = OK"); break;
    case 2: Serial.println(" = ADDRESS NOT ACKNOWLEDGED"); break;
    case 3: Serial.println(" = DATA NOT ACKNOWLEDGED"); break;
    case 5: Serial.println(" = I2C TIMEOUT"); break;
    default: Serial.println(" = I2C ERROR"); break;
  }
}

bool beginMazeMPU() {
  stopMotors();

  // Restart only the MPU bus; do not disturb the color sensor/camera bus.
  selectMazeI2C1(MPU_SDA, MPU_SCL);

  int sdaLevel = digitalRead(MPU_SDA);
  int sclLevel = digitalRead(MPU_SCL);
  Serial.print("SDA level: "); Serial.println(sdaLevel);
  Serial.print("SCL level: "); Serial.println(sclLevel);

  if (sdaLevel == LOW || sclLevel == LOW) {
    Serial.println("MPU I2C LINE HELD LOW - check MPU wiring on GP6/GP7.");
    return false;
  }

  const uint8_t addresses[] = {0x68, 0x69};
  for (uint8_t address : addresses) {
    Wire1.beginTransmission(address);
    byte status = Wire1.endTransmission();
    Serial.print("PROBE 0x"); Serial.print(address, HEX);
    Serial.print(" | STATUS: "); printMazeI2CStatus(status);
    if (status != 0) continue;

    mpu.setAddress(address);
    status = mpu.begin();
    Serial.print("MPU STATUS: "); printMazeI2CStatus(status);
    if (status == 0) {
      Serial.print("MPU CONNECTED AT 0x"); Serial.println(address, HEX);
      return true;
    }
  }

  Serial.println("NO WORKING MPU6050 ON GP6/GP7. Motors remain stopped.");
  return false;
}

void setup() {
  // MOTOR SETUP
  pinMode(L1, OUTPUT);
  pinMode(L2, OUTPUT);
  pinMode(R1, OUTPUT);
  pinMode(R2, OUTPUT);

  stopMotors();

  // Preload the first pulse before GP14 starts driving the gate.
  // Sensor checks and gyro calibration give the servo time to settle.
  if (KIT_DISPENSER_ENABLED) {
    kitGate.write(KIT_CLOSED_ANGLE);
    kitGate.attach(KIT_SERVO_PIN);
  }

  statusStrip.begin();
  statusStrip.setBrightness(STRIP_BRIGHTNESS);
  setStatusColor(160, 0, 255);

  // USB SERIAL
  Serial.begin(115200);

  // Start sensor checks on battery without waiting for a USB host.
  Serial.println(
    "PICO MAZE - STARTUP"
  );

  // EEPROM
  EEPROM.begin(EEPROM_BYTES);
  bool needsColorCalibration = !loadColorCalibration();

  // LED
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  // ULTRASONIC
  pinMode(FRONT_TRIG, OUTPUT);
  pinMode(FRONT_ECHO, INPUT);

  pinMode(LEFT_TRIG, OUTPUT);
  pinMode(LEFT_ECHO, INPUT);

  digitalWrite(FRONT_TRIG, LOW);
  digitalWrite(LEFT_TRIG, LOW);

  // MPU6050 uses a separate controller: Wire1 on GP6 / GP7.
  Serial.println("STARTING MPU6050: SDA GP6 / SCL GP7 (Wire1)");

  unsigned long lastMpuWarning = millis() - 2000UL;
  while (!beginMazeMPU()) {
    stopMotors();
    setStatusColor(255, 255, 0);
    if (millis() - lastMpuWarning >= 2000UL) {
      lastMpuWarning = millis();
      Serial.println("MPU NOT READY - retrying. Check power/GND/SDA GP6/SCL GP7. Motors stopped.");
    }
    delay(100);
  }

  prepareGyro(false);

  // TCS34725
  if (!beginColorSensor()) {
    recoverColorSensor();
  }

  Serial.println("COLOR SENSOR READY");
  if (VICTIM_VISION_ENABLED) visionPhase.store(VISION_START);

  pollCalibration();
  if (gyroPending) prepareGyro(true);
  if (calibrationPending) needsColorCalibration = true;
  if (needsColorCalibration) {
    runColorCalibration();
  } else {
    startStraightHeading();
    setStatusColor(0, 255, 0);
    Serial.println("STARTING MAZE NAVIGATION WITH SAVED TILE THRESHOLDS");
  }

  Serial.println(
    "Send g for gyro or c for colors."
  );
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {
  if (turnFault) {
    stopMotors();
    delay(25);
    return;
  }
  reportVisionStatus();
  if (saveFlash && millis() - saveTime >= 500UL) setStatusColor(0, 255, 0);
  if (pollCalibration()) {
    cancelVisionCheck();
    if (gyroPending) {
      // Keep any pending black-floor safety checks and the kit count.
      blueCount = blackCount = blueClearCount = 0;
      recalibrateGyro();
      return;
    }
    runColorCalibration();
    return;
  }
  if (serviceBlackRecovery()) return;

  updateMPU();

  // COLOR HAS PRIORITY
  if (checkColor()) {
    cancelVisionCheck();
    stopMotors();
    return;
  }

  float front = readFront();
  if (front == NO_ECHO) {
    cancelVisionCheck();
    // Turn in place only when the left sensor independently sees an opening.
    delay(SONAR_RETRY_DELAY_MS);
    if (!postTurnFrontCheck && millis() - lastTurnTime > turnCooldown &&
        confirmLeftOpening(readLeft())) {
      Serial.println("FRONT SONAR UNKNOWN; TURNING TOWARD MEASURED LEFT OPENING");
      turnLeft();
    }
    return;
  }

  const bool frontBlocked = front < frontStop;
  if (frontBlocked) {
    stopMotors();
  }

  delay(frontBlocked ? 100 : SONAR_RETRY_DELAY_MS);
  float leftDist = readLeft();

  Serial.print("FRONT: ");
  Serial.print(front);

  Serial.print(" | LEFT: ");
  Serial.print(leftDist);

  Serial.print(" | YAW: ");
  Serial.println(mpu.getAngleZ());

  if (checkVictim(leftDist)) return;

  // FRONT BLOCKED
  if (frontBlocked) {
    if (leftDist == NO_ECHO) {
      Serial.println("LEFT SONAR UNKNOWN WITH FRONT BLOCKED; WAITING");
      return;
    }

    if (leftDist > leftOpening) {
      if (!confirmLeftOpening(leftDist)) {
        return;
      }
      Serial.println("FRONT BLOCKED LEFT OPEN");

      if (turnLeft()) {
        findLeftWall();
      }
    }
    else {
      Serial.println("FRONT AND LEFT BLOCKED");

      if (!turnRight()) {
        stopMotors();
        return;
      }

      delay(100);

      float newFront = readFront();

      if (newFront != NO_ECHO && newFront < frontStop) {
        Serial.println("DEAD END");
        turnRight();
      }
    }

    return;
  }

  // LEFT OPENING
  if (
    leftDist > leftOpening &&
    millis() - lastTurnTime > turnCooldown &&
    (long)(millis() - ignoreLeftUntil) >= 0
  ) {
    if (confirmLeftOpening(leftDist)) {
      takeLeftOpening();
    }
    return;
  }

  // Move out of the corner at maneuver speed while the chassis realigns.
  int driveSpeed = millis() - lastTurnTime <= turnCooldown
    ? maneuverSpeed
    : speedForFrontDistance(front);

  // LEFT WALL FOLLOWING
  if (leftDist != NO_ECHO && leftDist <= leftOpening) {
    followLeftWall(leftDist, driveSpeed);
  }
  else {
    forwardMPU(driveSpeed);
  }

  delay(25);
}
