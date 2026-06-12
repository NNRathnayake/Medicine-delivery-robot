#include <Servo.h>
#include "WiFiFirebase.h"

// === Servo setup ===
Servo mainServo;
Servo pirServo;

// Stop angles
int stopAngles[] = {45, 90, 135, 180};
int numStops = sizeof(stopAngles) / sizeof(stopAngles[0]);
int currentStopIndex = 0;

String patientIDs[] = {"BO01", "BO02", "BO03", "BO04"};//hardcoded for easy use

// PIR
const int pirPin = D6;
unsigned long processStartTime = 0;
bool mainServoMoved = false;

// Track if go now has been sent
bool goNowSent = false;

enum Phase {IDLE, WAIT_9S, IGNORE_PIR, FIRST_PHASE, SECOND_PHASE, FINISHED};
Phase currentPhase = IDLE;

// Firebase handler
WiFiFirebase firebase;

void setup() {
  Serial.begin(9600);

  // Servo init
  mainServo.attach(D5, 500, 2500);
  mainServo.write(0);

  pirServo.attach(D7, 500, 2500);
  pirServo.write(0);

  pinMode(pirPin, INPUT);

  // WiFi + Firebase
  firebase.begin();

  Serial.println("NodeMCU ready.");
}

void loop() {
  // === Serial command ===
  if (Serial.available()) {
    String msg = Serial.readStringUntil('\n');
    msg.trim();
    if (msg.equalsIgnoreCase("med down")) {
      Serial.println("Received med down command.");
      firebase.sendMessage("greetings"); // initial greeting

      processStartTime = millis();
      currentPhase = WAIT_9S;
      mainServoMoved = false;
      goNowSent = false; // reset flag for new cycle
    }
  }

  unsigned long elapsed = millis() - processStartTime;

  switch (currentPhase) {
    case WAIT_9S:
      if (elapsed >= 9000 && !mainServoMoved) {
        moveMainServo();
        mainServoMoved = true;
        processStartTime = millis();  
        currentPhase = IGNORE_PIR;
      }
      break;

    case IGNORE_PIR:
      if (elapsed >= 9000) { 
        processStartTime = millis();
        currentPhase = FIRST_PHASE;
        Serial.println("Entering first phase (15s).");
      }
      break;

    case FIRST_PHASE:
      handlePhase(elapsed, true);
      break;

    case SECOND_PHASE:
      handlePhase(elapsed, false);
      break;

    case FINISHED:
      break;

    case IDLE:
    default:
      break;
  }
}

// === Phase handler with Firebase updates ===
void handlePhase(unsigned long elapsed, bool isFirstPhase) {
  int patientIndex = currentStopIndex - 1; // current patient

  if (digitalRead(pirPin) == HIGH) {
    Serial.println("Motion detected, waiting 10s...");
    firebase.sendMessage("thank_you");
    delay(10000);

    // Send "taken" status to Firebase
    firebase.sendPatientStatus(patientIDs[patientIndex], "taken");

    sendGoNow();
  } else if (elapsed >= 15000) {
    if (isFirstPhase) {
      Serial.println("No motion in first phase, waiting 5s before second phase...");
      firebase.sendMessage("please_take");
      delay(5000);
      processStartTime = millis();
      currentPhase = SECOND_PHASE;
    } else {
      Serial.println("No motion in second phase, waiting 2s then triggering secondary servo...");
      delay(2000);
      movePirServo();
      firebase.sendExpression("sad");
      delay(2000);

      // Send "haventtaken" status to Firebase
      firebase.sendPatientStatus(patientIDs[patientIndex], "haventtaken");
      firebase.sendExpression("happy");

      sendGoNow();
    }
  }
}

// === Servo functions ===
void moveMainServo() {
  if (currentStopIndex < numStops) {
    int targetAngle = stopAngles[currentStopIndex];
    Serial.print("Main servo moving to ");
    Serial.println(targetAngle);
    mainServo.write(targetAngle);

    currentStopIndex++; // advance to next stop
  } else {
    Serial.println("All stops reached, waiting for final go now...");
  }
}

void movePirServo() {
  for (int angle = 0; angle <= 60; angle += 5) {
    pirServo.write(angle);
    delay(50);
  }
  for (int angle = 60; angle >= 0; angle -= 5) {
    pirServo.write(angle);
    delay(50);
  }
  Serial.println("Secondary servo action complete.");
}

// === Go Now ===
void sendGoNow() {
  Serial.println("go now"); 
  goNowSent = true;

  // If last stop reached, return main servo to 0
  if (currentStopIndex == numStops && goNowSent) {
    Serial.println("Final go now, returning main servo to 0°.");
    mainServo.write(0);
    currentStopIndex = 0;
  }

  currentPhase = FINISHED;
}
