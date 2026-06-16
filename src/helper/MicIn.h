#pragma once
#include <M5Unified.h>

// Microphone input helper. begin() switches the shared I2S from speaker to mic
// (restored on end()); loudness() returns a non-blocking reading (DC-removed
// mean absolute deviation of the latest samples) — bigger = louder.
class MicIn {
public:
  bool begin() {
    M5.Speaker.end();
    _ok = M5.Mic.begin();
    if (_ok) M5.Mic.record(_buf, N, 16000);
    else     M5.Speaker.begin();
    return _ok;
  }

  void end() {
    if (_ok) { M5.Mic.end(); _ok = false; }
    M5.Speaker.begin();
  }

  float loudness() {
    if (_ok && !M5.Mic.isRecording()) {
      long sum = 0;
      for (int i = 0; i < N; i++) sum += _buf[i];
      int mean = (int)(sum / N);
      long ad = 0;
      for (int i = 0; i < N; i++) { int v = _buf[i] - mean; ad += (v < 0) ? -v : v; }
      _loud = (float)ad / N;
      M5.Mic.record(_buf, N, 16000);
    }
    return _loud;
  }

private:
  static constexpr int N = 256;
  int16_t _buf[N];
  float   _loud = 0;
  bool    _ok = false;
};
