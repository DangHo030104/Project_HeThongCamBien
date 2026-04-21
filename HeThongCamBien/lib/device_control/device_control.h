#ifndef _DEVICE_CONTROL_H_
#define _DEVICE_CONTROL_H_

#include <Arduino.h>

void device_init();
void controlFan_Task();
void controlLED1_Task();
void controlLED2_Task();
void touchSensor_Task();

/* Getter & Setter */
// ===== Fan =====
bool getFanState();
bool getFanMode();
void setFanState(bool state);
void setFanMode(bool mode);

float getTempOnFan();
float getTempOffFan();
void setTempOnFan(int value);
void setTempOffFan(int value);

// ===== LED1 =====
bool getLED1State();
bool getLED1Mode();
void setLED1State(bool state);
void setLED1Mode(bool mode);

// ===== LED2 =====
bool getLED2State();
bool getLED2Mode();
void setLED2State(bool state);
void setLED2Mode(bool mode);

// ===== Light Thresholds =====
int getLightOnLed();
int getLightOffLed();
void setLightOnLed(int value);
void setLightOffLed(int value);

#endif // _DEVICE_CONTROL_H_