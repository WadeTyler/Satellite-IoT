#include <Arduino.h>

#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Adafruit_AHTX0.h"

#define SCREEN_ADDRESS 0x3C
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_AHTX0 aht;

void initializeWire() {
    Wire.begin(21, 22);
    Wire.setClock(100000);
    delay(100);

    // Reset any stuck I2C devices
    for (int i = 0; i < 2; i++) {
        Wire.beginTransmission(0x38);
        Wire.endTransmission();
        delay(50);
    }
}

void initializeDisplay() {
    Serial.println("Initializing display...");
    if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
        Serial.println(F("SSD1306 allocation failed"));
        for (;;); // Don't proceed.
    }
    display.display();
    delay(2000);
    display.clearDisplay();

    display.setTextSize(1);
    display.setTextColor(WHITE);

    Serial.println("Display initialized");
}

void initializeSensors() {
    Serial.println("Initializing AHTX0...");
    Wire.beginTransmission(0x38);
    byte error = Wire.endTransmission();
    Serial.println(error == 0 ? "Found at 0x38" : "Not found");
    if (!aht.begin()) {
        Serial.println("Failed to initialize AHTX0");
        for (;;); // Don't proceed.
    }
    Serial.println("AHTX0 initialized");
}

void setup() {
    initializeWire(); // Initialize Wire should be before Serial.begin().
    Serial.begin(115200);
    initializeDisplay();
    initializeSensors();
    Serial.println("Setup complete.");
}

struct temp_data {
    float tempC;
    float tempF;
    float humidityPercent;

    temp_data(float tempC, float tempF, float humidityPercent) : tempC(tempC), tempF(tempF), humidityPercent(humidityPercent) {};
};

temp_data calculateTempData() {
    sensors_event_t humidity, temperature;
    aht.getEvent(&humidity, &temperature);
    delay(1000);

    float tempC = temperature.temperature;
    float tempF = (tempC * 9.0 / 5.0) + 32.0;
    float humidityPercent = humidity.relative_humidity;

    return temp_data(tempC, tempF, humidityPercent);
}

void displayTempData(const temp_data &tempData) {
    String tempFStr = String("Temp: " + String(tempData.tempF) + " F");
    String humidityPercentStr = String("Hum: " + String(tempData.humidityPercent) + " %");

    display.setCursor(0, 0);
    display.print("Satellite");

    display.setCursor(0, 20);
    display.println(tempFStr);

    display.setCursor(0, 40);
    display.println(humidityPercentStr);

    Serial.println(tempFStr);
    Serial.println(humidityPercentStr);

    display.display();
}

void loop() {
    display.clearDisplay();

    const temp_data tempData = calculateTempData();
    displayTempData(tempData);

    delay(5000);
}