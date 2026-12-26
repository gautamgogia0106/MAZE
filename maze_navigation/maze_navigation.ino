#include <EEPROM.h>
#include <Arduino.h>
#include <Wire.h>
#include <MPU6050_light.h>
#include <Adafruit_NeoPixel.h>

// Left-wall navigation using front and left sonar and MPU6050 heading.
// PWM polarity matches the motor leads on the tested robot.
#define L1 0
#define L2 1
#define R1 2
#define R2 3
#define MPU_SDA 6
#define MPU_SCL 7
#define FRONT_TRIG 16
#define FRONT_ECHO 17
#define LEFT_TRIG 20
#define LEFT_ECHO 21
int baseSpeed = 125;
const int maneuverSpeed = 100;
const int maxDrivePWM = 170;
int turnSpeed = 120;
float targetWall = 10.0;
const float frontStop = 8.0f;
const float frontSlowZone = 20.0f;
float leftOpening = 30.0;
float wallFoundDistance = 25.0;
float wallKp = 4.0;
float wallKd = 1.5;
float previousWallError = 0;
float headingKp = 2.0;
float headingKd = 0.5;
float wallHeadingKp = 0.5;
float targetHeading = 0;
float previousHeadingError = 0;
const int LEFT_GYRO_SIGN = 1;
// Gyro angle at motor cutoff. Set each side using its settled angle on the course.
const float LEFT_TURN_CUTOFF_DEG = 82.0f;
const float RIGHT_TURN_CUTOFF_DEG = 84.0f;
// Travel time at maneuverSpeed from the confirmed opening to the pivot point.
const unsigned long LEFT_OPENING_ALIGN_MS = 750UL;
const unsigned long searchTimeout = 5000;
const unsigned long turnCooldown = 500;
unsigned long lastTurnTime = 0;
bool postTurnFrontCheck = false;
unsigned long ignoreLeftUntil = 0;

MPU6050 mpu(Wire1);

constexpr int EEPROM_BYTES = 256;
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
    while (!measureGyro(data.bias)) {
      setStatusColor(255, 255, 0);
      Serial.println("GYRO RETRY - KEEP STILL AND CHECK MPU");
      delay(400);
      setStatusColor(160, 0, 255);
    }
    data.version = 0x47595201u;
    data.address = mpu.getAddress();
    data.check = data.checksum();
    EEPROM.put(GYRO_SLOT, data);
    Serial.println(EEPROM.commit() ? "GYRO SAVED" : "GYRO SAVE FAILED - USING RAM ONLY");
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

bool pollCalibration() {
  if (gyroPending) return true;
  while (Serial.available()) {
    int key = Serial.read();
    if (key == 'g' || key == 'G') {
      gyroPending = true;
      stopMotors();
      return true;
    }
  }
  return false;
}

void setMotors(int leftSpeed, int rightSpeed) {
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

constexpr float NO_ECHO = -1.0f;
constexpr unsigned long SONAR_RETRY_DELAY_MS = 35;


constexpr int STRIP_DATA_PIN = 15;
constexpr int STRIP_PIXEL_COUNT = 8;
constexpr uint8_t STRIP_BRIGHTNESS = 48;
static_assert(STRIP_PIXEL_COUNT >= 2, "Use at least two pixels for separate indicators");
Adafruit_NeoPixel statusStrip(STRIP_PIXEL_COUNT, STRIP_DATA_PIN, NEO_GRB + NEO_KHZ800);

void setStatusColor(uint8_t red, uint8_t green, uint8_t blue) {
  // Keep pixel 0 reserved so the strip matches final_maze.
  statusStrip.clear();
  statusStrip.fill(statusStrip.Color(red, green, blue), 1);
  statusStrip.show();
}

void showNavigationRecovery() {
  setStatusColor(255, 96, 0);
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

void updateMPU() {
  mpu.update();
}

void startStraightHeading() {
  updateMPU();

  targetHeading = mpu.getAngleZ();

  previousHeadingError = 0;
  previousWallError = 0;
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
    if (pollCalibration()) return false;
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

bool moveForward(unsigned long duration) {
  unsigned long startTime = millis();

  while (millis() - startTime < duration) {
    if (pollCalibration()) return false;
    updateMPU();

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

void findLeftWall() {
  Serial.println("SEARCHING FOR LEFT WALL");

  startStraightHeading();

  unsigned long startTime = millis();
  int wallConfirmations = 0;

  while (millis() - startTime < searchTimeout) {
    if (pollCalibration()) return;
    updateMPU();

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
  EEPROM.begin(EEPROM_BYTES);

  Serial.println("PICO MAZE - NAVIGATION ONLY");

  // ULTRASONIC
  pinMode(FRONT_TRIG, OUTPUT);
  pinMode(FRONT_ECHO, INPUT);

  pinMode(LEFT_TRIG, OUTPUT);
  pinMode(LEFT_ECHO, INPUT);

  digitalWrite(FRONT_TRIG, LOW);
  digitalWrite(LEFT_TRIG, LOW);

  // I2C
  Serial.println("STARTING MPU6050: SDA GP6 / SCL GP7 (Wire1)");

  Wire1.setSDA(MPU_SDA);
  Wire1.setSCL(MPU_SCL);
  Wire1.begin();
  Wire1.setClock(100000);

  while (mpu.begin() != 0) {
    stopMotors();
    Serial.println("MPU NOT READY - checking GP6/GP7 again.");
    delay(100);
  }
  prepareGyro(false);

  startStraightHeading();
  setStatusColor(0, 255, 0);
}

void loop() {
  if (pollCalibration()) {
    recalibrateGyro();
    return;
  }
  updateMPU();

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
