#include <Arduino.h>
#include <Wire.h>
#include <Seeed_Arduino_SSCMA.h>

SSCMA AI;
bool ready = false;
unsigned long attempts = 0, successes = 0;

void setup() {
  Serial.begin(115200);
  Wire.setSDA(8);
  Wire.setSCL(9);
  // Run once, using the library's default 400 kHz I2C configuration.
  ready = AI.begin(&Wire);
}

void loop() {
  // Repeat the cached device details so a late serial connection sees them.
  if (!ready) {
    Serial.println("CAMERA INIT FAILED on GP8/GP9. Check wiring and restart Pico.");
    delay(2000);
    return;
  }
  if (attempts % 10 == 0) {
    Serial.print("I2C results only 1,0,1 | Camera: ");
    Serial.print(AI.name());
    Serial.print(" | ID: ");
    Serial.println(AI.ID());
  }

  AI.classes().clear();
  unsigned long start = millis();
  // Seeed Arduino SSCMA 1.0.3 serializes (times, !filter, filter).
  // true sends AT+INVOKE=1,0,1: report unchanged results and omit images.
  int status = AI.invoke(1, true, false);
  unsigned long elapsed = millis() - start;
  ++attempts;
  if (status == 0) ++successes;
  Serial.printf("INVOKE %lu ms | status %d | successful calls %lu/%lu\n",
                elapsed, status, successes, attempts);
  if (status == 0) {
    if (AI.classes().empty()) Serial.println("NO CLASSES RETURNED");
    for (const auto &result : AI.classes()) {
      Serial.print("TARGET ");
      Serial.print((int)result.target);
      Serial.print(" SCORE ");
      Serial.println((int)result.score);
    }
  }
  delay(200);
}
