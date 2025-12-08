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

#define TOUCH_SENSOR_PIN 4
#define MAX_TIME_AWAKE 60000

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_AHTX0 aht;

float globeRotation = 0;
bool displayInitialized = false;

void goToSleep() {
    Serial.println("Going to sleep...");
    if (displayInitialized) {
        display.clearDisplay();
        display.display();
    }
    esp_deep_sleep_start();
}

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

void drawScanAnimation() {
    int centerX = 64;
    int centerY = 32;
    int maxRadius = 30;

    unsigned long startTime = millis();
    unsigned long duration = 4000; // 4 seconds

    while (millis() - startTime < duration) {
        display.clearDisplay();

        unsigned long elapsed = millis() - startTime;
        float progress = (float) elapsed / duration;

        // Draw concentric circles
        for (int r = 10; r <= maxRadius; r += 10) {
            display.drawCircle(centerX, centerY, r, WHITE);
        }

        // Draw crosshairs
        display.drawLine(centerX - maxRadius, centerY, centerX + maxRadius, centerY, WHITE);
        display.drawLine(centerX, centerY - maxRadius, centerX, centerY + maxRadius, WHITE);

        // Calculate sweep angle (0-360 degrees)
        float sweepAngle = progress * 360.0;

        // Draw the main sweep line
        float sweepRad = sweepAngle * PI / 180.0;
        int sweepX = centerX + (int) (maxRadius * cos(sweepRad - PI / 2));
        int sweepY = centerY + (int) (maxRadius * sin(sweepRad - PI / 2));
        display.drawLine(centerX, centerY, sweepX, sweepY, WHITE);

        // Draw fading trail (3 lines behind main sweep)
        for (int i = 1; i <= 3; i++) {
            float trailAngle = sweepAngle - (i * 15);
            if (trailAngle < 0) trailAngle += 360;
            float trailRad = trailAngle * PI / 180.0;
            int trailX = centerX + (int) ((maxRadius - i * 3) * cos(trailRad - PI / 2));
            int trailY = centerY + (int) ((maxRadius - i * 3) * sin(trailRad - PI / 2));
            display.drawLine(centerX, centerY, trailX, trailY, WHITE);
        }

        // Draw scanning blips (targets)
        // Blip 1 - appears when sweep passes over it
        float blip1Angle = 45;
        float blip1Dist = 20;
        if (abs(sweepAngle - blip1Angle) < 30 || abs(sweepAngle - blip1Angle - 360) < 30) {
            float b1Rad = blip1Angle * PI / 180.0;
            int b1X = centerX + (int) (blip1Dist * cos(b1Rad - PI / 2));
            int b1Y = centerY + (int) (blip1Dist * sin(b1Rad - PI / 2));
            display.fillCircle(b1X, b1Y, 2, WHITE);
        }

        // Blip 2
        float blip2Angle = 135;
        float blip2Dist = 25;
        if (abs(sweepAngle - blip2Angle) < 30 || abs(sweepAngle - blip2Angle - 360) < 30) {
            float b2Rad = blip2Angle * PI / 180.0;
            int b2X = centerX + (int) (blip2Dist * cos(b2Rad - PI / 2));
            int b2Y = centerY + (int) (blip2Dist * sin(b2Rad - PI / 2));
            display.fillCircle(b2X, b2Y, 2, WHITE);
        }

        // Blip 3
        float blip3Angle = 230;
        float blip3Dist = 15;
        if (abs(sweepAngle - blip3Angle) < 30 || abs(sweepAngle - blip3Angle - 360) < 30) {
            float b3Rad = blip3Angle * PI / 180.0;
            int b3X = centerX + (int) (blip3Dist * cos(b3Rad - PI / 2));
            int b3Y = centerY + (int) (blip3Dist * sin(b3Rad - PI / 2));
            display.fillCircle(b3X, b3Y, 2, WHITE);
        }

        // Blip 4
        float blip4Angle = 310;
        float blip4Dist = 28;
        if (abs(sweepAngle - blip4Angle) < 30 || abs(sweepAngle - blip4Angle - 360) < 30) {
            float b4Rad = blip4Angle * PI / 180.0;
            int b4X = centerX + (int) (blip4Dist * cos(b4Rad - PI / 2));
            int b4Y = centerY + (int) (blip4Dist * sin(b4Rad - PI / 2));
            display.fillCircle(b4X, b4Y, 2, WHITE);
        }

        // Display text
        display.setTextSize(1);
        display.setCursor(0, 0);
        display.println("INITIALIZING...");

        display.display();
        delay(30); // Smooth animation
    }
}

void initializeDisplay() {
    Serial.println("Initializing display...");
    if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
        Serial.println(F("SSD1306 allocation failed"));
        goToSleep();
    }
    display.clearDisplay();

    drawScanAnimation();

    display.clearDisplay();

    display.setTextSize(1);
    display.setTextColor(WHITE);

    displayInitialized = true;
    Serial.println("Display initialized");
}

void initializeTouchSensor() {
    pinMode(TOUCH_SENSOR_PIN, INPUT);
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_4, 1);
    Serial.println("Touch sensor initialized");
}

void initializeAHTX0() {
    Serial.println("Initializing AHTX0...");
    Wire.beginTransmission(0x38);
    byte error = Wire.endTransmission();
    Serial.println(error == 0 ? "Found at 0x38" : "Not found");
    if (!aht.begin()) {
        Serial.println("Failed to initialize AHTX0");
        goToSleep();
    }
    Serial.println("AHTX0 initialized");
}

void setup() {
    initializeWire();
    Serial.begin(115200);

    // Touch Sensor must be initialized first to ensure sleep mechanisms work.
    initializeTouchSensor();
    initializeAHTX0();

    initializeDisplay();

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
    if (millis() >= MAX_TIME_AWAKE) {
        goToSleep();
    }

    const temp_data tempData = calculateTempData();
    displayTempData(tempData);

    delay(80);
}