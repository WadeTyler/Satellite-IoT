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

float globeRotation = 0;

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
    display.clearDisplay();

    display.setTextSize(2);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Satellite");
    display.println();
    display.println("Loading");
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
    initializeWire();
    Serial.begin(115200);
    initializeDisplay();
    initializeSensors();
    Serial.println("Setup complete.");
}

struct temp_data {
    float tempC;
    float tempF;
    float humidityPercent;

    temp_data(float tempC, float tempF, float humidityPercent) : tempC(tempC), tempF(tempF),
                                                                 humidityPercent(humidityPercent) {
    };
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

void drawGlobe() {
    int centerX = 110;
    int centerY = 52;
    int radius = 11;

    // Draw outer circle (globe outline)
    display.drawCircle(centerX, centerY, radius, WHITE);

    // Draw latitude lines (horizontal)
    for (int lat = -2; lat <= 2; lat++) {
        int y = centerY + (lat * 4);
        if (y > centerY - radius && y < centerY + radius) {
            int width = (int) (sqrt(radius * radius - (lat * 4) * (lat * 4)));
            display.drawLine(centerX - width, y, centerX + width, y, WHITE);
        }
    }

    // Draw rotating longitude lines (vertical curves)
    for (int lon = 0; lon < 6; lon++) {
        float angle = (globeRotation + (lon * 60)) * PI / 180.0;

        // Only draw longitude lines on visible hemisphere
        float cosAngle = cos(angle);
        if (cosAngle > -0.2) {
            // Front-facing threshold
            // Draw curved longitude line
            for (int i = -radius; i <= radius; i++) {
                float t = (float) i / radius;
                int y = centerY + i;

                // Calculate x position for 3D effect
                float depth = sqrt(1 - t * t);
                int xOffset = (int) (depth * radius * sin(angle));
                int x = centerX + xOffset;

                // Fade based on depth
                if (abs(xOffset) < radius - 1) {
                    display.drawPixel(x, y, WHITE);
                }
            }
        }
    }

    // Draw continents (simplified land masses that rotate)
    // North America blob
    float naAngle = globeRotation * PI / 180.0;
    if (cos(naAngle) > 0) {
        int naX = centerX + (int) (6 * sin(naAngle));
        int naY = centerY - 4;
        display.fillCircle(naX, naY, 2, WHITE);
        display.fillCircle(naX + 1, naY + 2, 1, WHITE);
    }

    // Africa blob
    float afAngle = (globeRotation + 90) * PI / 180.0;
    if (cos(afAngle) > 0) {
        int afX = centerX + (int) (6 * sin(afAngle));
        int afY = centerY + 1;
        display.fillCircle(afX, afY, 2, WHITE);
        display.fillCircle(afX, afY + 2, 1, WHITE);
    }

    // Asia blob
    float asAngle = (globeRotation + 150) * PI / 180.0;
    if (cos(asAngle) > 0) {
        int asX = centerX + (int) (7 * sin(asAngle));
        int asY = centerY - 2;
        display.fillCircle(asX, asY, 3, WHITE);
    }

    // Update rotation
    globeRotation += 6;
    if (globeRotation >= 360) {
        globeRotation = 0;
    }
}

void displayTempData(const temp_data &tempData) {
    display.clearDisplay();
    String tempFStr = String(String(tempData.tempF, 1) + " F");
    String humidityPercentStr = String(String(tempData.humidityPercent, 1) + "% H");

    display.setTextSize(2);
    display.setCursor(0, 0);
    display.println("Satellite");
    display.println();
    display.println(tempFStr);
    display.println(humidityPercentStr);
    display.setTextSize(1);

    // Draw spinning globe
    drawGlobe();

    Serial.println(tempFStr);
    Serial.println(humidityPercentStr);

    display.display();
}

void loop() {
    const temp_data tempData = calculateTempData();
    displayTempData(tempData);
    delay(80);
}
