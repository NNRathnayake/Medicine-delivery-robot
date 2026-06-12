#include <Wire.h>
#include <math.h>

// ==== Motors ====
const int ENA = 5, IN1 = 2, IN2 = 3;
const int ENB = 6, IN3 = 4, IN4 = 7;

// ==== IR Sensors ====
const int leftSensorPin = A0;
const int middleSensorPin = A1;
const int rightSensorPin = A2;

// ==== Switch ====
const int switchPin = 8;

// ==== Ultrasonic Sensor ====
const int trigPin = 9;
const int echoPin = 10;
const int OBSTACLE_DISTANCE = 20; // in cm, stop if obstacle closer than this

// ==== Line-following constants ====
const int threshold = 200;
#define FORWARD_SPEED 180
#define SLIGHT_TURN_SPEED 180
#define TURN_SPEED 255

// ==== MPU6050 ====
const int MPU_ADDR = 0x68;
float angleZ = 0;  // Yaw only
float gz_offset = 0;
unsigned long lastTime;

// ==== State ====
bool inWhiteZone = false;
bool turning = false;
float targetYaw = 0; 

// ==== Ignore mode for post-turn ====
bool ignoreCorrection = false;
unsigned long ignoreStart = 0;
const unsigned long IGNORE_DURATION = 800; // 1 second for both turns

void setup() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(switchPin, INPUT_PULLUP);
  
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  Serial.begin(9600);
  Wire.begin();

  // Wake up MPU6050
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B); Wire.write(0);
  Wire.endTransmission(true);

  Serial.println("Calibrating gyro... Keep MPU stationary.");
  calibrateGyro();
  Serial.println("Calibration done!");

  lastTime = millis();
}

void loop() {
  // Stop if switch is OFF
  if (digitalRead(switchPin) != LOW) {
    stopMotors();
    return;
  }

  // ===== Obstacle check =====
  int distance = readDistance();
  if (distance > 0 && distance < OBSTACLE_DISTANCE) {
    stopMotors();
    Serial.print("Obstacle detected at "); Serial.print(distance); Serial.println(" cm → stopping");
    return;
  }

  // ======= Ignore mode immediately after turn =======
  if (ignoreCorrection) {
    if (millis() - ignoreStart < IGNORE_DURATION) {
      moveForward(FORWARD_SPEED);
      return; // Skip everything else
    } else {
      ignoreCorrection = false; // End ignore mode
    }
  }

  // Read sensors
  int leftVal = analogRead(leftSensorPin);
  int midVal = analogRead(middleSensorPin);
  int rightVal = analogRead(rightSensorPin);

  bool leftBlack = leftVal >= threshold;
  bool midBlack = midVal >= threshold;
  bool rightBlack = rightVal >= threshold;

  // Update yaw
  updateYaw();

  Serial.print("Yaw: "); Serial.print(angleZ); 
  Serial.print(" | L:"); Serial.print(leftVal);
  Serial.print(" M:"); Serial.print(midVal);
  Serial.print(" R:"); Serial.print(rightVal);
  Serial.print(" | Distance: "); Serial.println(distance);

  // Turn 80° left ONLY when middle + left are black
  if (midBlack && leftBlack && !rightBlack && !turning) {
    delay(25);
    turning = true;
    angleZ = 0;
    targetYaw = 80;
    Serial.println("Middle+Left black → 80° left turn");
  }

  // ====== Detect T-section (all black) ======
  if (leftBlack && midBlack && rightBlack && !turning) {
    delay(25);
    turning = true;
    angleZ = 0;           
    targetYaw = 78;       
    Serial.println("T-section detected → starting 80° turn");
  }

  // ====== Detect all-white zone ======
  bool allWhite = !leftBlack && !midBlack && !rightBlack;

  if (allWhite && !turning && !inWhiteZone) {
    inWhiteZone = true;
    turning = true;
    stopMotors();
    Serial.println("All white detected → stopping 5s");
    unsigned long stopStart = millis();
    while (millis() - stopStart < 5000) {
      updateYaw(); // Keep updating yaw during stop
    }
    angleZ = 0;
    targetYaw = 175;
    Serial.println("Starting 175° left turn");
  }

  // Reset white-zone flag when leaving
  if (!allWhite) {
    inWhiteZone = false;
  }

  // ====== Turning logic ======
  if (turning) {
    turnLeft2();
    if (angleZ >= targetYaw) {
      turning = false;
      stopMotors();
      angleZ = 0;

      // Enable ignore mode for both 80° and 175° turns
      if (targetYaw == 78 || targetYaw == 174) {
        ignoreCorrection = true;
        ignoreStart = millis();
        Serial.print(targetYaw);
        Serial.println("° turn complete → ignoring sensor logic for 1s, moving forward");
      }

      Serial.println("Turn complete → resuming line follow");
      delay(200);
    }
    return; // skip normal line following while turning
  }

  // ====== Normal line-following ======
  if (midBlack) moveForward(FORWARD_SPEED);
else if (leftBlack) moveForward(FORWARD_SPEED);
else if (rightBlack) moveForward(FORWARD_SPEED);

  else stopMotors();
}

// ==== Ultrasonic sensor function ====
int readDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  long duration = pulseIn(echoPin, HIGH, 30000); // max 30ms timeout
  if (duration == 0) return -1; // no reading
  int distanceCm = duration * 0.034 / 2;
  return distanceCm;
}

// ==== Motor functions ====
void moveForward(int speedVal) {
  analogWrite(ENA, speedVal); digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  analogWrite(ENB, speedVal); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void slightLeft() {
  analogWrite(ENA, SLIGHT_TURN_SPEED); digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  analogWrite(ENB, SLIGHT_TURN_SPEED); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void slightRight() {
  analogWrite(ENA, SLIGHT_TURN_SPEED); digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  analogWrite(ENB, SLIGHT_TURN_SPEED); digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
}

void turnLeft() {
  analogWrite(ENA, TURN_SPEED ); digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  analogWrite(ENB, TURN_SPEED); digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
}

void turnLeft2() {
  analogWrite(ENA, TURN_SPEED-29 ); digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  analogWrite(ENB, TURN_SPEED); digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
}

void stopMotors() {
  analogWrite(ENA, 0); digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  analogWrite(ENB, 0); digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

// ==== MPU6050 functions ====
void updateYaw() {
  unsigned long now = millis();
  float dt = (now - lastTime) / 1000.0;
  lastTime = now;

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B); 
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 14, true);

  if (Wire.available() == 14) {
    Wire.read(); Wire.read(); // ax skipped
    Wire.read(); Wire.read(); // ay skipped
    Wire.read(); Wire.read(); // az skipped

    Wire.read(); Wire.read(); // temp skipped
    Wire.read(); Wire.read(); // gx skipped
    Wire.read(); Wire.read(); // gy skipped
    int16_t gz = Wire.read() << 8 | Wire.read();

    float gz_dps = (gz - gz_offset) / 131.0;
    if (abs(gz_dps) < 0.5) gz_dps = 0;
    angleZ += gz_dps * dt;
  }
}

void calibrateGyro() {
  long sum = 0;
  int samples = 2000;
  for (int i = 0; i < samples; i++) {
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x43); 
    Wire.endTransmission(false);
    Wire.requestFrom(MPU_ADDR, 6, true);

    if (Wire.available() == 6) {
      Wire.read(); Wire.read(); Wire.read(); Wire.read();
      int16_t gz = Wire.read() << 8 | Wire.read();
      sum += gz;
    }
    delay(1);
  }
  gz_offset = sum / (float)samples;
  Serial.print("Gyro Z offset: "); Serial.println(gz_offset);
} 