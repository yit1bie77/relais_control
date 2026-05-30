#include <Time.h>
int state = HIGH;
int state_old = LOW;
int msg_serial = 0;
int pin = 7;
int pin_old = 0;
int i = 0;
int time_ms = millis();
int time_ms_old = time_ms;
//time_t t = now();

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.print('0');
  Serial.println(time_ms);
  pinMode(13,OUTPUT);
  pinMode(15,OUTPUT);
}

void loop() {
  // put your main code here, to run repeatedly:
  msg_serial = Serial.read()-'0';
//  if (msg_serial >= 0) {
//    //Serial.println("\n");
//    Serial.println(msg_serial);
//  }
  if (msg_serial >= 0) {
    if(msg_serial==7){
      pin=13;
    }
    else if (msg_serial==8){
      pin=15;
    }
    else{
      pin = msg_serial;
    }
    Serial.print("pin: ");
    Serial.println(msg_serial);
    delay(50);
    msg_serial = read_relevant_serial();
    //msg_serial=1;
    
    if (msg_serial == 1) {
      state = HIGH;
    }
    else if (msg_serial == 0) {
      state = LOW;
    }
    Serial.print("state: ");
    Serial.println(state);
  }

  if (state != state_old || pin != pin_old) {
    digitalWrite(pin, state);
    state_old = state;
    pin_old = pin;
  }
  delay(1000);
}

int read_relevant_serial() {
  time_ms = millis();
  time_ms_old = time_ms;
  while (abs(time_ms - time_ms_old) < 10000) {
    msg_serial = Serial.read() - '0';
    if (msg_serial >= 0) {
      return msg_serial;
    }
    delay(50);
    time_ms=millis();
  }
  Serial.println("follow up msg missing returning to main loop");
  return 1337;
}