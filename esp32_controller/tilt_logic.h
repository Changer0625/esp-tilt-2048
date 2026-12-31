#ifndef ESP_TILT_2048_LOGIC_H
#define ESP_TILT_2048_LOGIC_H

#include <stddef.h>
#include <stdint.h>

namespace tilt {

// Raw MPU6050 counts at the +/-2 g setting (16384 counts/g).
struct Sample { int32_t x, y, z; };
enum class Direction : uint8_t { Up = 0, Left = 1, Down = 2, Right = 3 };
struct Output { bool valid; Direction direction; };

inline int32_t unpackAxis(const uint8_t* bytes) {
  const int32_t raw = (static_cast<int32_t>(bytes[0]) << 8) | bytes[1];
  return raw < 0x8000 ? raw : raw - 0x10000;
}

inline Sample decodeAcceleration(const uint8_t* raw, bool swapXY, bool invertX, bool invertY) {
  const int32_t x = unpackAxis(swapXY ? raw + 2 : raw);
  const int32_t y = unpackAxis(swapXY ? raw : raw + 2);
  return {invertX ? -x : x, invertY ? -y : y, unpackAxis(raw + 4)};
}

constexpr uint8_t kCalibrationSamples = 32;
constexpr int32_t kFlatXY = 4000;
constexpr int32_t kFlatZMin = 14800;
constexpr int32_t kFlatZMax = 18000;
constexpr int32_t kStableSpan = 600;
constexpr int32_t kEngage = 5000;
constexpr int32_t kRelease = 2500;
constexpr uint8_t kConfirmSamples = 3;

inline int32_t magnitude(int32_t n) { return n < 0 ? -n : n; }

inline bool parseScore(const char* text, size_t length, uint32_t& score) {
  if (length == 0) return false;
  uint32_t value = 0;
  for (size_t i = 0; i < length; ++i) {
    const char c = text[i];
    if (c < '0' || c > '9') return false;
    const uint32_t digit = c - '0';
    if (value > (UINT32_MAX - digit) / 10) return false;
    value = value * 10 + digit;
  }
  score = value;
  return true;
}

class Controller {
 public:
  bool calibrated() const { return calibrated_; }
  void reset() { *this = Controller{}; }

  Output update(Sample sample) {
    if (!calibrated_) {
      calibrate(sample);
      return output_;
    }

    const int32_t dx = sample.x - baselineX_;
    const int32_t dy = sample.y - baselineY_;
    const int32_t ax = magnitude(dx), ay = magnitude(dy);
    if (output_.valid) {
      if (ax > kRelease || ay > kRelease) {
        confirmation_ = 0;
      } else if (++confirmation_ == kConfirmSamples) {
        output_.valid = false;
        confirmation_ = 0;
      }
    } else if (ax < kEngage && ay < kEngage) {
      confirmation_ = 0;
    } else {
      // The larger delta wins; choose X on a tie.
      const Direction next = ax >= ay ? (dx > 0 ? Direction::Right : Direction::Left)
                                     : (dy > 0 ? Direction::Up : Direction::Down);
      if (next != candidate_) {
        candidate_ = next;
        confirmation_ = 0;
      }
      if (++confirmation_ == kConfirmSamples) {
        output_ = {true, next};
        confirmation_ = 0;
      }
    }
    return output_;
  }

 private:
  void calibrate(Sample s) {
    const int32_t z = magnitude(s.z);
    if (magnitude(s.x) > kFlatXY || magnitude(s.y) > kFlatXY ||
        z < kFlatZMin || z > kFlatZMax) {
      count_ = 0;
      return;
    }
    if (count_ != 0) {
      expand(min_.x, max_.x, s.x);
      expand(min_.y, max_.y, s.y);
      expand(min_.z, max_.z, s.z);
      if (max_.x - min_.x > kStableSpan || max_.y - min_.y > kStableSpan ||
          max_.z - min_.z > kStableSpan) count_ = 0;
    }
    if (count_ == 0) {
      min_ = max_ = s;
      sumX_ = sumY_ = 0;
    }
    sumX_ += s.x;
    sumY_ += s.y;
    if (++count_ == kCalibrationSamples) {
      baselineX_ = sumX_ / kCalibrationSamples;
      baselineY_ = sumY_ / kCalibrationSamples;
      calibrated_ = true;
    }
  }

  static void expand(int32_t& lo, int32_t& hi, int32_t value) {
    if (value < lo) lo = value;
    if (value > hi) hi = value;
  }

  bool calibrated_ = false;
  uint8_t count_ = 0;
  Sample min_{}, max_{};
  int32_t sumX_ = 0, sumY_ = 0;
  int32_t baselineX_ = 0, baselineY_ = 0;
  Output output_{false, Direction::Up};
  Direction candidate_ = Direction::Up;
  uint8_t confirmation_ = 0;
};

}  // namespace tilt
#endif
