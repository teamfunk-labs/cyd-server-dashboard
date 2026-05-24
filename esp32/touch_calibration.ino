/*
 * Touch Calibration Sketch for CYD ESP32-2432S028R
 * Run this to find correct touch calibration values
 * 
 * Values will be printed to Serial Monitor
 */

#include <TFT_eSPI.h>
#include <SPI.h>

TFT_eSPI tft = TFT_eSPI();

int touchMinX = 32767, touchMaxX = 0;
int touchMinY = 32767, touchMaxY = 0;
bool calibrating = true;

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== CYD Touch Calibration ===");
  Serial.println("Touch the corners of the screen");
  Serial.println("Press the reset button when done\n");
  
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.print("Touch Calibration");
  
  drawTargets();
}

void loop() {
  uint16_t x, y;
  
  if (tft.getTouch(&x, &y)) {
    // Update min/max values
    if (x < touchMinX) touchMinX = x;
    if (x > touchMaxX) touchMaxX = x;
    if (y < touchMinY) touchMinY = y;
    if (y > touchMaxY) touchMaxY = y;
    
    // Visual feedback
    tft.fillRect(0, 280, 240, 40, TFT_NAVY);
    tft.setCursor(10, 285);
    tft.printf("X: %d-%d  Y: %d-%d", touchMinX, touchMaxX, touchMinY, touchMaxY);
    
    delay(100);
  }
}

void drawTargets() {
  tft.fillScreen(TFT_BLACK);
  
  // Draw 4 corner targets
  tft.fillRect(10, 10, 30, 30, TFT_RED);
  tft.fillRect(200, 10, 30, 30, TFT_GREEN);
  tft.fillRect(10, 280, 30, 30, TFT_BLUE);
  tft.fillRect(200, 280, 30, 30, TFT_YELLOW);
  
  tft.setTextColor(TFT_WHITE);
  tft.setCursor(50, 150);
  tft.print("Touch all 4 corners");
}

void printCalibration() {
  Serial.println("\n=== Calibration Values ===");
  Serial.printf("touchMinX = %d\n", touchMinX);
  Serial.printf("touchMaxX = %d\n", touchMaxX);
  Serial.printf("touchMinY = %d\n", touchMinY);
  Serial.printf("touchMaxY = %d\n", touchMaxY);
  Serial.println("\nAdd these to cyd_dashboard.ino:");
  Serial.printf("  int touchMinX = %d, touchMaxX = %d;\n", touchMinX, touchMaxX);
  Serial.printf("  int touchMinY = %d, touchMaxY = %d;\n", touchMinY, touchMaxY);
}
