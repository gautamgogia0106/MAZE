#include <Arduino.h>

// Stage 1 uses only the final driver pins. Leave sensors connected.
// LEFT MOTOR
// PWM polarity matches the motor leads on the tested robot.
#define L1 0
#define L2 1

// RIGHT MOTOR
#define R1 2
#define R2 3

int motorSpeed = 125;
int turnSpeed = 120;

void forward();
void backward();
void left();
void right();
void stopMotors();

void setup() {
  pinMode(L1, OUTPUT);
  pinMode(L2, OUTPUT);
  pinMode(R1, OUTPUT);
  pinMode(R2, OUTPUT);

  stopMotors();

  Serial.begin(115200);
  delay(2000);
}

void loop() {
  Serial.println("FORWARD");
  forward();
  delay(2000);
  stopMotors();
  delay(1000);

  Serial.println("BACKWARD");
  backward();
  delay(2000);
  stopMotors();
  delay(1000);

  Serial.println("LEFT");
  left();
  delay(2000);
  stopMotors();
  delay(1000);

  Serial.println("RIGHT");
  right();
  delay(2000);
  stopMotors();
  delay(1000);
}

void forward() {
  analogWrite(L2, 0);
  analogWrite(L1, motorSpeed);
  analogWrite(R2, 0);
  analogWrite(R1, motorSpeed);
}

void backward() {
  analogWrite(L1, 0);
  analogWrite(L2, motorSpeed);
  analogWrite(R1, 0);
  analogWrite(R2, motorSpeed);
}

void left() {
  // Left motor backward, right motor forward.
   analogWrite(L2, 0);
  analogWrite(L1, turnSpeed);
  analogWrite(R1, 0);
  analogWrite(R2, turnSpeed);
}

void right() {
  // Left motor forward, right motor backward.

   analogWrite(L1, 0);
  analogWrite(L2, turnSpeed);
  analogWrite(R2, 0);
  analogWrite(R1, turnSpeed);
}

void stopMotors() {
  analogWrite(L2, 0);
  analogWrite(L1, 0);
  analogWrite(R2, 0);
  analogWrite(R1, 0);
}