#include "blynk_manager.h"

#include "secrets.h"
#include <BlynkSimpleEsp32.h>
#include <Arduino.h>
#include "device_control.h"
#include "sensor_manager.h"

/* Private Functions */

/* Send data to Blynk */
static void sendDataToBlynk()
{
  Blynk.virtualWrite(V0, getTemp());
  Blynk.virtualWrite(V1, getHumi());

  Blynk.virtualWrite(V2, getFanState() ? 1 : 0);
  Blynk.virtualWrite(V3, getFanMode() ? 1 : 0);
  Blynk.virtualWrite(V4, isPresenceDetected() ? 1 : 0);
  Blynk.virtualWrite(V5, getFanState() ? "ON" : "OFF");
  Blynk.virtualWrite(V6, getTempOnFan());
  Blynk.virtualWrite(V7, getTempOffFan());

  Blynk.virtualWrite(V8, getLED1State() ? 1 : 0);
  Blynk.virtualWrite(V9, getLED1State() ? "ON" : "OFF");
  Blynk.virtualWrite(V10, getLightOnLed());
  Blynk.virtualWrite(V11, getLightOffLed());
  Blynk.virtualWrite(V12, getLED1Mode() ? 1 : 0);
  Blynk.virtualWrite(V13, getLightLevel());
  Blynk.virtualWrite(V14, getLightValuePercent());
  Blynk.virtualWrite(V15, getLightValue());

  Blynk.virtualWrite(V16, getLED2State() ? 1 : 0);
  Blynk.virtualWrite(V17, getLED2State() ? "ON" : "OFF");
  Blynk.virtualWrite(V18, getLED2Mode() ? 1 : 0);

  Blynk.virtualWrite(V19, isMovingDetected() ? 1 : 0);
  Blynk.virtualWrite(V20, isStationaryDetected() ? 1 : 0);
}

/* ===== Đồng bộ từ Blynk khi RECONNECT (Giữ nguyên trạng thái trước đó khi RECONNECT ESP32 ~ TH mất điện) ===== */
BLYNK_CONNECTED()
{
  Serial.println("Blynk connected -> sync V2, V3, V6, V7, V8, V10, V11, V12, V16, V18");
  Blynk.syncVirtual(V2, V3, V6, V7, V8, V10, V11, V12, V16, V18);
}

/* Receive data from Blynk */
BLYNK_WRITE(V2) // RELAY1_FAN
{
  int value = param.asInt();

  /* Log */
  Serial.print("V2 received: ");
  Serial.println(value);

  // chỉ cho phép điều khiển tay khi MANUAL ~ fanMode = false
  if (!getFanMode())
  {
    setFanState(value == 1);
  }
}

BLYNK_WRITE(V3) // FAN_MODE
{
  int value = param.asInt();

  /* Log */
  Serial.print("V3 received: ");
  Serial.println(value);

  setFanMode(value == 1);
}

BLYNK_WRITE(V6) // TEMP_ON_FAN
{
  int value = param.asInt();

  Serial.print("V6 received: ");
  Serial.println(value);

  setTempOnFan(value);
}

BLYNK_WRITE(V7) // TEMP_OFF_FAN
{
  int value = param.asInt();

  Serial.print("V7 received: ");
  Serial.println(value);

  setTempOffFan(value);
}

BLYNK_WRITE(V8) // RELAY2_LED1
{
  int value = param.asInt();

  Serial.print("V8 received: ");
  Serial.println(value);

  if (!getLED1Mode())
  {
    setLED1State(value == 1);
  }
}

BLYNK_WRITE(V10) // LIGHT_ON_LED
{
  int value = param.asInt();

  Serial.print("V10 received: ");
  Serial.println(value);

  setLightOnLed(value);
}

BLYNK_WRITE(V11) // LIGHT_OFF_LED
{
  int value = param.asInt();

  Serial.print("V11 received: ");
  Serial.println(value);

  setLightOffLed(value);
}

BLYNK_WRITE(V12) // LED1_MODE
{
  int value = param.asInt();

  Serial.print("V12 received: ");
  Serial.println(value);

  setLED1Mode(value == 1);
}

BLYNK_WRITE(V16) // RELAY3_LED2
{
  int value = param.asInt();

  Serial.print("V16 received: ");
  Serial.println(value);

  if (!getLED2Mode())
  {
    setLED2State(value == 1);
  }
}

BLYNK_WRITE(V18) // LED2_MODE
{
  int value = param.asInt();

  Serial.print("V18 received: ");
  Serial.println(value);

  setLED2Mode(value == 1);
}

/* Public Functions */

void blynk_init(BlynkTimer &timer)
{
  // Kết nối Blynk
  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect(10000);

  timer.setInterval(1000, sendDataToBlynk); // (2-5s) -> RealTime.
}

void blynk_run()
{
  Blynk.run();
}

/* Gửi dữ liệu Blynk ngay lập tức (dùng cho cập nhật urgent) */
void blynk_sendDataNow()
{
  if (Blynk.connected())
  {
    sendDataToBlynk();
  }
}