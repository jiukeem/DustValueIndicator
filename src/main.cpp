#include <Arduino.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "secrets.h"

const int LED_PIN = 23;
const char* logFilePath = "/pm25_log.txt";
const char* serverUrl = "http://192.168.0.14:3000/pm25";

// Function declarations
int getDustValue();
int getDustValueFromSerial();
int getDustValueFromLocalServer();
String getAirStatus(int pm25);
String makeLogLine(int pm25, String status);
void saveLog(String logLine);
void printSavedLogs();
void showLedStatus(String status);
void blinkLed(int intervalMs, int count);
void connectToWifi();
void clearLogs();

void setup() {
  pinMode(LED_PIN, OUTPUT);

  Serial.begin(115200);
  delay(1000);

  Serial.println("=== M3 PM2.5 Log Save Test Started ===");

  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS mount failed.");
    return;
  }

  Serial.println("LittleFS mounted.");

  // clearLogs(); activate only for resetting saved logs.

  connectToWifi();

  Serial.println("Existing logs:");
  printSavedLogs();
  Serial.println("=== New logs start below ===");
}

void loop() {
  int pm25 = getDustValue();

  if (pm25 < 0) {
    Serial.println("Failed to get PM2.5 from server.");
    showLedStatus("CONNECTION_ERROR");

    String logLine = makeLogLine(-1, "connection error");
    saveLog(logLine);

    delay(5000);
    return;
  }

  String status = getAirStatus(pm25);

  String logLine = makeLogLine(pm25, status);

  Serial.println(logLine);
  saveLog(logLine);

  showLedStatus(status);

  delay(3000);
}

int getDustValue() {
  return getDustValueFromLocalServer();
}

int getDustValueFromSerial() {
  Serial.println();
  Serial.println("Enter PM2.5 value and press Enter:");

  while(!Serial.available()) {
    delay(100);
  }

  String input = Serial.readStringUntil('\n');
  input.trim();

  int pm25 = input.toInt();

  Serial.print("Input PM2.5: ");
  Serial.println(pm25);

  return pm25;
}

int getDustValueFromLocalServer() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi is not connected. Using fallback value.");
    return -1;
  }

  HTTPClient http;

  Serial.print("Requesting PM2.5 from server: ");
  Serial.println(serverUrl);

  http.begin(serverUrl);

  int httpCode = http.GET();

  if (httpCode <= 0) {
    Serial.print("HTTP request failed. Error: ");
    Serial.println(http.errorToString(httpCode));
    http.end();
    return -1;
  }

  Serial.print("HTTP status code: ");
  Serial.println(httpCode);

  if (httpCode != 200) {
    Serial.println("Server returned non-200 response.");
    http.end();
    return -1;
  }

  String payload = http.getString();

  Serial.print("Response: ");
  Serial.println(payload);

  http.end();

  int pm25Index = payload.indexOf("\"pm25\":");

  if (pm25Index == -1) {
    Serial.println("pm25 field not found in response.");
    return -1;
  }

  int valueStartIndex = pm25Index + 7;
  int valueEndIndex = payload.indexOf("}", valueStartIndex);

  if (valueEndIndex == -1) {
    Serial.println("Invalid JSON format.");
    return -1;
  }

  String pm25String = payload.substring(valueStartIndex, valueEndIndex);
  pm25String.trim();

  int pm25 = pm25String.toInt();

  Serial.print("Parsed PM2.5: ");
  Serial.println(pm25);

  return pm25;
}

String getAirStatus(int pm25) {
  if (pm25 <= 15) {
    return "GOOD";
  } else if (pm25 <= 35) {
    return "NORMAL";
  } else if (pm25 <= 75) {
    return "BAD";
  } else {
    return "VERY_BAD";
  }
}

String makeLogLine(int pm25, String status) {
  unsigned long uptimeSeconds = millis() / 1000;

  String line = "";
  line += "uptime=";
  line += uptimeSeconds;
  line += "s";
  line += " | PM2.5: ";
  line += pm25;
  line += " | Status: ";
  line += status;

  return line;
}

void saveLog(String logLine) {
  File file = LittleFS.open(logFilePath, FILE_APPEND);

  if (!file) {
    Serial.println("Failed to open log file.");
    return;
  }

  file.println(logLine);
  file.close();

  Serial.println("Saved to log.");
}

void printSavedLogs() {
  File file = LittleFS.open(logFilePath, FILE_READ);

  if (!file) {
    Serial.println("No saved log file yet.");
    return;
  }

  while (file.available()) {
    Serial.write(file.read());
  }

  file.close();
}

void showLedStatus(String status) {
  if (status == "GOOD") {
    digitalWrite(LED_PIN, HIGH);
    delay(1000);
  } 
  else if (status == "NORMAL") {
    blinkLed(500, 2);
  } 
  else if (status == "BAD") {
    blinkLed(250, 4);
  } 
  else if (status == "VERY_BAD") {
    blinkLed(125, 8);
  }
  else if (status == "CONNECTION_ERROR") {
    blinkLed(100, 2);
    delay(300);
    blinkLed(100, 2);
  }

  digitalWrite(LED_PIN, LOW);
}

void blinkLed(int intervalMs, int count) {
  for (int i = 0; i < count; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(intervalMs);
    digitalWrite(LED_PIN, LOW);
    delay(intervalMs);
  }
}

void connectToWifi() {
  Serial.println();
  Serial.println("=== Wi-Fi Connection Test ===");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to Wi-Fi");

  int retryCount = 0;

  while (WiFi.status() != WL_CONNECTED && retryCount < 20) {
    delay(500);
    Serial.print(".");
    retryCount++;
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi connected.");
    Serial.print("SSID: ");
    Serial.println(WIFI_SSID);
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi connection failed.");
    Serial.print("WiFi status code: ");
    Serial.println(WiFi.status());
  }

  Serial.println("=== Wi-Fi Test Finished ===");
  Serial.println();
}

void clearLogs() {
  if (LittleFS.exists(logFilePath)) {
    LittleFS.remove(logFilePath);
    Serial.println("Log file cleared.");
  } else {
    Serial.println("No log file to clear");
  }
}