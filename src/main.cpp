#include <Arduino.h>
#include <LittleFS.h>

const int LED_PIN = 23;
const char* logFilePath = "/pm25_log.txt";

// Function declarations
int getDustValue();
String getAirStatus(int pm25);
String makeLogLine(int pm25, String status);
void saveLog(String logLine);
void printSavedLogs();
void showLedStatus(String status);
void blinkLed(int intervalMs, int count);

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
  Serial.println("Existing logs:");
  printSavedLogs();
  Serial.println("=== New logs start below ===");
}

void loop() {
  int pm25 = getDustValue();
  String status = getAirStatus(pm25);

  String logLine = makeLogLine(pm25, status);

  Serial.println(logLine);
  saveLog(logLine);

  showLedStatus(status);

  delay(3000);
}

int getDustValue() {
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
    blinkLed(700, 2);
  } 
  else if (status == "BAD") {
    blinkLed(250, 4);
  } 
  else if (status == "VERY_BAD") {
    blinkLed(100, 8);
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