#include "../../esp32_controller/tilt_logic.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

using namespace tilt;

static void requiresConsecutiveFlatStableSamples() {
  Controller controller;
  for (unsigned i = 0; i < 80; ++i) {
    assert(!controller.update({8000, 0, 14300}).valid);
  }
  assert(!controller.calibrated());

  // Both positions look flat individually, but this window is moving.
  for (unsigned i = 0; i < 80; ++i) {
    assert(!controller.update({i % 2 ? 1000 : -1000, 0, 16384}).valid);
  }
  assert(!controller.calibrated());

  controller.reset();
  for (unsigned i = 1; i < kCalibrationSamples; ++i) {
    assert(!controller.update({700, -500, 16384}).valid);
    assert(!controller.calibrated());
  }
  assert(!controller.update({700, -500, 16384}).valid);
  assert(controller.calibrated());
}

static void calibrateAt(Controller& controller, Sample flat) {
  for (unsigned i = 0; i < kCalibrationSamples; ++i) {
    assert(!controller.update(flat).valid);
  }
  assert(controller.calibrated());
}

static void mapsAllFourDirectionsRelativeToBaseline() {
  constexpr Sample flat{2000, -1000, 16384};
  constexpr Sample poses[] = {{2000, 4500, 15300}, {-3500, -1000, 15300},
                              {2000, -6500, 15300}, {7500, -1000, 15300}};
  for (unsigned code = 0; code < 4; ++code) {
    Controller controller;
    calibrateAt(controller, flat);
    // +3000 from baseline, even though raw X is already 5000.
    for (unsigned i = 0; i < 5; ++i) {
      assert(!controller.update({5000, -1000, 16000}).valid);
    }
    assert(!controller.update(poses[code]).valid);
    assert(!controller.update(poses[code]).valid);
    const Output output = controller.update(poses[code]);
    assert(output.valid && static_cast<unsigned>(output.direction) == code);
  }
}

static void requiresNeutralBeforeRetargeting() {
  Controller controller;
  constexpr Sample flat{0, 0, 16384}, diagonal{6000, 6000, 13900};
  const Sample right{6000, 0, 15300}, opposite{-6000, 0, 15300};
  calibrateAt(controller, flat);
  // Ties go to X; changing tilt thereafter never changes the latched bits.
  controller.update(right);
  controller.update(diagonal);
  assert(controller.update(diagonal).direction == Direction::Right);
  for (const Sample s : {opposite, Sample{3000, 0, 16000},
                         flat, flat, Sample{0, 2600, 16000}, flat, flat}) {
    const Output output = controller.update(s);
    assert(output.valid && output.direction == Direction::Right);
  }
  const Output released = controller.update(flat);
  assert(!released.valid && released.direction == Direction::Right);
  assert(!controller.update(opposite).valid);
  assert(!controller.update(opposite).valid);
  const Output left = controller.update(opposite);
  assert(left.valid && left.direction == Direction::Left);
  controller.reset();
  assert(!controller.calibrated() && !controller.update(opposite).valid);
}

static void validatesScoreAsUint32() {
  uint32_t value = 7;
  for (const char* bad : {"", " 12", "12 ", "+12", "-1", "12x", "1.2", "4294967296",
                          "18446744073709551615"}) {
    assert(!parseScore(bad, std::strlen(bad), value));
    assert(value == 7);
  }
  const char embeddedNul[] = {'1', '\0', '2'};
  assert(!parseScore(embeddedNul, sizeof embeddedNul, value));
  assert(parseScore("0", 1, value) && value == 0);
  assert(parseScore("00000000000012", 14, value) && value == 12);
  assert(parseScore("4294967295", 10, value) && value == UINT32_MAX);
}

static void mapsSignedSensorBytesForRotatedMounting() {
  constexpr uint8_t raw[] = {0x80, 0x00, 0x12, 0x34, 0xc0, 0x00};
  const Sample defaultAxes = decodeAcceleration(raw, false, false, false);
  assert(defaultAxes.x == -32768 && defaultAxes.y == 0x1234 && defaultAxes.z == -16384);
  const Sample rotatedAxes = decodeAcceleration(raw, true, false, true);
  assert(rotatedAxes.x == 0x1234 && rotatedAxes.y == 32768 && rotatedAxes.z == -16384);
  Controller controller;
  calibrateAt(controller, {0, 0, rotatedAxes.z});
}

int main() {
  requiresConsecutiveFlatStableSamples();
  mapsAllFourDirectionsRelativeToBaseline();
  requiresNeutralBeforeRetargeting();
  validatesScoreAsUint32();
  mapsSignedSensorBytesForRotatedMounting();
  std::puts("controller tests passed");
}
