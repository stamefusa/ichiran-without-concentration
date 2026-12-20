const int CALL_PIN = 7;

void setup() {
  Serial.begin(115200);

  pinMode(CALL_PIN, OUTPUT);
  digitalWrite(CALL_PIN, LOW);

  Serial.println("Ready");
}

void loop() {
  if (Serial.available() > 0) {
    char command = Serial.read();

    if (command == 'a') {
      ringCharumera();
    }
  }
}

void ringCharumera() {
  Serial.println("Charumera!");

  digitalWrite(CALL_PIN, HIGH);
  delay(200);
  digitalWrite(CALL_PIN, LOW);
}