#include "wifi_manager.h"

#include <WiFi.h>
#include <EEPROM.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"
#include "display_manager.h"

extern Adafruit_SSD1306 display; // Sử dụng obj display đã được khởi tạo trong display_manager.cpp

/* Button Reset WiFi */
#define BTN_PIN 0

/* EEPROM */
#define EEPROM_SIZE 128 // 128 bytes
#define SSID_ADDR 0
#define PASS_ADDR 32

/* WebServer */
static WebServer webServer(80);

/* WiFi config */
static String ssid = "";
static String password = "";
static bool wifiConnected = false;
static unsigned long lastTimePress = 0;

/* HTML cấu hình WiFi */
const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32 WiFi Config</title>
  <style>
    *{
      box-sizing:border-box;
      margin:0;
      padding:0;
    }

    body{
      font-family: Arial, Helvetica, sans-serif;
      min-height:100vh;
      display:flex;
      align-items:center;
      justify-content:center;
      padding:16px;
      background: linear-gradient(135deg, #0f172a, #1e293b, #334155);
      color:#e2e8f0;
    }

    .card{
      width:100%;
      max-width:420px;
      background: rgba(15, 23, 42, 0.92);
      border:1px solid rgba(255,255,255,0.08);
      border-radius:20px;
      padding:22px;
      box-shadow: 0 20px 50px rgba(0,0,0,0.35);
      backdrop-filter: blur(8px);
    }

    .header{
      text-align:center;
      margin-bottom:12px;
    }

    .badge{
      display:inline-block;
      padding:6px 12px;
      border-radius:999px;
      background: rgba(59,130,246,0.18);
      color:#93c5fd;
      font-size:12px;
      margin-bottom:4px;
      border:1px solid rgba(147,197,253,0.25);
    }

    .form-group{
      margin-bottom:16px;
    }

    label{
      display:block;
      margin-bottom:8px;
      font-size:14px;
      font-weight:bold;
      color:#cbd5e1;
    }

    select, input{
      width:100%;
      height:46px;
      border-radius:12px;
      border:1px solid rgba(255,255,255,0.10);
      background:#0f172a;
      color:#f8fafc;
      padding:0 14px;
      font-size:15px;
      outline:none;
      transition:0.25s;
    }

    select:focus, input:focus{
      border-color:#60a5fa;
      box-shadow:0 0 0 3px rgba(96,165,250,0.18);
    }

    .password-wrap{
      position:relative;
    }

    .toggle-pass{
      position:absolute;
      right:10px;
      top:50%;
      transform:translateY(-50%);
      border:none;
      background:transparent;
      color:#93c5fd;
      font-size:13px;
      cursor:pointer;
      padding:6px 8px;
    }

    .btn-group{
      display:grid;
      grid-template-columns:1fr 1fr 1fr;
      gap:10px;
      margin-top:8px;
    }

    button.action{
      height:44px;
      border:none;
      border-radius:12px;
      font-size:14px;
      font-weight:bold;
      cursor:pointer;
      transition:0.25s;
      color:white;
    }

    .scan{
      background: linear-gradient(135deg, #0ea5e9, #2563eb);
    }

    .save{
      background: linear-gradient(135deg, #10b981, #059669);
    }

    .restart{
      background: linear-gradient(135deg, #f59e0b, #ea580c);
    }

    button.action:hover{
      transform:translateY(-1px);
      filter:brightness(1.05);
    }

    button.action:active{
      transform:scale(0.98);
    }

    .status{
      margin-top:16px;
      min-height:44px;
      border-radius:12px;
      padding:12px 14px;
      background: rgba(255,255,255,0.05);
      border:1px solid rgba(255,255,255,0.06);
      font-size:14px;
      line-height:1.5;
      color:#cbd5e1;
    }

    .status.success{
      background: rgba(16,185,129,0.12);
      border-color: rgba(16,185,129,0.28);
      color:#a7f3d0;
    }

    .status.error{
      background: rgba(239,68,68,0.12);
      border-color: rgba(239,68,68,0.28);
      color:#fecaca;
    }

    .status.info{
      background: rgba(59,130,246,0.12);
      border-color: rgba(59,130,246,0.28);
      color:#bfdbfe;
    }

    .wifi-hint{
      margin-top:6px;
      font-size:12px;
      color:#94a3b8;
    }

    @media (max-width: 480px){
      .card{
        padding:18px;
      }

      .btn-group{
        grid-template-columns:1fr;
      }
    }
  </style>
</head>
<body>
  <div class="card">
    <div class="header">
      <div class="badge">ESP32 CONFIG WiFi</div>
    </div>

    <div class="form-group">
      <label for="ssid">Danh sách WiFi</label>
      <select id="ssid">
        <option value="">-- Chọn mạng WiFi --</option>
      </select>
      <div class="wifi-hint">Nhấn SCAN để quét lại các mạng khả dụng.</div>
    </div>

    <div class="form-group">
      <label for="password">Mật khẩu</label>
      <div class="password-wrap">
        <input id="password" type="password" placeholder="Nhập mật khẩu WiFi">
        <button type="button" class="toggle-pass" onclick="togglePassword()">Hiện</button>
      </div>
    </div>

    <div class="btn-group">
      <button class="action scan" onclick="scanWifi()">SCAN</button>
      <button class="action save" onclick="saveWifi()">SAVE</button>
      <button class="action restart" onclick="reStart()">RESTART</button>
    </div>

    <div id="status" class="status info">Sẵn sàng cấu hình WiFi.</div>
  </div>

  <script>
    function setStatus(message, type = "info"){     /* Cập nhật trạng thái trên giao diện */
      const status = document.getElementById("status");
      status.className = "status " + type;
      status.innerHTML = message;
    }

    function togglePassword(){   /* Hiển/ẩn mật khẩu */
      const input = document.getElementById("password");
      const btn = document.querySelector(".toggle-pass");
      if(input.type === "password"){
        input.type = "text";
        btn.textContent = "Ẩn";
      }else{
        input.type = "password";
        btn.textContent = "Hiện";
      }
    }

    window.onload = function() {    /* Sau khi tải trang xong thì auto scanWifi */
      scanWifi();
    }

    function scanWifi(){
      setStatus("Đang quét mạng WiFi...", "info");

      const xhttp = new XMLHttpRequest();
      xhttp.onreadystatechange = function(){
        if(xhttp.readyState == 4){
          if(xhttp.status == 200){
            try{
              let obj = JSON.parse(xhttp.responseText);
              let select = document.getElementById("ssid");
              select.innerHTML = '<option value="">-- Chọn mạng WiFi --</option>';

              for(let i = 0; i < obj.length; i++){
                select[select.length] = new Option(obj[i], obj[i]);
              }

              setStatus("Quét xong. Tìm thấy <b>" + obj.length + "</b> mạng WiFi.", "success");
            }catch(e){
              setStatus("Lỗi đọc danh sách WiFi!", "error");
            }
          }else{
            setStatus("Không thể quét WiFi. Vui lòng thử lại.", "error");
          }
        }
      };
      /* Gọi API "/scanWifi" từ ESP32 để lấy danh sách WiFi */
      xhttp.open("GET", "/scanWifi", true);
      xhttp.send();
    }

    function saveWifi(){
      let ssid = document.getElementById("ssid").value;
      let pass = document.getElementById("password").value;

      if(!ssid){
        setStatus("Vui lòng chọn tên WiFi trước khi lưu.", "error");
        return;
      }

      setStatus("Đang lưu cấu hình WiFi...", "info");

      const xhttp = new XMLHttpRequest();
      xhttp.onreadystatechange = function(){
        if(xhttp.readyState == 4){
          if(xhttp.status == 200){
            setStatus(xhttp.responseText, "success");
          }else{
            setStatus(xhttp.responseText || "Lưu WiFi thất bại!", "error");
          }
        }
      };
        /* Gọi API "/saveWifi" từ ESP32 để lưu SSID và PASS vào EEPROM */
        /* Dùng encodeURIComponent để đảm bảo SSID và PASS được gửi đúng định dạng qua URL */
      xhttp.open("GET", "/saveWifi?ssid=" + encodeURIComponent(ssid) + "&pass=" + encodeURIComponent(pass), true);
      xhttp.send();
    }

    function reStart(){
      setStatus("ESP32 đang khởi động lại...", "info");

      const xhttp = new XMLHttpRequest();
      xhttp.onreadystatechange = function(){
        if(xhttp.readyState == 4){
          if(xhttp.status == 200){
            setStatus(xhttp.responseText, "success");
          }else{
            setStatus("Không thể restart ESP32.", "error");
          }
        }
      };
        /* Gọi API "/reStart" từ ESP32 để khởi động lại thiết bị */
      xhttp.open("GET", "/reStart", true);
      xhttp.send();
    }
  </script>
</body>
</html>
)rawliteral";

/* Private Functions */

// ===== Đọc WiFi từ EEPROM =====
static void loadWifiFromEEPROM()
{
  ssid = EEPROM.readString(SSID_ADDR);
  password = EEPROM.readString(PASS_ADDR);

  ssid.trim();
  password.trim();

  Serial.println("Saved SSID: " + ssid);
  Serial.println("Saved PASS: " + password);
}

// ===== Xóa WiFi đã lưu =====
static void clearWifiCredentials()
{
  for (int i = 0; i < EEPROM_SIZE; i++)
  {
    EEPROM.write(i, 0);
  }
  EEPROM.commit(); // Lưu thay đổi vào EEPROM
  Serial.println("EEPROM cleared!");
}

// ===== Web handlers =====
static void setupWebServer()
{
  webServer.on("/", []()
               { webServer.send(200, "text/html", html); }); // Khi vào địa chỉ IP của ESP32 thì server trả về trang HTML cấu hình WiFi.

  webServer.on("/scanWifi", []()
               {
    Serial.println("Scanning wifi network...");

    WiFi.mode(WIFI_AP_STA);
    int wifi_nets = WiFi.scanNetworks();  // Quét các mạng WiFi xung quanh và trả về số lượng mạng tìm thấy.
    DynamicJsonDocument doc(1024);        // chứa chuỗi JSON

    for (int i = 0; i < wifi_nets; i++)
    {
      doc.add(WiFi.SSID(i));
    }

    String wifiList;
    serializeJson(doc, wifiList);
    webServer.send(200, "application/json", wifiList); }); // Trả về Client danh sách WiFi đã quét được dưới dạng JSON.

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
    EEPROM.commit();  // Lưu thay đổi vào EEPROM

    webServer.send(200, "text/plain", "WiFi saved! Please restart ESP32."); });

  webServer.on("/reStart", []()
               {
    webServer.send(200, "text/plain", "ESP32 is restarting...");
    delay(1500);
    ESP.restart(); });

  webServer.begin(); // Khởi tạo web server để lắng nghe các request từ client.
  Serial.println("WebServer started");
}

// ===== Tạo AP cấu hình =====
static void startConfigPortal()
{
  wifiConnected = false;

  WiFi.disconnect(true, true);
  delay(500);

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(ssid_AP, password_AP);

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

// ===== Kiểm tra nút giữ 5 giây để reset WiFi =====
static void checkButton()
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

// ===== Thử kết nối WiFi đã lưu =====
static bool connectToSavedWifi()
{
  if (ssid.length() == 0)
  {
    Serial.println("No saved WiFi");
    return false;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str()); // c_str(): chuyển String sang kiểu const char* phù hợp với hàm begin()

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

/* Public Functions */

void wifi_init()
{
  pinMode(BTN_PIN, INPUT_PULLUP);

  EEPROM.begin(EEPROM_SIZE);
  loadWifiFromEEPROM();

  if (!connectToSavedWifi())
  {
    startConfigPortal();
  }
  else
  {
    setupWebServer(); // vẫn chạy web server khi đã connect WiFi -> Thay đổi WiFi.
  }
}

void wifi_loop()
{
  checkButton();

  webServer.handleClient(); // Lắng nghe các request từ client.

  if (wifiConnected)
  {
    if (WiFi.status() != WL_CONNECTED)
    {
      wifiConnected = false;
      Serial.println("WiFi lost -> Start config portal");
      startConfigPortal();
    }
  }
}

bool wifi_isConnected()
{
  return wifiConnected;
}
