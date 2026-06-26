#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <DHT.h>

// =========================
// OLED (SH1106)
// =========================
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0);

// =========================
// DHT11
// =========================
#define DHTPIN 4
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// =========================
// MQ2
// =========================
#define MQ2_PIN 34

// =========================
// Outputs
// =========================
#define RED_LED    18
#define GREEN_LED  19
#define BUZZER     23

// =========================
// Gas Threshold
// =========================
#define GAS_THRESHOLD 1800

// =========================
// Shared Variables
// =========================
float temperature = 0;
float humidity = 0;
int gasValue = 0;

// =========================
// Mutex
// =========================
SemaphoreHandle_t dataMutex;

// =========================
// Task Prototypes
// =========================
void TaskDHT(void *pvParameters);
void TaskMQ2(void *pvParameters);
void TaskOLED(void *pvParameters);
void TaskAlarm(void *pvParameters);
void TaskSerial(void *pvParameters);

void setup()
{
    Serial.begin(115200);

    analogReadResolution(12);

    pinMode(RED_LED, OUTPUT);
    pinMode(GREEN_LED, OUTPUT);
    pinMode(BUZZER, OUTPUT);

    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(BUZZER, LOW);

    dht.begin();

    Wire.begin(21, 22);

    u8g2.begin();

    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB08_tr);
    u8g2.drawStr(10, 30, "SYSTEM STARTING");
    u8g2.sendBuffer();

    delay(2000);

    dataMutex = xSemaphoreCreateMutex();

    xTaskCreate(
        TaskDHT,
        "DHT Task",
        2048,
        NULL,
        1,
        NULL);

    xTaskCreate(
        TaskMQ2,
        "MQ2 Task",
        2048,
        NULL,
        1,
        NULL);

    xTaskCreate(
        TaskOLED,
        "OLED Task",
        4096,
        NULL,
        1,
        NULL);

    xTaskCreate(
        TaskAlarm,
        "Alarm Task",
        2048,
        NULL,
        2,
        NULL);

    xTaskCreate(
        TaskSerial,
        "Serial Task",
        2048,
        NULL,
        1,
        NULL);
}

void loop()
{
}

// =====================================
// DHT11 Task
// =====================================
void TaskDHT(void *pvParameters)
{
    while (1)
    {
        float t = dht.readTemperature();
        float h = dht.readHumidity();

        if (!isnan(t) && !isnan(h))
        {
            xSemaphoreTake(dataMutex, portMAX_DELAY);

            temperature = t;
            humidity = h;

            xSemaphoreGive(dataMutex);
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

// =====================================
// MQ2 Task
// =====================================
void TaskMQ2(void *pvParameters)
{
    while (1)
    {
        int gas = analogRead(MQ2_PIN);

        xSemaphoreTake(dataMutex, portMAX_DELAY);

        gasValue = gas;

        xSemaphoreGive(dataMutex);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

// =====================================
// OLED Task
// =====================================
void TaskOLED(void *pvParameters)
{
    char buffer[40];

    while (1)
    {
        float t;
        float h;
        int gas;

        xSemaphoreTake(dataMutex, portMAX_DELAY);

        t = temperature;
        h = humidity;
        gas = gasValue;

        xSemaphoreGive(dataMutex);

        u8g2.clearBuffer();

        u8g2.setFont(u8g2_font_6x12_tr);

        u8g2.drawStr(0, 10, "ENVIRONMENT MONITOR");

        sprintf(buffer, "Temp : %.1f C", t);
        u8g2.drawStr(0, 25, buffer);

        sprintf(buffer, "Hum  : %.1f %%", h);
        u8g2.drawStr(0, 38, buffer);

        sprintf(buffer, "Gas  : %d", gas);
        u8g2.drawStr(0, 51, buffer);

        if (gas > GAS_THRESHOLD)
            u8g2.drawStr(0, 64, "STATUS : WARNING");
        else
            u8g2.drawStr(0, 64, "STATUS : SAFE");

        u8g2.sendBuffer();

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

// =====================================
// Alarm Task
// =====================================
void TaskAlarm(void *pvParameters)
{
    while (1)
    {
        int gas;

        xSemaphoreTake(dataMutex, portMAX_DELAY);

        gas = gasValue;

        xSemaphoreGive(dataMutex);

        if (gas > GAS_THRESHOLD)
        {
            digitalWrite(RED_LED, HIGH);
            digitalWrite(GREEN_LED, LOW);
            digitalWrite(BUZZER, HIGH);
        }
        else
        {
            digitalWrite(RED_LED, LOW);
            digitalWrite(GREEN_LED, HIGH);
            digitalWrite(BUZZER, LOW);
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

// =====================================
// Serial Monitor Task
// =====================================
void TaskSerial(void *pvParameters)
{
    while (1)
    {
        float t;
        float h;
        int gas;

        xSemaphoreTake(dataMutex, portMAX_DELAY);

        t = temperature;
        h = humidity;
        gas = gasValue;

        xSemaphoreGive(dataMutex);

        Serial.println("--------------------------------");

        Serial.print("Temperature : ");
        Serial.println(t);

        Serial.print("Humidity    : ");
        Serial.println(h);

        Serial.print("Gas Value   : ");
        Serial.println(gas);

        if (gas > GAS_THRESHOLD)
            Serial.println("STATUS      : WARNING");
        else
            Serial.println("STATUS      : SAFE");

        Serial.println("--------------------------------");

        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}