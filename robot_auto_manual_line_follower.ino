/*
  4/5-Sensor Robot Car
  Automatic + Manual Modes

  Board: Arduino Uno
  Motor Driver: L298N

  Ground Sensors:
  OUT1 = 7
  OUT2 = 8
  OUT3 = 10
  OUT4 = 11
  OUT5 = 12

  Motor Driver:
  ENA = 2
  IN1 = 3
  IN2 = 5
  IN3 = 6
  IN4 = 9
  ENB = 4

  Ultrasonic:
  TRIG = A0
  ECHO = A1

  Serial:
  M = Manual Mode
  O = Automatic Mode
  W = Forward
  S = Backward
  A = Left
  D = Right
  X = Stop
  + = Speed Up
  - = Speed Down
*/

// PIN CONFIGURATION

const byte SENSOR_PINS[5] = {7, 8, 10, 11, 12};

const byte ENA = 2;
const byte IN1 = 3;
const byte IN2 = 5;
const byte IN3 = 6;
const byte IN4 = 9;
const byte ENB = 4;

const byte TRIG_PIN = A0;
const byte ECHO_PIN = A1;

// SPEED SETTINGS

const int MANUAL_SPEED = 160;
const int AUTO_BASE_SPEED = 135;
const int AUTO_TURN_SPEED = 115;

const bool SENSOR_ACTIVE_LOW = true;
const bool LINE_DARK = true;

const int OBSTACLE_STOP_CM = 15;

enum RobotMode {
  MODE_AUTO,
  MODE_MANUAL
};

RobotMode mode = MODE_AUTO;

int manualSpeed = MANUAL_SPEED;
int lastLineDirection = 0;

// MOTOR CONTROL

void setOneMotor(byte en, byte inA, byte inB, int speedValue) {

  speedValue = constrain(speedValue, -255, 255);

  if (speedValue > 0) {

    digitalWrite(inA, HIGH);
    digitalWrite(inB, LOW);
    analogWrite(en, speedValue);

  } else if (speedValue < 0) {

    digitalWrite(inA, LOW);
    digitalWrite(inB, HIGH);
    analogWrite(en, -speedValue);

  } else {

    digitalWrite(inA, LOW);
    digitalWrite(inB, LOW);
    analogWrite(en, 0);
  }
}

void drive(int leftSpeed, int rightSpeed) {

  setOneMotor(ENA, IN1, IN2, leftSpeed);
  setOneMotor(ENB, IN3, IN4, rightSpeed);
}

void stopMotors() {
  drive(0, 0);
}

void forward() {
  drive(manualSpeed, manualSpeed);
}

void backward() {
  drive(-manualSpeed, -manualSpeed);
}

void turnLeft() {
  drive(-manualSpeed, manualSpeed);
}

void turnRight() {
  drive(manualSpeed, -manualSpeed);
}

// GROUND SENSOR

bool sensorSeesLine(byte index) {

  int raw = digitalRead(SENSOR_PINS[index]);

  bool active = SENSOR_ACTIVE_LOW
                ? (raw == LOW)
                : (raw == HIGH);

  return LINE_DARK ? active : !active;
}

// ULTRASONIC SENSOR

long readDistanceCm() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration =
      pulseIn(ECHO_PIN, HIGH, 25000UL);

  if (duration == 0) return 999;

  return (long)(duration * 0.0343 / 2.0);
}

bool obstacleDetected() {

  if (OBSTACLE_STOP_CM <= 0) return false;

  long cm = readDistanceCm();

  return (cm > 0 && cm < OBSTACLE_STOP_CM);
}

// AUTOMATIC MODE

void automaticDrive() {

  if (obstacleDetected()) {

    stopMotors();
    return;
  }

  bool s[5];

  int count = 0;
  int weighted = 0;

  const int weights[5] = {-4, -2, 0, 2, 4};

  for (byte i = 0; i < 5; i++) {

    s[i] = sensorSeesLine(i);

    if (s[i]) {

      count++;
      weighted += weights[i];
    }
  }

  if (count == 0) {

    if (lastLineDirection < 0) {

      drive(-AUTO_TURN_SPEED, AUTO_TURN_SPEED);

    } else if (lastLineDirection > 0) {

      drive(AUTO_TURN_SPEED, -AUTO_TURN_SPEED);

    } else {

      stopMotors();
    }

    return;
  }

  int error = weighted / count;

  if (error < 0) lastLineDirection = -1;
  if (error > 0) lastLineDirection = 1;

  if (error <= -3) {

    drive(70, AUTO_BASE_SPEED);

  } else if (error == -2) {

    drive(95, AUTO_BASE_SPEED);

  } else if (error == -1) {

    drive(115, AUTO_BASE_SPEED);

  } else if (error == 0) {

    drive(AUTO_BASE_SPEED, AUTO_BASE_SPEED);

  } else if (error == 1) {

    drive(AUTO_BASE_SPEED, 115);

  } else if (error == 2) {

    drive(AUTO_BASE_SPEED, 95);

  } else {

    drive(AUTO_BASE_SPEED, 70);
  }
}

// SERIAL CONTROL

void handleSerial() {

  while (Serial.available() > 0) {

    char c = Serial.read();

    if (c == '\r' || c == '\n' || c == ' ')
      continue;

    if (c == 'O' || c == 'o') {

      mode = MODE_AUTO;

      Serial.println(F("MODE:AUTO"));

      stopMotors();

    } else if (c == 'M' || c == 'm') {

      mode = MODE_MANUAL;

      stopMotors();

      Serial.println(F("MODE:MANUAL"));

    } else if (c == '+' && mode == MODE_MANUAL) {

      manualSpeed = min(255, manualSpeed + 10);

      Serial.print(F("SPEED:"));
      Serial.println(manualSpeed);

    } else if (c == '-' && mode == MODE_MANUAL) {

      manualSpeed = max(60, manualSpeed - 10);

      Serial.print(F("SPEED:"));
      Serial.println(manualSpeed);

    } else if (mode == MODE_MANUAL) {

      switch (c) {

        case 'W':
        case 'w':
          forward();
          break;

        case 'S':
        case 's':
          backward();
          break;

        case 'A':
        case 'a':
          turnLeft();
          break;

        case 'D':
        case 'd':
          turnRight();
          break;

        case 'X':
        case 'x':
          stopMotors();
          break;
      }
    }
  }
}

// SETUP

void setup() {

  for (byte i = 0; i < 5; i++) {

    pinMode(SENSOR_PINS[i], INPUT);
  }

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  stopMotors();

  Serial.begin(9600);

  delay(300);

  mode = MODE_AUTO;

  Serial.println(
    F("Robot ready. Default mode=AUTO. Send M for manual.")
  );
}

// MAIN LOOP

void loop() {

  handleSerial();

  if (mode == MODE_AUTO) {

    automaticDrive();

    delay(10);
  }
}
