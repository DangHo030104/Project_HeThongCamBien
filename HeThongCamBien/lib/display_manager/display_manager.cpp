#include "display_manager.h"

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>

#include "sensor_manager.h"

/* OLED */
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// Cài đặt thời gian NTP
static const char *ntpServer = "pool.ntp.org"; // Máy chủ thời gian NTP
static const long gmtOffset_sec = 7 * 3600;    // Việt Nam GMT+7 -> 7 giờ = 7 * 3600 giây
static const int daylightOffset_sec = 0;       // Việt Nam không có DST (Daylight Saving Time) nên đặt là 0

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

/* Private Functions */

// ===== Icon nhiệt kế =====
static void drawThermometerIcon(int x, int y)
{
  display.drawCircle(x + 4, y + 12, 4, SSD1306_WHITE);  // bầu
  display.drawRect(x + 3, y + 1, 3, 10, SSD1306_WHITE); // thân
  display.fillRect(x + 4, y + 5, 1, 6, SSD1306_WHITE);  // cột
  display.fillCircle(x + 4, y + 12, 2, SSD1306_WHITE);
}

// ===== Icon giọt nước =====
static void drawDropIcon(int x, int y)
{
  display.drawCircle(x + 4, y + 10, 4, SSD1306_WHITE);
  display.drawTriangle(x + 4, y, x, y + 8, x + 8, y + 8, SSD1306_WHITE);
}

/* Public Functions */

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

void display_init()
{
  Wire.begin(21, 22); // I2C: SDA = 21, SCL = 22

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS))
  {
    Serial.println("Khong tim thay OLED!");
    while (true)
      ; // Block
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.display();
}

void display_showBootScreen()
{
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(18, 20);
  display.println("DHT11 + OLED");
  display.setCursor(8, 35);
  display.println("Connecting WiFi...");
  display.display();
}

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
  display.print(getTemp(), 1);
  display.print((char)247); // ký hiệu °
  display.print("C");

  // Humi + icon
  drawDropIcon(6, 42);
  display.setTextSize(1);
  display.setCursor(20, 46);
  display.print("Humi:");

  display.setTextSize(2);
  display.setCursor(55, 42);
  display.print(getHumi(), 1);
  display.print("%");

  // Cập nhật OLED
  display.display();
}

void configTime_NTP()
{
  // Đồng bộ thời gian NTP: lấy giờ từ server NTP + múi giờ GMT+7 -> Lưu làm thời gian hệ thống
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  delay(500);   // Chờ NTP sync xong.
}