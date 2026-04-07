#ifndef _SENSOR_MANAGER_H
#define _SENSOR_MANAGER_H

#include <Arduino.h>

void sensor_init();

void readDHT_Task();
void readLDR_Task();
void readRadar();

/* Getter */
float getTemp();
float getHumi();

int getLightValue();
int getLightValuePercent();
String getLightLevel();

bool isPresenceDetected();
bool isMovingDetected();
bool isStationaryDetected();

#endif // _SENSOR_MANAGER_H