#include "sensor_manager.h"

#include <Arduino.h>
#include "DHT.h"
#include <ld2410.h>

/* DHT11 */
#define DHTPIN 4
#define DHTTYPE DHT11

/* LDR */
#define LDR_PIN 34

/* LD2410 */
#define RADAR_SERIAL Serial1
#define RADAR_RX_PIN 17
#define RADAR_TX_PIN 18

// ===== Internal objects =====
static DHT dht(DHTPIN, DHTTYPE);
static ld2410 radar;

// ===== Internal states =====
static bool presenceDetected = false;
static bool movingDetected = false;
static bool stationaryDetected = false;

static float temp = 0.0f;
static float humi = 0.0f;

static int lightValue = 0;        // Gia tri ADC doc tu LDR
static int lightValuePercent = 0; // map ADC sang 0-100%
static String lightLevel = "";

/* Public Functions */

void sensor_init()
{
  dht.begin();
  
  RADAR_SERIAL.begin(256000, SERIAL_8N1, RADAR_RX_PIN, RADAR_TX_PIN); // Init radar UART
  
  if (radar.begin(RADAR_SERIAL))
  {
    Serial.println("Radar connected");
  }
  else
  {
    Serial.println("Radar NOT connected");
  }
}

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

void readLDR_Task()
{
  int sum = 0;
  for (int i = 0; i < 10; i++)
  {
    sum += analogRead(LDR_PIN);
  }
  lightValue = sum / 10;

  // Map ADC (4095-0) → 0–100%
  lightValuePercent = map(lightValue, 4095, 0, 0, 100);
  lightValuePercent = constrain(lightValuePercent, 0, 100); // cố định 0-100% -> Tránh nhiễu ADC.

  // Label Light
  if (lightValuePercent < 20)
    lightLevel = "🌑 TỐI";
  else if (lightValuePercent < 50)
    lightLevel = "🌘 HƠI TỐI";
  else if (lightValuePercent < 80)
    lightLevel = "⛅ BÌNH THƯỜNG";
  else
    lightLevel = "☀ SÁNG";
}

void readRadar()
{
  radar.read();

  presenceDetected = radar.presenceDetected();            
  movingDetected = radar.movingTargetDetected();
  stationaryDetected = radar.stationaryTargetDetected();
}

// Getters
float getTemp()
{
  return temp;
}

float getHumi()
{
  return humi;
}

int getLightValue()
{
  return lightValue;
}

int getLightValuePercent()
{
  return lightValuePercent;
}

String getLightLevel()
{
  return lightLevel;
}

bool isPresenceDetected()
{
  return presenceDetected;
}

bool isMovingDetected()
{
  return movingDetected;
}

bool isStationaryDetected()
{
  return stationaryDetected;
}