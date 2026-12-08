/*
  ArmAI.h - on-device AI for the teach-by-demonstration arm (Project 8).

  WHAT IT DOES
    A small neural network (multilayer perceptron 13 -> 16 -> 4) learns how each
    joint NORMALLY follows its command: servo lag, gravity load that depends on the
    pose, gear play, pot non-linearity. It is trained ON THE ESP32 (no laptop) from a
    few clean replays of a recorded routine.

    During every replay the ESP32 compares, 50 times per second,
        measured error  = pot angle - commanded angle
        expected error  = what the network predicts for this pose and motion
    If  |measured - expected|  stays above a learned limit for 4 ticks (80 ms),
    something is blocking or pushing the arm (collision) -> the sketch stops it.
    This is the same idea industrial collaborative robots use (model-based collision
    detection); here the model is learned instead of derived by hand.

  NETWORK
    inputs (13): for each of the 4 joints: commanded angle, velocity, acceleration
                 (from the last 3 commands) + gripper angle. Standardised (z-score).
    hidden (16): tanh
    outputs (4): expected tracking error of each joint (deg), linear
    training   : mean squared error, Adam, mini-batches of 16, 80 epochs,
                 last clean replay kept apart for validation (best epoch is kept).
    alarm limit: per joint, 1.5 x the worst SUSTAINED residual seen in the clean
                 replays (never below 3 deg). The sketch runs them at different
                 speeds, so the limit covers the speed slider. If the current motion is
                 outside the range seen while learning, the limit is widened
                 (the network "knows it does not know").

  Plain C++ with no Arduino calls, so the same file is tested on a PC.
*/
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

namespace armai {

// ---------------- sizes ----------------
const int kJ   = 4;             // arm joints
const int kIn  = 3 * kJ + 1;    // network inputs
const int kHid = 16;            // hidden neurons
const int kOut = kJ;            // network outputs
const uint32_t kMagic = 0x41524D32;   // "ARM2": marks a valid saved model

// ---------------- training / alarm settings ----------------
const int   kEpochs       = 80;
const int   kBatch        = 16;
const float kLearnRate    = 0.003f;
const int   kEvalEvery    = 5;      // check the validation loss every 5 epochs
const int   kPersistTicks = 4;      // residual must stay above the limit 4 ticks (80 ms)
const float kMargin       = 1.5f;   // limit = 1.5 x worst sustained residual in validation
const float kMinLimitDeg  = 3.0f;   // limit never below this (pot noise)
const float kNoveltyGain  = 0.5f;   // limit grows 50 % per std the input is outside the training range
const float kNoveltyMax   = 3.0f;   // ... up to 3 x the learned limit

// ---------------- data types ----------------
struct Net {                    // all weights, 292 floats
  float W1[kHid][kIn];
  float b1[kHid];
  float W2[kOut][kHid];
  float b2[kOut];
};
const int kParams = sizeof(Net) / sizeof(float);

struct Model {                  // everything saved to flash (~1.5 kB)
  uint32_t magic;
  uint32_t routine;                   // fingerprint of the routine it learned from (set by the sketch)
  Net   net;
  float xMean[kIn], xInvStd[kIn];     // input standardisation (xInvStd = 0: input not used)
  float xLo[kIn], xHi[kIn];           // range of each input seen while learning
  float yMean[kOut], yStd[kOut];      // output scaling
  float limit[kOut];                  // alarm limit per joint (deg)
  float limitNoAi[kOut];              // limit a plain fixed-threshold detector would need (deg)
  float rmsRaw[kOut];                 // validation: RMS tracking error (minus its average)
  float rmsRes[kOut];                 // validation: RMS error left after the AI prediction
};

struct Sample {                 // one 20 ms tick of a clean replay, 20 bytes in RAM
  int16_t u[kJ];                // commanded angle at the previous tick, 0.01 deg
  int16_t e[kJ];                // measured - commanded, 0.01 deg
  uint8_t grip;                 // gripper angle, deg
  uint8_t run;                  // which clean replay (0, 1, 2 ...)
  uint8_t seg;                  // logged ticks since the motion started (saturates at 255)
  uint8_t spare;
};

// ---------------- small helpers ----------------
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

inline int16_t toCenti(float v) {
  return (int16_t)lroundf(clampf(v * 100.0f, -32000.0f, 32000.0f));
}

// raw inputs from the last 3 commands (u0 newest) and the gripper angle
inline void makeFeatures(const float u0[kJ], const float u1[kJ], const float u2[kJ],
                         float grip, float x[kIn]) {
  for (int j = 0; j < kJ; j++) {
    x[3 * j]     = u0[j];                        // angle (deg)
    x[3 * j + 1] = u0[j] - u1[j];                // velocity (deg per tick)
    x[3 * j + 2] = u0[j] - 2.0f * u1[j] + u2[j]; // acceleration (deg per tick^2)
  }
  x[kIn - 1] = grip;
}

// z-score of each input. Inputs are first clipped to the range seen while learning,
// so the network never has to guess far outside what it was taught.
inline void standardise(const Model& m, const float xr[kIn], float x[kIn]) {
  for (int k = 0; k < kIn; k++)
    x[k] = (clampf(xr[k], m.xLo[k], m.xHi[k]) - m.xMean[k]) * m.xInvStd[k];
}

// how far (in standard deviations) the current motion is outside what the network saw
// while learning. 0 = familiar motion.
inline float novelty(const Model& m, const float xr[kIn]) {
  float worst = 0;
  for (int k = 0; k < kIn; k++) {
    float out = fmaxf(xr[k] - m.xHi[k], m.xLo[k] - xr[k]);
    if (out > 0) worst = fmaxf(worst, out * m.xInvStd[k]);
  }
  return worst;
}

// network: standardised inputs -> hidden (tanh) -> standardised outputs
inline void forward(const Net& n, const float x[kIn], float h[kHid], float y[kOut]) {
  for (int i = 0; i < kHid; i++) {
    float s = n.b1[i];
    for (int k = 0; k < kIn; k++) s += n.W1[i][k] * x[k];
    h[i] = tanhf(s);
  }
  for (int o = 0; o < kOut; o++) {
    float s = n.b2[o];
    for (int i = 0; i < kHid; i++) s += n.W2[o][i] * h[i];
    y[o] = s;
  }
}

// expected tracking error (deg) for raw inputs xr
inline void predict(const Model& m, const float xr[kIn], float errHat[kOut]) {
  float x[kIn], h[kHid], y[kOut];
  standardise(m, xr, x);
  forward(m.net, x, h, y);
  for (int o = 0; o < kOut; o++) errHat[o] = m.yMean[o] + m.yStd[o] * y[o];
}

// ---------------- collision detector (runs every tick during playback) ----------------
struct Detector {
  float ring[kPersistTicks][kJ];
  int   filled = 0, pos = 0;
  float peak[kJ];               // highest sustained score this run (1.0 = alarm)
  float widen = 1.0f;           // current limit multiplier (1 = familiar motion)

  Detector() { resetPeak(); }
  void restart() { filled = 0; pos = 0; }                    // a new motion starts
  void resetPeak() { for (int j = 0; j < kJ; j++) peak[j] = 0; }

  // e = measured - commanded (deg). residual = e - expected (deg).
  // Returns the joint that tripped the alarm, or -1.
  int update(const Model& m, const float u0[kJ], const float u1[kJ], const float u2[kJ],
             float grip, const float e[kJ], float residual[kJ]) {
    float xr[kIn], eh[kOut];
    makeFeatures(u0, u1, u2, grip, xr);
    predict(m, xr, eh);
    // unfamiliar motion -> the AI is less sure -> it tolerates more
    widen = fminf(kNoveltyMax, 1.0f + kNoveltyGain * novelty(m, xr));
    for (int j = 0; j < kJ; j++) {
      residual[j] = e[j] - eh[j];
      ring[pos][j] = fabsf(residual[j]) / (m.limit[j] * widen);
    }
    pos = (pos + 1) % kPersistTicks;
    if (filled < kPersistTicks) filled++;
    if (filled < kPersistTicks) return -1;

    int trip = -1;
    float worst = 1.0f;
    for (int j = 0; j < kJ; j++) {
      float sustained = ring[0][j];
      for (int t = 1; t < kPersistTicks; t++) sustained = fminf(sustained, ring[t][j]);
      if (sustained > peak[j]) peak[j] = sustained;
      if (sustained > worst) { worst = sustained; trip = j; }
    }
    return trip;
  }
};

// ---------------- trainer (collects clean replays, then learns) ----------------
class Trainer {
 public:
  int   epoch = 0;              // finished epochs
  int   bestEpoch = 0;
  float trainLoss = 0, valLoss = 0, bestVal = 1e30f;
  int   nTrain = 0, nVal = 0;
  bool  usedValidation = false;

  // reserve RAM for up to `capacity` ticks; asks for less if RAM is short. Returns what it got.
  int begin(int capacity) {
    end();
    while (capacity >= 300) {
      buf_ = (Sample*)malloc(sizeof(Sample) * capacity);
      idx_ = (uint16_t*)malloc(sizeof(uint16_t) * capacity);
      if (buf_ && idx_) { cap_ = capacity; n_ = 0; return cap_; }
      end();
      capacity = capacity * 3 / 4;
    }
    return 0;
  }

  void end() {
    free(buf_); free(idx_);
    buf_ = nullptr; idx_ = nullptr; cap_ = 0; n_ = 0;
  }

  int  size() const { return n_; }
  int  capacity() const { return cap_; }
  bool full() const { return n_ >= cap_; }

  bool add(const float u0[kJ], const float e[kJ], float grip, int run, int seg) {
    if (n_ >= cap_) return false;
    Sample& s = buf_[n_++];
    for (int j = 0; j < kJ; j++) { s.u[j] = toCenti(u0[j]); s.e[j] = toCenti(e[j]); }
    s.grip  = (uint8_t)clampf(grip + 0.5f, 0, 255);
    s.run   = (uint8_t)run;
    s.seg   = (uint8_t)(seg > 255 ? 255 : seg);
    s.spare = 0;
    return true;
  }

  // split train / validation, compute standardisation, initialise the network.
  // Returns false if there is too little data.
  bool prepare(Model& m, uint32_t seed) {
    int lastRun = -1;
    for (int k = 0; k < n_; k++) if (usable(k) && buf_[k].run > lastRun) lastRun = buf_[k].run;
    valRun_ = lastRun > 0 ? lastRun : -1;          // last replay = validation (if 2+ replays)
    nTrain = nVal = 0;
    for (int k = 0; k < n_; k++) if (usable(k) && buf_[k].run != valRun_) idx_[nTrain++] = (uint16_t)k;
    for (int k = 0; k < n_; k++) if (usable(k) && buf_[k].run == valRun_) idx_[nTrain + nVal++] = (uint16_t)k;
    if (nTrain < 100) return false;

    // standardisation from the training part only
    double sx[kIn] = {0}, sxx[kIn] = {0}, sy[kOut] = {0}, syy[kOut] = {0};
    for (int k = 0; k < kIn; k++) { m.xLo[k] = 1e30f; m.xHi[k] = -1e30f; }
    for (int i = 0; i < nTrain; i++) {
      float xr[kIn], e[kOut];
      rawSample(idx_[i], xr, e);
      for (int k = 0; k < kIn; k++) {
        sx[k] += xr[k]; sxx[k] += (double)xr[k] * xr[k];
        m.xLo[k] = fminf(m.xLo[k], xr[k]); m.xHi[k] = fmaxf(m.xHi[k], xr[k]);
      }
      for (int o = 0; o < kOut; o++) { sy[o] += e[o]; syy[o] += (double)e[o] * e[o]; }
    }
    for (int k = 0; k < kIn; k++) {
      double mean = sx[k] / nTrain, var = sxx[k] / nTrain - mean * mean;
      float sd = var > 0 ? (float)sqrt(var) : 0;
      // an input that never changed while learning carries no information: switch it off
      float minSd = (k == kIn - 1) ? 0.5f : (k % 3 == 0 ? 0.5f : 0.02f);
      m.xMean[k] = (float)mean;
      m.xInvStd[k] = sd >= minSd ? 1.0f / sd : 0.0f;
    }
    for (int o = 0; o < kOut; o++) {
      double mean = sy[o] / nTrain, var = syy[o] / nTrain - mean * mean;
      float sd = var > 0 ? (float)sqrt(var) : 0;
      m.yMean[o] = (float)mean;
      m.yStd[o]  = sd > 0.1f ? sd : 0.1f;
    }

    // Xavier initialisation, fixed seed -> reproducible
    rng_ = seed ? seed : 1;
    float a1 = sqrtf(6.0f / (kIn + kHid)), a2 = sqrtf(6.0f / (kHid + kOut));
    for (int i = 0; i < kHid; i++) {
      for (int k = 0; k < kIn; k++) m.net.W1[i][k] = a1 * (2 * rand01() - 1);
      m.net.b1[i] = 0;
    }
    for (int o = 0; o < kOut; o++) {
      for (int i = 0; i < kHid; i++) m.net.W2[o][i] = a2 * (2 * rand01() - 1);
      m.net.b2[o] = 0;
    }
    memset(&g_, 0, sizeof(g_)); memset(&m1_, 0, sizeof(m1_)); memset(&v1_, 0, sizeof(v1_));
    adamT_ = 0; inBatch_ = 0; pos_ = 0; epoch = 0;
    lossSum_ = 0; lossN_ = 0;
    bestVal = 1e30f; best_ = m.net; bestEpoch = 0;
    shuffle();
    return true;
  }

  // do up to `maxSamples` training steps. Returns true when all epochs are done
  // (the best network, by validation loss, is then in m.net).
  bool train(Model& m, int maxSamples) {
    if (epoch >= kEpochs) return true;
    for (int s = 0; s < maxSamples; s++) {
      trainOne(m, idx_[pos_]);
      if (++pos_ < nTrain) continue;

      if (inBatch_) adamStep(m.net);                   // end of epoch
      trainLoss = (float)(lossSum_ / lossN_);
      lossSum_ = 0; lossN_ = 0; pos_ = 0;
      epoch++;
      shuffle();
      if (epoch % kEvalEvery == 0 || epoch == kEpochs) {
        valLoss = nVal > 0 ? loss(m, nTrain, nVal) : trainLoss;
        if (valLoss < bestVal) { bestVal = valLoss; best_ = m.net; bestEpoch = epoch; }
      }
      if (epoch >= kEpochs) { m.net = best_; return true; }
    }
    return false;
  }

  // alarm limits and statistics. Call after train() returned true.
  //   RMS numbers: on the validation replay (data the network never trained on), or on
  //                the training data if there was only one replay.
  //   limits:      worst sustained residual over ALL clean replays. The replays run at
  //                different speeds, so the limit covers the whole speed range.
  void finish(Model& m) {
    usedValidation = nVal >= 50;

    double meanE[kJ] = {0};
    int count = 0;
    for (int k = 0; k < n_; k++) {
      if (!inStats(k)) continue;
      float xr[kIn], e[kOut];
      rawSample(k, xr, e);
      for (int j = 0; j < kJ; j++) meanE[j] += e[j];
      count++;
    }
    if (count == 0) count = 1;
    for (int j = 0; j < kJ; j++) meanE[j] /= count;

    double sRaw[kJ] = {0}, sRes[kJ] = {0};
    float ringRaw[kPersistTicks][kJ], ringRes[kPersistTicks][kJ];
    float peakRaw[kJ] = {0}, peakRes[kJ] = {0};
    int streak = 0, prev = -2;
    for (int k = 0; k < n_; k++) {                     // buffer order = time order
      if (!usable(k)) continue;
      if (!(k == prev + 1 && continues(k))) streak = 0;
      prev = k;
      float xr[kIn], e[kOut], eh[kOut];
      rawSample(k, xr, e);
      predict(m, xr, eh);
      bool stats = inStats(k);
      for (int j = 0; j < kJ; j++) {
        float raw = e[j] - (float)meanE[j];            // best constant-offset guess (no AI)
        float res = e[j] - eh[j];                      // what the AI could not explain
        if (stats) { sRaw[j] += raw * raw; sRes[j] += res * res; }
        ringRaw[streak % kPersistTicks][j] = fabsf(raw);
        ringRes[streak % kPersistTicks][j] = fabsf(res);
      }
      streak++;
      if (streak >= kPersistTicks) {
        for (int j = 0; j < kJ; j++) {
          float a = ringRaw[0][j], b = ringRes[0][j];
          for (int t = 1; t < kPersistTicks; t++) { a = fminf(a, ringRaw[t][j]); b = fminf(b, ringRes[t][j]); }
          peakRaw[j] = fmaxf(peakRaw[j], a);
          peakRes[j] = fmaxf(peakRes[j], b);
        }
      }
    }
    for (int j = 0; j < kJ; j++) {
      m.rmsRaw[j]    = sqrtf((float)(sRaw[j] / count));
      m.rmsRes[j]    = sqrtf((float)(sRes[j] / count));
      m.limit[j]     = fmaxf(kMinLimitDeg, kMargin * peakRes[j]);
      m.limitNoAi[j] = fmaxf(kMinLimitDeg, kMargin * peakRaw[j]);
    }
    m.magic = kMagic;
  }

  ~Trainer() { end(); }

 private:
  Sample*   buf_ = nullptr;
  uint16_t* idx_ = nullptr;     // training indices, then validation indices
  int cap_ = 0, n_ = 0, valRun_ = -1;
  Net g_, m1_, v1_, best_;      // gradient, Adam moments, best weights so far
  long  adamT_ = 0;
  int   inBatch_ = 0, pos_ = 0;
  double lossSum_ = 0; long lossN_ = 0;
  uint32_t rng_ = 1;

  float rand01() {              // xorshift32
    rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
    return (rng_ >> 8) * (1.0f / 16777216.0f);
  }

  // the sample has two earlier ticks of the same motion (needed for velocity / acceleration)
  bool usable(int k) const { return k >= 2 && buf_[k].seg >= 2; }

  // the sample counts for the RMS statistics (validation replay if there is one)
  bool inStats(int k) const {
    return usable(k) && (!usedValidation || buf_[k].run == valRun_);
  }

  bool continues(int k) const {
    const Sample &a = buf_[k - 1], &b = buf_[k];
    return a.run == b.run && (b.seg == a.seg + 1 || (b.seg == 255 && a.seg >= 254));
  }

  void rawSample(int k, float xr[kIn], float e[kOut]) const {
    float u0[kJ], u1[kJ], u2[kJ];
    for (int j = 0; j < kJ; j++) {
      u0[j] = buf_[k].u[j] * 0.01f;
      u1[j] = buf_[k - 1].u[j] * 0.01f;
      u2[j] = buf_[k - 2].u[j] * 0.01f;
      e[j]  = buf_[k].e[j] * 0.01f;
    }
    makeFeatures(u0, u1, u2, buf_[k].grip, xr);
  }

  void shuffle() {              // Fisher-Yates on the training indices
    for (int i = nTrain - 1; i > 0; i--) {
      int r = (int)(rand01() * (i + 1));
      if (r > i) r = i;
      uint16_t t = idx_[i]; idx_[i] = idx_[r]; idx_[r] = t;
    }
  }

  void trainOne(Model& m, int k) {
    float xr[kIn], e[kOut], x[kIn], h[kHid], y[kOut], dy[kOut];
    rawSample(k, xr, e);
    standardise(m, xr, x);
    forward(m.net, x, h, y);
    float l = 0;
    for (int o = 0; o < kOut; o++) {
      float t = (e[o] - m.yMean[o]) / m.yStd[o];
      float d = y[o] - t;
      l += d * d;
      dy[o] = 2.0f * d / kOut;                         // d(mean squared error)/dy
    }
    lossSum_ += l / kOut; lossN_++;

    // backpropagation: accumulate gradients of the mini-batch
    for (int o = 0; o < kOut; o++) {
      g_.b2[o] += dy[o];
      for (int i = 0; i < kHid; i++) g_.W2[o][i] += dy[o] * h[i];
    }
    for (int i = 0; i < kHid; i++) {
      float dh = 0;
      for (int o = 0; o < kOut; o++) dh += dy[o] * m.net.W2[o][i];
      float da = dh * (1.0f - h[i] * h[i]);           // tanh' = 1 - tanh^2
      g_.b1[i] += da;
      for (int kk = 0; kk < kIn; kk++) g_.W1[i][kk] += da * x[kk];
    }
    if (++inBatch_ >= kBatch) adamStep(m.net);
  }

  void adamStep(Net& net) {
    const float beta1 = 0.9f, beta2 = 0.999f, eps = 1e-7f;
    adamT_++;
    float c1 = 1.0f - powf(beta1, (float)adamT_);
    float c2 = 1.0f - powf(beta2, (float)adamT_);
    float* p  = (float*)&net;
    float* gr = (float*)&g_;
    float* mm = (float*)&m1_;
    float* vv = (float*)&v1_;
    float inv = 1.0f / inBatch_;
    for (int i = 0; i < kParams; i++) {
      float gi = gr[i] * inv;
      mm[i] = beta1 * mm[i] + (1 - beta1) * gi;
      vv[i] = beta2 * vv[i] + (1 - beta2) * gi * gi;
      p[i] -= kLearnRate * (mm[i] / c1) / (sqrtf(vv[i] / c2) + eps);
      gr[i] = 0;
    }
    inBatch_ = 0;
  }

  float loss(const Model& m, int from, int count) const {
    double s = 0;
    for (int i = 0; i < count; i++) {
      float xr[kIn], e[kOut], x[kIn], h[kHid], y[kOut];
      rawSample(idx_[from + i], xr, e);
      standardise(m, xr, x);
      forward(m.net, x, h, y);
      for (int o = 0; o < kOut; o++) {
        float d = y[o] - (e[o] - m.yMean[o]) / m.yStd[o];
        s += d * d;
      }
    }
    return (float)(s / count / kOut);
  }
};

}  // namespace armai
