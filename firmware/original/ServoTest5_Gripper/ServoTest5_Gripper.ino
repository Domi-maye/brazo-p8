/*
  ServoTest5_Gripper - 4 MG90S joints + pots, plus SG90 gripper, record & playback
  Project 8 (teach-by-demonstration arm). Same as ServoTest4 + gripper.
  ServoTest4 is left untouched.

  Board:   "ESP32 Dev Module"   Library: ESP32Servo (Kevin Harrington)

  Wiring:
    Joint      Pot wiper   Servo signal
    BASE       GPIO32      GPIO13
    SHOULDER   GPIO33      GPIO18
    ELBOW      GPIO34      GPIO19
    WRIST      GPIO35      GPIO23
    GRIPPER    (no pot)    GPIO25   (SG90)
    Teach button: one leg to GPIO26, other leg to GND (internal pull-up, no resistor)

    All servo +V (red, gripper too) -> +5 V of the external charger (NOT the ESP32)
    All servo GND                   -> charger GND AND ESP32 GND (common ground)
    1000 uF cap across charger 5 V / GND, close to the servos
    All pot outer pins              -> 3V3 and GND (never 5 V)

  Gripper (see README): "closed" = one end of the SG90 travel + ~10 deg.
  Set GRIP_CLOSED / GRIP_OPEN below. Open must be within 45 deg of closed
  (collision-free checked 0-40 deg). If your closed end is the 180 side,
  use e.g. GRIP_CLOSED = 170, GRIP_OPEN = 130.
  The gripper is NOT back-drivable: it stays powered while the arm is released
  for teaching. Press the button (or o / k / g) to open/close; it is recorded.

  Serial 115200, line ending "No line ending" or "Newline".
  Commands:
    l  live mode: each servo follows its pot (knob mode only, wiring check)
    r  release the 4 arm servos and record pots + gripper
    s  stop recording / stop live mode
    p  play back (arm + gripper move smoothly to the start first)
    h  4 arm joints to home (90 deg) and hold (gripper unchanged)
    c  calibrate pots, only when POT_COUPLED = true
    o  gripper open      k  gripper close      g  gripper toggle   (button = toggle)
    x  STOP: release ALL servos, gripper included (it will drop what it holds)
    m  toggle live monitor
*/

#include <ESP32Servo.h>

// ---------------- pins and settings ----------------
const int N = 4;
const char* NAMES[N]   = {"BASE", "SHOULDER", "ELBOW", "WRIST"};
const int SERVO_PIN[N] = {13, 18, 19, 23};
const int POT_PIN[N]   = {32, 33, 34, 35};   // ADC1 pins: keep working when Wi-Fi is on

const int GRIP_PIN = 25;
const int BTN_PIN  = 26;
const int GRIP_CLOSED = 95;          // measured with GripperHorn (foam just touching)
const int GRIP_OPEN   = 130;         // measured with GripperHorn
const float GRIP_SPEED = 150.0;      // deg/s, so it doesn't slam shut
const unsigned long BTN_DEBOUNCE_MS = 40;

static_assert(GRIP_OPEN - GRIP_CLOSED <= 45 && GRIP_CLOSED - GRIP_OPEN <= 45,
              "Gripper: GRIP_OPEN must be within 45 deg of GRIP_CLOSED");

const unsigned long SAMPLE_MS = 20;  // 50 Hz sampling and playback
const int   MAX_SAMPLES = 1500;      // 30 s
const int   HOME_ANGLE  = 90;
const float MOVE_SPEED  = 90.0;      // deg/s for moves to start / home / calibration
const int   SERVO_MIN_US = 500;
const int   SERVO_MAX_US = 2400;
const float LIVE_DEADBAND = 1.5;

const int   CAL_LOW  = 10;
const int   CAL_HIGH = 170;
const unsigned long CAL_SETTLE_MS = 800;

// false = loose pots used as knobs; true = pots coupled to the shafts (calibrate with c)
const bool POT_COUPLED = true;

// ---------------- state ----------------
Servo servo[N];
Servo grip;
uint16_t samples[MAX_SAMPLES][N];
uint8_t  gripSamples[MAX_SAMPLES];   // gripper target angle per sample
int sampleCount = 0;
int playIndex = 0;

int calRawLow[N]  = {-1, -1, -1, -1};
int calRawHigh[N] = {-1, -1, -1, -1};

enum Mode { IDLE, RECORDING, LIVE, MOVING, PLAYING, CALIBRATING };
Mode mode = IDLE;
Mode afterMove = IDLE;
bool releaseAfterMove = false;

float currentAngle[N] = {HOME_ANGLE, HOME_ANGLE, HOME_ANGLE, HOME_ANGLE};
float moveTarget[N]   = {HOME_ANGLE, HOME_ANGLE, HOME_ANGLE, HOME_ANGLE};
int   calJoint = 0;
int   calStep = 0;
unsigned long calTimer = 0;
unsigned long lastTick = 0;
bool  monitorOn = false;
int   tickCount = 0;

double errSumSq[N];
int    errN = 0;

float gripAngle  = GRIP_OPEN;        // last angle written to the gripper
float gripTarget = GRIP_OPEN;

bool btnStable = HIGH, btnLastRead = HIGH;
unsigned long btnChangedAt = 0;

// ---------------- arm helpers ----------------
int readRaw(int j) {
  long sum = 0;
  for (int i = 0; i < 16; i++) sum += analogRead(POT_PIN[j]);
  return sum / 16;
}

bool jointCalibrated(int j) {
  return calRawLow[j] >= 0 && calRawHigh[j] >= 0 && abs(calRawHigh[j] - calRawLow[j]) > 200;
}

bool calibrated() {
  if (!POT_COUPLED) return true;
  for (int j = 0; j < N; j++) if (!jointCalibrated(j)) return false;
  return true;
}

float rawToAngle(int j, int raw) {
  if (!POT_COUPLED || calRawLow[j] < 0 || calRawHigh[j] < 0)
    return raw * 180.0 / 4095.0;
  return CAL_LOW + (raw - calRawLow[j]) * (float)(CAL_HIGH - CAL_LOW) / (calRawHigh[j] - calRawLow[j]);
}

void writeAngle(int j, float a) {
  currentAngle[j] = constrain(a, 0, 180);
  servo[j].write((int)round(currentAngle[j]));
}

void releaseServo(int j) {
  servo[j].detach();
  pinMode(SERVO_PIN[j], OUTPUT);
  digitalWrite(SERVO_PIN[j], LOW);
}

void releaseArm() {
  for (int j = 0; j < N; j++) releaseServo(j);
}

void attachHolding(int j) {
  if (servo[j].attached()) return;
  if (POT_COUPLED) currentAngle[j] = constrain(rawToAngle(j, readRaw(j)), 0, 180);
  servo[j].attach(SERVO_PIN[j], SERVO_MIN_US, SERVO_MAX_US);
  writeAngle(j, currentAngle[j]);
}

void startMove(const float targets[N], Mode next, bool releaseWhenDone) {
  for (int j = 0; j < N; j++) {
    attachHolding(j);
    moveTarget[j] = constrain(targets[j], 0, 180);
  }
  afterMove = next;
  releaseAfterMove = releaseWhenDone;
  mode = MOVING;
}

void startMoveOne(int joint, float target, Mode next, bool releaseWhenDone) {
  float t[N];
  for (int j = 0; j < N; j++) t[j] = currentAngle[j];
  t[joint] = target;
  startMove(t, next, releaseWhenDone);
}

void goHome(bool releaseWhenDone) {
  float t[N] = {HOME_ANGLE, HOME_ANGLE, HOME_ANGLE, HOME_ANGLE};
  startMove(t, IDLE, releaseWhenDone);
}

// ---------------- gripper helpers ----------------
float gripLimit(float a) {
  float lo = min(GRIP_CLOSED, GRIP_OPEN);
  float hi = max(GRIP_CLOSED, GRIP_OPEN);
  return constrain(a, lo, hi);
}

void gripAttach() {
  if (grip.attached()) return;
  grip.attach(GRIP_PIN, SERVO_MIN_US, SERVO_MAX_US);
  grip.write((int)round(gripAngle));  // hold the last known angle -> no jump
}

void gripRelease() {
  grip.detach();
  pinMode(GRIP_PIN, OUTPUT);
  digitalWrite(GRIP_PIN, LOW);
}

void gripSet(float target) {
  gripAttach();
  gripTarget = gripLimit(target);
}

bool gripIsClosed() {
  return fabs(gripTarget - GRIP_CLOSED) < fabs(gripTarget - GRIP_OPEN);
}

void gripToggle() {
  gripSet(gripIsClosed() ? GRIP_OPEN : GRIP_CLOSED);
  Serial.println(gripIsClosed() ? "Gripper: CLOSE" : "Gripper: OPEN");
}

void gripUpdate() {                  // called every tick: ramp towards the target
  if (!grip.attached()) return;
  float step = GRIP_SPEED * SAMPLE_MS / 1000.0;
  float d = gripTarget - gripAngle;
  if (fabs(d) <= step) gripAngle = gripTarget;
  else gripAngle += (d > 0 ? step : -step);
  grip.write((int)round(gripAngle));
}

bool gripAllowed() {
  if (mode == PLAYING) { Serial.println("Playing: gripper follows the recording. Send x to stop."); return false; }
  return true;
}

void checkButton() {
  bool r = digitalRead(BTN_PIN);
  unsigned long now = millis();
  if (r != btnLastRead) { btnLastRead = r; btnChangedAt = now; }
  if (now - btnChangedAt >= BTN_DEBOUNCE_MS && r != btnStable) {
    btnStable = r;
    if (btnStable == LOW && gripAllowed()) gripToggle();   // pressed
  }
}

// ---------------- reporting ----------------
void finishPlayback() {
  if (errN > 0) {
    Serial.println("RMS tracking error (includes servo lag):");
    for (int j = 0; j < N; j++) {
      Serial.print("  "); Serial.print(NAMES[j]); Serial.print(": ");
      Serial.print(sqrt(errSumSq[j] / errN), 2); Serial.println(" deg");
    }
  }
  Serial.println("Returning home (gripper stays as it is)...");
  goHome(false);
}

void printStatus() {
  for (int j = 0; j < N; j++) {
    int raw = readRaw(j);
    Serial.print(NAMES[j]); Serial.print(" ");
    Serial.print(raw); Serial.print("/");
    Serial.print(rawToAngle(j, raw), 1); Serial.print("deg  ");
  }
  Serial.print("GRIP ");
  Serial.print(gripIsClosed() ? "closed " : "open ");
  Serial.print(gripAngle, 0); Serial.println("deg");
}

// ---------------- serial commands ----------------
void handleSerial() {
  if (!Serial.available()) return;
  char c = tolower(Serial.read());

  if (c == 'x') {
    releaseArm();
    gripRelease();
    mode = IDLE;
    Serial.println("STOP. All servos released (gripper too).");
    return;
  }
  if (c == 'm') { monitorOn = !monitorOn; return; }
  if (c == 'o') { if (gripAllowed()) { gripSet(GRIP_OPEN);   Serial.println("Gripper: OPEN"); }  return; }
  if (c == 'k') { if (gripAllowed()) { gripSet(GRIP_CLOSED); Serial.println("Gripper: CLOSE"); } return; }
  if (c == 'g') { if (gripAllowed()) gripToggle(); return; }

  if (mode == MOVING || mode == PLAYING || mode == CALIBRATING) {
    if (c == 'r' || c == 'p' || c == 'c' || c == 'h' || c == 'l') Serial.println("Busy. Send x to stop.");
    return;
  }

  switch (c) {
    case 'l':
      if (POT_COUPLED) { Serial.println("Live mode is for loose pots only (POT_COUPLED = false)."); break; }
      for (int j = 0; j < N; j++) attachHolding(j);
      mode = LIVE;
      Serial.println("Live: each servo follows its pot. Send s to stop.");
      break;

    case 'r':
      releaseArm();
      gripAttach();                  // gripper stays powered while teaching
      sampleCount = 0;
      mode = RECORDING;
      Serial.println("Recording arm + gripper (button = open/close)... Send s to stop.");
      break;

    case 's':
      if (mode == RECORDING) {
        mode = IDLE;
        Serial.print("Stopped. Samples: ");
        Serial.print(sampleCount);
        Serial.print(" (");
        Serial.print(sampleCount * SAMPLE_MS / 1000.0, 1);
        Serial.println(" s). Send p to play.");
      } else if (mode == LIVE) {
        mode = IDLE;
        Serial.println("Live stopped. Servos holding. Send x to release.");
      }
      break;

    case 'p': {
      if (sampleCount == 0) { Serial.println("Nothing recorded. Send r first."); break; }
      if (!calibrated())    { Serial.println("Not calibrated. Send c first."); break; }
      Serial.println("Moving to the start of the recording...");
      for (int j = 0; j < N; j++) errSumSq[j] = 0;
      errN = 0;
      float t[N];
      for (int j = 0; j < N; j++) t[j] = rawToAngle(j, samples[0][j]);
      gripSet(gripSamples[0]);
      startMove(t, PLAYING, false);
      break;
    }

    case 'c':
      if (!POT_COUPLED) { Serial.println("Knob mode: no calibration needed (POT_COUPLED = false)."); break; }
      Serial.println("Calibrating one joint at a time (10 and 170 deg). Keep hands clear.");
      for (int j = 0; j < N; j++) attachHolding(j);
      calJoint = 0;
      calStep = 1;
      Serial.print("  "); Serial.println(NAMES[calJoint]);
      startMoveOne(calJoint, CAL_LOW, CALIBRATING, false);
      break;

    case 'h':
      goHome(false);
      break;
  }
}

// ---------------- setup / loop ----------------
void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  for (int t = 0; t < 4; t++) ESP32PWM::allocateTimer(t);
  for (int j = 0; j < N; j++) servo[j].setPeriodHertz(50);
  grip.setPeriodHertz(50);
  pinMode(BTN_PIN, INPUT_PULLUP);
  releaseArm();                      // arm starts limp

  gripAngle = gripTarget = GRIP_OPEN;
  gripAttach();                      // gripper starts powered and OPEN

  Serial.println();
  Serial.println("ServoTest5_Gripper ready. Arm released, gripper open.");
  Serial.println("l=live r=record s=stop p=play h=home c=calibrate o/k/g=gripper x=STOP m=monitor");
}

void loop() {
  handleSerial();
  checkButton();

  unsigned long now = millis();
  if (now - lastTick < SAMPLE_MS) return;
  lastTick = now;
  tickCount++;

  switch (mode) {
    case RECORDING:
      for (int j = 0; j < N; j++) samples[sampleCount][j] = readRaw(j);
      gripSamples[sampleCount] = (uint8_t)round(gripTarget);
      sampleCount++;
      if (sampleCount >= MAX_SAMPLES) {
        mode = IDLE;
        Serial.println("Memory full (30 s). Send p to play.");
      }
      break;

    case LIVE:
      for (int j = 0; j < N; j++) {
        float a = rawToAngle(j, readRaw(j));
        if (fabs(a - currentAngle[j]) >= LIVE_DEADBAND) writeAngle(j, a);
      }
      break;

    case MOVING: {
      float step = MOVE_SPEED * SAMPLE_MS / 1000.0;
      bool allThere = true;
      for (int j = 0; j < N; j++) {
        float d = moveTarget[j] - currentAngle[j];
        if (fabs(d) <= step) writeAngle(j, moveTarget[j]);
        else { writeAngle(j, currentAngle[j] + (d > 0 ? step : -step)); allThere = false; }
      }
      if (allThere) {
        if (releaseAfterMove) { releaseArm(); Serial.println("Done. Arm servos released."); }
        mode = afterMove;
        if (mode == PLAYING)     { playIndex = 1; Serial.println("Playing..."); }
        if (mode == CALIBRATING) calTimer = now;
      }
      break;
    }

    case PLAYING:
      if (playIndex < sampleCount) {
        if (POT_COUPLED) {
          for (int j = 0; j < N; j++) {
            float e = rawToAngle(j, readRaw(j)) - currentAngle[j];
            errSumSq[j] += e * e;
          }
          errN++;
        }
        for (int j = 0; j < N; j++) writeAngle(j, rawToAngle(j, samples[playIndex][j]));
        gripTarget = gripLimit(gripSamples[playIndex]);
        playIndex++;
      } else {
        finishPlayback();
      }
      break;

    case CALIBRATING:
      if (now - calTimer >= CAL_SETTLE_MS) {
        if (calStep == 1) {
          calRawLow[calJoint] = readRaw(calJoint);
          calStep = 2;
          startMoveOne(calJoint, CAL_HIGH, CALIBRATING, false);
        } else {
          calRawHigh[calJoint] = readRaw(calJoint);
          Serial.print("    raw at "); Serial.print(CAL_LOW);  Serial.print(" deg: "); Serial.print(calRawLow[calJoint]);
          Serial.print(" | at "); Serial.print(CAL_HIGH); Serial.print(" deg: "); Serial.println(calRawHigh[calJoint]);
          if (!jointCalibrated(calJoint)) Serial.println("    WARNING: pot barely moved. Is it coupled to the servo shaft?");
          calJoint++;
          if (calJoint < N) {
            calStep = 1;
            Serial.print("  "); Serial.println(NAMES[calJoint]);
            float t[N];
            for (int j = 0; j < N; j++) t[j] = currentAngle[j];
            t[calJoint - 1] = HOME_ANGLE;
            t[calJoint] = CAL_LOW;
            startMove(t, CALIBRATING, false);
          } else {
            Serial.println(calibrated() ? "Calibrated." : "Calibration incomplete: check the warnings.");
            goHome(true);
          }
        }
      }
      break;

    case IDLE:
      break;
  }

  gripUpdate();

  if (monitorOn && tickCount % 10 == 0 && (mode == IDLE || mode == RECORDING || mode == LIVE)) printStatus();
}
