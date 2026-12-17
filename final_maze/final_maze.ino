#include <Arduino.h>
#include <Wire.h>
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
constexpr int VICTIM_MIN_SCORE = 80;
constexpr float VICTIM_MAX_WALL_CM = 12.5f;
constexpr unsigned long VISION_POLL_MS = 500;
constexpr unsigned long CHASSIS_SETTLE_MS = 120;
constexpr unsigned long VICTIM_HALF_BLINK_MS = 500;
constexpr int VICTIM_BLINK_COUNT = 5;
constexpr int VICTIM_CLEAR_FRAMES = 3;
constexpr int VICTIM_CLASS_COUNT = 3;

// Keep disabled until one calibrated sweep releases exactly one kit.
constexpr bool KIT_DISPENSER_ENABLED = false;
constexpr int KIT_SERVO_PIN = 14;
constexpr int KIT_CLOSED_ANGLE = 20;
constexpr int KIT_RELEASE_ANGLE = 70;
constexpr unsigned long KIT_SERVO_SETTLE_MS = 400;
constexpr int KITS_LOADED_AT_START = 8;
static_assert(KITS_LOADED_AT_START >= 0 && KITS_LOADED_AT_START <= 8,
              "The 2026 rules permit at most eight kits");

Servo kitGate;
int kitsRemaining = KITS_LOADED_AT_START;
SSCMA victimVision;
bool victimVisionReady = false;
bool victimSignalLatched = false;
int clearVictimFrames = 0;
unsigned long lastVisionPoll = 0;


// ==========================================
// GAUTAM - ROBOCUP RESCUE MAZE
// RASPBERRY PI PICO
// ==========================================

enum TileType {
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
// MPU6050: Wire1 (I2C1), SDA GP6 / SCL GP7.
// TCS34725 + victim camera: Wire (I2C0), SDA GP8 / SCL GP9.
// These are GPIO numbers: GP6/GP7 are physical header pins 9/10.
// ==========================================

#define MPU_SDA 6
#define MPU_SCL 7
#define I2C_SDA 8
#define I2C_SCL 9

// ==========================================
// ULTRASONIC PINS
// ==========================================

#define FRONT_TRIG 16
#define FRONT_ECHO 17

#define LEFT_TRIG 20
#define LEFT_ECHO 21

// ==========================================
// SENSOR OBJECTS
// ==========================================

MPU6050 mpu(Wire1);

Adafruit_TCS34725 tcs(
  TCS34725_INTEGRATIONTIME_50MS,
  TCS34725_GAIN_4X
);

// ==========================================
// MOTOR SETTINGS
// ==========================================

int baseSpeed = 125;
const int maneuverSpeed = 100;
const int maxDrivePWM = 170;
int turnSpeed = 120;

// ==========================================
// ULTRASONIC SETTINGS
// ==========================================

float targetWall = 10.0;
const float frontStop = 8.0f;
const float frontSlowZone = 20.0f;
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
bool blackLock = false;

int blackWhiteCount = 0;

bool blackForwardClearEnabled = false;
unsigned long blackForwardStart = 0;

const unsigned long BLACK_REARM_FORWARD_MS = 500;

// ==========================================
// BLACK TILE ESCAPE SETTINGS
// ==========================================

const unsigned long BLACK_REVERSE_MIN = 500;
const unsigned long BLACK_REVERSE_MAX = 1200;

// ==========================================
// VARIABLE SPEED MOTOR CONTROL
// Same motor polarity as the movement test
// ==========================================

void setMotors(int leftSpeed, int rightSpeed) {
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
bool frontSonarWaiting = false;

void showNavigationRecovery() {
  setStatusColor(255, 96, 0);
}

void clearNavigationRecovery() {
  setStatusColor(0, 255, 0);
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


void setStatusColor(uint8_t red, uint8_t green, uint8_t blue) {
  statusStrip.clear();
  statusStrip.fill(statusStrip.Color(red, green, blue), 1);
  statusStrip.show();
}

void setVictimPixel(bool lit) {
  statusStrip.setPixelColor(0, lit ? statusStrip.Color(255, 0, 0) : 0);
  statusStrip.show();
}

void beginVictimVision() {
  if (!VICTIM_VISION_ENABLED) {
    return;
  }

  victimVisionReady = victimVision.begin(&Wire, -1, 0x62, 2, 100000);
  Serial.println(victimVisionReady ? "VICTIM CAMERA READY" : "VICTIM CAMERA UNAVAILABLE");
  if (victimVisionReady && KIT_DISPENSER_ENABLED) {
    kitGate.write(KIT_CLOSED_ANGLE);
    kitGate.attach(KIT_SERVO_PIN);
    delay(KIT_SERVO_SETTLE_MS);
  }
}

// -3 means letter boxes were below the confidence threshold.
// -2 means inference failed; -1 means no supported letter boxes were present.
int readVictimClass() {
  int status = victimVision.invoke(1, false, false);
  updateMPU();
  if (status != 0) {
    Serial.println("VICTIM CAMERA INFERENCE FAILED");
    return -2;
  }

  int target = -1;
  int bestScore = VICTIM_MIN_SCORE - 1;
  bool hasLetterBox = false;
  for (const auto &box : victimVision.boxes()) {
    if (box.target >= VICTIM_CLASS_COUNT) {
      continue;
    }
    hasLetterBox = true;
    if (box.score > bestScore) {
      bestScore = box.score;
      target = box.target;
    }
  }
  return target == -1 && hasLetterBox ? -3 : target;
}

void dispenseVictimKits(int victimClass) {
  if (!KIT_DISPENSER_ENABLED || !kitGate.attached()) {
    return;
  }

  const int kitsByClass[] = {2, 1, 0};
  int count = min(kitsByClass[victimClass], kitsRemaining);
  for (int i = 0; i < count; i++) {
    kitGate.write(KIT_RELEASE_ANGLE);
    delay(KIT_SERVO_SETTLE_MS);
    updateMPU();
    kitGate.write(KIT_CLOSED_ANGLE);
    delay(KIT_SERVO_SETTLE_MS);
    updateMPU();
    kitsRemaining--;
  }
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
    delay(VICTIM_HALF_BLINK_MS);
    setVictimPixel(false);
    unsigned long offStarted = millis();
    updateMPU();
    unsigned long elapsed = millis() - offStarted;
    if (elapsed < VICTIM_HALF_BLINK_MS) {
      delay(VICTIM_HALF_BLINK_MS - elapsed);
    }
  }
  dispenseVictimKits(victimClass);
  startStraightHeading();
  setStatusColor(0, 255, 0);
}

bool checkVictim(float leftDistance) {
  if (!victimVisionReady || millis() - lastVisionPoll < VISION_POLL_MS) {
    return false;
  }

  // While latched, keep polling even after leaving the wall so empty
  // frames can clear the latch. A timeout alone never clears it.
  if (!victimSignalLatched &&
      (leftDistance == NO_ECHO || leftDistance > VICTIM_MAX_WALL_CM)) {
    return false;
  }

  // The SSCMA call can block until its timeout. Leave PWM off while it runs.
  stopMotors();
  delay(CHASSIS_SETTLE_MS);
  int victimClass = readVictimClass();
  lastVisionPoll = millis();

  if (victimSignalLatched) {
    clearVictimFrames = victimClass == -1 ? clearVictimFrames + 1 : 0;
    if (clearVictimFrames >= VICTIM_CLEAR_FRAMES) {
      victimSignalLatched = false;
      clearVictimFrames = 0;
    }
    return false;
  }

  if (victimClass < 0 || readVictimClass() != victimClass) {
    lastVisionPoll = millis();
    return false;
  }

  // Keep the two ultrasonic bursts separated, even after a fast inference.
  delay(SONAR_RETRY_DELAY_MS);
  float confirmedDistance = readLeft();
  if (confirmedDistance == NO_ECHO || confirmedDistance > VICTIM_MAX_WALL_CM) {
    lastVisionPoll = millis();
    return false;
  }

  victimSignalLatched = true;
  signalVictim(victimClass);
  lastVisionPoll = millis();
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

bool gyroTurn(float cutoffDegrees, bool leftTurn) {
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

  while (millis() - startTime < 4000) {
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
  while (millis() - settleStart < 150UL) {
    updateMPU();
    delay(5);
  }

  lastTurnTime = millis();
  postTurnFrontCheck = true;
  startStraightHeading();
  Serial.print("SETTLED TURN DEGREES: ");
  Serial.println(direction * (mpu.getAngleZ() - startAngle));
  setStatusColor(0, 255, 0);

  if (!completed) {
    Serial.println("TURN TIMEOUT");
  }

  return completed;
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

TileType readTile() {
  uint16_t r, g, b, c;

  tcs.getRawData(&r, &g, &b, &c);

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
// STOP 5 SEC WITH SOLID BLUE STATUS PIXELS
// FORWARD 1.5 SEC
// ==========================================

void handleBlueTile() {
  stopMotors();

  Serial.println("BLUE TILE DETECTED");
  Serial.println("WAITING 5 SECONDS");

  setStatusColor(0, 0, 255);
  unsigned long startTime = millis();

  while (millis() - startTime < 5000UL) {
    updateMPU();
    delay(5);
  }

  setStatusColor(0, 255, 0);

  startStraightHeading();

  Serial.println("FORWARD 1500 MS");

  unsigned long moveStart = millis();

  while (millis() - moveStart < 1500) {
    updateMPU();

    float front = readFront();

    if (front == NO_ECHO) {
      return;
    }
    if (front < frontStop) {
      stopMotors();
      Serial.println("BLUE EXIT FRONT BLOCKED");
      break;
    }

    forwardMPU(maneuverSpeed);
    delay(5);
  }

  stopMotors();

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
bool blackTurnWaiting = false;
int blackTurnsCompleted = 0;
float blackTurnGoal = 0;

float blackTurnRemaining() {
  updateMPU();
  return -LEFT_GYRO_SIGN * (blackTurnGoal - mpu.getAngleZ());
}

void finishBlackUTurn() {
  while (blackTurnsCompleted < 2) {
    delay(200);
    updateMPU();
    blackTurnGoal = mpu.getAngleZ() - LEFT_GYRO_SIGN * BLACK_TILE_TURN_ANGLE;
    if (!turnRight()) {
      float remaining = blackTurnRemaining();
      // Resume the uncompleted portion of this turn once, not a new full turn.
      if (remaining > 2.0f && !gyroTurn(remaining, false)) {
        blackTurnWaiting = true;
        showNavigationRecovery();
        Serial.println("BLACK TILE: TURN INCOMPLETE; WAITING FOR SAFE HEADING");
        return;
      }
    }
    blackTurnsCompleted++;
  }

  stopMotors();
  startStraightHeading();
  blackForwardClearEnabled = true;
  blackForwardStart = 0;
  if (!frontSonarWaiting) {
    clearNavigationRecovery();
  }
  Serial.println("BLACK U TURN COMPLETE; RESUMING NAVIGATION");
}

bool serviceBlackRecovery() {
  if (blackRetreatWaiting) {
    blackWhiteCount = readTile() == WHITE_TILE ? blackWhiteCount + 1 : 0;
    if (blackWhiteCount >= BLACK_CLEAR_CONFIRM) {
      blackRetreatWaiting = false;
      blackWhiteCount = 0;
      finishBlackUTurn();
    }
    return true;
  }

  if (blackTurnWaiting) {
    if (blackTurnRemaining() <= 2.0f) {
      blackTurnWaiting = false;
      blackTurnsCompleted++;
      finishBlackUTurn();
    } else {
      delay(25);
    }
    return true;
  }

  return false;
}

void handleBlackTile() {
  stopMotors();

  Serial.println("BLACK TILE DETECTED");

  blackLock = true;
  blackTurnsCompleted = 0;
  blackForwardClearEnabled = false;
  blackForwardStart = 0;
  blackWhiteCount = 0;

  delay(150);

  Serial.println("REVERSING OFF BLACK TILE");

  unsigned long reverseStart = millis();
  int reverseClearCount = 0;
  bool retreatConfirmed = false;

  while (
    millis() - reverseStart < BLACK_REVERSE_MAX + BLACK_EXTRA_REVERSE_MS
  ) {
    updateMPU();

    backward();

    TileType tile = readTile();

    if (tile == WHITE_TILE) {
      reverseClearCount++;
    }
    else {
      reverseClearCount = 0;
    }

    if (
      millis() - reverseStart >= BLACK_REVERSE_MIN &&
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

  // BLACK LOCK MANAGEMENT
  if (blackLock) {
    if (
      blackForwardClearEnabled &&
      blackForwardStart != 0 &&
      millis() - blackForwardStart >=
        BLACK_REARM_FORWARD_MS &&
      tile == WHITE_TILE
    ) {
      blackWhiteCount++;

      if (
        blackWhiteCount >= BLACK_CLEAR_CONFIRM
      ) {
        blackLock = false;
        blackForwardClearEnabled = false;
        blackForwardStart = 0;
        blackWhiteCount = 0;

        Serial.println("BLACK TILE CLEARED");
        Serial.println("BLACK DETECTION REARMED");
      }
    }
    else {
      blackWhiteCount = 0;
    }
  }

  // BLUE TILE
  if (tile == BLUE_TILE) {
    blueCount++;
    blackCount = 0;

    if (
      blueCount >= COLOR_CONFIRM_COUNT &&
      !blueHandled
    ) {
      blueHandled = true;
      handleBlueTile();
      return true;
    }
  }

  // BLACK TILE
  else if (tile == BLACK_TILE) {
    blackCount++;
    blueCount = 0;
    blueHandled = false;

    if (
      blackCount >= COLOR_CONFIRM_COUNT &&
      !blackLock
    ) {
      handleBlackTile();
      return true;
    }
  }

  // WHITE TILE
  else {
    blueCount = 0;
    blackCount = 0;
    blueHandled = false;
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

// ==========================================
// TRACK FORWARD MOTION FOR BLACK REARM
// ==========================================

void recordForwardMotion() {
  if (
    blackLock &&
    blackForwardClearEnabled &&
    blackForwardStart == 0
  ) {
    blackForwardStart = millis();
  }
}

// ==========================================
// TIMED FORWARD MOVEMENT
// ==========================================

bool moveForward(unsigned long duration) {
  unsigned long startTime = millis();

  while (millis() - startTime < duration) {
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
    recordForwardMotion();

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
    recordForwardMotion();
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

    tcs.getRawData(&r, &g, &b, &c);

    if (c == 0 || 100.0f * b / c > 100.0f) {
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

    if (command == 'w') {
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

      Serial.println(
        "Place robot on the WHITE starting tile. Starting in 3 seconds..."
      );

      unsigned long countdownStart = millis();

      while (
        millis() - countdownStart < 3000UL
      ) {
        updateMPU();
        delay(5);
      }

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

  blackLock = false;
  blackWhiteCount = 0;
  blackForwardClearEnabled = false;
  blackForwardStart = 0;

  startStraightHeading();
  stopMotors();

  setStatusColor(0, 255, 0);
  Serial.println(
    "CALIBRATION COMPLETE - STARTING MAZE NAVIGATION"
  );
}

// ==========================================
// MPU STARTUP DIAGNOSTICS
// Uses the Earle F. Philhower Arduino-Pico core.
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
  Wire1.end();
  Wire1.setSDA(MPU_SDA);
  Wire1.setSCL(MPU_SCL);
  Wire1.begin();
  Wire1.setClock(100000);
  delay(500);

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

// ==========================================
// SETUP
// ==========================================

void setup() {
  // MOTOR SETUP
  pinMode(L1, OUTPUT);
  pinMode(L2, OUTPUT);
  pinMode(R1, OUTPUT);
  pinMode(R2, OUTPUT);

  stopMotors();

  statusStrip.begin();
  statusStrip.setBrightness(STRIP_BRIGHTNESS);
  setStatusColor(0, 255, 0);

  // USB SERIAL
  Serial.begin(115200);

  unsigned long serialWaitStart = millis();

  while (
    !Serial &&
    millis() - serialWaitStart < 8000UL
  ) {
    delay(10);
  }

  delay(200);

  Serial.println(
    "PICO MAZE - STARTUP"
  );

  // EEPROM
  EEPROM.begin(EEPROM_BYTES);
  bool needsColorCalibration = !loadColorCalibration();

  // ULTRASONIC
  pinMode(FRONT_TRIG, OUTPUT);
  pinMode(FRONT_ECHO, INPUT);

  pinMode(LEFT_TRIG, OUTPUT);
  pinMode(LEFT_ECHO, INPUT);

  digitalWrite(FRONT_TRIG, LOW);
  digitalWrite(LEFT_TRIG, LOW);

  // Color sensor and camera keep their existing Wire bus on GP8 / GP9.
  Wire.setSDA(I2C_SDA);
  Wire.setSCL(I2C_SCL);
  Wire.begin();
  Wire.setClock(100000);

  // MPU6050 uses a separate controller: Wire1 on GP6 / GP7.
  Serial.println("STARTING MPU6050: SDA GP6 / SCL GP7 (Wire1)");

  while (!beginMazeMPU()) {
    stopMotors();
    setStatusColor(255, 0, 0);
    Serial.println("MPU NOT READY - retrying in 2 seconds.");
    Serial.println("Check MPU power/GND/SDA GP6/SCL GP7. Motors remain stopped.");
    delay(2000);
  }

  setStatusColor(160, 0, 255);
  Serial.println("KEEP ROBOT STILL");

  delay(1000);

  mpu.calcOffsets();

  Serial.println("MPU READY");

  // TCS34725
  if (!tcs.begin(TCS34725_ADDRESS, &Wire)) {
    stopMotors();

    while (true) {
      Serial.println(
        "COLOR SENSOR FAILED - CHECK TCS34725 WIRING ON GP8/GP9 AND RESET."
      );
      delay(1000);
    }
  }

  Serial.println("COLOR SENSOR READY");
  beginVictimVision();

  if (!needsColorCalibration) {
    setStatusColor(160, 0, 255);
    Serial.println("Using saved tile thresholds. Starting in 3 seconds; send c to recalibrate.");
    unsigned long countdownStart = millis();
    while (millis() - countdownStart < 3000UL) {
      updateMPU();
      if (Serial.available()) {
        int command = Serial.read();
        if (command == 'c' || command == 'C') {
          needsColorCalibration = true;
          break;
        }
      }
      delay(5);
    }
  }

  if (needsColorCalibration) {
    runColorCalibration();
  } else {
    startStraightHeading();
    setStatusColor(0, 255, 0);
    Serial.println("STARTING MAZE NAVIGATION WITH SAVED TILE THRESHOLDS");
  }

  Serial.println(
    "Send c while running to stop and recalibrate."
  );
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {
  if (serviceBlackRecovery()) {
    return;
  }

  if (Serial.available()) {
    char command = (char)Serial.read();

    if (command == 'c' || command == 'C') {
      runColorCalibration();
      return;
    }
  }

  updateMPU();

  // COLOR HAS PRIORITY
  if (checkColor()) {
    stopMotors();
    return;
  }

  float front = readFront();
  if (front == NO_ECHO) {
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

  if (checkVictim(leftDist)) {
    return;
  }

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
    recordForwardMotion();
  }
  else {
    forwardMPU(driveSpeed);
    recordForwardMotion();
  }

  delay(25);
}