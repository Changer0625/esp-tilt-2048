# 體感 2048｜ESP8266 × ESP32

**撰寫日期：2023/01/12**（原專題日期標註）。本 repo 收錄原 MicroPython 專題的去識別化封存，以及後來改寫的 Arduino C++ 版本。下文的編譯、接線及遊玩步驟適用於 Arduino 版；原版的接線和流程另見[原專題筆記](legacy/micropython/README.md)。

ESP8266 負責 4×4 棋盤、合併、計分和 OLED 顯示；ESP32 讀取 MPU6050 的加速度，將傾斜方向透過三條 GPIO 線傳給 ESP8266。不設定 Wi-Fi 也能玩。可選擇在區網內把結算分數傳給 ESP32，由序列埠顯示。此版不包含原報告的 IFTTT／LINE 通知。

## 檔案

- [`esp8266_game/esp8266_game.ino`](esp8266_game/esp8266_game.ino)：遊戲與 SSD1306 顯示。
- [`esp32_controller/esp32_controller.ino`](esp32_controller/esp32_controller.ino)：MPU6050 方向判定、GPIO 輸出及選用的區網收分。
- [`legacy/micropython/`](legacy/micropython/README.md)：原始雙板入口（去識別化）、材料、接線、操作流程與版本差異。想重現專題歷史時看這裡；新燒錄建議使用兩份 Arduino sketch。

## 材料與接線

準備一塊 ESP8266（如 NodeMCU）、一塊經典 ESP32（如 ESP32 Dev Module）、一片 128×64 I²C SSD1306 OLED（位址 `0x3C`）、一片 MPU6050（位址 `0x68`）、杜邦線及兩條 USB 線。

以下數字是 **GPIO 編號**，不是開發板上的 `D` 編號。先斷電接線，兩塊板必須共地，訊號使用 3.3 V 邏輯，不可接 5 V。兩塊板可各自 USB 供電，不需把兩邊的 3.3 V 電源輸出互接。確認模組支援 3.3 V 供電，I²C 上拉也需接到 3.3 V。

- **ESP8266 ↔ OLED**：GPIO4 → SDA；GPIO5 → SCL；模組 VCC → ESP8266 的 3.3 V；GND → GND。
- **ESP32 ↔ MPU6050**：GPIO21 → SDA；GPIO22 → SCL；模組 VCC → ESP32 的 3.3 V；GND → GND。如有 AD0 腳，接 GND 以使用 `0x68`。
- **ESP32 → ESP8266**：GPIO19 → GPIO14（有效訊號）；GPIO18 → GPIO12（高位）；GPIO5 → GPIO13（低位）；GND ↔ GND。建議在 ESP8266 的 GPIO14 加一顆 10 kΩ 下拉至 GND，避免 ESP32 尚未啟動時誤觸；不要在 ESP32 的 GPIO5 加外部下拉。
- 有效訊號為高時，方向碼 `00` 前／上、`01` 左、`10` 後／下、`11` 右。回中後才會接受下一次傾斜。

## 編譯與遊玩

1. 在 Arduino IDE 的開發板管理員安裝 `esp8266`（3.1.2）與 `esp32`（2.0.17）。如找不到，先加入 [ESP8266 索引](https://arduino.esp8266.com/stable/package_esp8266com_index.json)與 [Espressif 索引](https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json)。
2. 從程式庫管理員安裝 **Adafruit SSD1306 2.5.13** 及其相依程式庫（Adafruit GFX Library、Adafruit BusIO）。ESP32 端不需要另外安裝 MPU6050 程式庫。
3. 分別開啟兩個 `.ino`，選對開發板及序列埠，再各自上傳。若用 Arduino CLI，可在 repo 根目錄執行：

   ```sh
   arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2 esp8266_game
   arduino-cli compile --fqbn esp32:esp32:esp32 esp32_controller
   ```

4. 將 MPU6050 平放，再啟動 ESP32；校正時不要移動，可在 115200 baud 的序列監控視窗確認 `Tilt calibrated.`。向後傾兩次開始（兩次之間須回中）；往四個方向傾斜可移動棋盤。棋盤無路可走時會顯示分數，向前傾兩次回到歡迎畫面。若安裝後左右或前後顛倒，可在 ESP32 sketch 調整 `kSwapXY`、`kInvertX` 或 `kInvertY`。

## 選用：區域網路回傳分數

在兩個 sketch 的資料夾各自建立 `local_config.h`。以下是假資料；只在本機把它們換成同一個受信任 Wi-Fi 網路的名稱（SSID）與密碼：

```cpp
#define TILT_WIFI_SSID "YOUR_WIFI_SSID"
#define TILT_WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
```

另外在 **ESP8266** 的 `local_config.h` 加入 `#define TILT_SCORE_HOST "192.0.2.10"`，將示例位址換成 ESP32 在序列監控視窗顯示的區網 IP（建議在路由器設定 DHCP 保留位址）。遊戲結束時，ESP8266 對 ESP32 的 TCP 80 埠送出 `GET /?score=<分數>`。此介面沒有加密或驗證，僅用於受信任區網，不要對外轉發。`local_config.h` 已加入 `.gitignore`，請勿用 `git add -f` 加入 Git。

## 實機驗收

- 上電後 OLED 顯示歡迎畫面；保持中立時不應自行移動。若 OLED 無畫面，先核對 SDA／SCL、供電及位址。
- 每個方向各試一次，確認實際安裝方向與輸出一致；維持傾斜不應連續出現多步。驗證開局、一般移動、無路可走及回到歡迎畫面。
- 若啟用區網收分，確認兩塊板在同一個區網，並核對 ESP32 序列埠收到的分數與 OLED 顯示一致。關閉 Wi-Fi 後應仍可以玩。

## 邏輯測試

不需要開發板；在 repo 根目錄用支援 C++11 的主機編譯器執行：

```sh
c++ -std=c++11 -Wall -Wextra -Werror tests/game/game_test.cpp -o /tmp/tilt-game-test
/tmp/tilt-game-test
c++ -std=c++11 -Wall -Wextra -Werror tests/controller/controller_test.cpp -o /tmp/tilt-controller-test
/tmp/tilt-controller-test
```
