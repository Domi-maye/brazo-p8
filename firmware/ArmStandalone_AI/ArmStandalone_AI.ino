/*
  ArmStandalone_AI - teach-by-demonstration arm (Project 8) with:
    - up to 5 NAMED routines saved in flash (record, name, list, select, replay)
    - smooth replay: zero-phase low-pass filter + linear interpolation between samples
    - adjustable speed 0.5x - 2x (changes are ramped, no jumps) and LOOP mode
    - trapezoidal velocity profile for every point-to-point move (to start / home)
    - per-joint angle limits
    - data logging for validation: recorded vs commanded vs measured, per-cycle RMS,
      cycle time and end position (CSV over Wi-Fi or Serial)
    - on-device AI collision detection (ArmAI.h), one model per routine
    - web panel: the ESP32 makes its own Wi-Fi; open http://192.168.4.1 on a phone/PC

  Files in this folder (Arduino shows them as tabs):
    ArmStandalone_AI.ino   this file
    ArmAI.h                neural network + training + collision detector
    WebPage.h              the web panel (HTML/JS)
    ConsoleLog.h           Serial output that the web panel also shows
    Logo.h                 team logo shown on the web panel

  Board: "ESP32 Dev Module", Partition Scheme: "Default 4MB with spiffs".
  Library: ESP32Servo. Preferences, LittleFS, WiFi and WebServer come with the ESP32 core.

  Wiring (unchanged):
    Joint      Pot wiper   Servo signal
    BASE       GPIO32      GPIO13
    SHOULDER   GPIO33      GPIO18
    ELBOW      GPIO34      GPIO19
    WRIST      GPIO35      GPIO23
    GRIPPER    -           GPIO25 (SG90)
    Buttons: one leg to the GPIO, the other to GND (internal pull-ups)
      GRIP GPIO26   REC GPIO27   PLAY GPIO14
    Status LED: on-board blue LED (GPIO2)
    Power: charger 5 V -> ESP32 VIN/5V and servos, common GND, 1000 uF near the servos.

  BUTTONS (they still work without the phone)
    GRIP  short press   open / close the gripper
          hold 2 s      AI TRAINING for the selected routine (3 clean replays, then learns)
    REC   short press   record into the SELECTED routine (overwrites it, keeps its name)
          press again   stop and save
          hold 3 s      calibrate (arm moves each joint to 10 and 170 deg!)
    PLAY  short press   play the selected routine (with the speed / loop set on the panel)
          hold 1.5 s    arm to home (90 deg)
    ANY button while the arm moves = STOP and hold where it is.

  Serial (115200): r s p h c l o k g x m a i   as before, plus
    1..5  select routine        + / -  speed +-0.1x       n  loop on/off
    d     print the trace CSV   e      print the cycles CSV   v  Serial Plotter (next joint)
    u     protect / unprotect the selected routine

  ROUTINES ARE KEPT
    - They live in flash and survive power-off and new uploads of this sketch
      (as long as the Partition Scheme stays the same and "Erase All Flash" is off).
    - A saved routine is PROTECTED: it cannot be recorded over or deleted (buttons, panel
      or serial) until someone unprotects it on the panel.
    - Backup in the code: the panel button "Guardar rutinas en el código" downloads
      RutinasGuardadas.h. Put it in this folder: at power-up every EMPTY slot is filled
      from it, even on a new board or after the flash was erased.
*/

#include <ESP32Servo.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <WebServer.h>
#include "ArmAI.h"
#include "WebPage.h"
#include "ConsoleLog.h"
#include "Logo.h"

// Routines kept inside the code (made by the panel, see the header comment). Optional file.
struct SavedRoutine {
  int slot;
  const char* name;
  int count;
  const uint16_t (*s)[4];            // raw pot readings, 4 joints
  const uint8_t* grip;
};
#if defined(__has_include)
#if __has_include("RutinasGuardadas.h")
#include "RutinasGuardadas.h"
#endif
#endif

// ---------------- pins and settings ----------------
const int N = 4;
const char* NAMES[N]   = {"BASE", "SHOULDER", "ELBOW", "WRIST"};
const int SERVO_PIN[N] = {13, 18, 19, 23};
const int POT_PIN[N]   = {32, 33, 34, 35};   // ADC1 pins: they keep working with Wi-Fi on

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
const unsigned long LONG_GRIP_MS = 2000;   // hold GRIP -> AI training

const unsigned long SAMPLE_MS = 20;  // 50 Hz recording, replay and control
const int   MAX_SAMPLES = 1500;      // 30 s per routine
const int   HOME_ANGLE  = 90;
const int   SERVO_MIN_US = 500;
const int   SERVO_MAX_US = 2400;
const float LIVE_DEADBAND = 1.5;

const int   CAL_LOW  = 10;
const int   CAL_HIGH = 170;
const unsigned long CAL_SETTLE_MS = 800;

const bool POT_COUPLED = true;       // pots are on the joints

// ---- routines ----
const int NUM_ROUTINES = 5;          // the rubric asks for at least 3
const int NAME_LEN     = 24;         // bytes, including the final 0
const int MIN_SAMPLES  = 25;         // shorter than 0.5 s = not saved

// ---- replay ----
const float SMOOTH_HZ  = 3.0;        // low-pass cut-off for the recorded path (0 = off)
const float SPEED_MIN  = 0.5;
const float SPEED_MAX  = 2.0;
const float SPEED_RAMP = 1.0;        // speed factor change per second (no jumps)
const unsigned long END_PAUSE_MS = 500;   // still time at the end of each cycle (pen mark)
const int   MAX_LOOPS  = 50;

// ---- point-to-point moves (to start, home, calibration): trapezoidal profile ----
const float MOVE_SPEED = 90.0;       // deg/s, cruise speed of the joint that moves most
const float MOVE_ACCEL = 180.0;      // deg/s^2 -> 0.5 s to reach cruise speed

// ---- per-joint limits (deg). Measure your arm's real range with "m" and set them. ----
const float JOINT_MIN[N] = {  5,  10,  10,   5};
const float JOINT_MAX[N] = {175, 170, 170, 175};

// ---- AI ----
const int   AI_TRAIN_RUNS = 3;                         // clean replays (the last one validates)
const float AI_TRAIN_SPEED[AI_TRAIN_RUNS] = {2.0, 0.5, 1.0};   // covers the speed slider
const int   AI_WARMUP_TICKS = 5;     // ignore the first 100 ms of every motion
const int   AI_LOG_MAX      = 4500;  // max ticks kept in RAM while learning (22 bytes each)
const unsigned long AI_SLICE_US = 12000;
const uint32_t AI_SEED      = 12345;

// ---- data log (for the report) ----
const int LOG_MAX    = 2000;         // replay ticks kept (40 s at 50 Hz), 22 bytes each
const int MAX_CYCLES = 50;

// ---- web ----
const bool  WEB_ENABLED = true;      // false if Wi-Fi makes the board reset (weak charger)
const char* AP_SSID = "BrazoIA-P8";
const char* AP_PASS = "brazo1234";   // at least 8 characters. Change it!

static_assert(N == armai::kJ, "ArmAI.h is built for 4 joints");

// ---------------- types ----------------
enum Mode { IDLE, RECORDING, LIVE, MOVING, PLAYING, CALIBRATING, AI_LEARNING };

enum BtnEvent { EV_NONE, EV_PRESS, EV_SHORT, EV_LONG };
struct Btn {
  int pin;
  bool stable, lastRead;
  unsigned long changedAt, pressedAt;
  bool consumed;
};

const uint32_t ROUTINE_MAGIC = 0x52544E31;   // "RTN1"
struct RoutineHeader {
  uint32_t magic;
  char     name[NAME_LEN];
  int32_t  count;
  uint32_t id;                       // fingerprint of the data (the AI model refers to it)
};
struct RoutineInfo {
  bool used;
  char name[NAME_LEN];
  int  count;
  uint32_t id;
  bool aiTrained;
  bool locked;                       // protected: no recording over it, no delete
};

struct Cycle {                       // one replay cycle, for the report
  uint16_t n;
  uint8_t  routine;
  float speed;                       // speed factor at the end of the cycle
  float playS;                       // time spent replaying the routine (s)
  float cycleS;                      // full cycle incl. move to start and end pause (s)
  float rms[N];                      // RMS of measured - commanded during the routine (deg)
  float aiPeak[N];                   // 1.00 = the AI would have stopped (-1 = AI not watching)
  float endMeas[N];                  // measured angles after the end pause (repeatability)
  uint16_t clamped;                  // commands cut by the joint limits
};

struct LogRow {                      // one replay tick, 22 bytes
  uint16_t pos10;                    // position in the recording x 10 (sample units)
  uint16_t tick;                     // ticks since the cycle's replay started
  uint8_t  cycle;
  uint8_t  spare;
  int16_t  cmd[N];                   // commanded, 0.01 deg
  int16_t  meas[N];                  // measured,  0.01 deg
};

struct LivePt {                      // one tick for the live charts
  uint32_t seq;
  uint8_t  flags;                    // bit0: AI prediction valid, bit1: AI stop here
  int16_t  e[N], eh[N], lim[N];      // 0.01 deg
};

struct CurvePt { int16_t epoch; float train, val; };

typedef void (*CsvGen)(Print&);

// ---------------- state ----------------
Tee Out;
uint8_t lockMask = 0xFF;            // bit i = routine i protected (default: all)
Servo servo[N];
Servo grip;
Preferences prefs;
WebServer server(80);
bool fsOk = false;
bool webOn = false;

uint16_t samples[MAX_SAMPLES][N];    // recorded pot readings (raw ADC), as recorded
uint16_t smooth[MAX_SAMPLES][N];     // the same after the zero-phase low-pass filter
uint8_t  gripSamples[MAX_SAMPLES];
int sampleCount = 0;
uint32_t recId = 0;

RoutineInfo routines[NUM_ROUTINES];
int  cur = 0;                        // selected routine (the one in RAM)
char recName[NAME_LEN];              // name for the routine being recorded

int calRawLow[N]  = {-1, -1, -1, -1};
int calRawHigh[N] = {-1, -1, -1, -1};
int calBackLow[N], calBackHigh[N];  // calibration before the current attempt (restored if it fails)

Mode mode = IDLE;
Mode afterMove = IDLE;
bool releaseAfterMove = false;
bool limitsOn = true;                // off only while calibrating

float currentAngle[N] = {HOME_ANGLE, HOME_ANGLE, HOME_ANGLE, HOME_ANGLE};
float moveFrom[N], moveTarget[N];
float moveDur = 0;                   // s
int   moveTick = 0;
int   calJoint = 0;
int   calStep = 0;
unsigned long calTimer = 0;
unsigned long lastTick = 0;
bool  monitorOn = false;
int   tickCount = 0;
float measNow[N];                    // pots, read once per tick while the arm moves

float gripAngle  = GRIP_OPEN;
float gripTarget = GRIP_OPEN;

// replay
float speedSet = 1.0f, speedNow = 1.0f;
float playSpeedFixed = 0;            // > 0 during AI training replays
bool  loopOn = false;
int   loopCount = 5;                 // 0 = until stopped
int   cycleNum = 0, cycleTotal = 1;
float playPos = 0;
int   playTick = 0;
bool  endPause = false;
int   endPauseTicks = 0;
unsigned long cycleStartMs = 0, playStartMs = 0, playEndMs = 0;
float curCmdPos = -1, lastCmdPos = -1;   // recording position commanded this / last tick
int   curCmdTick = 0, lastCmdTick = 0;
float lastCmd[N];
uint16_t clampHits = 0;
double rmsSum[N];
int    rmsCount = 0;

Cycle cycles[MAX_CYCLES];
int   cycleCount = 0;                // cycles stored since the last PLAY
bool  cyclesFull = false;

LogRow* logBuf = nullptr;
int   logCap = 0, logN = 0;
bool  logFull = false;
int   logRoutine = -1;
uint32_t logRecId = 0;

// live charts
const int LIVE_RING = 64;
LivePt live[LIVE_RING];
uint32_t liveSeq = 0;

// AI
armai::Model    aiModel;
armai::Model    aiNew;
armai::Trainer  aiTrainer;
armai::Detector aiDet;
bool  aiReady = false;               // aiModel holds a trained network (for the routine in RAM)
bool  aiWatch = true;
bool  aiRunArmed = false;
bool  aiCollecting = false;
int   aiRunsStarted = 0;
int   aiRunId = 0;
int   aiRunBudget[AI_TRAIN_RUNS];
int   aiRunLogged = 0;
float aiHist[3][N];
int   aiHistCount = 0;
int   aiTicks = 0;
int   aiLastEpoch = -1;
unsigned long aiLearnStartMs = 0;
unsigned long aiStopAt = 0;
uint32_t aiStopSeq = 0;
int   aiStopJoint = -1;
float aiStopDev = 0, aiStopLim = 0;
CurvePt aiCurve[armai::kEpochs / armai::kEvalEvery + 2];
int   aiCurveN = 0;
float aiLastTrainS = 0;
int   plotJoint = -1;                // Serial Plotter joint (-1 = off)

Btn bGrip = {BTN_GRIP, HIGH, HIGH, 0, 0, false};
Btn bRec  = {BTN_REC,  HIGH, HIGH, 0, 0, false};
Btn bPlay = {BTN_PLAY, HIGH, HIGH, 0, 0, false};

// ---------------- prototypes ----------------
void startPlayback();
void beginCycle();
void goHome(bool releaseWhenDone);
void setupWeb();

// ---------------- buttons ----------------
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

// a joint without a valid calibration uses a rough raw -> angle scale (never absurd values)
float rawToAngle(int j, float raw) {
  if (!POT_COUPLED || !jointCalibrated(j))
    return raw * 180.0f / 4095.0f;
  return CAL_LOW + (raw - calRawLow[j]) * (float)(CAL_HIGH - CAL_LOW) / (calRawHigh[j] - calRawLow[j]);
}

float jointLo(int j) { return limitsOn ? JOINT_MIN[j] : 0; }
float jointHi(int j) { return limitsOn ? JOINT_MAX[j] : 180; }

void writeAngle(int j, float a) {
  float c = constrain(a, jointLo(j), jointHi(j));
  if (c != a && mode == PLAYING) clampHits++;
  currentAngle[j] = c;
  servo[j].writeMicroseconds((int)lroundf(SERVO_MIN_US + c * (SERVO_MAX_US - SERVO_MIN_US) / 180.0f));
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

// Point-to-point move with a TRAPEZOIDAL velocity profile: accelerate at MOVE_ACCEL,
// cruise at MOVE_SPEED, decelerate. All joints start and finish together (the joint
// that moves most sets the time), so the path is a straight line in joint space.
void startMove(const float targets[N], Mode next, bool releaseWhenDone) {
  float d = 0;
  for (int j = 0; j < N; j++) {
    attachHolding(j);
    moveFrom[j] = currentAngle[j];
    moveTarget[j] = constrain(targets[j], jointLo(j), jointHi(j));
    d = fmaxf(d, fabsf(moveTarget[j] - moveFrom[j]));
  }
  float ta = MOVE_SPEED / MOVE_ACCEL;
  if (d >= MOVE_SPEED * ta) moveDur = d / MOVE_SPEED + ta;      // reaches cruise speed
  else                      moveDur = 2.0f * sqrtf(d / MOVE_ACCEL);   // triangle
  moveTick = 0;
  afterMove = next;
  releaseAfterMove = releaseWhenDone;
  mode = MOVING;
}

// fraction 0..1 of the move done at time t (s), trapezoidal profile
float trapezoid(float t, float T) {
  if (T <= 0 || t >= T) return 1.0f;
  float ta = MOVE_SPEED / MOVE_ACCEL;
  if (2 * ta > T) ta = T / 2;                 // triangle profile
  float v = 1.0f / (T - ta);                  // cruise speed as a fraction per second
  float a = v / ta;
  if (t < ta)     return 0.5f * a * t * t;
  if (t < T - ta) return 0.5f * a * ta * ta + v * (t - ta);
  float r = T - t;
  return 1.0f - 0.5f * a * r * r;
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
  Out.println("Going home.");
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
  Out.println(gripIsClosed() ? "Gripper: CLOSE" : "Gripper: OPEN");
}

void gripUpdate() {
  if (!grip.attached()) return;
  float step = GRIP_SPEED * SAMPLE_MS / 1000.0;
  float d = gripTarget - gripAngle;
  if (fabs(d) <= step) gripAngle = gripTarget;
  else gripAngle += (d > 0 ? step : -step);
  grip.write((int)round(gripAngle));
}

// ---------------- recorded path: filter and interpolation ----------------
// Zero-phase low-pass: a first-order filter run forwards and then backwards, so the
// filtered path is not delayed. It removes pot noise and hand tremor (>3 Hz), which
// would otherwise show as servo jitter.
void makeSmooth() {
  if (sampleCount <= 0) return;
  if (SMOOTH_HZ <= 0) { memcpy(smooth, samples, sizeof(uint16_t) * N * sampleCount); return; }
  float dt = SAMPLE_MS / 1000.0f;
  float rc = 1.0f / (2.0f * (float)M_PI * SMOOTH_HZ);
  float a = dt / (rc + dt);
  for (int j = 0; j < N; j++) {
    float s = samples[0][j];
    for (int i = 0; i < sampleCount; i++) { s += a * (samples[i][j] - s); smooth[i][j] = (uint16_t)lroundf(s); }
    s = smooth[sampleCount - 1][j];
    for (int i = sampleCount - 1; i >= 0; i--) { s += a * (smooth[i][j] - s); smooth[i][j] = (uint16_t)lroundf(s); }
  }
}

// commanded angle at a fractional position of the recording: linear interpolation
float pathAngle(int j, float pos) {
  if (sampleCount <= 0) return HOME_ANGLE;
  if (pos <= 0) return rawToAngle(j, smooth[0][j]);
  int i = (int)pos;
  if (i >= sampleCount - 1) return rawToAngle(j, smooth[sampleCount - 1][j]);
  float f = pos - i;
  return rawToAngle(j, smooth[i][j] * (1 - f) + smooth[i + 1][j] * f);
}

// the same on the unfiltered recording (for the "recorded" column of the CSV)
float recordedAngle(int j, float pos) {
  if (sampleCount <= 0) return NAN;
  int i = (int)pos;
  if (i >= sampleCount - 1) return rawToAngle(j, samples[sampleCount - 1][j]);
  if (i < 0) i = 0;
  float f = pos - i;
  return rawToAngle(j, samples[i][j] * (1 - f) + samples[i + 1][j] * f);
}

// ---------------- flash storage ----------------
uint32_t crcFeed(uint32_t c, const uint8_t* p, size_t n) {   // CRC-32
  for (size_t i = 0; i < n; i++) {
    c ^= p[i];
    for (int b = 0; b < 8; b++) c = (c >> 1) ^ (0xEDB88320UL & (0UL - (c & 1)));
  }
  return c;
}

uint32_t dataId() {                  // fingerprint of the recording in RAM
  uint32_t c = crcFeed(0xFFFFFFFFUL, (const uint8_t*)&sampleCount, sizeof(sampleCount));
  c = crcFeed(c, (const uint8_t*)samples, sampleCount * N * sizeof(uint16_t));
  c = crcFeed(c, gripSamples, sampleCount);
  return ~c;
}

void routinePath(int i, char* p) { snprintf(p, 16, "/r%d.bin", i); }
void modelPath(int i, char* p)   { snprintf(p, 16, "/m%d.bin", i); }

void defaultName(int i, char* out) { snprintf(out, NAME_LEN, "Rutina %d", i + 1); }

// keep printable characters, no quotes / backslash / < >, cut without breaking UTF-8
void cleanName(const char* in, char* out, int slot) {
  int n = 0;
  while (*in == ' ') in++;
  for (; *in && n < NAME_LEN - 1; in++) {
    uint8_t c = (uint8_t)*in;
    if (c < 0x20 || c == 0x7F || c == '"' || c == '\\' || c == '<' || c == '>') continue;
    out[n++] = (char)c;
  }
  int p = n;                         // drop a UTF-8 character cut in half
  while (p > 0 && (((uint8_t)out[p - 1]) & 0xC0) == 0x80) p--;
  if (p > 0 && ((uint8_t)out[p - 1]) >= 0xC0) {
    uint8_t lead = (uint8_t)out[p - 1];
    int len = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : 2;
    if (p - 1 + len > n) n = p - 1;
  }
  while (n > 0 && out[n - 1] == ' ') n--;
  out[n] = 0;
  if (n == 0) defaultName(slot, out);
}

bool readHeader(int i, RoutineHeader& h) {
  char p[16]; routinePath(i, p);
  if (!fsOk || !LittleFS.exists(p)) return false;
  File f = LittleFS.open(p, "r");
  bool ok = f && f.read((uint8_t*)&h, sizeof(h)) == sizeof(h) && h.magic == ROUTINE_MAGIC &&
            h.count > 0 && h.count <= MAX_SAMPLES;
  if (f) f.close();
  if (ok) h.name[NAME_LEN - 1] = 0;
  return ok;
}

bool modelFileMatches(int i, uint32_t id) {
  char p[16]; modelPath(i, p);
  if (!fsOk || !LittleFS.exists(p)) return false;
  File f = LittleFS.open(p, "r");
  uint32_t head[2] = {0, 0};
  bool ok = f && f.read((uint8_t*)head, sizeof(head)) == sizeof(head) &&
            head[0] == armai::kMagic && head[1] == id;
  if (f) f.close();
  return ok;
}

void scanRoutines() {
  for (int i = 0; i < NUM_ROUTINES; i++) {
    RoutineHeader h;
    RoutineInfo& r = routines[i];
    r.used = readHeader(i, h);
    if (r.used) {
      memcpy(r.name, h.name, NAME_LEN);
      r.count = h.count;
      r.id = h.id;
      r.aiTrained = modelFileMatches(i, h.id);
      r.locked = (lockMask >> i) & 1;
    } else {
      defaultName(i, r.name);
      r.count = 0; r.id = 0; r.aiTrained = false; r.locked = false;
    }
  }
}

void setLock(int i, bool on) {
  if (on) lockMask |= (1 << i); else lockMask &= ~(1 << i);
  routines[i].locked = on && routines[i].used;
  prefs.begin("arm", false);
  prefs.putUChar("lock", lockMask);
  prefs.end();
}

bool isLocked(int i) { return routines[i].used && routines[i].locked; }

bool saveRoutine(int i, const char* name) {
  if (!fsOk) { Out.println("No file system: routine NOT saved (check Partition Scheme)."); return false; }
  RoutineHeader h;
  memset(&h, 0, sizeof(h));
  h.magic = ROUTINE_MAGIC;
  cleanName(name, h.name, i);
  h.count = sampleCount;
  h.id = recId = dataId();
  char p[16]; routinePath(i, p);
  File f = LittleFS.open(p, "w");
  if (!f) { Out.println("Could not save the routine."); return false; }
  size_t w = f.write((const uint8_t*)&h, sizeof(h));
  w += f.write((const uint8_t*)samples, sampleCount * N * sizeof(uint16_t));
  w += f.write(gripSamples, sampleCount);
  f.close();
  bool ok = w == sizeof(h) + sampleCount * (N * sizeof(uint16_t) + 1);
  if (!ok) { Out.println("Flash full? Routine NOT saved."); LittleFS.remove(p); scanRoutines(); return false; }
  char mp[16]; modelPath(i, mp);
  if (LittleFS.exists(mp)) LittleFS.remove(mp);        // the old model belongs to the old data
  RoutineInfo& r = routines[i];
  r.used = true; memcpy(r.name, h.name, NAME_LEN); r.count = sampleCount; r.id = h.id; r.aiTrained = false;
  setLock(i, true);
  Out.printf("Routine %d \"%s\" saved and protected (%.1f s).\n", i + 1, r.name, sampleCount * SAMPLE_MS / 1000.0);
  return true;
}

bool renameRoutine(int i, const char* name) {
  RoutineHeader h;
  if (!readHeader(i, h)) return false;
  cleanName(name, h.name, i);
  char p[16]; routinePath(i, p);
  File f = LittleFS.open(p, "r+");
  if (!f) return false;
  f.seek(0);
  bool ok = f.write((const uint8_t*)&h, sizeof(h)) == sizeof(h);
  f.close();
  if (ok) { memcpy(routines[i].name, h.name, NAME_LEN); Out.printf("Routine %d renamed to \"%s\".\n", i + 1, h.name); }
  return ok;
}

bool deleteRoutine(int i) {
  if (isLocked(i)) { Out.printf("Routine %d is protected: unprotect it first.\n", i + 1); return false; }
  char p[16];
  routinePath(i, p); if (LittleFS.exists(p)) LittleFS.remove(p);
  modelPath(i, p);   if (LittleFS.exists(p)) LittleFS.remove(p);
  if (i == cur) { sampleCount = 0; recId = 0; aiReady = false; }
  scanRoutines();
  Out.printf("Routine %d deleted.\n", i + 1);
  return true;
}

void aiLoadFor(int i) {
  aiReady = false;
  aiModel.magic = 0;
  char p[16]; modelPath(i, p);
  if (fsOk && LittleFS.exists(p)) {
    File f = LittleFS.open(p, "r");
    if (f && f.read((uint8_t*)&aiModel, sizeof(aiModel)) == sizeof(aiModel)) aiReady = (aiModel.magic == armai::kMagic);
    if (f) f.close();
  }
  if (!aiReady) aiModel.magic = 0;
}

void aiSaveFor(int i) {
  char p[16]; modelPath(i, p);
  File f = fsOk ? LittleFS.open(p, "w") : File();
  bool ok = f && f.write((const uint8_t*)&aiModel, sizeof(aiModel)) == sizeof(aiModel);
  if (f) f.close();
  Out.println(ok ? "AI model saved to flash." : "AI model NOT saved (flash error).");
  routines[i].aiTrained = ok;
}

void aiForgetAll() {
  for (int i = 0; i < NUM_ROUTINES; i++) {
    char p[16]; modelPath(i, p);
    if (fsOk && LittleFS.exists(p)) LittleFS.remove(p);
    routines[i].aiTrained = false;
  }
  aiModel.magic = 0;
  aiReady = false;
}

bool loadRoutine(int i) {
  sampleCount = 0; recId = 0;
  RoutineHeader h;
  bool ok = readHeader(i, h);
  if (ok) {
    char p[16]; routinePath(i, p);
    File f = LittleFS.open(p, "r");
    int n = h.count;
    ok = f && f.seek(sizeof(h)) &&
         f.read((uint8_t*)samples, n * N * sizeof(uint16_t)) == (int)(n * N * sizeof(uint16_t)) &&
         f.read(gripSamples, n) == n;
    if (f) f.close();
    if (ok) {
      sampleCount = n;
      recId = dataId();
      if (recId != h.id) { Out.printf("Routine %d is damaged; record it again.\n", i + 1); sampleCount = 0; ok = false; }
    }
  }
  if (ok) makeSmooth();
  aiLoadFor(i);
  return ok;
}

void saveSettings() {
  prefs.begin("arm", false);
  prefs.putUChar("sel", (uint8_t)cur);
  prefs.putFloat("spd", speedSet);
  prefs.putBool("lpon", loopOn);
  prefs.putUChar("lpn", (uint8_t)loopCount);
  prefs.end();
}

void selectRoutine(int i) {
  if (i < 0 || i >= NUM_ROUTINES) return;
  cur = i;
  if (routines[i].used && loadRoutine(i))
    Out.printf("Selected routine %d \"%s\" (%.1f s, AI %s).\n", i + 1, routines[i].name,
               sampleCount * SAMPLE_MS / 1000.0, routines[i].aiTrained ? "trained" : "not trained");
  else {
    sampleCount = 0; aiReady = false;
    Out.printf("Selected empty slot %d: press REC to record into it.\n", i + 1);
  }
  saveSettings();
}

void saveCalibration() {
  prefs.begin("arm", false);
  prefs.putBytes("lo", calRawLow, sizeof(calRawLow));
  prefs.putBytes("hi", calRawHigh, sizeof(calRawHigh));
  prefs.end();
  Out.println("Calibration saved to flash.");
}

void loadSettings() {
  prefs.begin("arm", true);
  if (prefs.getBytesLength("lo") == sizeof(calRawLow) && prefs.getBytesLength("hi") == sizeof(calRawHigh)) {
    prefs.getBytes("lo", calRawLow, sizeof(calRawLow));
    prefs.getBytes("hi", calRawHigh, sizeof(calRawHigh));
  }
  cur       = prefs.getUChar("sel", 0);
  speedSet  = prefs.getFloat("spd", 1.0f);
  loopOn    = prefs.getBool("lpon", false);
  loopCount = prefs.getUChar("lpn", 5);
  lockMask  = prefs.getUChar("lock", 0xFF);
  prefs.end();
  if (cur < 0 || cur >= NUM_ROUTINES) cur = 0;
  if (!(speedSet >= SPEED_MIN && speedSet <= SPEED_MAX)) speedSet = 1.0f;
  if (loopCount < 0 || loopCount > MAX_LOOPS) loopCount = 5;
  Out.println(calibrated() ? "Calibration loaded." : "No calibration saved: hold REC 3 s.");
}

// the earlier sketch kept one routine in /rec.bin and its AI model in NVS: COPY them to
// slot 1 (once). The originals stay, so the earlier sketch still finds its recording.
void migrateOldRecording() {
  prefs.begin("arm", true);
  bool done = prefs.getBool("migr", false);
  prefs.end();
  if (done || !fsOk || !LittleFS.exists("/rec.bin") || routines[0].used) return;
  File f = LittleFS.open("/rec.bin", "r");
  int n = 0;
  bool ok = f && f.read((uint8_t*)&n, sizeof(n)) == sizeof(n) && n > 0 && n <= MAX_SAMPLES &&
            f.read((uint8_t*)samples, n * N * sizeof(uint16_t)) == (int)(n * N * sizeof(uint16_t)) &&
            f.read(gripSamples, n) == n;
  if (f) f.close();
  if (!ok) return;
  sampleCount = n;
  if (!saveRoutine(0, "Rutina 1")) return;
  prefs.begin("ai", false);
  if (prefs.getBytesLength("model") == sizeof(aiModel)) {
    prefs.getBytes("model", &aiModel, sizeof(aiModel));
    if (aiModel.magic == armai::kMagic && aiModel.routine == recId) aiSaveFor(0);
  }
  prefs.end();
  prefs.begin("arm", false);
  prefs.putBool("migr", true);
  prefs.end();
  Out.println("Old recording copied to routine 1 (the original is kept).");
}

// fill EMPTY slots from RutinasGuardadas.h (if that file is in the sketch folder)
void restoreSavedRoutines() {
#ifdef HAS_SAVED_ROUTINES
  for (int k = 0; k < SAVED_COUNT; k++) {
    const SavedRoutine& r = SAVED_ROUTINES[k];
    if (r.slot < 0 || r.slot >= NUM_ROUTINES || routines[r.slot].used) continue;
    if (r.count < MIN_SAMPLES || r.count > MAX_SAMPLES) continue;
    memcpy(samples, r.s, sizeof(uint16_t) * N * r.count);
    memcpy(gripSamples, r.grip, r.count);
    sampleCount = r.count;
    if (saveRoutine(r.slot, r.name)) Out.printf("Routine %d restored from RutinasGuardadas.h\n", r.slot + 1);
  }
  sampleCount = 0;
#endif
}

// RutinasGuardadas.h: every saved routine as C arrays, read straight from flash
void writeSavedHeader(Print& o) {
  o.print("// RutinasGuardadas.h - routines saved inside the code (made by the arm's web panel).\n"
          "// Put this file in the ArmStandalone_AI folder and upload again. At power-up, every\n"
          "// EMPTY routine slot is filled from here (new board, erased flash, other sketch).\n"
          "// Values are raw pot readings: they match this arm. Retrain the AI after a restore.\n"
          "#pragma once\n#define HAS_SAVED_ROUTINES 1\n\n");
  int n = 0;
  for (int i = 0; i < NUM_ROUTINES; i++) {
    RoutineHeader h;
    if (!readHeader(i, h)) continue;
    char p[16]; routinePath(i, p);
    File f = LittleFS.open(p, "r");
    if (!f || !f.seek(sizeof(h))) { if (f) f.close(); continue; }
    o.printf("// %d. %s (%.1f s)\nconst char SAVED_N%d[] = \"%s\";\nconst uint16_t SAVED_S%d[%d][4] PROGMEM = {\n",
             i + 1, h.name, h.count * SAMPLE_MS / 1000.0, i, h.name, i, (int)h.count);
    for (int k = 0; k < h.count; k++) {
      uint16_t v[N];
      if (f.read((uint8_t*)v, sizeof(v)) != (int)sizeof(v)) memset(v, 0, sizeof(v));
      o.printf("{%u,%u,%u,%u},%s", v[0], v[1], v[2], v[3], (k % 6 == 5) ? "\n" : "");
    }
    o.printf("};\nconst uint8_t SAVED_G%d[%d] PROGMEM = {\n", i, (int)h.count);
    for (int k = 0; k < h.count; k++) {
      uint8_t g = 0;
      f.read(&g, 1);
      o.printf("%u,%s", g, (k % 24 == 23) ? "\n" : "");
    }
    o.print("};\n\n");
    f.close();
    n++;
  }
  o.print("const SavedRoutine SAVED_ROUTINES[] = {\n");
  for (int i = 0; i < NUM_ROUTINES; i++)
    if (routines[i].used) o.printf("  {%d, SAVED_N%d, %d, SAVED_S%d, SAVED_G%d},\n", i, i, routines[i].count, i, i);
  if (n == 0) o.print("  {-1, \"\", 0, nullptr, nullptr},\n");
  o.printf("};\nconst int SAVED_COUNT = %d;\n", n == 0 ? 1 : n);
}

// ---------------- data log ----------------
bool logEnsure() {
  if (logBuf) return true;
  for (int cap = LOG_MAX; cap >= 250; cap /= 2) {
    logBuf = (LogRow*)malloc(sizeof(LogRow) * cap);
    if (logBuf) { logCap = cap; return true; }
  }
  return false;
}

void logFree() { free(logBuf); logBuf = nullptr; logCap = 0; logN = 0; }

inline int16_t centi(float v) { return (int16_t)lroundf(constrain(v * 100.0f, -32000.0f, 32000.0f)); }

void logRow() {                      // the command of the last tick + what the pots read now
  if (!logBuf || lastCmdPos < 0) return;
  if (logN >= logCap) { logFull = true; return; }
  LogRow& r = logBuf[logN++];
  r.pos10 = (uint16_t)lroundf(lastCmdPos * 10);
  r.tick  = (uint16_t)lastCmdTick;
  r.cycle = (uint8_t)min(cycleNum, 255);
  r.spare = 0;
  for (int j = 0; j < N; j++) { r.cmd[j] = centi(lastCmd[j]); r.meas[j] = centi(measNow[j]); }
}

void writeTraceCsv(Print& o) {
  o.print("cycle,t_s,pos_sample");
  for (int j = 0; j < N; j++) o.printf(",rec_%s", NAMES[j]);
  for (int j = 0; j < N; j++) o.printf(",cmd_%s", NAMES[j]);
  for (int j = 0; j < N; j++) o.printf(",meas_%s", NAMES[j]);
  o.print("\n");
  bool sameRoutine = logRoutine == cur && logRecId == recId && sampleCount > 0;
  for (int i = 0; i < logN; i++) {
    const LogRow& r = logBuf[i];
    float pos = r.pos10 / 10.0f;
    o.printf("%d,%.2f,%.1f", r.cycle, r.tick * SAMPLE_MS / 1000.0f, pos);
    for (int j = 0; j < N; j++) {
      if (sameRoutine) o.printf(",%.2f", recordedAngle(j, pos)); else o.print(",");
    }
    for (int j = 0; j < N; j++) o.printf(",%.2f", r.cmd[j] / 100.0f);
    for (int j = 0; j < N; j++) o.printf(",%.2f", r.meas[j] / 100.0f);
    o.print("\n");
  }
}

void writeCyclesCsv(Print& o) {
  o.print("cycle,routine,speed,play_s,cycle_s");
  for (int j = 0; j < N; j++) o.printf(",rms_%s", NAMES[j]);
  for (int j = 0; j < N; j++) o.printf(",aipeak_%s", NAMES[j]);
  for (int j = 0; j < N; j++) o.printf(",end_%s", NAMES[j]);
  o.print(",clamped\n");
  for (int i = 0; i < cycleCount; i++) {
    const Cycle& c = cycles[i];
    o.printf("%d,%d,%.2f,%.3f,%.3f", c.n, c.routine + 1, c.speed, c.playS, c.cycleS);
    for (int j = 0; j < N; j++) o.printf(",%.3f", c.rms[j]);
    for (int j = 0; j < N; j++) { if (c.aiPeak[j] >= 0) o.printf(",%.3f", c.aiPeak[j]); else o.print(","); }
    for (int j = 0; j < N; j++) o.printf(",%.2f", c.endMeas[j]);
    o.printf(",%d\n", c.clamped);
  }
}

void writeAiCsv(Print& o) {
  o.print("epoch,train_loss,validation_loss\n");
  for (int i = 0; i < aiCurveN; i++) o.printf("%d,%.5f,%.5f\n", aiCurve[i].epoch, aiCurve[i].train, aiCurve[i].val);
  o.print("\njoint,error_rms_deg,left_after_ai_deg,limit_without_ai_deg,limit_with_ai_deg\n");
  if (aiReady)
    for (int j = 0; j < N; j++)
      o.printf("%s,%.3f,%.3f,%.3f,%.3f\n", NAMES[j], aiModel.rmsRaw[j], aiModel.rmsRes[j], aiModel.limitNoAi[j], aiModel.limit[j]);
}

// ---------------- AI ----------------
bool aiKnowsRoutine() { return aiReady && sampleCount > 0 && aiModel.routine == recId; }

bool aiArmMoving() {
  return calibrated() && (mode == PLAYING || (mode == MOVING && afterMove != CALIBRATING));
}

void aiPrintModel() {
  Out.println("AI model (deg; RMS on the validation replay, limits over all clean replays):");
  Out.println("  joint      error RMS*   left after AI   limit without AI   limit with AI");
  for (int j = 0; j < N; j++)
    Out.printf("  %-9s  %7.2f      %7.2f         %7.2f            %7.2f\n", NAMES[j],
               aiModel.rmsRaw[j], aiModel.rmsRes[j], aiModel.limitNoAi[j], aiModel.limit[j]);
  Out.println("  * tracking error minus its average offset (what a fixed limit must tolerate)");
  Out.print("  AI watch: ");
  if (!aiWatch)               Out.println("OFF (send i to switch on)");
  else if (!aiKnowsRoutine()) Out.println("paused (trained on another recording)");
  else                        Out.println("ON");
}

void livePush(const LivePt& p) { live[p.seq % LIVE_RING] = p; }

void aiStop(int jt, const float e[N], const float res[N]) {
  for (int j = 0; j < N; j++) writeAngle(j, aiHist[0][j] + e[j]);  // hold where it really is
  mode = IDLE;
  aiStopAt = millis();
  aiStopSeq++;
  aiStopJoint = jt;
  aiStopDev = fabsf(res[jt]);
  aiStopLim = aiModel.limit[jt] * aiDet.widen;
  Out.printf("AI STOP: %s is %.1f deg away from where the AI expected it (limit %.1f deg). "
             "Obstacle or push? Holding position.\n", NAMES[jt], aiStopDev, aiStopLim);
}

// start of every tick: compare the pots with the last command
void aiObserve() {
  if (!aiArmMoving()) { aiHistCount = 0; aiTicks = 0; return; }
  if (aiHistCount < 3 || ++aiTicks <= AI_WARMUP_TICKS) return;
  if (aiTicks == AI_WARMUP_TICKS + 1) aiDet.restart();

  float e[N];                        // measured - commanded
  for (int j = 0; j < N; j++) e[j] = measNow[j] - aiHist[0][j];
  if (mode == PLAYING && lastCmdPos >= 0) {
    for (int j = 0; j < N; j++) rmsSum[j] += e[j] * e[j];
    rmsCount++;
  }

  LivePt p;
  p.seq = ++liveSeq;
  p.flags = 0;
  for (int j = 0; j < N; j++) { p.e[j] = centi(e[j]); p.eh[j] = 0; p.lim[j] = 0; }

  if (aiCollecting) {
    if (aiRunLogged < aiRunBudget[aiRunId] &&
        aiTrainer.add(aiHist[0], e, gripAngle, aiRunId, aiTicks - AI_WARMUP_TICKS - 1))
      aiRunLogged++;
    livePush(p);
    if (plotJoint >= 0) Serial.printf("error:%.2f\n", e[plotJoint]);
    return;
  }
  int trip = -1;
  float res[N];
  if (aiRunArmed) {
    trip = aiDet.update(aiModel, aiHist[0], aiHist[1], aiHist[2], gripAngle, e, res);
    p.flags |= 1;
    for (int j = 0; j < N; j++) {
      p.eh[j]  = centi(e[j] - res[j]);
      p.lim[j] = centi(aiModel.limit[j] * aiDet.widen);
    }
    if (trip >= 0) p.flags |= 2;
  }
  livePush(p);
  if (plotJoint >= 0) {
    int j = plotJoint;
    if (aiRunArmed) {
      float eh = e[j] - res[j], l = aiModel.limit[j] * aiDet.widen;
      Serial.printf("error:%.2f,AI_expected:%.2f,band_low:%.2f,band_high:%.2f\n", e[j], eh, eh - l, eh + l);
    } else {
      Serial.printf("error:%.2f\n", e[j]);
    }
  }
  if (trip >= 0) aiStop(trip, e, res);
}

void aiPushHistory() {
  if (!aiArmMoving()) { aiHistCount = 0; aiTicks = 0; return; }
  for (int j = 0; j < N; j++) {
    aiHist[2][j] = aiHist[1][j];
    aiHist[1][j] = aiHist[0][j];
    aiHist[0][j] = currentAngle[j];
  }
  if (aiHistCount < 3) aiHistCount++;
}

void aiNextRun() {
  aiRunId = aiRunsStarted++;
  aiRunLogged = 0;
  playSpeedFixed = AI_TRAIN_SPEED[aiRunId];
  Out.printf("AI: clean replay %d/%d at %.1fx\n", aiRunId + 1, AI_TRAIN_RUNS, playSpeedFixed);
  startPlayback();
}

void aiCancel() {
  if (!aiCollecting && mode != AI_LEARNING) return;
  aiCollecting = false;
  playSpeedFixed = 0;
  aiTrainer.end();
  if (mode == AI_LEARNING) mode = IDLE;
  aiLoadFor(cur);                    // keep the previous model, if any
  Out.println(aiReady ? "AI training cancelled (previous model kept)." : "AI training cancelled.");
}

void aiStartTraining() {
  if (sampleCount == 0) { Out.println("AI: record a routine first."); return; }
  if (!calibrated())    { Out.println("AI: calibrate first (hold REC 3 s)."); return; }
  logFree();                         // the training data needs the RAM
  float expect[AI_TRAIN_RUNS], total = 0;
  for (int r = 0; r < AI_TRAIN_RUNS; r++) {
    expect[r] = sampleCount / AI_TRAIN_SPEED[r] + 250;  // replay + moves + end pause
    total += expect[r];
  }
  int want = (int)min((float)AI_LOG_MAX, total);
  int got = aiTrainer.begin(want);
  if (got == 0) { Out.println("AI: not enough free RAM."); return; }
  for (int r = 0; r < AI_TRAIN_RUNS; r++) aiRunBudget[r] = (int)(got * expect[r] / total);
  if (got < total) Out.println("AI: routine too long for the RAM; each replay is partly used.");
  aiCollecting = true;
  aiRunsStarted = 0;
  aiCurveN = 0;
  Out.printf("AI TRAINING \"%s\": %d clean replays, then learning. Keep the workspace clear. "
             "Any button cancels.\n", routines[cur].name, AI_TRAIN_RUNS);
  aiNextRun();
}

void aiBeginLearning() {
  aiCollecting = false;
  playSpeedFixed = 0;
  if (!aiTrainer.prepare(aiNew, AI_SEED)) {
    Out.println("AI: not enough data (routine too short?). Not trained.");
    aiTrainer.end();
    aiLoadFor(cur);
    return;
  }
  Out.printf("AI: learning from %d samples, validating on %d ...\n", aiTrainer.nTrain, aiTrainer.nVal);
  aiLastEpoch = 0;
  aiLearnStartMs = millis();
  mode = AI_LEARNING;
}

void aiFinishLearning() {
  aiTrainer.finish(aiNew);
  aiTrainer.end();
  aiNew.routine = recId;
  aiModel = aiNew;
  aiReady = true;
  aiWatch = true;
  mode = IDLE;
  aiLastTrainS = (millis() - aiLearnStartMs) / 1000.0f;
  Out.printf("AI: done in %.1f s on the ESP32. Network 13-16-4 (%d weights), best epoch %d.\n",
             aiLastTrainS, armai::kParams, aiTrainer.bestEpoch);
  if (!aiTrainer.usedValidation) Out.println("AI: only one replay fitted in RAM: RMS comes from training data.");
  aiSaveFor(cur);
  aiPrintModel();
}

void aiLearnStep() {
  unsigned long t0 = micros();
  bool done = false;
  int e0 = aiTrainer.epoch;
  while (!done && micros() - t0 < AI_SLICE_US && aiTrainer.epoch == e0) done = aiTrainer.train(aiNew, 32);
  if (aiTrainer.epoch != aiLastEpoch && (aiTrainer.epoch % armai::kEvalEvery == 0 || done)) {
    aiLastEpoch = aiTrainer.epoch;
    if (aiCurveN < (int)(sizeof(aiCurve) / sizeof(aiCurve[0])))
      aiCurve[aiCurveN++] = {(int16_t)aiTrainer.epoch, aiTrainer.trainLoss, aiTrainer.valLoss};
    if (aiTrainer.epoch % 10 == 0 || done)
      Out.printf("  epoch %2d/%d   train loss %.3f   validation loss %.3f\n",
                 aiTrainer.epoch, armai::kEpochs, aiTrainer.trainLoss, aiTrainer.valLoss);
  }
  if (done) aiFinishLearning();
}

// ---------------- replay ----------------
void startPlayback() {
  if (sampleCount == 0) { Out.println("Nothing recorded in this routine."); return; }
  if (!calibrated())    { Out.println("Not calibrated: hold REC 3 s."); return; }
  if (!aiCollecting) {
    cycleCount = 0; cyclesFull = false;
    if (logEnsure()) { logN = 0; logFull = false; logRoutine = cur; logRecId = recId; }
    else Out.println("Low RAM: this replay is not logged.");
  }
  cycleNum = 0;
  cycleTotal = (!aiCollecting && loopOn) ? loopCount : 1;
  if (!aiCollecting)
    Out.printf("PLAY \"%s\" at %.1fx%s\n", routines[cur].name, speedSet,
               cycleTotal == 0 ? ", loop until STOP" : cycleTotal > 1 ? ", loop" : "");
  beginCycle();
}

void beginCycle() {
  cycleNum++;
  for (int j = 0; j < N; j++) rmsSum[j] = 0;
  rmsCount = 0;
  clampHits = 0;
  aiDet.resetPeak();
  aiRunArmed = false;
  if (!aiCollecting && aiWatch) {
    if (aiKnowsRoutine()) aiRunArmed = true;
    else if (cycleNum == 1) Out.println("AI paused: this routine is not trained yet. Hold GRIP 2 s to train it.");
  }
  if (cycleTotal != 1) Out.printf("Cycle %d%s\n", cycleNum, aiRunArmed ? " (AI watching)" : "");
  cycleStartMs = millis();
  float t[N];
  for (int j = 0; j < N; j++) t[j] = pathAngle(j, 0);
  gripSet(gripSamples[0]);
  startMove(t, PLAYING, false);
}

void finishCycle() {
  Cycle c;
  c.n = (uint16_t)cycleNum;
  c.routine = (uint8_t)cur;
  c.speed = speedNow;
  c.playS = (playEndMs - playStartMs) / 1000.0f;
  c.cycleS = (millis() - cycleStartMs) / 1000.0f;
  for (int j = 0; j < N; j++) {
    c.rms[j] = rmsCount > 0 ? sqrtf(rmsSum[j] / rmsCount) : 0;
    c.aiPeak[j] = aiRunArmed ? aiDet.peak[j] : -1;
    c.endMeas[j] = measNow[j];
  }
  c.clamped = clampHits;
  Out.printf("Cycle %d: %.2f s (replay %.2f s). RMS deg:", c.n, c.cycleS, c.playS);
  for (int j = 0; j < N; j++) Out.printf(" %s %.2f", NAMES[j], c.rms[j]);
  if (aiRunArmed) {
    float worst = 0;
    for (int j = 0; j < N; j++) worst = fmaxf(worst, c.aiPeak[j]);
    Out.printf("  AI peak %.2f", worst);
  }
  Out.println();
  if (clampHits > 0) Out.printf("  %d commands were cut by the joint limits.\n", clampHits);

  if (aiCollecting) { goHome(false); return; }          // IDLE then starts the next clean replay
  if (cycleCount < MAX_CYCLES) cycles[cycleCount++] = c; else cyclesFull = true;
  if (cycleTotal == 0 || cycleNum < cycleTotal) { beginCycle(); return; }
  Out.println(cycleTotal > 1 ? "Loop done." : "Playback done.");
  goHome(false);
}

void playTickStep() {
  if (!endPause) {
    float target = playSpeedFixed > 0 ? playSpeedFixed : speedSet;
    float step = SPEED_RAMP * SAMPLE_MS / 1000.0f;
    if (playSpeedFixed > 0) speedNow = target;
    else if (fabsf(target - speedNow) <= step) speedNow = target;
    else speedNow += target > speedNow ? step : -step;
    playPos += speedNow;
    playTick++;
    if (playPos >= sampleCount - 1) {
      playPos = sampleCount - 1;
      endPause = true;
      endPauseTicks = 0;
      playEndMs = millis();
    }
    for (int j = 0; j < N; j++) writeAngle(j, pathAngle(j, playPos));
    int gi = (int)(playPos + 0.5f);
    gripTarget = gripLimit(gripSamples[min(gi, sampleCount - 1)]);
    curCmdPos = playPos;
    curCmdTick = playTick;
  } else {
    if (++endPauseTicks * SAMPLE_MS >= END_PAUSE_MS) finishCycle();
  }
}

// ---------------- actions ----------------
bool armBusy() { return mode == MOVING || mode == PLAYING || mode == CALIBRATING || mode == AI_LEARNING; }

void calAbort() {                    // calibration interrupted: keep the previous one
  if (mode == CALIBRATING || (mode == MOVING && afterMove == CALIBRATING)) {
    memcpy(calRawLow, calBackLow, sizeof(calRawLow));
    memcpy(calRawHigh, calBackHigh, sizeof(calRawHigh));
    Out.println("Calibration cancelled: previous calibration kept.");
  }
}

void stopHold() {
  calAbort();
  aiCancel();
  limitsOn = true;
  mode = IDLE;
  Out.println("STOP. Holding position.");
}

void stopRelease() {
  calAbort();
  aiCancel();
  limitsOn = true;
  releaseArm();
  gripRelease();
  mode = IDLE;
  Out.println("STOP. All servos released (gripper too).");
}

void startRecording(int slot, const char* name) {
  if (!calibrated()) { Out.println("Calibrate first (hold REC 3 s)."); return; }
  if (isLocked(slot)) {
    Out.printf("Routine %d \"%s\" is protected: unprotect it on the panel (or send u) to record over it.\n",
               slot + 1, routines[slot].name);
    return;
  }
  if (slot != cur) { cur = slot; saveSettings(); }
  cleanName(name, recName, slot);
  releaseArm();
  gripAttach();
  sampleCount = 0;
  aiReady = false;
  mode = RECORDING;
  Out.printf("Recording \"%s\" into routine %d... (REC again to stop, max 30 s)\n", recName, slot + 1);
}

void stopRecording() {
  mode = IDLE;
  if (sampleCount < MIN_SAMPLES) {
    Out.println("Too short (< 0.5 s): NOT saved.");
    if (!routines[cur].used || !loadRoutine(cur)) { sampleCount = 0; aiReady = false; }
    return;
  }
  Out.print("Stopped. "); Out.print(sampleCount * SAMPLE_MS / 1000.0, 1); Out.println(" s.");
  if (saveRoutine(cur, recName)) {
    makeSmooth();
    aiReady = false;
    aiModel.magic = 0;
    Out.println("New routine: the AI is paused for it until you train it (hold GRIP 2 s).");
  }
}

void startCalibration() {
  if (!POT_COUPLED) { Out.println("Knob mode: no calibration needed."); return; }
  Out.println("Calibrating (10 and 170 deg per joint). Keep hands clear.");
  limitsOn = false;
  for (int j = 0; j < N; j++) attachHolding(j);
  memcpy(calBackLow, calRawLow, sizeof(calRawLow));
  memcpy(calBackHigh, calRawHigh, sizeof(calRawHigh));
  calJoint = 0;
  calStep = 1;
  Out.print("  "); Out.println(NAMES[calJoint]);
  startMoveOne(calJoint, CAL_LOW, CALIBRATING, false);
}

void setSpeed(float s) {
  speedSet = constrain(roundf(s * 10) / 10.0f, SPEED_MIN, SPEED_MAX);
  saveSettings();
  Out.printf("Speed %.1fx\n", speedSet);
}

void setLoop(bool on, int n) {
  loopOn = on;
  loopCount = constrain(n, 0, MAX_LOOPS);
  if (mode == PLAYING || mode == MOVING) if (!aiCollecting && cycleNum > 0) cycleTotal = loopOn ? loopCount : 1;
  saveSettings();
  if (!loopOn) Out.println("Loop OFF");
  else if (loopCount == 0) Out.println("Loop ON: until STOP");
  else Out.printf("Loop ON: %d cycles\n", loopCount);
}

// ---------------- input handling ----------------
void handleButtons() {
  BtnEvent eg = updateBtn(bGrip, mode == IDLE ? LONG_GRIP_MS : 0);
  BtnEvent er = updateBtn(bRec,  LONG_REC_MS);
  BtnEvent ep = updateBtn(bPlay, LONG_PLAY_MS);

  if (armBusy()) {
    if (eg == EV_PRESS || er == EV_PRESS || ep == EV_PRESS) {
      if (eg == EV_PRESS) bGrip.consumed = true;
      if (er == EV_PRESS) bRec.consumed  = true;
      if (ep == EV_PRESS) bPlay.consumed = true;
      stopHold();
    }
    return;
  }

  if (mode == RECORDING) {
    if (eg == EV_PRESS) { bGrip.consumed = true; gripToggle(); }
    if (er == EV_PRESS) { bRec.consumed = true; stopRecording(); }
    return;
  }

  if (eg == EV_SHORT) gripToggle();
  if (eg == EV_LONG)  aiStartTraining();
  if (er == EV_SHORT) startRecording(cur, routines[cur].name);
  if (er == EV_LONG)  startCalibration();
  if (ep == EV_SHORT) startPlayback();
  if (ep == EV_LONG)  goHome(false);
}

void handleSerial() {
  if (!Serial.available()) return;
  char c = tolower(Serial.read());

  if (c == 'x') { stopRelease(); return; }
  if (c == 'm') { monitorOn = !monitorOn; return; }
  if (c == 'v') {
    plotJoint = plotJoint >= N - 1 ? -1 : plotJoint + 1;
    if (plotJoint >= 0) Out.printf("Serial Plotter: %s (send v for the next joint)\n", NAMES[plotJoint]);
    else Out.println("Serial Plotter off.");
    return;
  }
  if (c == '+' || c == '-') { setSpeed(speedSet + (c == '+' ? 0.1f : -0.1f)); return; }
  if (c == 'n') { setLoop(!loopOn, loopCount); return; }
  if (c == 'o' || c == 'k' || c == 'g') {
    if (mode == PLAYING) { Out.println("Playing: gripper follows the recording."); return; }
    if (c == 'o') gripSet(GRIP_OPEN);
    else if (c == 'k') gripSet(GRIP_CLOSED);
    else gripToggle();
    return;
  }
  if (armBusy() || mode == RECORDING) {
    if (c == 's' && mode == RECORDING) { stopRecording(); return; }
    if (strchr("rpchlaideu12345", c)) Out.println("Busy. Send x or press a button.");
    return;
  }
  if (c >= '1' && c < '1' + NUM_ROUTINES) { selectRoutine(c - '1'); return; }
  switch (c) {
    case 'l':
      if (POT_COUPLED) { Out.println("Live mode is for loose pots only."); break; }
      for (int j = 0; j < N; j++) attachHolding(j);
      mode = LIVE;
      break;
    case 'r': startRecording(cur, routines[cur].name); break;
    case 's': if (mode == LIVE) mode = IDLE; break;
    case 'p': startPlayback(); break;
    case 'c': startCalibration(); break;
    case 'h': goHome(false); break;
    case 'a': aiStartTraining(); break;
    case 'd': if (logBuf) writeTraceCsv(Serial); else Out.println("No replay logged yet."); break;
    case 'e': writeCyclesCsv(Serial); break;
    case 'u':
      if (!routines[cur].used) { Out.println("This slot is empty."); break; }
      setLock(cur, !routines[cur].locked);
      Out.printf("Routine %d %s.\n", cur + 1, routines[cur].locked ? "protected" : "NOT protected: it can be recorded over or deleted");
      break;
    case 'i':
      if (!aiReady) { Out.println("No AI model for this routine: hold GRIP 2 s (or send a)."); break; }
      aiWatch = !aiWatch;
      aiPrintModel();
      break;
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
    case AI_LEARNING: on = (now % 500) >= 100; break;
    default:
      if (aiStopAt != 0 && now - aiStopAt < 5000) { unsigned long t = now % 1000; on = t < 450 && (t % 150) < 75; }
      else if (!calibrated()) { unsigned long t = now % 1000; on = (t < 80) || (t > 200 && t < 280); }
      else if (aiWatch && aiKnowsRoutine()) on = (now % 2000) < 300;
      else on = (now % 2000) < 60;
  }
  digitalWrite(LED_PIN, on ? HIGH : LOW);
}

void printStatus() {
  for (int j = 0; j < N; j++) {
    int raw = readRaw(j);
    Out.print(NAMES[j]); Out.print(" ");
    Out.print(raw); Out.print("/");
    Out.print(rawToAngle(j, raw), 1); Out.print("deg  ");
  }
  Out.print("GRIP "); Out.println(gripIsClosed() ? "closed" : "open");
}

// ---------------- web panel ----------------
class ChunkOut : public Print {      // streams a long CSV in 1 kB pieces
 public:
  size_t write(uint8_t c) override { buf_[n_++] = (char)c; if (n_ == sizeof(buf_)) flush(); return 1; }
  size_t write(const uint8_t* b, size_t n) override { for (size_t i = 0; i < n; i++) write(b[i]); return n; }
  void flush() { if (n_) { server.sendContent(buf_, n_); n_ = 0; } }
 private:
  char buf_[1024];
  size_t n_ = 0;
};

void jsonStr(String& s, const char* v) {
  s += '"';
  for (; *v; v++) {
    char c = *v;
    if (c == '"' || c == '\\') { s += '\\'; s += c; }
    else if ((uint8_t)c < 0x20) s += ' ';
    else s += c;
  }
  s += '"';
}

void jsonNum(String& s, float v, int dec) {
  if (isnan(v) || isinf(v)) { s += "null"; return; }
  char b[24];
  snprintf(b, sizeof(b), "%.*f", dec, v);
  s += b;
}

void jsonArr(String& s, const float* v, int n, int dec) {
  s += '[';
  for (int i = 0; i < n; i++) { if (i) s += ','; jsonNum(s, v[i], dec); }
  s += ']';
}

const char* modeKey() {
  switch (mode) {
    case RECORDING:   return "rec";
    case LIVE:        return "live";
    case MOVING:      return aiCollecting ? "train" : "move";
    case PLAYING:     return aiCollecting ? "train" : "play";
    case CALIBRATING: return "calib";
    case AI_LEARNING: return "learn";
    default:          return "idle";
  }
}

void apiPoll() {
  uint32_t since = server.hasArg("since") ? strtoul(server.arg("since").c_str(), nullptr, 10) : 0;
  uint32_t ls    = server.hasArg("ls")    ? strtoul(server.arg("ls").c_str(), nullptr, 10) : 0;
  String s;
  s.reserve(4096);
  s += "{\"mode\":\""; s += modeKey(); s += '"';
  s += ",\"cal\":"; s += calibrated() ? "true" : "false";
  s += ",\"sel\":"; s += cur;
  s += ",\"n\":"; s += sampleCount;
  s += ",\"routines\":[";
  for (int i = 0; i < NUM_ROUTINES; i++) {
    const RoutineInfo& r = routines[i];
    if (i) s += ',';
    s += "{\"u\":"; s += r.used ? "true" : "false";
    s += ",\"name\":"; jsonStr(s, mode == RECORDING && i == cur ? recName : r.name);
    s += ",\"s\":"; jsonNum(s, r.count * SAMPLE_MS / 1000.0f, 1);
    s += ",\"ai\":"; s += r.aiTrained ? "true" : "false";
    s += ",\"lk\":"; s += r.locked ? "true" : "false";
    s += '}';
  }
  s += "],\"recS\":"; jsonNum(s, mode == RECORDING ? sampleCount * SAMPLE_MS / 1000.0f : 0, 1);
  s += ",\"speed\":"; jsonNum(s, speedSet, 1);
  s += ",\"speedNow\":"; jsonNum(s, speedNow, 2);
  s += ",\"loop\":"; s += loopOn ? "true" : "false";
  s += ",\"loopN\":"; s += loopCount;
  s += ",\"cycle\":"; s += cycleNum;
  s += ",\"cycleTotal\":"; s += cycleTotal;
  s += ",\"prog\":"; jsonNum(s, (mode == PLAYING && sampleCount > 1) ? playPos / (sampleCount - 1) : 0, 3);
  float a[N];
  bool moving = mode == MOVING || mode == PLAYING;
  for (int j = 0; j < N; j++) a[j] = moving ? measNow[j] : rawToAngle(j, readRaw(j));
  s += ",\"meas\":"; jsonArr(s, a, N, 1);
  s += ",\"jcal\":[";
  for (int j = 0; j < N; j++) { if (j) s += ','; s += jointCalibrated(j) ? "true" : "false"; }
  s += "],\"raw\":[";
  for (int j = 0; j < N; j++) { if (j) s += ','; s += moving ? 0 : readRaw(j); }
  s += ']';
  s += ",\"cmd\":"; jsonArr(s, currentAngle, N, 1);
  s += ",\"grip\":\""; s += gripIsClosed() ? "closed" : "open"; s += '"';
  s += ",\"lim\":["; jsonArr(s, JOINT_MIN, N, 0); s += ','; jsonArr(s, JOINT_MAX, N, 0); s += ']';

  // AI
  s += ",\"ai\":{\"ready\":"; s += aiKnowsRoutine() ? "true" : "false";
  s += ",\"watch\":"; s += aiWatch ? "true" : "false";
  s += ",\"armed\":"; s += aiRunArmed ? "true" : "false";
  s += ",\"collect\":"; s += aiCollecting ? "true" : "false";
  s += ",\"run\":"; s += aiCollecting ? aiRunId + 1 : 0;
  s += ",\"runs\":"; s += AI_TRAIN_RUNS;
  s += ",\"runSpeed\":"; jsonNum(s, playSpeedFixed, 1);
  s += ",\"epoch\":"; s += mode == AI_LEARNING ? aiTrainer.epoch : 0;
  s += ",\"epochs\":"; s += armai::kEpochs;
  s += ",\"trainS\":"; jsonNum(s, aiLastTrainS, 1);
  s += ",\"curve\":[";
  for (int i = 0; i < aiCurveN; i++) {
    if (i) s += ',';
    s += '['; s += aiCurve[i].epoch; s += ','; jsonNum(s, aiCurve[i].train, 4);
    s += ','; jsonNum(s, aiCurve[i].val, 4); s += ']';
  }
  s += "],\"model\":";
  if (aiKnowsRoutine()) {
    s += "{\"rmsRaw\":"; jsonArr(s, aiModel.rmsRaw, N, 2);
    s += ",\"rmsRes\":"; jsonArr(s, aiModel.rmsRes, N, 2);
    s += ",\"limNo\":";  jsonArr(s, aiModel.limitNoAi, N, 2);
    s += ",\"lim\":";    jsonArr(s, aiModel.limit, N, 2);
    s += '}';
  } else s += "null";
  s += ",\"stop\":{\"seq\":"; s += aiStopSeq;
  s += ",\"j\":"; s += aiStopJoint;
  s += ",\"dev\":"; jsonNum(s, aiStopDev, 1);
  s += ",\"lim\":"; jsonNum(s, aiStopLim, 1);
  s += "}}";

  // cycles (number only; the table is fetched when it changes)
  s += ",\"cycles\":"; s += cycleCount;
  s += ",\"logN\":"; s += logN;
  s += ",\"logFull\":"; s += logFull ? "true" : "false";

  // live points newer than "since"
  s += ",\"liveSeq\":"; s += liveSeq;
  s += ",\"live\":[";
  uint32_t from = liveSeq > LIVE_RING - 1 ? liveSeq - (LIVE_RING - 1) : 1;
  if (since + 1 > from) from = since + 1;
  bool first = true;
  for (uint32_t q = from; q <= liveSeq; q++) {
    const LivePt& p = live[q % LIVE_RING];
    if (p.seq != q) continue;
    if (!first) s += ',';
    first = false;
    s += '['; s += p.seq; s += ','; s += p.flags;
    for (int j = 0; j < N; j++) { s += ','; s += p.e[j]; }
    for (int j = 0; j < N; j++) { s += ','; s += p.eh[j]; }
    for (int j = 0; j < N; j++) { s += ','; s += p.lim[j]; }
    s += ']';
  }
  s += ']';

  // console lines newer than "ls"
  s += ",\"logSeq\":"; s += Out.seq;
  s += ",\"lines\":[";
  uint32_t l0 = Out.seq > (uint32_t)Tee::kLines ? Out.seq - Tee::kLines : 0;
  if (ls > l0) l0 = ls;
  for (uint32_t q = l0; q < Out.seq; q++) { if (q > l0) s += ','; jsonStr(s, Out.lines[q % Tee::kLines]); }
  s += "]}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}

void apiCycles() {
  String s;
  s.reserve(200 + cycleCount * 160);
  s += "[";
  for (int i = 0; i < cycleCount; i++) {
    const Cycle& c = cycles[i];
    if (i) s += ',';
    s += "{\"n\":"; s += c.n;
    s += ",\"sp\":"; jsonNum(s, c.speed, 1);
    s += ",\"t\":"; jsonNum(s, c.cycleS, 2);
    s += ",\"tp\":"; jsonNum(s, c.playS, 2);
    s += ",\"rms\":"; jsonArr(s, c.rms, N, 2);
    float pk = -1;
    for (int j = 0; j < N; j++) pk = fmaxf(pk, c.aiPeak[j]);
    s += ",\"pk\":"; jsonNum(s, pk >= 0 ? pk : NAN, 2);
    s += ",\"end\":"; jsonArr(s, c.endMeas, N, 1);
    s += '}';
  }
  s += "]";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}

void reply(bool ok, const char* msg) {
  server.send(ok ? 200 : 409, "text/plain", msg);
}

void apiCmd() {
  String c = server.arg("c");
  if (c == "stop") { if (armBusy() || aiCollecting) stopHold(); else if (mode == RECORDING) stopRecording(); return reply(true, "ok"); }
  if (c == "recstop") { if (mode == RECORDING) stopRecording(); return reply(true, "ok"); }
  if (c == "grip") {
    if (mode == PLAYING) return reply(false, "Durante la reproduccion el gripper sigue la rutina.");
    gripToggle(); return reply(true, "ok");
  }
  if (c == "watch") {
    if (!aiReady) return reply(false, "No hay modelo de IA para esta rutina.");
    aiWatch = !aiWatch; aiPrintModel(); return reply(true, "ok");
  }
  if (armBusy() || mode == RECORDING) return reply(false, "El brazo esta ocupado. Pulsa STOP primero.");
  if (mode == LIVE) mode = IDLE;
  if (c == "play")  { startPlayback(); return reply(true, "ok"); }
  if (c == "home")  { goHome(false); return reply(true, "ok"); }
  if (c == "train") { aiStartTraining(); return reply(true, "ok"); }
  if (c == "calib") { startCalibration(); return reply(true, "ok"); }
  reply(false, "Orden desconocida.");
}

int argSlot() {
  if (!server.hasArg("i")) return -1;
  int i = server.arg("i").toInt();
  return (i >= 0 && i < NUM_ROUTINES) ? i : -1;
}

void apiSelect() {
  int i = argSlot();
  if (i < 0) return reply(false, "Rutina invalida.");
  if (mode != IDLE) return reply(false, "El brazo esta ocupado.");
  selectRoutine(i);
  reply(true, "ok");
}

void apiRecord() {
  int i = argSlot();
  if (i < 0) return reply(false, "Rutina invalida.");
  if (mode != IDLE && mode != LIVE) return reply(false, "El brazo esta ocupado.");
  if (!calibrated()) return reply(false, "Primero calibra (mantener REC 3 s).");
  if (isLocked(i)) return reply(false, "Esa rutina esta protegida. Desprotegela primero (candado).");
  mode = IDLE;
  startRecording(i, server.arg("name").c_str());
  reply(true, "ok");
}

void apiRename() {
  int i = argSlot();
  if (i < 0 || !routines[i].used) return reply(false, "Esa rutina esta vacia.");
  if (mode == RECORDING) return reply(false, "Termina la grabacion primero.");
  reply(renameRoutine(i, server.arg("name").c_str()), "ok");
}

void apiDelete() {
  int i = argSlot();
  if (i < 0) return reply(false, "Rutina invalida.");
  if (mode != IDLE) return reply(false, "El brazo esta ocupado.");
  if (isLocked(i)) return reply(false, "Esa rutina esta protegida. Desprotegela primero (candado).");
  reply(deleteRoutine(i), "No se pudo borrar.");
}

void apiLock() {
  int i = argSlot();
  if (i < 0 || !routines[i].used) return reply(false, "Esa rutina esta vacia.");
  setLock(i, server.arg("on") == "1");
  Out.printf("Routine %d %s.\n", i + 1, routines[i].locked ? "protected" : "NOT protected");
  reply(true, "ok");
}

void apiSpeed() {
  if (!server.hasArg("v")) return reply(false, "falta v");
  setSpeed(server.arg("v").toFloat());
  reply(true, "ok");
}

void apiLoop() {
  setLoop(server.arg("on") == "1", server.hasArg("n") ? server.arg("n").toInt() : loopCount);
  reply(true, "ok");
}

void sendCsv(const char* file, CsvGen gen) {
  if (armBusy() || mode == RECORDING) {
    server.send(409, "text/plain", "Espera a que el brazo este quieto para descargar.");
    return;
  }
  char cd[80];
  snprintf(cd, sizeof(cd), "attachment; filename=\"%s\"", file);
  server.sendHeader("Content-Disposition", cd);
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, strstr(file, ".h") ? "text/plain" : "text/csv", "");
  ChunkOut o;
  gen(o);
  o.flush();
  server.sendContent("");            // end of the chunked reply
}

void csvTrace(Print& o)  { if (logBuf) writeTraceCsv(o); else o.print("no replay logged yet\n"); }
void csvCycles(Print& o) { writeCyclesCsv(o); }
void csvAi(Print& o)     { writeAiCsv(o); }
void hSaved(Print& o)    { writeSavedHeader(o); }

void setupWeb() {
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(AP_SSID, AP_PASS)) { Out.println("Wi-Fi: could not start the access point."); return; }
  WiFi.setTxPower(WIFI_POWER_8_5dBm);   // enough for a classroom, fewer current peaks
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", WEB_PAGE); });
  server.on("/logo.webp", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "max-age=86400");
    server.send_P(200, "image/webp", (const char*)LOGO_WEBP, sizeof(LOGO_WEBP));
  });
  server.on("/api/poll",   HTTP_GET, apiPoll);
  server.on("/api/cycles", HTTP_GET, apiCycles);
  server.on("/api/cmd",    HTTP_GET, apiCmd);
  server.on("/api/select", HTTP_GET, apiSelect);
  server.on("/api/record", HTTP_GET, apiRecord);
  server.on("/api/rename", HTTP_GET, apiRename);
  server.on("/api/delete", HTTP_GET, apiDelete);
  server.on("/api/speed",  HTTP_GET, apiSpeed);
  server.on("/api/loop",   HTTP_GET, apiLoop);
  server.on("/trace.csv",  HTTP_GET, []() { sendCsv("trace.csv", csvTrace); });
  server.on("/cycles.csv", HTTP_GET, []() { sendCsv("cycles.csv", csvCycles); });
  server.on("/ai.csv",     HTTP_GET, []() { sendCsv("ai.csv", csvAi); });
  server.on("/api/lock",   HTTP_GET, apiLock);
  server.on("/RutinasGuardadas.h", HTTP_GET, []() { sendCsv("RutinasGuardadas.h", hSaved); });
  server.onNotFound([]() { server.sendHeader("Location", "/"); server.send(302, "text/plain", ""); });
  server.begin();
  webOn = true;
  Out.printf("Wi-Fi \"%s\" (password %s): open http://%s\n", AP_SSID, AP_PASS, WiFi.softAPIP().toString().c_str());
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
  releaseArm();

  gripAngle = gripTarget = GRIP_OPEN;
  gripAttach();

  Out.println();
  Out.println("ArmStandalone_AI ready.");
  fsOk = LittleFS.begin(true);
  if (!fsOk) Out.println("LittleFS failed: routines won't be saved (Partition Scheme?).");
  loadSettings();
  scanRoutines();
  migrateOldRecording();
  restoreSavedRoutines();
  selectRoutine(cur);
  if (WEB_ENABLED) setupWeb();
  Out.println("Buttons: GRIP (hold 2 s = AI training) | REC (hold 3 s = calibrate) | PLAY (hold 1.5 s = home)");
}

void loop() {
  if (webOn) server.handleClient();
  handleSerial();
  handleButtons();

  unsigned long now = millis();
  updateLed(now);
  if (now - lastTick < SAMPLE_MS) return;
  lastTick = now;
  tickCount++;

  if (mode == MOVING || mode == PLAYING) for (int j = 0; j < N; j++) measNow[j] = rawToAngle(j, readRaw(j));
  aiObserve();                       // pots vs AI expectation (may stop the arm)
  if (mode == PLAYING) logRow();
  curCmdPos = -1;

  switch (mode) {
    case RECORDING:
      for (int j = 0; j < N; j++) samples[sampleCount][j] = readRaw(j);
      gripSamples[sampleCount] = (uint8_t)round(gripTarget);
      sampleCount++;
      if (sampleCount >= MAX_SAMPLES) {
        Out.println("Memory full (30 s).");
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
      moveTick++;
      float s = trapezoid(moveTick * SAMPLE_MS / 1000.0f, moveDur);
      for (int j = 0; j < N; j++) writeAngle(j, moveFrom[j] + (moveTarget[j] - moveFrom[j]) * s);
      if (s >= 1.0f) {
        if (releaseAfterMove) { releaseArm(); Out.println("Done. Arm released."); }
        mode = afterMove;
        if (mode == PLAYING) {
          playPos = 0; playTick = 0; endPause = false;
          speedNow = playSpeedFixed > 0 ? playSpeedFixed : speedSet;
          playStartMs = millis();
          if (!aiCollecting && cycleTotal == 1) Out.println("Playing...");
        }
        if (mode == CALIBRATING) calTimer = now;
      }
      break;
    }

    case PLAYING:
      playTickStep();
      break;

    case CALIBRATING:
      if (now - calTimer >= CAL_SETTLE_MS) {
        if (calStep == 1) {
          calRawLow[calJoint] = readRaw(calJoint);
          calStep = 2;
          startMoveOne(calJoint, CAL_HIGH, CALIBRATING, false);
        } else {
          calRawHigh[calJoint] = readRaw(calJoint);
          Out.print("    raw at 10: "); Out.print(calRawLow[calJoint]);
          Out.print(" | at 170: ");     Out.println(calRawHigh[calJoint]);
          if (!jointCalibrated(calJoint)) Out.println("    WARNING: pot barely moved.");
          calJoint++;
          if (calJoint < N) {
            calStep = 1;
            Out.print("  "); Out.println(NAMES[calJoint]);
            float t[N];
            for (int j = 0; j < N; j++) t[j] = currentAngle[j];
            t[calJoint - 1] = HOME_ANGLE;
            t[calJoint] = CAL_LOW;
            startMove(t, CALIBRATING, false);
          } else {
            if (calibrated()) {
              saveCalibration();
              aiForgetAll();
              Out.println("AI models cleared (new calibration): retrain each routine (hold GRIP 2 s).");
              if (sampleCount > 0) makeSmooth();
            }
            else {
              Out.print("Calibration FAILED for:");
              for (int j = 0; j < N; j++) if (!jointCalibrated(j)) Out.printf(" %s", NAMES[j]);
              Out.println(". Its pot barely changed between 10 and 170 deg: check the wire from the pot's middle pin");
              Out.println("  to the ESP32 and that the pot turns with the servo shaft. NOT saved; previous calibration kept.");
              memcpy(calRawLow, calBackLow, sizeof(calRawLow));
              memcpy(calRawHigh, calBackHigh, sizeof(calRawHigh));
            }
            limitsOn = true;
            goHome(false);
          }
        }
      }
      break;

    case AI_LEARNING:
      aiLearnStep();
      break;

    case IDLE:
      aiRunArmed = false;
      if (aiCollecting) {
        if (aiRunsStarted < AI_TRAIN_RUNS) aiNextRun();
        else aiBeginLearning();
      }
      break;
  }

  lastCmdPos = curCmdPos;            // what was commanded this tick (logged next tick)
  lastCmdTick = curCmdTick;
  for (int j = 0; j < N; j++) lastCmd[j] = currentAngle[j];
  aiPushHistory();
  gripUpdate();

  if (monitorOn && tickCount % 10 == 0 && (mode == IDLE || mode == RECORDING || mode == LIVE)) printStatus();
}
