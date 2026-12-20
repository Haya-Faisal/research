#include <Servo.h>

// ---- Pins (L298N) ----
const int ENA = 5;    // left motor speed (PWM)
const int IN1 = 7;
const int IN2 = 8;
const int ENB = 6;    // right motor speed (PWM)
const int IN3 = 12;
const int IN4 = 13;
const int SERVO_PIN = 11;

// Change to -1 if a motor spins the wrong way
const int LEFT_DIR  = 1;
const int RIGHT_DIR = 1;

const unsigned long TIMEOUT_MS = 500;   // stop if no command for this long

Servo tiltServo;
char buf[32];
byte len = 0;
unsigned long lastCmd = 0;

void setMotor(int en, int inA, int inB, int speed) {
  speed = constrain(speed, -100, 100);
  int pwm = map(abs(speed), 0, 100, 0, 255);
  if (speed > 0)      { digitalWrite(inA, HIGH); digitalWrite(inB, LOW); }
  else if (speed < 0) { digitalWrite(inA, LOW);  digitalWrite(inB, HIGH); }
  else                { digitalWrite(inA, LOW);  digitalWrite(inB, LOW); }
  analogWrite(en, pwm);
}

void stopMotors() {
  setMotor(ENA, IN1, IN2, 0);
  setMotor(ENB, IN3, IN4, 0);
  digitalWrite(LED_BUILTIN, LOW);
}

void handleLine(char *line) {
  int l, r, t;
  if (sscanf(line, "%d,%d,%d", &l, &r, &t) == 3) {
    setMotor(ENA, IN1, IN2, l * LEFT_DIR);
    setMotor(ENB, IN3, IN4, r * RIGHT_DIR);
    tiltServo.write(constrain(t, 30, 150));
    digitalWrite(LED_BUILTIN, (l != 0 || r != 0) ? HIGH : LOW);
    lastCmd = millis();
  }
}

void setup() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  tiltServo.attach(SERVO_PIN);
  tiltServo.write(90);
  stopMotors();
  Serial.begin(9600);
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      buf[len] = '\0';
      handleLine(buf);
      len = 0;
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = c;
    } else {
      len = 0;                          // line too long, discard it
    }
  }

  if (millis() - lastCmd > TIMEOUT_MS) {
    stopMotors();                       // safety stop
  }
}