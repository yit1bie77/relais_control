// --- Status is now reported on demand ---

void printStatusLine() {
  int statusOfPin7 = digitalRead(7);
  int statusOfPin8 = digitalRead(8);

  Serial.print("Pin 7 is ");
  Serial.print(statusOfPin7 == HIGH ? "HIGH" : "LOW");
  Serial.print(" | Pin 8 is ");
  Serial.println(statusOfPin8 == HIGH ? "HIGH" : "LOW");
}

void setup() {
  Serial.begin(115200);

  pinMode(7, OUTPUT);
  pinMode(8, OUTPUT);

  Serial.println("--- Arduino Multi-Pin Controller & Monitor ---");
  Serial.println("Single command: pin,state (e.g., 7,1)");
  Serial.println("Multi command:  pin1,state1,pin2,state2 (e.g., 7,1,8,0)");
  Serial.println("Ready.");
}

void loop() {
  if (Serial.available() > 0) {
    if (Serial.peek() == '?') {
      Serial.read();
      while (Serial.available() > 0 && Serial.peek() != '\n') {
        Serial.read();
      }
      if (Serial.available() > 0 && Serial.peek() == '\n') {
        Serial.read();
      }
      printStatusLine();
    } else {
      bool commandExecuted = false;

      int pin1 = Serial.parseInt();
      if (Serial.read() == ',') {
        int state1 = Serial.parseInt();

        if (pin1 == 7 || pin1 == 8) {
          digitalWrite(pin1, state1);
          commandExecuted = true;
        } else {
          Serial.println("Error: Invalid first pin number.");
        }
      }

      if (Serial.peek() == ',') {
        Serial.read(); // Consume the comma
        
        int pin2 = Serial.parseInt();
        if (Serial.read() == ',') {
          int state2 = Serial.parseInt();

          if (pin2 == 7 || pin2 == 8) {
            digitalWrite(pin2, state2);
            commandExecuted = true;
          } else {
            Serial.println("Error: Invalid second pin number.");
          }
        }
      }
      
      while (Serial.available() > 0) { Serial.read(); }

      if (commandExecuted) {
        printStatusLine();
      }
    }
  }
}
