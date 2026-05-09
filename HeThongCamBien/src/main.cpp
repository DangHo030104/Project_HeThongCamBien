#include "secrets.h"
#include "wifi_manager.h"
#include "blynk_manager.h"
#include "device_control.h"
#include "sensor_manager.h"
#include "display_manager.h"
#include "app_manager.h"

/* Device objects */
BlynkTimer timer; // Sử dụng BlynkTimer để quản lý các tác vụ định kỳ

void setup()
{
  Serial.begin(115200);

  sensor_init();

  device_init();

  display_init();
  display_showBootScreen();

  wifi_init();

  app_init(timer);

  if (wifi_isConnected())
  {
    configTime_NTP();

    blynk_init(timer);
  }
}

void loop()
{
  wifi_loop();

  if (wifi_isConnected())
  {
    blynk_run();
    timer.run(); // Chạy các tác vụ định kỳ
  }
}
