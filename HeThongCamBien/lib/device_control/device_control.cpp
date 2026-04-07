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
static bool fanMode = true; // Blynk: 0: MANUAL, 1: AUTO

static float tempOnFan = 30.0;
static float tempOffFan = 29.0;

static bool led1State = false;
static bool led1Mode = true; // Blynk: 0: MANUAL, 1: AUTO

static bool led2State = false;
static bool led2Mode = true; // Blynk: 0: MANUAL, 1: AUTO

static int lightOnLed = 2500;  // Tối hơn mức này (Lớn hơn) -> bật LED
static int lightOffLed = 1500; // Sáng hơn mức này (Nhỏ hơn) -> tắt LED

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

void controlFan_Task()
{
    readRadar(); 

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

void controlLED2_Task()
{
    int lightValue = getLightValue();

    if (led2Mode)
    {
        if (!led2State && lightValue >= getLightOnLed() && isPresenceDetected())  // Chỉ bật LED2 khi có người và ánh sáng đủ tối
        {
            led2State = true;
        } 
        else if (led2State && (lightValue <= getLightOffLed() || !isPresenceDetected()))
        {
            led2State = false;
        }
    }

    digitalWrite(LED2_PIN, led2State ? LOW : HIGH);
}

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
        lightOnLed = lightOffLed + 500;
    }
}

void setLightOffLed(int value)
{
    lightOffLed = value;

    if (lightOnLed <= lightOffLed)
    {
        lightOnLed = lightOffLed + 500;
    }
}
