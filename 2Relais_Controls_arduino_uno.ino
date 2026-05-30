const byte RELAY_PINS[] = {7, 8};
const size_t RELAY_PIN_COUNT = sizeof(RELAY_PINS) / sizeof(RELAY_PINS[0]);
const unsigned long SERIAL_BAUD_RATE = 115200;
const int RELAY_ON = HIGH;
const int RELAY_OFF = LOW;

char serialBuffer[32];
size_t serialBufferLength = 0;

bool isAllowedRelayPin(int pin) {
  for (size_t index = 0; index < RELAY_PIN_COUNT; ++index) {
    if (RELAY_PINS[index] == pin) {
      return true;
    }
  }

  return false;
}

void setAllRelaysOff() {
  for (size_t index = 0; index < RELAY_PIN_COUNT; ++index) {
    digitalWrite(RELAY_PINS[index], RELAY_OFF);
  }
}

void handleCommand(const char *command) {
  int pin = -1;
  int requestedState = -1;

  if (sscanf(command, "%d %d", &pin, &requestedState) != 2) {
    Serial.println("ERR invalid format. Use: <pin> <0|1>");
    return;
  }

  if (!isAllowedRelayPin(pin)) {
    Serial.println("ERR unsupported pin");
    return;
  }

  if (requestedState != 0 && requestedState != 1) {
    Serial.println("ERR invalid state");
    return;
  }

  digitalWrite(pin, requestedState == 1 ? RELAY_ON : RELAY_OFF);
  Serial.print("OK ");
  Serial.print(pin);
  Serial.print(' ');
  Serial.println(requestedState);
}

void setup() {
  Serial.begin(SERIAL_BAUD_RATE);

  for (size_t index = 0; index < RELAY_PIN_COUNT; ++index) {
    pinMode(RELAY_PINS[index], OUTPUT);
  }

  setAllRelaysOff();
  Serial.println("READY");
}

void loop() {
  while (Serial.available() > 0) {
    char incomingByte = static_cast<char>(Serial.read());

    if (incomingByte == '\r') {
      continue;
    }

    if (incomingByte == '\n') {
      serialBuffer[serialBufferLength] = '\0';
      if (serialBufferLength > 0) {
        handleCommand(serialBuffer);
      }
      serialBufferLength = 0;
      continue;
    }

    if (serialBufferLength < sizeof(serialBuffer) - 1) {
      serialBuffer[serialBufferLength++] = incomingByte;
    } else {
      serialBufferLength = 0;
      Serial.println("ERR command too long");
    }
  }
}