// ESP tilt 2048 controller — original project date: 2023/01/12.
#include <Arduino.h>
#include <Wire.h>

#include "tilt_logic.h"

// Optional: define both macros as string literals in ignored local_config.h.
#if __has_include("local_config.h")
#include "local_config.h"
#endif
#if defined(TILT_WIFI_SSID) && defined(TILT_WIFI_PASSWORD)
#include <WiFi.h>
#include <WebServer.h>
#endif

constexpr int kSdaPin = 21, kSclPin = 22;
constexpr int kValidPin = 19, kMsbPin = 18, kLsbPin = 5;
constexpr uint8_t kMpuAddress = 0x68;
constexpr uint8_t kSampleDivider = 0x19, kFilterConfig = 0x1A, kAccelConfig = 0x1C;
constexpr uint8_t kAccelStart = 0x3B, kPower1 = 0x6B, kPower2 = 0x6C, kWhoAmI = 0x75;
constexpr uint32_t kSampleMs = 10, kRetryMs = 500, kSensorSettleMs = 100;
constexpr uint16_t kWireTimeoutMs = 10;
constexpr uint32_t kDirectionSetupUs = 5;

// Sensor axes -> controller axes: optionally swap X/Y first, then flip signs.
// Default: positive sensor X is right, positive sensor Y is forward/up.
constexpr bool kSwapXY = false, kInvertX = false, kInvertY = false;

static tilt::Controller controller;
static bool busReady = false, sensorReady = false, validPinHigh = false;
static uint32_t lastSensorAction = 0, sensorWait = 0;

static bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(kMpuAddress);
  const bool queued = Wire.write(reg) == 1 && Wire.write(value) == 1;
  return (Wire.endTransmission(true) == 0) && queued;
}

static bool readRegisters(uint8_t reg, uint8_t* buffer, size_t count) {
  Wire.beginTransmission(kMpuAddress);
  if (Wire.write(reg) != 1) {
    Wire.endTransmission(true);
    return false;
  }
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(kMpuAddress, count, true) != count) return false;
  for (size_t i = 0; i < count; ++i) {
    const int byteRead = Wire.read();
    if (byteRead < 0) return false;
    buffer[i] = static_cast<uint8_t>(byteRead);
  }
  return true;
}

static bool initializeSensor() {
  uint8_t deviceId = 0;
  return readRegisters(kWhoAmI, &deviceId, 1) && deviceId == kMpuAddress &&
         writeRegister(kPower1, 0x01) &&       // Wake, PLL with X gyro reference.
         writeRegister(kPower2, 0x00) &&       // Enable all axes.
         writeRegister(kFilterConfig, 0x04) && // Accelerometer DLPF: 21 Hz.
         writeRegister(kSampleDivider, 9) &&   // 1 kHz / (1 + 9) = 100 Hz.
         writeRegister(kAccelConfig, 0x00);   // +/-2 g.
}

static bool readAcceleration(tilt::Sample& sample) {
  uint8_t raw[6];
  if (!readRegisters(kAccelStart, raw, sizeof raw)) return false;
  sample = tilt::decodeAcceleration(raw, kSwapXY, kInvertX, kInvertY);
  return true;
}

static void driveOutput(bool valid, tilt::Direction direction) {
  if (valid == validPinHigh) return;
  if (valid) {
    const uint8_t bits = static_cast<uint8_t>(direction);
    digitalWrite(kMsbPin, (bits & 0x02) ? HIGH : LOW);
    digitalWrite(kLsbPin, (bits & 0x01) ? HIGH : LOW);
    delayMicroseconds(kDirectionSetupUs);
    digitalWrite(kValidPin, HIGH);
  } else {
    // Leave direction bits unchanged; the receiver must ignore them while invalid.
    digitalWrite(kValidPin, LOW);
  }
  validPinHigh = valid;
}

static void serviceSensor() {
  if (millis() - lastSensorAction < sensorWait) return;
  if (!sensorReady) {
    if (!busReady) {
      Wire.setTimeOut(kWireTimeoutMs);
      busReady = Wire.begin(kSdaPin, kSclPin, 100000);
    }
    sensorReady = busReady && initializeSensor();
    lastSensorAction = millis();
    sensorWait = sensorReady ? kSensorSettleMs : kRetryMs;
    if (sensorReady) Serial.println("MPU6050 ready; hold controller flat and still.");
    return;
  }

  lastSensorAction = millis();
  sensorWait = kSampleMs;
  tilt::Sample sample{};
  if (!readAcceleration(sample)) {
    // Fault exception to the neutral rule: never leave a stale command asserted.
    driveOutput(false, tilt::Direction::Up);
    controller.reset();
    sensorReady = false;
    lastSensorAction = millis();
    sensorWait = kRetryMs;
    Serial.println("MPU6050 read failed; retrying.");
    return;
  }
  const bool wasCalibrated = controller.calibrated();
  const tilt::Output output = controller.update(sample);
  driveOutput(output.valid, output.direction);
  if (!wasCalibrated && controller.calibrated()) Serial.println("Tilt calibrated.");
}

#if defined(TILT_WIFI_SSID) && defined(TILT_WIFI_PASSWORD)
// Trusted LAN only: no auth, TLS, cloud, or storage. Keep client I/O off the
// motion loop so a slow HTTP client or connection attempt cannot hold it up.
static void scoreTask(void*) {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(TILT_WIFI_SSID, TILT_WIFI_PASSWORD);

  WebServer server(80);
  server.on("/", HTTP_GET, [&server]() {
    uint32_t score = 0;
    if (server.args() != 1 || server.argName(0) != "score") {
      server.send(400, "text/plain", "Expected one score parameter\n");
      return;
    }
    const String value = server.arg(0);
    if (!tilt::parseScore(value.c_str(), value.length(), score)) {
      server.send(400, "text/plain", "Expected an unsigned 32-bit decimal score\n");
      return;
    }
    Serial.printf("Score: %lu\n", static_cast<unsigned long>(score));
    server.send(200, "text/plain", "OK\n");
  });

  bool listening = false;
  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      if (!listening) {
        server.begin();
        listening = true;
        Serial.print("Score server IP: ");
        Serial.println(WiFi.localIP());
      }
      server.handleClient();
    } else if (listening) {
      server.stop();
      listening = false;
    }
    delay(listening ? 1 : 100);
  }
}
#endif

void setup() {
  pinMode(kValidPin, OUTPUT);
  digitalWrite(kValidPin, LOW);
  pinMode(kMsbPin, OUTPUT);
  pinMode(kLsbPin, OUTPUT);
  digitalWrite(kMsbPin, LOW);
  digitalWrite(kLsbPin, LOW);
  Serial.begin(115200);
#if defined(TILT_WIFI_SSID) && defined(TILT_WIFI_PASSWORD)
  if (xTaskCreate(scoreTask, "tilt_score", 8192, nullptr, 1, nullptr) != pdPASS) {
    Serial.println("Score task could not start; tilt remains offline.");
  }
#endif
}

void loop() {
  serviceSensor();
  delay(1);
}
