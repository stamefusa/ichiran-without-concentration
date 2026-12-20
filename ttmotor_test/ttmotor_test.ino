#include "pwm.h"

const int CALL_PIN = 7;
const int ENABLE_PIN = 8;
const int PHASE_PIN = 9;

PwmOut motor(ENABLE_PIN);

void setup() {
  Serial.begin(115200);

  pinMode(CALL_PIN, OUTPUT);
  pinMode(PHASE_PIN, OUTPUT);

  digitalWrite(CALL_PIN, LOW);
  digitalWrite(PHASE_PIN, HIGH);

  // 25kHz、初期状態は停止
  if (!motor.begin(25000.0f, 0.0f)) {
    pinMode(ENABLE_PIN, OUTPUT);
    digitalWrite(ENABLE_PIN, LOW);
    while (true) {
      Serial.println("PWM initialization failed");
      delay(1000);
    }
  }

  Serial.println("Ready");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    if (cmd == "a") {
      digitalWrite(CALL_PIN, HIGH);
      delay(200);
      digitalWrite(CALL_PIN, LOW);
    }
    else if (cmd.length() > 0 && isDigit(cmd[0])) {
      int speed = constrain(cmd.toInt(), 0, 255);

      rotateMotor(speed);

      Serial.println(speed);
    }
  }
}

void rotateMotor(int speed) {
  float duty = speed * 100.0f / 255.0f;
  motor.pulse_perc(duty);
}