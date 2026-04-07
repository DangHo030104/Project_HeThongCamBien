#ifndef _DISPLAY_MANAGER_H
#define _DISPLAY_MANAGER_H

#include <Arduino.h>

String getTimeString();

void display_init();
void display_showBootScreen();
void updateOLED_Task();
void configTime_NTP();

#endif // _DISPLAY_MANAGER_H