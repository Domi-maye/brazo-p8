/*
  ArmStandalone - 4 MG90S joints + pots + SG90 gripper, runs WITHOUT a laptop.
  Project 8 (teach-by-demonstration arm). Based on ServoTest5_Gripper (left untouched).

  Board: "ESP32 Dev Module", Partition Scheme: "Default 4MB with spiffs" (needed to save
  the recording). Library: ESP32Servo. Preferences + LittleFS come with the ESP32 core.

  Calibration and the last recording are SAVED IN FLASH and loaded at power-up.
  Calibrate once (long-press REC) and it survives power-off.

  Wiring (same as ServoTest5 + 2 buttons):
    Joint      Pot wiper   Servo signal
    BASE       GPIO32      GPIO13
    SHOULDER   GPIO33      GPIO18
    ELBOW      GPIO34      GPIO19
    WRIST      GPIO35      GPIO23
    GRIPPER    -           GPIO25 (SG90)
    Buttons: one leg to the GPIO, the other to GND (internal pull-ups, no resistors)
      GRIP button  GPIO26
      REC  button  GPIO27
      PLAY button  GPIO14
    Status LED: on-board blue LED (GPIO2)
    Power without laptop: charger 5 V -> ESP32 "VIN"/"5V" pin, charger GND -> ESP32 GND.
    1000 uF cap across charger 5 V / GND near the servos (+ to 5 V, stripe to GND).

  BUTTONS
    GRIP  press         open / close the gripper (also while recording)
    REC   short press   start recording (arm goes limp, move it by hand)
          press again   stop recording and save it
          hold 3 s      calibrate (arm moves each joint to 10 and 170 deg!)
    PLAY  short press   play the saved recording
          hold 1.5 s    arm to home (90 deg)
    ANY button while the arm is moving = STOP and hold where it is.

  LED
    short blink every 2 s   ready
    double fast blinks      NOT calibrated: hold REC 3 s
    solid on                recording
    blinking                moving / playing
    very fast blinking      calibrating

  Serial (115200) still works for debugging:
    r s p h c l o k g x m   (same as ServoTest5; x releases everything)
*/

#include <ESP32Servo.h>
#include <Preferences.h>
#include <LittleFS.h>

// ---------------- pins and settings ----------------
const int N = 4;
const char* NAMES[N]   = {"BASE", "SHOULDER", "ELBOW", "WRIST"};
const int SERVO_PIN[N] = {13, 18, 19, 23};
const int POT_PIN[N]   = {32, 33, 34, 35};

const int GRIP_PIN = 25;
const int BTN_GRIP = 26;
const int BTN_REC  = 27;
const int BTN_PLAY = 14;
const int LED_PIN  = 2;

const int GRIP_CLOSED = 95;          // measured with GripperHorn
const int GRIP_OPEN   = 130;
const float GRIP_SPEED = 150.0;

const unsigned long DEBOUNCE_MS  = 40;
const unsigned long LONG_REC_MS  = 3000;   // hold REC  -> calibrate
const unsigned long LONG_PLAY_MS = 1500;   // hold PLAY -> home

const unsigned long SAMPLE_MS = 20;
const int   MAX_SAMPLES = 1500;      // 30 s
const int   HOME_ANGLE  = 90;
const float MOVE_SPEED  = 90.0;
const int   SERVO_MIN_US = 500;
const int   SERVO_MAX_US = 2400;
const float LIVE_DEADBAND = 1.5;

const int   CAL_LOW  = 10;
const int   CAL_HIGH = 170;
const unsigned long CAL_SETTLE_MS = 800;

const bool POT_COUPLED = true;       // pots are on the joints now

// ---------------- state ----------------
Servo servo[N];
Servo grip;
Preferences prefs;
bool fsOk = false;

uint16_t samples[MAX_SAMPLES][N];
uint8_t  gripSamples[MAX_SAMPLES];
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

float gripAngle  = GRIP_OPEN;
float gripTarget = GRIP_OPEN;

// ---------------- buttons ----------------
enum BtnEvent { EV_NONE, EV_PRESS, EV_SHORT, EV_LONG };
struct Btn {
  int pin;
  bool stable, lastRead;
  unsigned long changedAt, pressedAt;
  bool consumed;                     // long press fired or used as STOP: ignore the release
};
Btn bGrip = {BTN_GRIP, HIGH, HIGH, 0, 0, false};
Btn bRec  = {BTN_REC,  HIGH, HIGH, 0, 0, false};
Btn bPlay = {BTN_PLAY, HIGH, HIGH, 0, 0, false};

BtnEvent updateBtn(Btn &b, unsigned long longMs) {
  unsigned long now = millis();
  bool r = digitalRead(b.pin);
  if (r != b.lastRead) { b.lastRead = r; b.changedAt = now; }
  if (now - b.changedAt >= DEBOUNCE_MS && r != b.stable) {
    b.stable = r;
    if (b.stable == LOW) { b.pressedAt = now; b.consumed = false; return EV_PRESS; }
    if (!b.consumed) return EV_SHORT;
    return EV_NONE;
  }
  if (longMs > 0 && b.stable == LOW && !b.consumed && now - b.pressedAt >= longMs) {
    b.consumed = true;
    return EV_LONG;
  }
  return EV_NONE;
}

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
  Serial.println("Going home.");
}

// ---------------- gripper ----------------
float gripLimit(float a) {
  float lo = min(GRIP_CLOSED, GRIP_OPEN);
  float hi = max(GRIP_CLOSED, GRIP_OPEN);
  return constrain(a, lo, hi);
}

void gripAttach() {
  if (grip.attached()) return;
  grip.attach(GRIP_PIN, SERVO_MIN_US, SERVO_MAX_US);
  grip.write((int)round(gripAngle));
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

void gripUpdate() {
  if (!grip.attached()) return;
  float step = GRIP_SPEED * SAMPLE_MS / 1000.0;
  float d = gripTarget - gripAngle;
  if (fabs(d) <= step) gripAngle = gripTarget;
  else gripAngle += (d > 0 ? step : -step);
  grip.write((int)round(gripAngle));
}

// ---------------- flash storage ----------------
void saveCalibration() {
  prefs.begin("arm", false);
  prefs.putBytes("lo", calRawLow, sizeof(calRawLow));
  prefs.putBytes("hi", calRawHigh, sizeof(calRawHigh));
  prefs.end();
  Serial.println("Calibration saved to flash.");
}

void loadCalibration() {
  prefs.begin("arm", true);
  if (prefs.getBytesLength("lo") == sizeof(calRawLow) && prefs.getBytesLength("hi") == sizeof(calRawHigh)) {
    prefs.getBytes("lo", calRawLow, sizeof(calRawLow));
    prefs.getBytes("hi", calRawHigh, sizeof(calRawHigh));
  }
  prefs.end();
  Serial.println(calibrated() ? "Calibration loaded." : "No calibration saved: hold REC 3 s.");
}

void saveRecording() {
  if (!fsOk) { Serial.println("No file system: recording NOT saved (check Partition Scheme)."); return; }
  File f = LittleFS.open("/rec.bin", "w");
  if (!f) { Serial.println("Could not save the recording."); return; }
  f.write((const uint8_t*)&sampleCount, sizeof(sampleCount));
  f.write((const uint8_t*)samples, sampleCount * N * sizeof(uint16_t));
  f.write(gripSamples, sampleCount);
  f.close();
  Serial.println("Recording saved to flash.");
}

void loadRecording() {
  if (!fsOk || !LittleFS.exists("/rec.bin")) { Serial.println("No saved recording."); return; }
  File f = LittleFS.open("/rec.bin", "r");
  int n = 0;
  if (f && f.read((uint8_t*)&n, sizeof(n)) == sizeof(n) && n > 0 && n <= MAX_SAMPLES &&
      f.read((uint8_t*)samples, n * N * sizeof(uint16_t)) == (int)(n * N * sizeof(uint16_t)) &&
      f.read(gripSamples, n) == n) {
    sampleCount = n;
    Serial.print("Recording loaded: "); Serial.print(n * SAMPLE_MS / 1000.0, 1); Serial.println(" s.");
  } else {
    sampleCount = 0;
    Serial.println("Saved recording is damaged; record again.");
  }
  if (f) f.close();
}

// ---------------- actions (used by buttons and serial) ----------------
void stopHold() {                    // stop moving, keep the arm where it is
  mode = IDLE;
  Serial.println("STOP. Holding position.");
}

void stopRelease() {                 // serial x: release everything
  releaseArm();
  gripRelease();
  mode = IDLE;
  Serial.println("STOP. All servos released (gripper too).");
}

void startRecording() {
  releaseArm();
  gripAttach();
  sampleCount = 0;
  mode = RECORDING;
  Serial.println("Recording... (REC again to stop)");
}

void stopRecording() {
  mode = IDLE;
  Serial.print("Stopped. "); Serial.print(sampleCount * SAMPLE_MS / 1000.0, 1); Serial.println(" s.");
  saveRecording();
}

void startPlayback() {
  if (sampleCount == 0) { Serial.println("Nothing recorded."); return; }
  if (!calibrated())    { Serial.println("Not calibrated: hold REC 3 s."); return; }
  Serial.println("Moving to the start of the recording...");
  float t[N];
  for (int j = 0; j < N; j++) t[j] = rawToAngle(j, samples[0][j]);
  gripSet(gripSamples[0]);
  startMove(t, PLAYING, false);
}

void startCalibration() {
  if (!POT_COUPLED) { Serial.println("Knob mode: no calibration needed."); return; }
  Serial.println("Calibrating (10 and 170 deg per joint). Keep hands clear.");
  for (int j = 0; j < N; j++) attachHolding(j);
  calJoint = 0;
  calStep = 1;
  Serial.print("  "); Serial.println(NAMES[calJoint]);
  startMoveOne(calJoint, CAL_LOW, CALIBRATING, false);
}

// ---------------- input handling ----------------
void handleButtons() {
  BtnEvent eg = updateBtn(bGrip, 0);
  BtnEvent er = updateBtn(bRec,  LONG_REC_MS);
  BtnEvent ep = updateBtn(bPlay, LONG_PLAY_MS);

  if (mode == MOVING || mode == PLAYING || mode == CALIBRATING) {
    if (eg == EV_PRESS || er == EV_PRESS || ep == EV_PRESS) {
      if (eg == EV_PRESS) bGrip.consumed = true;
      if (er == EV_PRESS) bRec.consumed  = true;
      if (ep == EV_PRESS) bPlay.consumed = true;
      stopHold();
    }
    return;
  }

  if (eg == EV_PRESS) gripToggle();

  if (mode == RECORDING) {
    if (er == EV_PRESS) { bRec.consumed = true; stopRecording(); }
    return;                          // PLAY does nothing while recording
  }

  // IDLE or LIVE
  if (er == EV_SHORT) startRecording();
  if (er == EV_LONG)  startCalibration();
  if (ep == EV_SHORT) startPlayback();
  if (ep == EV_LONG)  goHome(false);
}

void handleSerial() {
  if (!Serial.available()) return;
  char c = tolower(Serial.read());

  if (c == 'x') { stopRelease(); return; }
  if (c == 'm') { monitorOn = !monitorOn; return; }
  if (c == 'o' || c == 'k' || c == 'g') {
    if (mode == PLAYING) { Serial.println("Playing: gripper follows the recording."); return; }
    if (c == 'o') gripSet(GRIP_OPEN);
    else if (c == 'k') gripSet(GRIP_CLOSED);
    else gripToggle();
    return;
  }
  if (mode == MOVING || mode == PLAYING || mode == CALIBRATING) {
    if (c == 'r' || c == 'p' || c == 'c' || c == 'h' || c == 'l') Serial.println("Busy. Send x or press a button.");
    return;
  }
  switch (c) {
    case 'l':
      if (POT_COUPLED) { Serial.println("Live mode is for loose pots only."); break; }
      for (int j = 0; j < N; j++) attachHolding(j);
      mode = LIVE;
      break;
    case 'r': startRecording(); break;
    case 's':
      if (mode == RECORDING) stopRecording();
      else if (mode == LIVE) mode = IDLE;
      break;
    case 'p': startPlayback(); break;
    case 'c': startCalibration(); break;
    case 'h': goHome(false); break;
  }
}

// ---------------- LED ----------------
void updateLed(unsigned long now) {
  bool on = false;
  switch (mode) {
    case RECORDING:   on = true; break;
    case MOVING:
    case PLAYING:     on = (now / 250) % 2; break;
    case CALIBRATING: on = (now / 80) % 2; break;
    default:
      if (!calibrated()) { unsigned long t = now % 1000; on = (t < 80) || (t > 200 && t < 280); }
      else on = (now % 2000) < 60;
  }
  digitalWrite(LED_PIN, on ? HIGH : LOW);
}

// ---------------- monitor ----------------
void printStatus() {
  for (int j = 0; j < N; j++) {
    int raw = readRaw(j);
    Serial.print(NAMES[j]); Serial.print(" ");
    Serial.print(raw); Serial.print("/");
    Serial.print(rawToAngle(j, raw), 1); Serial.print("deg  ");
  }
  Serial.print("GRIP "); Serial.println(gripIsClosed() ? "closed" : "open");
}

// ---------------- setup / loop ----------------
void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  for (int t = 0; t < 4; t++) ESP32PWM::allocateTimer(t);
  for (int j = 0; j < N; j++) servo[j].setPeriodHertz(50);
  grip.setPeriodHertz(50);
  pinMode(BTN_GRIP, INPUT_PULLUP);
  pinMode(BTN_REC,  INPUT_PULLUP);
  pinMode(BTN_PLAY, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  releaseArm();                      // arm starts limp

  gripAngle = gripTarget = GRIP_OPEN;
  gripAttach();                      // gripper starts powered and open

  Serial.println();
  Serial.println("ArmStandalone ready.");
  fsOk = LittleFS.begin(true);       // true = format on first use
  if (!fsOk) Serial.println("LittleFS failed: recordings won't be saved (Partition Scheme?).");
  loadCalibration();
  loadRecording();
  Serial.println("Buttons: GRIP | REC (hold 3 s = calibrate) | PLAY (hold 1.5 s = home)");
}

void loop() {
  handleSerial();
  handleButtons();

  unsigned long now = millis();
  updateLed(now);
  if (now - lastTick < SAMPLE_MS) return;
  lastTick = now;
  tickCount++;

  switch (mode) {
    case RECORDING:
      for (int j = 0; j < N; j++) samples[sampleCount][j] = readRaw(j);
      gripSamples[sampleCount] = (uint8_t)round(gripTarget);
      sampleCount++;
      if (sampleCount >= MAX_SAMPLES) {
        Serial.println("Memory full (30 s).");
        stopRecording();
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
        if (releaseAfterMove) { releaseArm(); Serial.println("Done. Arm released."); }
        mode = afterMove;
        if (mode == PLAYING)     { playIndex = 1; Serial.println("Playing..."); }
        if (mode == CALIBRATING) calTimer = now;
      }
      break;
    }

    case PLAYING:
      if (playIndex < sampleCount) {
        for (int j = 0; j < N; j++) writeAngle(j, rawToAngle(j, samples[playIndex][j]));
        gripTarget = gripLimit(gripSamples[playIndex]);
        playIndex++;
      } else {
        Serial.println("Playback done.");
        goHome(false);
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
          Serial.print("    raw at 10: "); Serial.print(calRawLow[calJoint]);
          Serial.print(" | at 170: ");     Serial.println(calRawHigh[calJoint]);
          if (!jointCalibrated(calJoint)) Serial.println("    WARNING: pot barely moved.");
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
            if (calibrated()) saveCalibration();
            else Serial.println("Calibration incomplete: NOT saved.");
            goHome(false);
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
