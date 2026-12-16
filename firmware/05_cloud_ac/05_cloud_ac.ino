// CoolStart cloud: control the Voltas AC from anywhere through a web link.
// The ESP32 connects OUT to a free MQTT relay (broker.hivemq.com),
// so no router settings are needed.
// IR LED: pin 4 -> 100 ohm -> long leg, short leg -> GND
// Needs library: PubSubClient (by Nick O'Leary)

#include <WiFi.h>
#include <PubSubClient.h>
#include <time.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include "secrets.h"   // Wi-Fi name and password

// Private channel name. The web page uses the same one.
#define CHANNEL "coolstart/fag0olssgbzu"

const char* BROKER = "broker.hivemq.com";

IRsend irsend(4);
WiFiClient net;
PubSubClient mqtt(net);

// Copied from your Voltas remote (Cool, 27C, fan auto)
uint8_t acOnCode[10]  = {0x33, 0xE8, 0x80, 0x1B, 0x35, 0x35, 0x3B, 0x11, 0x00, 0x93};
uint8_t acOffCode[10] = {0x33, 0xE8, 0x00, 0x1B, 0x35, 0x35, 0x3B, 0x11, 0x00, 0x13};

unsigned long lastCommand = 0;

void sendThreeTimes(uint8_t code[]) {
  for (int i = 0; i < 3; i++) {
    irsend.sendVoltas(code, 10);
    delay(150);
  }
}

String nowText() {
  struct tm t;
  if (!getLocalTime(&t, 50)) return "";
  char buf[24];
  strftime(buf, sizeof(buf), "%d %b, %I:%M %p", &t);
  return String(buf);
}

// Keep names short and safe to put inside JSON.
String cleanName(String s) {
  String out = "";
  for (unsigned int i = 0; i < s.length() && out.length() < 24; i++) {
    char c = s[i];
    if (isalnum(c) || c == ' ' || c == '.' || c == '-') out += c;
  }
  out.trim();
  return out.length() ? out : "Someone";
}

void publishState(const char* power, String by) {
  String json = "{\"power\":\"" + String(power) + "\",\"by\":\"" + by +
                "\",\"at\":\"" + nowText() + "\"}";
  mqtt.publish(CHANNEL "/state", json.c_str(), true);  // retained
}

// A message arrived from the web page: "on|Name" or "off|Name"
void onMessage(char* topic, byte* payload, unsigned int len) {
  String msg = "";
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  int bar = msg.indexOf('|');
  String cmd = (bar >= 0 ? msg.substring(0, bar) : msg);
  String by  = cleanName(bar >= 0 ? msg.substring(bar + 1) : "");
  cmd.toLowerCase();

  if (millis() - lastCommand < 3000) return;  // ignore button spamming
  lastCommand = millis();

  if (cmd == "on") {
    sendThreeTimes(acOnCode);
    rgbLedWrite(48, 0, 20, 0);
    publishState("ON", by);
    Serial.println("Cloud: AC ON by " + by);
  } else if (cmd == "off") {
    sendThreeTimes(acOffCode);
    rgbLedWrite(48, 20, 0, 0);
    publishState("OFF", by);
    Serial.println("Cloud: AC OFF by " + by);
  }
}

void connectWiFi() {
  Serial.print("Connecting to Wi-Fi");
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" connected!");
}

void connectCloud() {
  while (!mqtt.connected()) {
    Serial.print("Connecting to cloud... ");
    String id = "coolstart-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    // If power or Wi-Fi drops, the relay tells the page we are offline.
    if (mqtt.connect(id.c_str(), CHANNEL "/online", 0, true, "offline")) {
      mqtt.publish(CHANNEL "/online", "online", true);
      mqtt.subscribe(CHANNEL "/cmd");
      Serial.println("connected! Waiting for commands.");
      rgbLedWrite(48, 0, 0, 20);  // blue = online
    } else {
      Serial.println("failed, retrying in 3 s");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  irsend.begin();
  connectWiFi();
  configTime(19800, 0, "pool.ntp.org");  // India time, for "turned on at"
  mqtt.setServer(BROKER, 1883);
  mqtt.setCallback(onMessage);
  connectCloud();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqtt.connected()) connectCloud();
  mqtt.loop();
}
