#ifndef _BLYNK_MANAGER_H_
#define _BLYNK_MANAGER_H_

#include <Blynk/BlynkTimer.h>

void blynk_init(BlynkTimer &timer);
void blynk_run();
void blynk_sendDataNow();

#endif /* _BLYNK_MANAGER_H_ */