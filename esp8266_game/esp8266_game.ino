// Tilt 2048 — original project date: 2023/01/12
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <inttypes.h>
#include <stdio.h>
#include "game2048.h"

#if __has_include("local_config.h")
#include "local_config.h"
#endif
#if defined(TILT_WIFI_SSID) && defined(TILT_WIFI_PASSWORD) && defined(TILT_SCORE_HOST)
#define TILT_ENABLE_SCORE_TRANSPORT 1
#include <ESP8266WiFi.h>
#endif

using tilt2048::Game;
using tilt2048::Page;

constexpr uint8_t kValid = 14;
constexpr uint8_t kMsb = 12;
constexpr uint8_t kLsb = 13;
constexpr uint8_t kSda = 4;
constexpr uint8_t kScl = 5;
constexpr uint8_t kOledAddress = 0x3C;
Adafruit_SSD1306 display(128, 64, &Wire, -1);
Game game;
bool oledReady = false;

static uint8_t randomBelow(uint8_t limit) {
  return static_cast<uint8_t>(random(limit));
}

static void drawScore(int16_t y) {
  display.setCursor(0, y);
  display.print(F("Score: "));
  display.print(static_cast<unsigned long>(game.board.score));
}

static void drawBoard() {
  drawScore(0);
  constexpr int16_t tileWidth = 32;
  constexpr int16_t tileHeight = 13;
  constexpr int16_t boardTop = 12;
  for (uint8_t row = 0; row < 4; ++row) {
    for (uint8_t col = 0; col < 4; ++col) {
      const int16_t x = col * tileWidth;
      const int16_t y = boardTop + row * tileHeight;
      display.drawRect(x, y, tileWidth, tileHeight, SSD1306_WHITE);
      const uint32_t value = game.board.tiles[row][col];
      if (value == 0) continue;
      char label[12];
      // Large power-of-two tiles fit as exact multiples of 1024 (e.g. 128k).
      const int length = value >= 100000
          ? snprintf(label, sizeof(label), "%" PRIu32 "k", value / 1024)
          : snprintf(label, sizeof(label), "%" PRIu32, value);
      display.setCursor(x + (tileWidth - length * 6) / 2, y + 3);
      display.print(label);
    }
  }
}

static void drawScreen() {
  if (!oledReady) return;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);
  display.setTextSize(1);
  if (game.page == Page::Playing) {
    drawBoard();
  } else {
    display.setTextSize(2);
    display.setCursor(0, 0);
    if (game.page == Page::Welcome) display.print(F("TILT 2048"));
    else display.print(F("GAME OVER"));
    display.setTextSize(1);
    if (game.page == Page::GameOver) drawScore(20);
    display.setCursor(0, 34);
    if (game.page == Page::Welcome) display.print(F("Tilt back to start"));
    else display.print(F("Tilt forward to menu"));
    display.setCursor(0, 47);
    display.print(game.progress);
    display.print(F("/2 (neutral between)"));
  }
  display.display();
}

#if defined(TILT_ENABLE_SCORE_TRANSPORT)
static void sendScore(uint32_t score) {
  IPAddress host;
  // Configure the ESP32's local IPv4 address; no DNS or cloud service is needed.
  if (WiFi.status() != WL_CONNECTED || !host.fromString(TILT_SCORE_HOST)) return;

  char request[96];
  const int length = snprintf(request, sizeof(request),
      "GET /?score=%" PRIu32 " HTTP/1.0\r\nHost: %s\r\nConnection: close\r\n\r\n",
      score, TILT_SCORE_HOST);
  if (length <= 0 || length >= static_cast<int>(sizeof(request))) return;

  WiFiClient client;
  client.setTimeout(300);  // ESP8266 client timeout in milliseconds.
  if (!client.connect(host, 80)) return;
  if (client.availableForWrite() >= length) {
    client.write(reinterpret_cast<const uint8_t *>(request), length);
  }
  client.stop(150);  // Best effort, with no wait for an HTTP response and no retries.
}
#endif

void setup() {
  // Use external pull-downs on the direction inputs when the sender may be absent.
  pinMode(kValid, INPUT);
  pinMode(kMsb, INPUT);
  pinMode(kLsb, INPUT);
  Wire.begin(kSda, kScl);
  oledReady = display.begin(SSD1306_SWITCHCAPVCC, kOledAddress, false, false);
  drawScreen();
#if defined(TILT_ENABLE_SCORE_TRANSPORT)
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.begin(TILT_WIFI_SSID, TILT_WIFI_PASSWORD);  // Do not wait for association.
#endif
}

void loop() {
  const bool valid = digitalRead(kValid) == HIGH;
  const bool msb = valid && digitalRead(kMsb) == HIGH;
  const bool lsb = valid && digitalRead(kLsb) == HIGH;
#if defined(TILT_ENABLE_SCORE_TRANSPORT)
  const Page previous = game.page;
#endif
  if (game.poll(valid, msb, lsb, randomBelow)) {
    drawScreen();
#if defined(TILT_ENABLE_SCORE_TRANSPORT)
    if (previous != Page::GameOver && game.page == Page::GameOver) {
      sendScore(game.board.score);
    }
#endif
  }
  delay(1);
}
