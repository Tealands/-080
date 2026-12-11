#include <Servo.h>
#include <string.h>

const uint8_t JOYSTICK_X_PIN = A0;
const uint8_t JOYSTICK_Y_PIN = A1;
const uint8_t PITCHER_SERVO_PIN = 6;
const uint8_t BATTER_SERVO_PIN = 5;

const int SERVO_HOME_DEG = 90;
const int PITCHER_START_DEG = 90;
const int PITCHER_SWING_DEG = 0;
const int JOYSTICK_LEFT_THRESHOLD = 492;
const int JOYSTICK_RIGHT_THRESHOLD = 532;
const int JOYSTICK_Y_NEGATIVE_TRIGGER_THRESHOLD = 100;
const int JOYSTICK_Y_POSITIVE_TRIGGER_THRESHOLD = 923;
const int JOYSTICK_Y_CENTER_LOW_THRESHOLD = 450;
const int JOYSTICK_Y_CENTER_HIGH_THRESHOLD = 575;

const unsigned long PITCHER_STEP_INTERVAL_MS = 5;
const unsigned long BATTER_STEP_INTERVAL_MS = 0;
const int PITCHER_STEP_DEG = 10;
const int BATTER_STEP_DEG = 1;
const unsigned long JOYSTICK_UPDATE_INTERVAL_MS = 1;
const unsigned long JOYSTICK_LOG_INTERVAL_MS = 500;
const unsigned long BALL_FLIGHT_MS = 600;
const unsigned long MIN_PITCH_DELAY_MS = 2000;
const unsigned long MAX_PITCH_DELAY_MS = 10000;
const unsigned long STOPPED_LOOP_DELAY_MS = 10;

enum GameState {
  WAITING_FOR_GO,
  WAITING_FOR_PITCH,
  PITCHING,
  PITCHER_RETURNING,
  BALL_IN_FLIGHT
};

enum JoystickYDirection {
  JOYSTICK_Y_NEGATIVE = -1,
  JOYSTICK_Y_CENTERED = 0,
  JOYSTICK_Y_POSITIVE = 1
};

Servo pitcherServo;
Servo batterServo;

GameState gameState = WAITING_FOR_GO;
int pitcherAngle = PITCHER_START_DEG;
int batterAngle = SERVO_HOME_DEG;
int batterTargetAngle = SERVO_HOME_DEG;
int pitchTargetAngle = PITCHER_SWING_DEG;
int joystickXValue = 0;
int joystickYValue = 0;
JoystickYDirection joystickYDirection = JOYSTICK_Y_CENTERED;
bool joystickMappingReversed = false;

unsigned long stateStartedAt = 0;
unsigned long nextPitchAt = 0;
unsigned long lastPitcherStepAt = 0;
unsigned long lastBatterStepAt = 0;
unsigned long lastJoystickUpdateAt = 0;
unsigned long lastJoystickLogAt = 0;
unsigned long stoppedAt = 0;

bool controllerRunning = true;
char commandBuffer[12];
uint8_t commandLength = 0;
bool commandOverflow = false;

bool advanceServo(Servo &servo, int &currentAngle, int targetAngle,
                  unsigned long &lastStepAt, unsigned long now,
                  unsigned long stepIntervalMs, int stepDegrees) {
  if (currentAngle == targetAngle) {
    return true;
  }
  if (now - lastStepAt < stepIntervalMs) {
    return false;
  }

  lastStepAt = now;
  const int remainingDegrees = targetAngle - currentAngle;
  if (remainingDegrees > stepDegrees) {
    currentAngle += stepDegrees;
  } else if (remainingDegrees < -stepDegrees) {
    currentAngle -= stepDegrees;
  } else {
    currentAngle = targetAngle;
  }
  servo.write(currentAngle);
  return currentAngle == targetAngle;
}

void scheduleNextPitch(unsigned long now) {
  nextPitchAt = now + random(MIN_PITCH_DELAY_MS, MAX_PITCH_DELAY_MS + 1);
}

void toggleJoystickMapping() {
  joystickMappingReversed = !joystickMappingReversed;
  Serial.print(F("Joystick mapping: "));
  Serial.println(joystickMappingReversed ? F("reversed.") : F("normal."));
}

void requestPitch() {
  if (!controllerRunning) {
    Serial.println(F("Controller is stopped. Send START before GO."));
  } else if (gameState == WAITING_FOR_GO) {
    scheduleNextPitch(millis());
    gameState = WAITING_FOR_PITCH;
    Serial.println(F("GO received. Pitch scheduled after a random 2-10 second delay."));
  } else {
    Serial.println(F("Pitch already scheduled or in progress."));
  }
}

void updateBatterTargetFromJoystick(unsigned long now) {
  if (now - lastJoystickUpdateAt < JOYSTICK_UPDATE_INTERVAL_MS) {
    return;
  }

  lastJoystickUpdateAt = now;
  joystickXValue = analogRead(JOYSTICK_X_PIN);
  joystickYValue = analogRead(JOYSTICK_Y_PIN);

  if (joystickYDirection == JOYSTICK_Y_CENTERED) {
    if (joystickYValue < JOYSTICK_Y_NEGATIVE_TRIGGER_THRESHOLD) {
      joystickYDirection = JOYSTICK_Y_NEGATIVE;
      requestPitch();
    } else if (joystickYValue > JOYSTICK_Y_POSITIVE_TRIGGER_THRESHOLD) {
      joystickYDirection = JOYSTICK_Y_POSITIVE;
      toggleJoystickMapping();
    }
  } else if (joystickYValue >= JOYSTICK_Y_CENTER_LOW_THRESHOLD &&
             joystickYValue <= JOYSTICK_Y_CENTER_HIGH_THRESHOLD) {
    joystickYDirection = JOYSTICK_Y_CENTERED;
  }

  if (joystickXValue < JOYSTICK_LEFT_THRESHOLD) {
    batterTargetAngle = map(joystickXValue, 0, JOYSTICK_LEFT_THRESHOLD,
                            0, SERVO_HOME_DEG);
  } else if (joystickXValue > JOYSTICK_RIGHT_THRESHOLD) {
    batterTargetAngle = map(joystickXValue, JOYSTICK_RIGHT_THRESHOLD, 1023,
                            SERVO_HOME_DEG, 180);
  } else {
    batterTargetAngle = SERVO_HOME_DEG;
  }

  if (joystickMappingReversed) {
    batterTargetAngle = 180 - batterTargetAngle;
  }

  if (now - lastJoystickLogAt >= JOYSTICK_LOG_INTERVAL_MS) {
    lastJoystickLogAt = now;
    Serial.print(F("Joystick X: "));
    Serial.print(joystickXValue);
    Serial.print(F(", Y: "));
    Serial.print(joystickYValue);
    Serial.print(F(", batter target: "));
    Serial.print(batterTargetAngle);
    Serial.println(F(" deg"));
  }
}

void processSerialCommands() {
  while (Serial.available() > 0) {
    char ch = Serial.read();

    if (ch == '\r' || ch == '\n') {
      commandBuffer[commandLength] = '\0';
      if (commandOverflow) {
        Serial.println(F("Command too long."));
      } else if (strcmp(commandBuffer, "REVERSE") == 0) {
        toggleJoystickMapping();
      } else if (strcmp(commandBuffer, "GO") == 0) {
        requestPitch();
      } else if (strcmp(commandBuffer, "STOP") == 0) {
        if (controllerRunning) {
          controllerRunning = false;
          stoppedAt = millis();
          Serial.println(F("Stopped. Send START to resume."));
        }
      } else if (strcmp(commandBuffer, "START") == 0) {
        if (!controllerRunning) {
          const unsigned long now = millis();
          const unsigned long pauseDuration = now - stoppedAt;
          nextPitchAt += pauseDuration;
          stateStartedAt += pauseDuration;
          lastPitcherStepAt = now;
          lastBatterStepAt = now;
          lastJoystickUpdateAt = now;
          lastJoystickLogAt = now;
          controllerRunning = true;
          Serial.println(F("Resumed."));
        }
      } else if (commandLength > 0) {
        Serial.println(F("Unknown command. Send GO, REVERSE, STOP, or START."));
      }

      commandLength = 0;
      commandOverflow = false;
      continue;
    }

    if (ch >= 'a' && ch <= 'z') {
      ch = ch - 'a' + 'A';
    }
    if (commandLength < sizeof(commandBuffer) - 1) {
      commandBuffer[commandLength++] = ch;
    } else {
      commandOverflow = true;
    }
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(JOYSTICK_X_PIN, INPUT);
  pinMode(JOYSTICK_Y_PIN, INPUT);

  pitcherServo.attach(PITCHER_SERVO_PIN);
  batterServo.attach(BATTER_SERVO_PIN);
  pitcherServo.write(pitcherAngle);
  batterServo.write(batterAngle);

  randomSeed(analogRead(JOYSTICK_X_PIN) + micros());
  Serial.println(F("Baseball game ready."));
  Serial.println(F("Send GO to schedule a pitch after a random 2-10 second delay."));
  Serial.println(F("Pitcher swings from 90 to 0 deg, then returns to 90 deg."));
  Serial.println(F("Joystick Y positive: REVERSE; negative: GO."));
  Serial.println(F("Batter neutral position: 90 deg."));
  Serial.println(F("Joystick maps left to 0 deg and right to 180 deg."));
  Serial.println(F("Serial commands: GO / REVERSE / STOP / START (send with newline)."));
}

void loop() {
  processSerialCommands();
  if (!controllerRunning) {
    delay(STOPPED_LOOP_DELAY_MS);
    return;
  }

  const unsigned long now = millis();
  updateBatterTargetFromJoystick(now);

  advanceServo(batterServo, batterAngle, batterTargetAngle,
               lastBatterStepAt, now, BATTER_STEP_INTERVAL_MS,
               BATTER_STEP_DEG);

  switch (gameState) {
    case WAITING_FOR_GO:
      break;

    case WAITING_FOR_PITCH:
      if (now - nextPitchAt < 0x80000000UL) {
        pitchTargetAngle = PITCHER_SWING_DEG;
        gameState = PITCHING;
        Serial.println(F("Pitcher swings."));
      }
      break;

    case PITCHING:
      if (advanceServo(pitcherServo, pitcherAngle, pitchTargetAngle,
                       lastPitcherStepAt, now, PITCHER_STEP_INTERVAL_MS,
                       PITCHER_STEP_DEG)) {
        gameState = PITCHER_RETURNING;
      }
      break;

    case PITCHER_RETURNING:
      if (advanceServo(pitcherServo, pitcherAngle, PITCHER_START_DEG,
                       lastPitcherStepAt, now, PITCHER_STEP_INTERVAL_MS,
                       PITCHER_STEP_DEG)) {
        stateStartedAt = now;
        gameState = BALL_IN_FLIGHT;
      }
      break;

    case BALL_IN_FLIGHT:
      if (now - stateStartedAt >= BALL_FLIGHT_MS) {
        gameState = WAITING_FOR_GO;
        Serial.println(F("Ball arrived. Send GO for the next pitch."));
      }
      break;
  }
}
