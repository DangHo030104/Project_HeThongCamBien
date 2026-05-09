#include "device_control.h"
#include "sensor_manager.h"

/* RELAY1 -> Quạt */
#define FAN_PIN 25

/* RELAY2 -> LED 1 */
#define LED1_PIN 26

/* RELAY3 -> LED 2 */
#define LED2_PIN 27

// ===== Internal states =====
static bool fanState = false;
static bool fanMode = true; // 0: MANUAL, 1: AUTO

static float tempOnFan = 30.0;
static float tempOffFan = 29.0;

static bool led1State = false;
static bool led1Mode = true; // 0: MANUAL, 1: AUTO

static bool led2State = false;
static bool led2Mode = true; // 0: MANUAL, 1: AUTO

static int lightOnLed = 2500;  // Tối hơn mức này (Lớn hơn) -> bật LED
static int lightOffLed = 1500; // Sáng hơn mức này (Nhỏ hơn) -> tắt LED

/* Lưu trạng thái Touch trước đó để chỉ xử lý khi có thay đổi */
static bool lastFanTouchState = HIGH;
static bool lastLED1TouchState = HIGH;
static bool lastLED2TouchState = HIGH;
/* Debounce Touch */
static unsigned long lastFanDebounceTime = 0;
static unsigned long lastLED1DebounceTime = 0;
static unsigned long lastLED2DebounceTime = 0;
/* Tap Touch Count */
static unsigned long lastFanTapTime = 0;
static int fanTapCount = 0;

static unsigned long lastLed1TapTime = 0;
static int led1TapCount = 0;

static unsigned long lastLed2TapTime = 0;
static int led2TapCount = 0;

/* Public Functions */

void device_init()
{
    /* RELAY active LOW -> HIGH = OFF */
    pinMode(FAN_PIN, OUTPUT);
    pinMode(LED1_PIN, OUTPUT);
    pinMode(LED2_PIN, OUTPUT);

    digitalWrite(FAN_PIN, HIGH);
    digitalWrite(LED1_PIN, HIGH);
    digitalWrite(LED2_PIN, HIGH);
}

/* ===== AUTO MODE ===== */
void controlFan_Task()
{
    if (fanMode)
    {
        if (!fanState && getTemp() >= getTempOnFan() && isPresenceDetected())
        {
            fanState = true;
        }
        else if (fanState && (getTemp() <= getTempOffFan() || !isPresenceDetected()))
        {
            fanState = false;
        }
    }

    digitalWrite(FAN_PIN, fanState ? LOW : HIGH);
}

// LED1: sân vườn
void controlLED1_Task()
{
    int lightValue = getLightValue();

    if (led1Mode)
    {
        if (!led1State && lightValue >= getLightOnLed())
        {
            led1State = true;
        }
        else if (led1State && lightValue <= getLightOffLed())
        {
            led1State = false;
        }
    }

    digitalWrite(LED1_PIN, led1State ? LOW : HIGH);
}

// LED2: trong nhà
void controlLED2_Task()
{
    int lightValue = getLightValue();

    if (led2Mode)
    {
        if (!led2State && lightValue >= getLightOnLed() && isPresenceDetected()) // Chỉ bật LED2 khi có người và ánh sáng đủ tối
        {
            led2State = true;
        }
        else if (led2State && (lightValue <= getLightOffLed() || !isPresenceDetected())) // Tắt LED2 khi ánh sáng đủ sáng hoặc không có người
        {
            led2State = false;
        }
    }

    digitalWrite(LED2_PIN, led2State ? LOW : HIGH);
}

/* ===== MANUAL MODE ===== */
// void touchSensor_Task()
// {
//     bool fanTouchState = getTouchFan();
//     bool led1TouchState = getTouchLED1();
//     bool led2TouchState = getTouchLED2();

//     // FAN
//     if (fanTouchState != lastFanTouchState)
//     {
//         if (millis() - lastFanDebounceTime >= 100) // debouce 100 ms
//         {
//             lastFanDebounceTime = millis();
//             if (millis() - lastFanTapTime < 400) // double tap
//             {
//                 fanTapCount++;
//             }
//             else
//             {
//                 fanTapCount = 1; // reset
//             }

//             lastFanTapTime = millis();

//             if (fanTapCount == 2)
//             {
//                 setFanMode(true);
//                 fanTapCount = 0;

//                 Serial.println("Fan Double Tap! -> AUTO");
//             }
//             else if (fanTapCount == 1)
//             {
//                 setFanMode(false);      // MANUAL
//                 // setFanState(!fanState); // Toggle 
//                 setFanState(fanTouchState == LOW); // LOW = ON, HIGH = OFF
//             }
//             lastFanTouchState = fanTouchState;
//         }
//     }

//     // LED1
//     if (led1TouchState != lastLED1TouchState)
//     {
//         if (millis() - lastLED1DebounceTime >= 100) // debouce 100 ms
//         {
//             lastLED1DebounceTime = millis();
//             if (millis() - lastLed1TapTime < 400) // double tap 
//             {
//                 led1TapCount++;
//             }
//             else
//             {
//                 led1TapCount = 1; // reset 
//             }

//             lastLed1TapTime = millis();

//             if (led1TapCount == 2)
//             {
//                 setLED1Mode(true);
//                 led1TapCount = 0;

//                 Serial.println("Fan Double Tap! -> AUTO");
//             }
//             else if (led1TapCount == 1)
//             {
//                 setLED1Mode(false);      // MANUAL
//                 setLED1State(led1TouchState == LOW); // LOW = ON, HIGH = OFF
//             }
//             lastLED1TouchState = led1TouchState;
//         }
//     }

//     // LED2
//     if (led2TouchState != lastLED2TouchState)
//     {
//         if (millis() - lastLED2DebounceTime >= 100) // debouce 100 ms
//         {
//             lastLED2DebounceTime = millis();
//             if (millis() - lastLed2TapTime < 400) // double tap 
//             {
//                 led2TapCount++;
//             }
//             else
//             {
//                 led2TapCount = 1; // reset 
//             }

//             lastLed2TapTime = millis();

//             if (led2TapCount == 2)
//             {
//                 setLED2Mode(true);
//                 led2TapCount = 0;

//                 Serial.println("Fan Double Tap! -> AUTO");
//             }
//             else if (led2TapCount == 1)
//             {
//                 setLED2Mode(false);      // MANUAL
//                 setLED2State(led2TouchState == LOW); // LOW = ON, HIGH = OFF
//             }
//             lastLED2TouchState = led2TouchState;
//         }
//     }
// }

void touchSensor_Task()
{
    bool fanTouchState = getTouchFan();
    bool led1TouchState = getTouchLED1();
    bool led2TouchState = getTouchLED2();

    // FAN
    if (fanTouchState != lastFanTouchState)
    {
        if (millis() - lastFanDebounceTime >= 100) // debouce 100 ms
        {
            lastFanDebounceTime = millis();
            lastFanTouchState = fanTouchState;
            setFanMode(false);                 // MANUAL
            setFanState(fanTouchState == LOW); // LOW = ON, HIGH = OFF
        }
    }

    // LED1
    if (led1TouchState != lastLED1TouchState)
    {
        if (millis() - lastLED1DebounceTime >= 100) // debouce 100 ms
        {
            lastLED1DebounceTime = millis();
            lastLED1TouchState = led1TouchState;
            setLED1Mode(false);                  // MANUAL
            setLED1State(led1TouchState == LOW); // LOW = ON, HIGH = OFF
        }
    }

    // LED2
    if (led2TouchState != lastLED2TouchState)
    {
        if (millis() - lastLED2DebounceTime >= 100) // debouce 100 ms
        {
            lastLED2DebounceTime = millis();
            lastLED2TouchState = led2TouchState;
            setLED2Mode(false);                  // MANUAL
            setLED2State(led2TouchState == LOW); // LOW = ON, HIGH = OFF
        }
    }
}

/* Getter & Setter */

// ===== Fan =====
bool getFanState()
{
    return fanState;
}

bool getFanMode()
{
    return fanMode;
}

void setFanState(bool state)
{
    fanState = state;
    digitalWrite(FAN_PIN, fanState ? LOW : HIGH);
}

void setFanMode(bool mode)
{
    fanMode = mode;
}

float getTempOnFan()
{
    return tempOnFan;
}

float getTempOffFan()
{
    return tempOffFan;
}

void setTempOnFan(int value)
{
    tempOnFan = value;

    // Đảm bảo hysteresis đúng
    if (tempOnFan <= tempOffFan)
    {
        tempOnFan = tempOffFan + 1;
    }
}

void setTempOffFan(int value)
{
    tempOffFan = value;

    if (tempOnFan <= tempOffFan)
    {
        tempOnFan = tempOffFan + 1;
    }
}

// ===== LED1 =====
bool getLED1State()
{
    return led1State;
}

bool getLED1Mode()
{
    return led1Mode;
}

void setLED1State(bool state)
{
    led1State = state;
    digitalWrite(LED1_PIN, led1State ? LOW : HIGH);
}

void setLED1Mode(bool mode)
{
    led1Mode = mode;
}

// ===== LED2 =====
bool getLED2State()
{
    return led2State;
}

bool getLED2Mode()
{
    return led2Mode;
}

void setLED2State(bool state)
{
    led2State = state;
    digitalWrite(LED2_PIN, led2State ? LOW : HIGH);
}

void setLED2Mode(bool mode)
{
    led2Mode = mode;
}

// ===== LDR =====
int getLightOnLed()
{
    return lightOnLed;
}

int getLightOffLed()
{
    return lightOffLed;
}

void setLightOnLed(int value)
{
    lightOnLed = value;

    if (lightOnLed <= lightOffLed)
    {
        lightOnLed = lightOffLed + 1000;
    }
}

void setLightOffLed(int value)
{
    lightOffLed = value;

    if (lightOnLed <= lightOffLed)
    {
        lightOnLed = lightOffLed + 1000;
    }
}
