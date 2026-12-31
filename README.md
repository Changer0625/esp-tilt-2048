# 體感 2048｜MicroPython

**撰寫日期：2023/01/12** · Python 物聯網實作期末專題

用傾斜代替鍵盤玩 2048。ESP8266 負責棋盤、計分與 OLED 顯示；ESP32 讀取 MPU6050、透過 GPIO 傳送方向，並在結算時接收 ESP8266 傳來的分數。這是原專題的 MicroPython 版本，程式中的真實網路設定已替換。

## 程式入口

- [`esp8266/main.py`](esp8266/main.py)：遊戲、SSD1306 顯示、方向輸入及區網傳分。對應原始檔 `ESP8266/main013.py`。
- [`esp32/main.py`](esp32/main.py)：MPU6050 讀值、方向判定及 HTTP 收分。對應原始檔 `ESP32/main004.py`。感測器讀取已寫在入口中，不需要另外安裝 `mpu6050.py`。

## 材料與接線

需要 ESP8266、ESP32、128×64 I²C SSD1306 OLED、MPU6050 各一，另備杜邦線及兩條 USB 線。以下是 **GPIO 編號**，不是開發板上的 `D` 編號。先斷電再接線，兩板須共地，訊號使用 3.3 V 邏輯；若各自用 USB 供電，不必互接兩板的電源輸出。

- **ESP8266 → SSD1306**：GPIO4 → SDA、GPIO5 → SCL；OLED 預設位址 `0x3C`。
- **ESP32 → MPU6050**：GPIO21 → SDA、GPIO22 → SCL；感測器位址 `0x68`（如有 AD0 腳，接 GND）。
- **ESP32 → ESP8266**：GPIO19 → GPIO14（有效訊號）、GPIO18 → GPIO12（方向高位）、GPIO5 → GPIO13（方向低位）。有效訊號為高時，`00` 前／上、`01` 左、`10` 後／下、`11` 右。
- **ESP8266 → ESP32**：GPIO0 → GPIO34（結算通知）。GPIO0 也是 ESP8266 的開機設定腳，重置時不可被外部線路拉低。
- OLED 與感測模組的 VCC 分別接到對應板的 3.3 V（先確認模組支援），GND 接地。

## 設定與上傳

1. 在兩塊板上安裝各板相容的 MicroPython 韌體。ESP8266 需要 `ssd1306`、`urequests`；ESP32 需要 `urequests`。未內建時可用 [mpremote](https://docs.micropython.org/en/latest/reference/mpremote.html) 安裝對應模組。例如只接一塊板時，兩板各執行 `mpremote mip install urequests`，ESP8266 另外執行 `mpremote mip install ssd1306`。
2. 在 **Git 工作目錄以外** 各複製一份 `main.py` 再設定。將兩份程式裡的 `"YOUR_WIFI_SSID"` 和 `"YOUR_WIFI_PASSWORD"` 改成同一個受信任區網的設定。將 ESP8266 程式中的示例位址 `192.0.2.10` 改成 ESP32 的區網 IP（可在路由器的 DHCP 清單確認）。勿提交含真實設定的副本。
3. 逐一連接開發板，從對應的本機副本資料夾用 `mpremote fs cp main.py :main.py` 上傳，再重啟該板。兩份入口不要交互上傳；同時連接兩板時，用 `mpremote connect` 指定各板的序列埠。

## 遊玩與結算

1. ESP8266 連上 Wi-Fi 後會顯示歡迎畫面。向後傾兩次開始遊戲，再用四個傾斜方向移動方塊。
2. 棋盤沒有可移動或合併的方塊時，ESP8266 先透過 GPIO0 發出結算通知，再以 `GET /?score=<分數>` 把成績傳給 ESP32 的 TCP 80 埠。
3. 結算畫面向前傾兩次，回到歡迎畫面。

原專題曾以 IFTTT／LINE 通知分數；本 repo 已移除金鑰，預設不呼叫 Webhook。區網收分介面沒有加密或驗證，不要將 80 埠轉發到公網。

## 驗證範圍

兩份入口均通過 `mpy-cross` 編譯，尚未重新用實體板驗證。原程式使用固定的傾斜校正值，Wi-Fi 連線與收分也可能阻塞；實測時請分別確認 OLED、四向操作、遊戲結算、區網傳分和返回歡迎畫面。原始 Word／PDF 與本機 `原專案` 資料夾未上傳。
