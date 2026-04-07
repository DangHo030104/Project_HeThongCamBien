#ifndef _WIFI_MANAGER_H_
#define _WIFI_MANAGER_H_

#include <Arduino.h>

void wifi_init();
void wifi_loop();

bool wifi_isConnected();

#endif // _WIFI_MANAGER_H_