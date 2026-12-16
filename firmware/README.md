# CoolStart ESP32 firmware

`05_cloud_ac` lets the web page switch a Voltas AC from anywhere.

## Parts and wiring
- ESP32-S3 DevKitC-1 (N16R8)
- IR LED: pin 4 -> 100 ohm resistor -> LED long leg; LED short leg -> GND
- Point the IR LED at the AC's receiver window (about 1 m range without a transistor)

## Flash it again
1. Arduino IDE with **esp32 by Espressif** board package.
2. Libraries: **IRremoteESP8266** (David Conran) and **PubSubClient** (Nick O'Leary).
3. Copy `secrets.example.h` to `secrets.h` and put in your Wi-Fi name and password.
4. Open `05_cloud_ac/05_cloud_ac.ino`.
5. Tools: Board **ESP32S3 Dev Module**, USB CDC On Boot **Enabled**, Flash Size **16MB**, PSRAM **OPI PSRAM**.
6. Upload. If it fails: hold BOOT, tap RST, release BOOT, then Upload.
7. Serial Monitor at 115200 should say `connected! Waiting for commands.` The board LED turns blue.

## How it works
The ESP32 connects to the public MQTT relay `broker.hivemq.com` on channel `coolstart/fag0olssgbzu`.
The page publishes `on|Name` or `off|Name` to `<channel>/cmd`; the ESP32 sends the IR code and
publishes the result to `<channel>/state`. `<channel>/online` shows whether the device is connected.

The IR codes in the sketch were captured from the real Voltas remote (model 122LZF, Cool, 27C, fan auto).
