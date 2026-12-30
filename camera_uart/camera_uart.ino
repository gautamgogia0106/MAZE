#include <Arduino.h>
#include <Wire.h>
#include <Seeed_Arduino_SSCMA.h>

SSCMA AI;
bool ready = false;
unsigned long attempts = 0, successes = 0;

void setup() {
  Serial.begin(115200);
  // GP4/GP5 are UART1 on the Pico. Disconnect the Grove I2C lines first.
  Serial2.setTX(4);
  Serial2.setRX(5);
  Serial2.setFIFOSize(2048);
  delay(2000);  // Allow the Grove to boot before the single handshake.
  ready = AI.begin(&Serial2, -1, 921600);
}

void loop() {
  // Repeat the cached device details so a late serial connection sees them.
  if (!ready) {
    Serial.println("UART INIT FAILED on GP4/GP5. Check wiring and restart Pico.");
    delay(2000);
    return;
  }
  if (attempts % 10 == 0) {
    Serial.print("UART 921600 Camera: ");
    Serial.print(AI.name());
    Serial.print(" | ID: ");
    Serial.println(AI.ID());
  }

  AI.classes().clear();
  unsigned long start = millis();
  int status = AI.invoke(1, false, false);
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
