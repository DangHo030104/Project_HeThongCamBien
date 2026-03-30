/* BLYNK */
#define BLYNK_PRINT Serial // Cho phép debug qua Serial Monitor

#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "DHT.h"
#include "time.h"
#include <EEPROM.h>
#include <WebServer.h>
#include <ArduinoJson.h>

#include "secrets.h"
#include <BlynkSimpleEsp32.h>

/* OLED */
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

/* DHT11 */
#define DHTPIN 4
#define DHTTYPE DHT11

/* RELAY1 -> Quạt */
#define FAN_PIN 13

/* PIR */
#define PIR_PIN 5

/* Button Reset WiFi */
#define BTN_PIN 0

/* EEPROM */
#define EEPROM_SIZE 128
#define SSID_ADDR 0
#define PASS_ADDR 32

/* WebServer */
WebServer webServer(80);

/* WiFi config */
String ssid = "";
String password = "";
bool wifiConnected = false;
unsigned long lastTimePress = 0;

// Cài đặt thời gian NTP
const char *ntpServer = "pool.ntp.org"; // Máy chủ thời gian NTP
const long gmtOffset_sec = 7 * 3600;    // Việt Nam GMT+7 -> 7 giờ = 7 * 3600 giây
const int daylightOffset_sec = 0;       // Việt Nam không có DST (Daylight Saving Time) nên đặt là 0

/* Variables Global */
bool fanState = false;
bool motionDetected = false;
bool autoMode = true; // 0: MANUAL, 1: AUTO

float temp = 0;
float humi = 0;

float tempOnFan = 30.0;
float tempOffFan = 29.0;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
DHT dht(DHTPIN, DHTTYPE);
BlynkTimer timer; // Sử dụng BlynkTimer để quản lý các tác vụ định kỳ

/* HTML cấu hình WiFi */
const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>ESP32 WiFi Config</title>
  <style>
    body{font-family:Arial;padding:20px}
    button{width:120px;height:40px;margin-top:10px}
    label,span{font-size:18px}
    input,select{margin-bottom:10px;width:240px;height:30px}
  </style>
</head>
<body>
  <h2>ESP32 WiFi Config</h2>
  <label>Wifi name:</label><br>
  <select id="ssid">
    <option value="">Choose wifi name</option>
  </select><br>

  <label>Password:</label><br>
  <input id="password" type="text"><br>

  <button onclick="scanWifi()">SCAN</button>
  <button onclick="saveWifi()">SAVE</button>
  <button onclick="reStart()">RESTART</button>

  <script>
    let xhttp = new XMLHttpRequest();

    window.onload = function() {
      scanWifi();
    }

    function scanWifi(){
      xhttp.onreadystatechange = function(){
        if(xhttp.readyState == 4 && xhttp.status == 200){
          let data = xhttp.responseText;
          let obj = JSON.parse(data);
          let select = document.getElementById("ssid");
          select.innerHTML = '<option value="">Choose wifi name</option>';
          for(let i=0; i<obj.length; i++){
            select[select.length] = new Option(obj[i], obj[i]);
          }
        }
      }
      xhttp.open("GET", "/scanWifi", true);
      xhttp.send();
    }

    function saveWifi(){
      let ssid = document.getElementById("ssid").value;
      let pass = document.getElementById("password").value;

      xhttp.onreadystatechange = function(){
        if(xhttp.readyState == 4 && xhttp.status == 200){
          alert(xhttp.responseText);
        }
      }
      xhttp.open("GET", "/saveWifi?ssid=" + encodeURIComponent(ssid) + "&pass=" + encodeURIComponent(pass), true);
      xhttp.send();
    }

    function reStart(){
      xhttp.onreadystatechange = function(){
        if(xhttp.readyState == 4 && xhttp.status == 200){
          alert(xhttp.responseText);
        }
      }
      xhttp.open("GET", "/reStart", true);
      xhttp.send();
    }
  </script>
</body>
</html>
)rawliteral";

// ===== Web handlers =====
void setupWebServer()
{
  webServer.on("/", []()
               { webServer.send(200, "text/html", html); });

  webServer.on("/scanWifi", []()
               {
    Serial.println("Scanning wifi network...");

    WiFi.mode(WIFI_AP_STA);
    int wifi_nets = WiFi.scanNetworks();
    DynamicJsonDocument doc(1024);

    for (int i = 0; i < wifi_nets; i++)
    {
      doc.add(WiFi.SSID(i));
    }

    String wifiList;
    serializeJson(doc, wifiList);
    webServer.send(200, "application/json", wifiList); });

  webServer.on("/saveWifi", []()
               {
    String ssid_temp = webServer.arg("ssid");
    String password_temp = webServer.arg("pass");

    if (ssid_temp.length() == 0)
    {
      webServer.send(400, "text/plain", "SSID is empty!");
      return;
    }

    EEPROM.writeString(SSID_ADDR, ssid_temp);
    EEPROM.writeString(PASS_ADDR, password_temp);
    EEPROM.commit();

    webServer.send(200, "text/plain", "WiFi saved! Please restart ESP32."); });

  webServer.on("/reStart", []()
               {
    webServer.send(200, "text/plain", "ESP32 is restarting...");
    delay(1500);
    ESP.restart(); });

  webServer.begin();
  Serial.println("WebServer started");
}

// ===== Đọc WiFi từ EEPROM =====
void loadWifiFromEEPROM()
{
  ssid = EEPROM.readString(SSID_ADDR);
  password = EEPROM.readString(PASS_ADDR);

  ssid.trim();
  password.trim();

  Serial.println("Saved SSID: " + ssid);
  Serial.println("Saved PASS: " + password);
}

// ===== Xóa WiFi đã lưu =====
void clearWifiCredentials()
{
  for (int i = 0; i < EEPROM_SIZE; i++)
  {
    EEPROM.write(i, 0);
  }
  EEPROM.commit();
  Serial.println("EEPROM cleared!");
}

// ===== Kiểm tra nút giữ 5 giây để reset WiFi =====
void checkButton()
{
  if (digitalRead(BTN_PIN) == LOW)
  {
    if (lastTimePress == 0)
      lastTimePress = millis();

    if (millis() - lastTimePress >= 5000)
    {
      Serial.println("Button held 5s -> reset WiFi config");
      clearWifiCredentials();

      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(5, 20);
      display.println("WiFi config cleared");
      display.setCursor(5, 35);
      display.println("Restarting...");
      display.display();

      delay(1500);
      ESP.restart();
    }
  }
  else
  {
    lastTimePress = 0;
  }
}

// ===== Tạo AP cấu hình =====
void startConfigPortal()
{
  wifiConnected = false;

  WiFi.disconnect(true, true);
  delay(500);

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("ESP32_Config");

  Serial.println("Config portal started");
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("CONFIG WIFI MODE");
  display.setCursor(0, 16);
  display.println("AP: ESP32_Config");
  display.setCursor(0, 30);
  display.print("IP: ");
  display.println(WiFi.softAPIP());
  display.setCursor(0, 48);
  display.println("Open browser to config");
  display.display();

  setupWebServer();
}

// ===== Thử kết nối WiFi đã lưu =====
bool connectToSavedWifi()
{
  if (ssid.length() == 0)
  {
    Serial.println("No saved WiFi");
    return false;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());

  Serial.print("Connecting WiFi");
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 18);
  display.println("Connecting WiFi...");
  display.setCursor(0, 34);
  display.println(ssid);
  display.display();

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000)
  {
    delay(500);
    Serial.print(".");
    checkButton();
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED)
  {
    wifiConnected = true;
    Serial.println("WiFi connected");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 18);
    display.println("WiFi connected!");
    display.setCursor(0, 34);
    display.print("IP: ");
    display.println(WiFi.localIP());
    display.display();
    delay(1500);

    return true;
  }

  Serial.println("WiFi connect failed");
  return false;
}

// ===== Icon nhiệt kế =====
void drawThermometerIcon(int x, int y)
{
  display.drawCircle(x + 4, y + 12, 4, SSD1306_WHITE);  // bầu
  display.drawRect(x + 3, y + 1, 3, 10, SSD1306_WHITE); // thân
  display.fillRect(x + 4, y + 5, 1, 6, SSD1306_WHITE);  // cột
  display.fillCircle(x + 4, y + 12, 2, SSD1306_WHITE);
}

// ===== Icon giọt nước =====
void drawDropIcon(int x, int y)
{
  display.drawCircle(x + 4, y + 10, 4, SSD1306_WHITE);
  display.drawTriangle(x + 4, y, x, y + 8, x + 8, y + 8, SSD1306_WHITE);
}

// ===== Lấy giờ dạng HH:MM:SS =====
String getTimeString()
{
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) // Lấy thời gian thất bại
  {
    return "--:--:--";
  }

  char timeStr[9];
  strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &timeinfo); // Định dạng giờ: HH:MM:SS
  return String(timeStr);
}

/* ===== Đồng bộ từ Blynk khi kết nối (Giữ nguyên trạng thái MODE trước đó khi khởi động lại ESP32 ~ TH mất điện) ===== */
BLYNK_CONNECTED()
{
  Serial.println("Blynk connected -> sync V2, V3");
  Blynk.syncVirtual(V2, V3);
}

// ===== Blynk nhận nút bật/tắt quạt =====
BLYNK_WRITE(V2)
{
  int value = param.asInt();

  /* Log */
  Serial.print("Log V2: received: ");
  Serial.print(value);
  Serial.print(" | autoMode = ");
  Serial.println(autoMode);

  // chỉ cho phép điều khiển tay khi MANUAL ~ autoMode = false
  if (!autoMode)
  {
    fanState = (value == 1);
    digitalWrite(FAN_PIN, fanState ? HIGH : LOW);
  }
}

BLYNK_WRITE(V3)
{
  int value = param.asInt();

  /* Log */
  Serial.print("Log V3: received: ");
  Serial.print(value);

  autoMode = (value == 1);

  Serial.print(" | Mode set to: ");
  Serial.println(autoMode ? "AUTO" : "MANUAL");
}

BLYNK_WRITE(V6)
{
  tempOnFan = param.asInt();
  Serial.print("Log V6: received: ");
  Serial.println(tempOnFan);
}

BLYNK_WRITE(V7)
{
  tempOffFan = param.asInt();
  Serial.print("Log V7: received: ");
  Serial.println(tempOffFan);
}

// ===== Gửi dữ liệu lên Blynk =====
void sendDataToBlynk()
{
  Blynk.virtualWrite(V0, temp);
  Blynk.virtualWrite(V1, humi);
  Blynk.virtualWrite(V2, fanState ? 1 : 0);
  Blynk.virtualWrite(V3, autoMode ? 1 : 0);
  Blynk.virtualWrite(V4, motionDetected ? 1 : 0);
  Blynk.virtualWrite(V5, fanState ? "ON" : "OFF");
  Blynk.virtualWrite(V6, tempOnFan);
  Blynk.virtualWrite(V7, tempOffFan);
}

// ===== Đọc DHT11  =====
void readDHT_Task()
{
  humi = dht.readHumidity();
  temp = dht.readTemperature();

  if (isnan(humi) || isnan(temp)) // kiểm tra dữ liệu có phải hợp lệ?
  {
    Serial.println("Error reading DHT11!");
    return;
  }
}

// ===== Logic diều khiển quạt =====
void controlFan_Task()
{
  motionDetected = digitalRead(PIR_PIN);

  if (autoMode)
  {
    if (!fanState && temp >= tempOnFan && motionDetected)
    {
      fanState = true;
    }
    else if (fanState && (temp <= tempOffFan || !motionDetected))
    {
      fanState = false;
    }
  }

  digitalWrite(FAN_PIN, fanState ? HIGH : LOW);
}

// ===== OLED =====
void updateOLED_Task()
{
  display.clearDisplay();

  // Viền ngoài (0,0) -> (128,64)
  display.drawRect(0, 0, 128, 64, SSD1306_WHITE);

  // Dòng thời gian
  display.setTextSize(1);
  display.setCursor(5, 4);
  display.print("Time:");
  display.setCursor(38, 4);
  display.print(getTimeString());

  // Đường phân cách
  display.drawLine(1, 14, 126, 14, SSD1306_WHITE);

  // Temp + icon
  drawThermometerIcon(6, 18);
  display.setTextSize(1);
  display.setCursor(20, 22);
  display.print("Temp:");

  display.setTextSize(2);
  display.setCursor(55, 18);
  display.print(temp, 1);
  display.print((char)247); // ký hiệu °
  display.print("C");

  // Humi + icon
  drawDropIcon(6, 42);
  display.setTextSize(1);
  display.setCursor(20, 46);
  display.print("Humi:");

  display.setTextSize(2);
  display.setCursor(55, 42);
  display.print(humi, 1);
  display.print("%");

  // Cập nhật OLED
  display.display();
}

// ===== Debug Log =====
void debugLog_Task()
{
  Serial.print("Time: ");
  Serial.print(getTimeString());
  Serial.print(" | Temp: ");
  Serial.print(temp);
  Serial.print(" C | Humi: ");
  Serial.print(humi);
  Serial.println(" %");
  Serial.print("Fan: ");
  Serial.print(fanState ? "ON" : "OFF");
  Serial.print(" | PIR: ");
  Serial.print(motionDetected ? "MOTION DETECTED" : "NO MOTION DETECTED");
  Serial.print(" | Mode: ");
  Serial.println(autoMode ? "AUTO" : "MANUAL");
  Serial.println("\r\n-----------------------------------\r\n");
}

void setup()
{
  Serial.begin(9600);

  pinMode(BTN_PIN, INPUT_PULLUP);

  EEPROM.begin(EEPROM_SIZE);
  loadWifiFromEEPROM();

  dht.begin();

  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(FAN_PIN, LOW);

  pinMode(PIR_PIN, INPUT);

  Wire.begin(21, 22); // I2C: SDA = 21, SCL = 22

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS))
  {
    Serial.println("Khong tim thay OLED!");
    while (true)
      ; // Block
  }

  // Thông báo on OLED
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(18, 20);
  display.println("DHT11 + OLED");
  display.setCursor(8, 35);
  display.println("Connecting WiFi...");
  display.display();

  if (!connectToSavedWifi())
  {
    startConfigPortal();
  }
  else
  {
    setupWebServer(); // vẫn chạy web server khi đã connect WiFi

    // Đồng bộ thời gian NTP: lấy giờ từ máy chủ NTP + múi giờ GMT+7 -> Lưu làm thời gian hệ thống
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

    // Kết nối Blynk
    // Blynk.begin(BLYNK_AUTH_TOKEN, ssid, password);
    Blynk.config(BLYNK_AUTH_TOKEN);
    Blynk.connect(10000);

    timer.setInterval(2000L, readDHT_Task);    // 2 giây
    timer.setInterval(1000L, controlFan_Task); // 1 giây
    timer.setInterval(2000L, sendDataToBlynk); // 2 giây
    timer.setInterval(1000L, updateOLED_Task); // 0.2 giây
    timer.setInterval(2000L, debugLog_Task);   // 2 giây
  }
}

void loop()
{
  checkButton();
  webServer.handleClient(); // Lắng nghe các request từ web server (client).

  if (wifiConnected)
  {
    Blynk.run();
    timer.run();

    if (WiFi.status() != WL_CONNECTED)
    {
      wifiConnected = false;
      Serial.println("WiFi lost -> Start config portal");
      startConfigPortal();
    }
  }
}