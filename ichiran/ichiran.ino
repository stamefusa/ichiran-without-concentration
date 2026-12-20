#include "pwm.h"
#include <Servo.h>

const int CALL_PIN = 7;
const int ENABLE_PIN = 8;
const int PHASE_PIN = 9;
const int NOREN_PIN = 6;
const int NOREN_CLOSED = 120;
const int NOREN_OPEN = 20;

const int START_SPEED = 120;
const int NORMAL_SPEED = 100;

const unsigned long START_DURATION = 200;
const long RANDOM_WAIT_MIN_MS = 5000L;
const long RANDOM_WAIT_MAX_MS = 20000L;

PwmOut motor(ENABLE_PIN);
Servo noren;
enum class NorenMode { Manual, Test, Random };
NorenMode norenMode = NorenMode::Manual;
bool norenOpen = false;
unsigned long norenChangedAt = 0;
unsigned long norenDuration = 0;

bool motorRandom = false;
bool charumeraRandom = false;
bool motorRunning = false;
bool boosting = false;
bool ringing = false;

unsigned long motorStartTime = 0;
unsigned long motorStopTime = 0;
unsigned long ringStartTime = 0;
unsigned long ringWaitStart = 0;
unsigned long ringWaitDuration = 0;

unsigned long rotateDuration = 0;
unsigned long waitDuration = 0;

void setup() {
  Serial.begin(115200);

  pinMode(CALL_PIN, OUTPUT);
  pinMode(PHASE_PIN, OUTPUT);

  digitalWrite(CALL_PIN, LOW);
  digitalWrite(PHASE_PIN, HIGH);

  if (!motor.begin(25000.0f, 0.0f)) {
    pinMode(ENABLE_PIN, OUTPUT);
    digitalWrite(ENABLE_PIN, LOW);

    while (true) {
      Serial.println("PWM initialization failed");
      delay(1000);
    }
  }

  randomSeed(analogRead(A0));

  Serial.println("Ready");
}

void loop() {
  handleSerial();
  updateMotor();
  updateCharumera();
  updateNoren();
}

void handleSerial() {
  while (Serial.available()) {
    char cmd = Serial.read();

    switch (cmd) {
      case 'o':
      case 'c':
        norenMode = NorenMode::Manual;
        setNoren(cmd == 'o');
        break;

      case 't':
      case 'n':
        norenMode = cmd == 't' ? NorenMode::Test : NorenMode::Random;
        setNoren(false);
        break;

      case 'a':
        ringCharumera();
        break;

      case 'b':
        motorRandom = false;
        startMotor();
        break;

      case 'r':
        motorRandom = true;
        stopMotor();
        charumeraRandom = true;
        scheduleCharumera();
        norenMode = NorenMode::Random;
        setNoren(false);
        Serial.println("Random mode ON");
        break;

      case 's':
        motorRandom = false;
        charumeraRandom = false;
        stopMotor();
        norenMode = NorenMode::Manual;
        if (noren.attached()) setNoren(false);
        Serial.println("Random mode OFF");
        break;
    }
  }
}

void setNoren(bool open) {
  // 初回の操作までサーボに信号を送らない。
  if (!noren.attached() && !noren.attach(NOREN_PIN)) {
    norenMode = NorenMode::Manual;
    Serial.println("Servo initialization failed");
    return;
  }

  norenOpen = open;
  int angle = open ? NOREN_OPEN : NOREN_CLOSED;
  noren.write(angle);
  norenChangedAt = millis();
  if (norenMode == NorenMode::Random) {
    norenDuration = open ? random(2000L, 5001L) : random(RANDOM_WAIT_MIN_MS, RANDOM_WAIT_MAX_MS + 1);
  } else if (norenMode == NorenMode::Test) {
    norenDuration = 2000;
  }
  Serial.print("Noren: ");
  Serial.println(angle);
}

void updateNoren() {
  if (norenMode == NorenMode::Manual || millis() - norenChangedAt < norenDuration) return;
  if (norenMode == NorenMode::Test && norenOpen) {
    norenMode = NorenMode::Manual;
  }
  setNoren(!norenOpen);
}

void setMotorSpeed(int speed) {
  motor.pulse_perc(speed * 100.0f / 255.0f);
}

void startMotor() {
  motorRunning = true;
  boosting = true;
  motorStartTime = millis();

  rotateDuration = random(2000L, 5001L);

  setMotorSpeed(START_SPEED);

  Serial.println("Motor start");
}

void stopMotor() {
  motorRunning = false;
  boosting = false;
  motorStopTime = millis();

  waitDuration = random(RANDOM_WAIT_MIN_MS, RANDOM_WAIT_MAX_MS + 1);

  setMotorSpeed(0);

  Serial.println("Motor stop");
}

void updateMotor() {
  unsigned long now = millis();

  // 始動後200msで定常速度に変更
  if (boosting && now - motorStartTime >= START_DURATION) {
    setMotorSpeed(NORMAL_SPEED);
    boosting = false;
  }

  if (!motorRandom) return;

  if (motorRunning) {
    if (now - motorStartTime >= rotateDuration) {
      stopMotor();
    }
  } else {
    if (now - motorStopTime >= waitDuration) {
      startMotor();
    }
  }
}

void scheduleCharumera() {
  ringWaitStart = millis();
  ringWaitDuration = random(RANDOM_WAIT_MIN_MS, RANDOM_WAIT_MAX_MS + 1);
}

void ringCharumera() {
  digitalWrite(CALL_PIN, HIGH);
  ringStartTime = millis();
  ringing = true;
  // 手動で鳴らした直後にも自動再生が重ならないようにする。
  if (charumeraRandom) scheduleCharumera();

  Serial.println("Charumera!");
}

void updateCharumera() {
  if (ringing && millis() - ringStartTime >= 200) {
    digitalWrite(CALL_PIN, LOW);
    ringing = false;
  }
  if (charumeraRandom && !ringing && millis() - ringWaitStart >= ringWaitDuration) {
    ringCharumera();
  }
}
