/**
 * ============================================================================
 * ESP32 + ASAIR ACD10 CO2 Sensor (сенсор ACD1200 тоже использует I2C)
 * ============================================================================
 * Возможности:
 *   - Чтение CO2 и температуры через I2C (библиотека RobTillaart/ACD10)
 *   - Веб-интерфейс (2 вкладки: мониторинг CO2 и настройки)
 *   - Blynk (отображение CO2 на V0, калибровка через V1)
 *   - WiFi: DHCP или статический IP
 *   - Калибровка датчика через веб-интерфейс
 *   - Конфигурация сохраняется в LittleFS (config.json)
 *   - Blynk-токен читается из blynk.txt в LittleFS
 *   - RGB светодиод — индикация качества воздуха
 *
 * ======================== ПОЛНАЯ РАСПИНОВКА ========================
 *
 *  ДАТЧИК ACD10 / ACD1200 (I2C):
 *    ACD10 VCC  -> 3.3V (или 5V — проверьте даташит вашей модели)
 *    ACD10 GND  -> GND
 *    ACD10 SDA  -> GPIO21  (ESP32 I2C SDA)
 *    ACD10 SCL  -> GPIO22  (ESP32 I2C SCL)
 *    I2C адрес  -> 0x2A (фиксированный)
 *
 *  RGB СВЕТОДИОД (common anode — общий плюс):
 *    RGB VCC (анод)  -> 3.3V
 *    RGB R (катод)   -> GPIO16  + резистор 220–330 Ом
 *    RGB G (катод)   -> GPIO17  + резистор 220–330 Ом
 *    RGB B (катод)   -> GPIO18  + резистор 220–330 Ом
 *
 *  Цвета индикации CO2:
 *    < 800  ppm  -> Зелёный          (воздух хороший)
 *    800–1200   -> Жёлтый/Оранжевый  (нормально, проветрите)
 *    1200–2000  -> Красный           (плохо, откройте окна)
 *    ≥ 2000     -> Красный мигающий  (опасно!)
 *    Прогрев    -> Синий (тусклый)
 *    Ошибка     -> Фиолетовый мигающий
 *
 * ===================================================================
 *
 * ВНИМАНИЕ: После подачи питания датчику нужно ~2 минуты на прогрев
 *           Пре-хит: 120 секунд
 * ============================================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <ACD10.h>
#include <ArduinoJson.h>
#include <time.h>

// ===================== Версия прошивки =====================
#define FIRMWARE_VERSION "2.1.0"

// ===================== Часовой пояс (смещение от UTC в секундах) =====================
// Для Москвы (UTC+3):      3 * 3600
// Для Екатеринбурга (UTC+5):  5 * 3600
#define TIMEZONE_OFFSET_SEC  (5 * 3600)

// ===================== Пины I2C для ACD10 =====================
#define ACD10_SDA_PIN  21
#define ACD10_SCL_PIN  22

// ===================== RGB светодиод (CO2 индикатор) =====================
#define LED_R_PIN  16
#define LED_G_PIN  17
#define LED_B_PIN  18
#define LED_PWM_CH_R  0
#define LED_PWM_CH_G  1
#define LED_PWM_CH_B  2
#define LED_PWM_FREQ  5000
#define LED_PWM_RES  8

// ===================== Тайминги =====================
#define CO2_READ_INTERVAL_MS   5000
#define WIFI_TIMEOUT_MS        15000
#define BLYNK_RECONNECT_DELAY  5000

// ===================== Тренд (история CO2) =====================
#define MAX_TREND_POINTS 120   // 2 часа (1 точка/мин)
#define TREND_INTERVAL_MS 60000
struct TrendPoint {
    uint16_t co2;
    uint32_t epoch;
};
TrendPoint trendBuffer[MAX_TREND_POINTS];
int trendCount = 0;
unsigned long lastTrendTime = 0;

// ===================== Структуры данных =====================

// WiFi-конфигурация
struct WiFiConfig {
  char ssid[64] = "";
  char password[64] = "";
  bool useDHCP = true;
  char staticIP[16] = "";
  char gateway[16] = "";
  char subnet[16] = "";
  char dns[16] = "";
};

// Blynk-конфигурация (читается из blynk.txt)
struct BlynkConfig {
  char templateName[64] = "CO2 Monitor";
  char authToken[64] = "";
};

// ===================== Глобальные переменные =====================

WiFiConfig wifiCfg;
BlynkConfig blynkCfg;

// Текущие показания
volatile uint32_t co2Value = 0;
volatile uint16_t temperatureRaw = 0;
volatile float temperatureValue = -999.0f;
volatile bool co2DataValid = false;
volatile bool sensorPreheatDone = false;

// Состояние WiFi
bool wifiConnected = false;
bool apModeActive = false;
unsigned long wifiConnectStart = 0;

// Web-сервер (порт 80)
WebServer server(80);

// Датчик ACD10
ACD10 mySensor(&Wire);

// Флаг перезагрузки
bool pendingReboot = false;
unsigned long rebootTime = 0;

// ===================== Прототипы функций =====================

// Файловая система
bool initFS();
bool loadConfig();
bool saveConfig();
bool parseBlynkFile();

// WiFi
bool connectToWiFi();
void startAPMode();
void checkWiFiConnection();

// ACD10
bool initSensor();
bool readSensorData();
bool calibrateSensorManual(uint16_t co2ppm);

// Web server
void handleRoot();
void handleAPICo2();
void handleAPITrend();
void handleAPITime();
void handleAPIConfig();
void handleAPIConfigSave();
void handleAPICalibrate();
void handleAPIWiFiScan();
void handleAPIWiFiStatus();
void handleAPIInfo();
void handleReboot();
void handleNotFound();

// Blynk
void initBlynk();
void runBlynk();

// RGB светодиод
void initRGB();
void setRGB(uint8_t r, uint8_t g, uint8_t b);
void updateRGBStatus();

// Общие
void printSystemInfo();

// Включаем встроенную веб-страницу
#include "webpage.h"

// ===================== Инициализация датчика ACD10 =====================
bool initSensor() {
  Wire.begin(ACD10_SDA_PIN, ACD10_SCL_PIN);
  delay(100);

  // I2C сканер - ищем все устройства на шине
  Serial.println("[I2C] Сканирование шины I2C...");
  byte error, address;
  int nDevices = 0;
  for (address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();
    if (error == 0) {
      Serial.printf("[I2C] Устройство найдено по адресу 0x%02X\n", address);
      nDevices++;
      delay(3);
    }
  }
  if (nDevices == 0) {
    Serial.println("[I2C] Устройства не найдены!");
    Serial.println("[I2C] Проверьте подключение: SDA->GPIO21, SCL->GPIO22, питание, подтяжку!");
  } else {
    Serial.printf("[I2C] Найдено устройств: %d\n", nDevices);
  }

  if (!mySensor.begin()) {
    Serial.println("[SENSOR] ACD10 не найден по I2C адресу 0x2A!");
    Serial.println("[SENSOR] Проверьте подключение SDA->GPIO21, SCL->GPIO22");
    return false;
  }

  Serial.println("[SENSOR] ACD10 обнаружен!");
  Serial.print("[SENSOR] I2C адрес: 0x");
  Serial.println(mySensor.getAddress(), HEX);

  // Проверяем прогрев
  if (mySensor.preHeatDone()) {
    sensorPreheatDone = true;
    Serial.println("[SENSOR] Прогрев завершён");
  } else {
    Serial.print("[SENSOR] Ожидание прогрева: ");
    Serial.print(mySensor.preHeatMillisLeft() / 1000);
    Serial.println(" сек");
  }

  // Читаем версию прошивки
  char fw[11];
  mySensor.readFirmwareVersion(fw);
  Serial.print("[SENSOR] Firmware: ");
  Serial.println(fw);

  return true;
}

// ===================== Чтение данных с датчика =====================
bool readSensorData() {
  static uint8_t readFailCount = 0;

  if (!sensorPreheatDone) {
    if (mySensor.preHeatDone()) {
      sensorPreheatDone = true;
      Serial.println("[SENSOR] Прогрев завершён!");
    } else {
      return false;
    }
  }

  // Отправляем запрос на чтение
  int ret = mySensor.requestSensor();
  if (ret != 0) {
    Serial.printf("[SENSOR] Ошибка запроса: %d\n", ret);
    if (++readFailCount >= 3) co2DataValid = false;
    return false;
  }

  // Ждём готовности данных (~80ms)
  unsigned long timeout = millis() + 500;
  while (!mySensor.requestReady() && millis() < timeout) {
    delay(5);
  }

  if (!mySensor.requestReady()) {
    Serial.println("[SENSOR] Таймаут ожидания данных");
    if (++readFailCount >= 3) co2DataValid = false;
    return false;
  }

  // Читаем данные
  ret = mySensor.readSensor();
  if (ret != ACD10_OK) {
    Serial.printf("[SENSOR] Ошибка чтения: %d\n", ret);
    if (ret == ACD10_CRC_ERROR) Serial.println("[SENSOR] CRC ошибка - возможно проблемы с подключением");
    if (ret == ACD10_REQUEST_ERROR) Serial.println("[SENSOR] I2C ошибка запроса - проверьте контакты");
    if (ret == ACD10_NOT_READY) Serial.println("[SENSOR] Данные ещё не готовы");
    if (++readFailCount >= 3) co2DataValid = false;
    return false;
  }

  // Получаем значения
  co2Value = mySensor.getCO2Concentration();
  temperatureRaw = mySensor.getTemperature();
  temperatureValue = temperatureRaw / 100.0f;  // температура в 0.01°C

  // Валидация значений
  if (co2Value < 300 || co2Value > 10000) {
    Serial.printf("[SENSOR] CO2 вне диапазона: %u ppm — пропущено\n", co2Value);
    if (++readFailCount >= 3) co2DataValid = false;
    return false;
  }
  if (temperatureValue < -20.0f || temperatureValue > 85.0f) {
    Serial.printf("[SENSOR] Температура вне диапазона: %.1f°C — пропущено\n", temperatureValue);
    if (++readFailCount >= 3) co2DataValid = false;
    return false;
  }

  readFailCount = 0;
  co2DataValid = true;

  Serial.printf("[CO2] %u ppm, Температура: %.2f°C (raw: %u)\n", co2Value, temperatureValue, temperatureRaw);
  return true;
}

// ===================== Калибровка =====================
bool calibrateSensorManual(uint16_t co2ppm) {
  if (co2ppm < 400 || co2ppm > 5000) {
    Serial.printf("[CALIB] Значение %u вне диапазона (400-5000)\n", co2ppm);
    return false;
  }

  Serial.printf("[CALIB] Установка ручной калибровки: %u ppm\n", co2ppm);

  // Переключаем в ручной режим
  if (!mySensor.setCalibrationMode(ACD10_CALIBRATE_MANUAL)) {
    Serial.println("[CALIB] Ошибка переключения в ручной режим");
    return false;
  }

  delay(50);

  // Устанавливаем значение
  if (!mySensor.setManualCalibration(co2ppm)) {
    Serial.println("[CALIB] Ошибка установки калибровочного значения");
    return false;
  }

  Serial.println("[CALIB] Калибровка выполнена успешно");
  return true;
}

// ===================== Файловая система =====================

bool initFS() {
  if (!LittleFS.begin(false)) {
    Serial.println("[FS] Ошибка монтирования, пробуем форматировать...");
    if (!LittleFS.begin(true)) {
      Serial.println("[FS] Критическая ошибка!");
      return false;
    }
  }
  Serial.println("[FS] LittleFS смонтирована");
  return true;
}

// Чтение строкового поля из JSON-документа с ограничением длины
static void jsonStrCpy(JsonDocument &doc, const char *key, char *dest, size_t destSize) {
  const char *val = doc[key];
  if (val) {
    strlcpy(dest, val, destSize);
  }
}

// Загрузка конфигурации из LittleFS
bool loadConfig() {
  // --- Читаем blynk.txt ---
  if (!parseBlynkFile()) {
    Serial.println("[CFG] blynk.txt не найден или повреждён");
  }

  // --- Читаем config.json ---
  if (!LittleFS.exists("/config.json")) {
    Serial.println("[CFG] config.json не найден, используем умолчания");
    return false;
  }

  File f = LittleFS.open("/config.json", "r");
  if (!f) {
    Serial.println("[CFG] Не удалось открыть config.json");
    return false;
  }

  size_t size = f.size();
  std::unique_ptr<char[]> buf(new char[size + 1]);
  f.readBytes(buf.get(), size);
  buf[size] = '\0';
  f.close();

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, buf.get());
  if (err) {
    Serial.printf("[CFG] Ошибка парсинга config.json: %s\n", err.c_str());
    return false;
  }

  jsonStrCpy(doc, "ssid", wifiCfg.ssid, sizeof(wifiCfg.ssid));
  jsonStrCpy(doc, "password", wifiCfg.password, sizeof(wifiCfg.password));
  jsonStrCpy(doc, "ip", wifiCfg.staticIP, sizeof(wifiCfg.staticIP));
  jsonStrCpy(doc, "gateway", wifiCfg.gateway, sizeof(wifiCfg.gateway));
  jsonStrCpy(doc, "subnet", wifiCfg.subnet, sizeof(wifiCfg.subnet));
  jsonStrCpy(doc, "dns", wifiCfg.dns, sizeof(wifiCfg.dns));
  wifiCfg.useDHCP = doc["dhcp"] | true;

  Serial.println("[CFG] Конфигурация загружена");
  return true;
}

// Сохранение конфигурации в LittleFS
bool saveConfig() {
  File f = LittleFS.open("/config.json", "w");
  if (!f) {
    Serial.println("[CFG] Ошибка записи config.json");
    return false;
  }

  JsonDocument doc;
  doc["ssid"] = wifiCfg.ssid;
  doc["password"] = wifiCfg.password;
  doc["dhcp"] = wifiCfg.useDHCP;
  doc["ip"] = wifiCfg.staticIP;
  doc["gateway"] = wifiCfg.gateway;
  doc["subnet"] = wifiCfg.subnet;
  doc["dns"] = wifiCfg.dns;

  serializeJsonPretty(doc, f);
  f.close();
  Serial.println("[CFG] Конфигурация сохранена");
  return true;
}

// Парсинг blynk.txt
bool parseBlynkFile() {
  if (!LittleFS.exists("/blynk.txt")) {
    Serial.println("[BLYNK] blynk.txt не найден");
    return false;
  }

  File f = LittleFS.open("/blynk.txt", "r");
  if (!f) return false;

  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();

    if (line.startsWith("#define BLYNK_TEMPLATE_NAME")) {
      int s = line.indexOf('"');
      int e = line.indexOf('"', s + 1);
      if (s >= 0 && e > s) {
        line.substring(s + 1, e).toCharArray(blynkCfg.templateName, sizeof(blynkCfg.templateName));
      }
    } else if (line.startsWith("#define BLYNK_AUTH_TOKEN")) {
      int s = line.indexOf('"');
      int e = line.indexOf('"', s + 1);
      if (s >= 0 && e > s) {
        line.substring(s + 1, e).toCharArray(blynkCfg.authToken, sizeof(blynkCfg.authToken));
      }
    }
  }
  f.close();

  Serial.printf("[BLYNK] Template: %s, Token: %s\n",
                blynkCfg.templateName,
                strlen(blynkCfg.authToken) > 0 ? "***" : "(пусто)");
  return strlen(blynkCfg.authToken) > 0;
}

// ===================== WiFi =====================

bool connectToWiFi() {
  if (strlen(wifiCfg.ssid) == 0) {
    Serial.println("[WiFi] SSID не задан");
    return false;
  }

  Serial.printf("[WiFi] Подключение к %s ", wifiCfg.ssid);

  WiFi.mode(WIFI_STA);

  if (!wifiCfg.useDHCP && strlen(wifiCfg.staticIP) > 0) {
    IPAddress ip, gw, sn, dns;
    if (ip.fromString(wifiCfg.staticIP) &&
        gw.fromString(wifiCfg.gateway) &&
        sn.fromString(wifiCfg.subnet)) {
      if (strlen(wifiCfg.dns) > 0) {
        dns.fromString(wifiCfg.dns);
      } else {
        dns = gw;
      }
      WiFi.config(ip, gw, sn, dns);
      Serial.printf("[WiFi] Статический IP: %s\n", wifiCfg.staticIP);
    } else {
      Serial.println("[WiFi] Ошибка парсинга статического IP, используем DHCP");
    }
  }

  WiFi.begin(wifiCfg.ssid, wifiCfg.password);
  wifiConnectStart = millis();

  while (millis() - wifiConnectStart < WIFI_TIMEOUT_MS) {
    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("\n[WiFi] Подключено! IP: %s\n", WiFi.localIP().toString().c_str());
      wifiConnected = true;
      return true;
    }
    delay(500);
    Serial.print(".");
  }

  Serial.printf("\n[WiFi] Таймаут подключения (статус: %d)\n", WiFi.status());
  wifiConnected = false;
  return false;
}

void startAPMode() {
  Serial.println("[WiFi] Режим AP: ESP32_CO2_Config");
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("ESP32_CO2_Config", "12345678");
  Serial.printf("[WiFi] AP IP: %s\n", WiFi.softAPIP().toString().c_str());
  apModeActive = true;
}

void checkWiFiConnection() {
  if (wifiConnected && WiFi.status() != WL_CONNECTED) {
    Serial.println("[WiFi] Соединение потеряно, переподключение...");
    wifiConnected = false;
    wifiConnectStart = millis();
  }

  if (!wifiConnected && !apModeActive && WiFi.status() != WL_CONNECTED) {
    if (millis() - wifiConnectStart > 30000) {
      connectToWiFi();
    }
  }
}

// ===================== Веб-сервер =====================

void handleRoot() {
  server.send(200, "text/html", WEBPAGE_HTML);
}

// ===================== API: CO2 =====================
void handleAPICo2() {
  JsonDocument doc;
  doc["co2"] = (uint32_t)co2Value;
  doc["temperature"] = serialized(String(temperatureValue, 1));
  doc["valid"] = co2DataValid;
  doc["preheatDone"] = sensorPreheatDone;
  doc["preheatLeft"] = sensorPreheatDone ? 0 : (mySensor.preHeatMillisLeft() / 1000);
  doc["uptime"] = millis() / 1000;
  String json;
  json.reserve(256);
  serializeJson(doc, json);
  server.send(200, "application/json", json);
}

// ===================== API: тренд CO2 =====================
void handleAPITrend() {
  JsonDocument doc;
  JsonArray points = doc["points"].to<JsonArray>();
  for (int i = 0; i < trendCount; i++) {
    JsonObject p = points.add<JsonObject>();
    p["t"] = trendBuffer[i].epoch;
    p["v"] = trendBuffer[i].co2;
  }
  String json;
  json.reserve(2048);
  serializeJson(doc, json);
  server.send(200, "application/json", json);
}

// ===================== API: время =====================
void handleAPITime() {
  time_t now = time(nullptr);
  JsonDocument doc;
  doc["epoch"] = (now >= 100000) ? (unsigned long)now : 0;
  doc["tzOffset"] = TIMEZONE_OFFSET_SEC;
  String json;
  json.reserve(128);
  serializeJson(doc, json);
  server.send(200, "application/json", json);
}

// ===================== API: конфигурация =====================
void handleAPIConfig() {
  // Маскируем токен — показываем только первые 4 символа
  String rawToken = String(blynkCfg.authToken);
  String maskedToken = rawToken.length() > 4 ? rawToken.substring(0, 4) + "****" : rawToken;

  JsonDocument doc;
  doc["ssid"] = wifiCfg.ssid;
  doc["dhcp"] = wifiCfg.useDHCP;
  doc["ip"] = wifiCfg.staticIP;
  doc["gateway"] = wifiCfg.gateway;
  doc["subnet"] = wifiCfg.subnet;
  doc["dns"] = wifiCfg.dns;
  doc["blynkTemplate"] = blynkCfg.templateName;
  doc["blynkToken"] = maskedToken;
  doc["wifiConnected"] = wifiConnected;
  doc["wifiIP"] = wifiConnected ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  doc["rssi"] = wifiConnected ? WiFi.RSSI() : -999;
  String json;
  json.reserve(512);
  serializeJson(doc, json);
  server.send(200, "application/json", json);
}

// ===================== API: сохранение =====================
void handleAPIConfigSave() {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\": \"no data\"}");
    return;
  }

  String body = server.arg("plain");
  Serial.printf("[API] Сохранение конфигурации: %s\n", body.c_str());

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, body);
  if (err) {
    Serial.printf("[API] Ошибка парсинга JSON: %s\n", err.c_str());
    JsonDocument rsp;
    rsp["error"] = "invalid JSON";
    rsp["detail"] = err.c_str();
    String json;
    serializeJson(rsp, json);
    server.send(400, "application/json", json);
    return;
  }

  // Обязательное поле
  const char *newSsid = doc["ssid"];
  if (!newSsid || strlen(newSsid) == 0) {
    server.send(400, "application/json", "{\"error\": \"SSID не может быть пустым\"}");
    return;
  }

  jsonStrCpy(doc, "ssid", wifiCfg.ssid, sizeof(wifiCfg.ssid));
  // Пустой password = "не менять"
  {
    const char *newPass = doc["password"];
    if (newPass && strlen(newPass) > 0) {
      strlcpy(wifiCfg.password, newPass, sizeof(wifiCfg.password));
    }
  }
  jsonStrCpy(doc, "ip", wifiCfg.staticIP, sizeof(wifiCfg.staticIP));
  jsonStrCpy(doc, "gateway", wifiCfg.gateway, sizeof(wifiCfg.gateway));
  jsonStrCpy(doc, "subnet", wifiCfg.subnet, sizeof(wifiCfg.subnet));
  jsonStrCpy(doc, "dns", wifiCfg.dns, sizeof(wifiCfg.dns));
  wifiCfg.useDHCP = doc["dhcp"] | true;

  if (saveConfig()) {
    server.send(200, "application/json", "{\"status\": \"ok\", \"message\": \"Сохранено. Перезагрузка через 3 сек...\"}");
    pendingReboot = true;
    rebootTime = millis() + 3000;
  } else {
    server.send(500, "application/json", "{\"error\": \"Ошибка записи\"}");
  }
}

// ===================== API: калибровка =====================
void handleAPICalibrate() {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\": \"no data\"}");
    return;
  }

  String body = server.arg("plain");
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, body);
  if (err) {
    JsonDocument rsp;
    rsp["status"] = "error";
    rsp["message"] = "Invalid JSON";
    String json;
    serializeJson(rsp, json);
    server.send(400, "application/json", json);
    return;
  }

  uint16_t calValue = doc["value"] | 400;

  if (calValue < 400 || calValue > 5000) {
    JsonDocument rsp;
    rsp["status"] = "error";
    rsp["message"] = "Значение должно быть 400-5000 ppm";
    String json;
    serializeJson(rsp, json);
    server.send(400, "application/json", json);
    return;
  }

  Serial.printf("[API] Калибровка: %u ppm\n", calValue);

  bool ok = calibrateSensorManual(calValue);

  JsonDocument rsp;
  if (ok) {
    rsp["status"] = "ok";
    rsp["message"] = "Калибровка выполнена";
  } else {
    rsp["status"] = "error";
    rsp["message"] = "Ошибка калибровки. Проверьте подключение датчика.";
  }
  String json;
  serializeJson(rsp, json);
  server.send(ok ? 200 : 500, "application/json", json);
}

// ===================== API: WiFi сканирование =====================
void handleAPIWiFiScan() {
  int n = WiFi.scanComplete();

  if (n == -1) {
    // Сканирование уже выполняется — не начинаем новое, ждём
    server.send(200, "application/json", "{\"status\": \"scanning\"}");
    return;
  }

  if (n == -2) {
    // Сканирование ещё не запускали — запускаем
    WiFi.scanNetworks(true);
    server.send(200, "application/json", "{\"status\": \"scanning\"}");
    return;
  }

  JsonDocument doc;
  JsonArray networks = doc["networks"].to<JsonArray>();

  if (n > 0) {
    for (int i = 0; i < n; i++) {
      JsonObject net = networks.add<JsonObject>();
      net["ssid"] = WiFi.SSID(i);
      net["rssi"] = WiFi.RSSI(i);
      net["enc"] = WiFi.encryptionType(i);
    }
  }

  String json;
  json.reserve(1024);
  serializeJson(doc, json);
  server.send(200, "application/json", json);
  WiFi.scanDelete();
}

// ===================== API: статус WiFi =====================
void handleAPIWiFiStatus() {
  JsonDocument doc;
  doc["connected"] = wifiConnected;
  doc["ssid"] = wifiConnected ? WiFi.SSID() : "";
  doc["ip"] = wifiConnected ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  doc["rssi"] = wifiConnected ? WiFi.RSSI() : -999;
  doc["apMode"] = apModeActive;

  String json;
  serializeJson(doc, json);
  server.send(200, "application/json", json);
}

// ===================== API: информация =====================
void handleAPIInfo() {
  JsonDocument doc;
  doc["firmware"] = FIRMWARE_VERSION;
  doc["uptime"] = millis() / 1000;
  doc["freeHeap"] = ESP.getFreeHeap();
  doc["chipModel"] = ESP.getChipModel();
  doc["chipRevision"] = ESP.getChipRevision();
  doc["cpuFreqMHz"] = ESP.getCpuFreqMHz();

  String json;
  serializeJson(doc, json);
  server.send(200, "application/json", json);
}

// ===================== Перезагрузка =====================
void handleReboot() {
  server.send(200, "application/json", "{\"status\": \"rebooting\"}");
  delay(500);
  ESP.restart();
}

// ===================== 404 =====================
void handleNotFound() {
  server.send(404, "application/json", "{\"error\": \"not found\"}");
}

// ===================== Blynk =====================

void initBlynk() {
  if (strlen(blynkCfg.authToken) > 0 && wifiConnected) {
    Serial.println("[BLYNK] Инициализация Blynk...");
    Blynk.config(blynkCfg.authToken);
    Blynk.connect(3000);
  }
}

void runBlynk() {
  static unsigned long lastBlynkReconnect = 0;
  const unsigned long BLYNK_RECONNECT_INTERVAL = 30000;

  if (wifiConnected && strlen(blynkCfg.authToken) > 0 && Blynk.connected()) {
    Blynk.run();
  } else if (wifiConnected && strlen(blynkCfg.authToken) > 0 &&
             !Blynk.connected() &&
             millis() - lastBlynkReconnect >= BLYNK_RECONNECT_INTERVAL) {
    Serial.println("[BLYNK] Попытка переподключения...");
    Blynk.connect(3000);
    lastBlynkReconnect = millis();
  }
}

// Blynk: калибровка через V1
BLYNK_WRITE(V1) {
  int cmd = param.asInt();
  if (cmd >= 400 && cmd <= 5000) {
    Serial.printf("[BLYNK] Калибровка: %d ppm\n", cmd);
    calibrateSensorManual((uint16_t)cmd);
  }
}

// ===================== RGB светодиод =====================
void initRGB() {
  ledcSetup(LED_PWM_CH_R, LED_PWM_FREQ, LED_PWM_RES);
  ledcSetup(LED_PWM_CH_G, LED_PWM_FREQ, LED_PWM_RES);
  ledcSetup(LED_PWM_CH_B, LED_PWM_FREQ, LED_PWM_RES);
  ledcAttachPin(LED_R_PIN, LED_PWM_CH_R);
  ledcAttachPin(LED_G_PIN, LED_PWM_CH_G);
  ledcAttachPin(LED_B_PIN, LED_PWM_CH_B);
  // Common anode: LOW = ON, поэтому инвертируем значения
  setRGB(0, 0, 0); // все выключены
  Serial.println("[RGB] LED инициализирован (GPIO16=R, GPIO17=G, GPIO18=B)");
}

// Установка цвета (0-255, где 0 = выкл, 255 = макс. яркость)
void setRGB(uint8_t r, uint8_t g, uint8_t b) {
  // Инверсия для common anode: duty = 255 - brightness
  ledcWrite(LED_PWM_CH_R, 255 - r);
  ledcWrite(LED_PWM_CH_G, 255 - g);
  ledcWrite(LED_PWM_CH_B, 255 - b);
}

// Обновление цвета по текущему CO2
void updateRGBStatus() {
  static unsigned long lastBlink = 0;
  static bool blinkState = false;

  if (!sensorPreheatDone) {
    // Прогрев — синий
    setRGB(0, 0, 80);
    return;
  }

  if (!co2DataValid || co2Value == 0) {
    // Нет данных — фиолетовый мигающий
    if (millis() - lastBlink > 500) {
      blinkState = !blinkState;
      lastBlink = millis();
      setRGB(blinkState ? 255 : 0, 0, blinkState ? 255 : 0);
    }
    return;
  }

  if (co2Value >= 2000) {
    // Опасно! — красный мигающий 500ms
    if (millis() - lastBlink > 250) {
      blinkState = !blinkState;
      lastBlink = millis();
      setRGB(blinkState ? 255 : 0, 0, 0);
    }
    return;
  }

  if (co2Value >= 1200) {
    // Плохо — красный
    setRGB(255, 20, 0);
    return;
  }

  if (co2Value >= 800) {
    // Нормально, но проветрить — жёлтый/оранжевый
    setRGB(255, 160, 0);
    return;
  }

  // Хорошо — зелёный
  setRGB(0, 255, 0);
}

// ===================== Информация о системе =====================
void printSystemInfo() {
  Serial.println("\n========== ESP32 CO2 Monitor ==========");
  Serial.printf("Прошивка: v%s\n", FIRMWARE_VERSION);
  Serial.printf("Чип: %s rev.%d\n", ESP.getChipModel(), ESP.getChipRevision());
  Serial.printf("Свободно RAM: %d байт\n", ESP.getFreeHeap());
  Serial.printf("Датчик: ACD10 (I2C 0x%02X, SDA=GPIO%d, SCL=GPIO%d)\n",
                mySensor.getAddress(), ACD10_SDA_PIN, ACD10_SCL_PIN);
  Serial.printf("Прогрев: %s\n", sensorPreheatDone ? "завершён" : "идёт...");
  if (!sensorPreheatDone) {
    Serial.printf("Осталось: %u сек\n", mySensor.preHeatMillisLeft() / 1000);
  }
  Serial.printf("Blynk Template: %s\n", blynkCfg.templateName);
  Serial.printf("Blynk Token: %s\n", strlen(blynkCfg.authToken) > 0 ? "задан" : "НЕ ЗАДАН!");
  Serial.printf("WiFi SSID: %s\n", strlen(wifiCfg.ssid) > 0 ? wifiCfg.ssid : "(не задан)");
  Serial.printf("WiFi режим: %s\n", wifiCfg.useDHCP ? "DHCP" : "Статический IP");
  if (wifiConnected) {
    Serial.printf("IP адрес: %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("RSSI: %d dBm\n", WiFi.RSSI());
  } else if (apModeActive) {
    Serial.printf("AP IP: %s\n", WiFi.softAPIP().toString().c_str());
  }
  Serial.println("=======================================\n");
}

// ===================== SETUP =====================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=== ESP32 CO2 Monitor v" FIRMWARE_VERSION " ===");

  // Файловая система
  if (!initFS()) {
    Serial.println("[FS] Критическая ошибка! Продолжаем без файловой системы.");
  }

  // Загрузка конфигурации
  loadConfig();

  // Инициализация датчика (I2C)
  initSensor();

  // Инициализация RGB светодиода
  initRGB();

  // Попытка подключения к WiFi
  bool wifiOk = connectToWiFi();

  // Если не удалось — запускаем AP режим
  if (!wifiOk) {
    startAPMode();
  }

  // Настройка веб-сервера
  server.on("/", handleRoot);
  server.on("/api/co2", handleAPICo2);
  server.on("/api/trend", handleAPITrend);
  server.on("/api/time", handleAPITime);
  server.on("/api/config", HTTP_GET, handleAPIConfig);
  server.on("/api/config", HTTP_POST, handleAPIConfigSave);
  server.on("/api/calibrate", HTTP_POST, handleAPICalibrate);
  server.on("/api/wifi/scan", handleAPIWiFiScan);
  server.on("/api/wifi/status", handleAPIWiFiStatus);
  server.on("/api/info", handleAPIInfo);
  server.on("/api/reboot", HTTP_POST, handleReboot);
  server.onNotFound(handleNotFound);
  server.begin();

  // Информация о системе
  printSystemInfo();

  // NTP синхронизация
  if (wifiConnected) {
    configTime(TIMEZONE_OFFSET_SEC, 0, "pool.ntp.org", "time.nist.gov");
    Serial.printf("[NTP] Синхронизация времени (фоновая, UTC%+d)...\n", TIMEZONE_OFFSET_SEC / 3600);
  }

  Serial.printf("[WEB] http://%s\n",
                wifiConnected ? WiFi.localIP().toString().c_str() :
                WiFi.softAPIP().toString().c_str());

  // Инициализация Blynk
  initBlynk();
}

// ===================== LOOP =====================
void loop() {
  // Веб-сервер
  server.handleClient();

  // Blynk
  runBlynk();

  // Проверка WiFi
  static unsigned long lastWifiCheck = 0;
  if (millis() - lastWifiCheck > 10000) {
    checkWiFiConnection();
    lastWifiCheck = millis();
  }

  // Чтение CO2
  static unsigned long lastRead = 0;
  if (millis() - lastRead >= CO2_READ_INTERVAL_MS) {
    bool readOk = readSensorData();
    lastRead = millis();

    // Сохраняем в тренд (раз в минуту) — не пишем точки без NTP-времени
    if (readOk && co2DataValid && millis() - lastTrendTime >= TREND_INTERVAL_MS) {
      lastTrendTime = millis();
      time_t now = time(nullptr);
      uint32_t epoch = (now >= 100000) ? (uint32_t)now : 0;
      if (epoch > 0) {
        if (trendCount < MAX_TREND_POINTS) {
          trendBuffer[trendCount].co2 = co2Value;
          trendBuffer[trendCount].epoch = epoch;
          trendCount++;
        } else {
          memmove(trendBuffer, trendBuffer + 1, (MAX_TREND_POINTS - 1) * sizeof(TrendPoint));
          trendBuffer[MAX_TREND_POINTS - 1].co2 = co2Value;
          trendBuffer[MAX_TREND_POINTS - 1].epoch = epoch;
        }
      }
    }

    // Отправка в Blynk
    if (wifiConnected && Blynk.connected() && co2DataValid) {
      Blynk.virtualWrite(V0, co2Value);
    }
  }

  // Обновление RGB светодиода (каждый цикл, для плавного мигания)
  updateRGBStatus();

  // Перезагрузка
  if (pendingReboot && millis() >= rebootTime) {
    Serial.println("[SYS] Перезагрузка...");
    ESP.restart();
  }

  delay(10);
}
