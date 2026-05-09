#include "app_manager.h"

#include <Arduino.h>
#include <time.h>

#include "sensor_manager.h"
#include "device_control.h"
#include "display_manager.h"

/* Private Functions */

static void debugLog_Task()
{
  Serial.print("Time: ");
  Serial.print(getTimeString());
  Serial.print(" | Temp: ");
  Serial.print(getTemp());
  Serial.print(" C | Humi: ");
  Serial.print(getHumi());
  Serial.println(" %");

  Serial.print("Presence: ");
  Serial.print(isPresenceDetected() ? "YES" : "NO");
  Serial.print(" - Moving: ");
  Serial.print(isMovingDetected() ? "YES" : "NO");
  Serial.print(" - Stationary: ");
  Serial.print(isStationaryDetected() ? "YES" : "NO");
  Serial.print(" | LDR: ");
  Serial.print(getLightValue());
  Serial.print(" ~ ");
  Serial.print(getLightValuePercent());
  Serial.println("%");

  Serial.print("Fan: ");
  Serial.print(getFanState() ? "ON" : "OFF");
  Serial.print(" | LED1: ");
  Serial.print(getLED1State() ? "ON" : "OFF");
  Serial.print(" | LED2: ");
  Serial.println(getLED2State() ? "ON" : "OFF");
  Serial.print("Fan Mode: ");
  Serial.print(getFanMode() ? "AUTO" : "MANUAL");
  Serial.print(" | LED1 Mode: ");
  Serial.print(getLED1Mode() ? "AUTO" : "MANUAL");
  Serial.print(" | LED2 Mode: ");
  Serial.println(getLED2Mode() ? "AUTO" : "MANUAL");

  Serial.println("\r\n-----------------------------------\r\n");
}

/* Public Functions */

void app_init(BlynkTimer &timer) // Schedule tasks
{
  timer.setInterval(2000L, readDHT_Task);     // 2s
  timer.setInterval(1000L, readLDR_Task);     // 1s
  timer.setInterval(1000L, readRadar_Task);   // 1s

  timer.setInterval(50L, touchSensor_Task);   // 50ms

  timer.setInterval(200L, controlFan_Task);   // 200ms
  timer.setInterval(200L, controlLED1_Task);  // 200ms
  timer.setInterval(200L, controlLED2_Task);  // 200ms

  timer.setInterval(1000L, updateOLED_Task);  // 1s
  //timer.setInterval(2000L, debugLog_Task);    // 5s
}