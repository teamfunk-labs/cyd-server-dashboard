/*
 * CYD Server Dashboard - ESP32-2432S028R Firmware
 * Displays server metrics, Docker container status, and allows script triggering
 * 
 * Hardware: ESP32-2432S028R (Cheap Yellow Display)
 * Display: 2.8" ILI9341 240x320 with XPT2046 touch
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <TFT_eSPI.h>
#include <SPI.h>

// ==================== CONFIGURATION ====================
// Update these for your network
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Server URL (use Tailscale IP or local IP)
const char* SERVER_URL = "http://192.168.1.100:5000";  // Change to your server IP

// Refresh interval in milliseconds
const int REFRESH_INTERVAL = 5000;

// ==================== DISPLAY SETUP ====================
TFT_eSPI tft = TFT_eSPI();

// Colors
#define COLOR_BG 0x1111
#define COLOR_TEXT 0xFFFF
#define COLOR_GREEN 0x07E0
#define COLOR_RED 0xF800
#define COLOR_YELLOW 0xFFE0
#define COLOR_BLUE 0x001F
#define COLOR_ORANGE 0xFD20
#define COLOR_GRAY 0x8410

// Button positions
#define BUTTON_ROWS 2
#define BUTTON_COLS 2
#define BUTTON_WIDTH 110
#define BUTTON_HEIGHT 50
#define BUTTON_SPACING 10
#define BUTTON_START_X 5
#define BUTTON_START_Y 220

// ==================== DATA STRUCTURES ====================
struct ContainerInfo {
  String name;
  String status;
  bool running;
  bool healthy;
};

struct ButtonConfig {
  int id;
  String text;
  String script;
  String color;
};

struct Metrics {
  float cpuPercent;
  float memPercent;
  float diskPercent;
  float memUsed;
  float memTotal;
  float diskUsed;
  float diskTotal;
};

// Global data
ContainerInfo containers[20];
int containerCount = 0;
ButtonConfig buttons[10];
int buttonCount = 0;
Metrics metrics = {0, 0, 0, 0, 0, 0, 0};
String statusMessages[5];
int messageCount = 0;

// Touch calibration (adjust for your display)
int touchMinX = 200, touchMaxX = 3700;
int touchMinY = 200, touchMaxY = 3700;

// ==================== TOUCH FUNCTIONS ====================
bool getTouch(int &x, int &y) {
  uint16_t rx, ry;
  if (tft.getTouch(&rx, &ry)) {
    // Apply calibration
    if (rx < touchMinX) rx = touchMinX;
    if (rx > touchMaxX) rx = touchMaxX;
    if (ry < touchMinY) ry = touchMinY;
    if (ry > touchMaxY) ry = touchMaxY;
    
    x = map(rx, touchMinX, touchMaxX, 0, 240);
    y = map(ry, touchMinY, touchMaxY, 0, 320);
    return true;
  }
  return false;
}

int checkButtonTouch(int x, int y) {
  for (int i = 0; i < buttonCount; i++) {
    int bx = BUTTON_START_X + (i % BUTTON_COLS) * (BUTTON_WIDTH + BUTTON_SPACING);
    int by = BUTTON_START_Y + (i / BUTTON_COLS) * (BUTTON_HEIGHT + BUTTON_SPACING);
    
    if (x >= bx && x <= bx + BUTTON_WIDTH &&
        y >= by && y <= by + BUTTON_HEIGHT) {
      return buttons[i].id;
    }
  }
  return -1;
}

// ==================== HTTP FUNCTIONS ====================
String httpGet(const char* endpoint) {
  HTTPClient http;
  String url = String(SERVER_URL) + endpoint;
  
  http.begin(url);
  http.setTimeout(5000);
  
  int httpCode = http.GET();
  String response = "";
  
  if (httpCode > 0) {
    response = http.getString();
  }
  
  http.end();
  return response;
}

bool httpPost(const char* endpoint) {
  HTTPClient http;
  String url = String(SERVER_URL) + endpoint;
  
  http.begin(url);
  http.setTimeout(10000);
  http.addHeader("Content-Type", "application/json");
  
  int httpCode = http.POST("{}");
  bool success = (httpCode == 200);
  
  http.end();
  return success;
}

// ==================== DATA PARSING ====================
void parseDashboardData(String json) {
  StaticJsonDocument<4096> doc;
  DeserializationError error = deserializeJson(doc, json);
  
  if (error) {
    Serial.print("JSON parse error: ");
    Serial.println(error.c_str());
    return;
  }
  
  // Parse metrics
  if (doc.containsKey("metrics")) {
    JsonObject m = doc["metrics"];
    if (m.containsKey("cpu")) metrics.cpuPercent = m["cpu"]["percent"];
    if (m.containsKey("memory")) {
      metrics.memPercent = m["memory"]["percent"];
      metrics.memUsed = m["memory"]["used_gb"];
      metrics.memTotal = m["memory"]["total_gb"];
    }
    if (m.containsKey("disk")) {
      metrics.diskPercent = m["disk"]["percent"];
      metrics.diskUsed = m["disk"]["used_gb"];
      metrics.diskTotal = m["disk"]["total_gb"];
    }
  }
  
  // Parse containers
  containerCount = 0;
  if (doc.containsKey("containers")) {
    JsonArray arr = doc["containers"];
    for (JsonObject c : arr) {
      if (containerCount < 20) {
        containers[containerCount].name = c["name"].as<String>();
        containers[containerCount].status = c["status"].as<String>();
        containers[containerCount].running = c["running"];
        containers[containerCount].healthy = c["healthy"];
        containerCount++;
      }
    }
  }
  
  // Parse buttons
  buttonCount = 0;
  if (doc.containsKey("config") && doc["config"].containsKey("buttons")) {
    JsonArray arr = doc["config"]["buttons"];
    for (JsonObject b : arr) {
      if (buttonCount < 10) {
        buttons[buttonCount].id = b["id"];
        buttons[buttonCount].text = b["text"].as<String>();
        buttons[buttonCount].script = b["script"].as<String>();
        buttons[buttonCount].color = b["color"].as<String>();
        buttonCount++;
      }
    }
  }
  
  // Parse status messages
  messageCount = 0;
  if (doc.containsKey("messages")) {
    JsonArray arr = doc["messages"];
    for (JsonObject msg : arr) {
      if (messageCount < 5) {
        statusMessages[messageCount] = msg["source"].as<String>() + ": " + msg["message"].as<String>();
        messageCount++;
      }
    }
  }
}

// ==================== DISPLAY FUNCTIONS ====================
void drawProgressBar(int x, int y, int width, int height, float percent, uint16_t color) {
  tft.fillRect(x, y, width, height, COLOR_GRAY);
  int fillWidth = (int)(width * (percent / 100.0));
  tft.fillRect(x, y, fillWidth, height, color);
  
  // Border
  tft.drawRect(x, y, width, height, COLOR_TEXT);
}

void drawMetrics() {
  tft.fillRect(0, 0, 240, 70, COLOR_BG);
  
  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(1);
  
  // CPU
  tft.setCursor(5, 5);
  tft.print("CPU: ");
  tft.print(metrics.cpuPercent, 1);
  tft.print("%");
  drawProgressBar(5, 20, 70, 10, metrics.cpuPercent, 
                  metrics.cpuPercent > 80 ? COLOR_RED : metrics.cpuPercent > 50 ? COLOR_YELLOW : COLOR_GREEN);
  
  // Memory
  tft.setCursor(85, 5);
  tft.print("RAM: ");
  tft.print(metrics.memPercent, 1);
  tft.print("%");
  drawProgressBar(85, 20, 70, 10, metrics.memPercent,
                  metrics.memPercent > 80 ? COLOR_RED : metrics.memPercent > 50 ? COLOR_YELLOW : COLOR_GREEN);
  
  // Disk
  tft.setCursor(165, 5);
  tft.print("DISK: ");
  tft.print(metrics.diskPercent, 1);
  tft.print("%");
  drawProgressBar(165, 20, 70, 10, metrics.diskPercent,
                  metrics.diskPercent > 90 ? COLOR_RED : metrics.diskPercent > 70 ? COLOR_YELLOW : COLOR_GREEN);
  
  // Details
  tft.setCursor(5, 40);
  tft.printf("%.1f/%.1f GB", metrics.memUsed, metrics.memTotal);
  
  tft.setCursor(120, 40);
  tft.printf("%.1f/%.1f GB", metrics.diskUsed, metrics.diskTotal);
}

void drawContainers() {
  tft.fillRect(0, 75, 240, 140, COLOR_BG);
  
  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(1);
  tft.setCursor(5, 80);
  tft.print("Docker Containers:");
  
  int y = 95;
  for (int i = 0; i < containerCount && i < 6; i++) {
    // Status indicator
    uint16_t statusColor = containers[i].running ? 
                          (containers[i].healthy ? COLOR_GREEN : COLOR_YELLOW) : COLOR_RED;
    tft.fillCircle(10, y + 5, 4, statusColor);
    
    // Name
    tft.setCursor(20, y);
    tft.print(containers[i].name.substring(0, 15));
    
    // Status
    tft.setCursor(140, y);
    tft.setTextColor(containers[i].running ? COLOR_GREEN : COLOR_RED);
    tft.print(containers[i].running ? "Running" : "Stopped");
    tft.setTextColor(COLOR_TEXT);
    
    y += 18;
  }
}

void drawStatusMessages() {
  tft.fillRect(0, 215, 240, 0, COLOR_BG);  // Clear area
  
  if (messageCount > 0) {
    tft.setTextColor(COLOR_YELLOW);
    tft.setTextSize(1);
    tft.setCursor(5, 218);
    tft.print(statusMessages[0].substring(0, 35));
  }
}

void drawButton(int index) {
  if (index >= buttonCount) return;
  
  int x = BUTTON_START_X + (index % BUTTON_COLS) * (BUTTON_WIDTH + BUTTON_SPACING);
  int y = BUTTON_START_Y + (index / BUTTON_COLS) * (BUTTON_HEIGHT + BUTTON_SPACING);
  
  // Parse color from hex string
  uint16_t color = COLOR_BLUE;
  if (buttons[index].color.length() >= 7) {
    int r = strtol(buttons[index].color.substring(1, 3).c_str(), NULL, 16);
    int g = strtol(buttons[index].color.substring(3, 5).c_str(), NULL, 16);
    int b = strtol(buttons[index].color.substring(5, 7).c_str(), NULL, 16);
    color = tft.color565(r, g, b);
  }
  
  // Button background
  tft.fillRect(x, y, BUTTON_WIDTH, BUTTON_HEIGHT, color);
  tft.drawRect(x, y, BUTTON_WIDTH, BUTTON_HEIGHT, COLOR_TEXT);
  
  // Button text (centered)
  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(2);
  int textWidth = buttons[index].text.length() * 12;
  int textX = x + (BUTTON_WIDTH - textWidth) / 2;
  int textY = y + (BUTTON_HEIGHT - 24) / 2;
  tft.setCursor(textX, textY);
  tft.print(buttons[index].text);
}

void drawButtons() {
  tft.fillRect(0, BUTTON_START_Y - 5, 240, 100, COLOR_BG);
  for (int i = 0; i < buttonCount; i++) {
    drawButton(i);
  }
}

void drawConnectionStatus(bool connected) {
  tft.fillRect(200, 0, 40, 20, connected ? COLOR_GREEN : COLOR_RED);
  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(1);
  tft.setCursor(205, 3);
  tft.print(connected ? "OK" : "ERR");
}

void clearScreen() {
  tft.fillRect(0, 0, 240, 320, COLOR_BG);
}

// ==================== SETUP & LOOP ====================
void setup() {
  Serial.begin(115200);
  Serial.println("\n\nCYD Server Dashboard Starting...");
  
  // Initialize display
  tft.init();
  tft.setRotation(1);  // Landscape
  tft.fillScreen(COLOR_BG);
  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.print("CYD Dashboard");
  
  // Connect to WiFi
  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);
  tft.setCursor(10, 50);
  tft.print("Connecting...");
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    
    tft.setTextColor(COLOR_GREEN);
    tft.setCursor(10, 80);
    tft.print("Connected!");
    tft.setCursor(10, 100);
    tft.print(WiFi.localIP());
  } else {
    Serial.println("\nWiFi connection failed!");
    tft.setTextColor(COLOR_RED);
    tft.setCursor(10, 80);
    tft.print("Connection failed!");
  }
  
  delay(2000);
  clearScreen();
  
  // Initial data fetch
  fetchData();
  drawDashboard();
}

void loop() {
  // Refresh data
  static unsigned long lastRefresh = 0;
  if (millis() - lastRefresh > REFRESH_INTERVAL) {
    fetchData();
    drawDashboard();
    lastRefresh = millis();
  }
  
  // Check touch input
  int x, y;
  if (getTouch(x, y)) {
    int buttonId = checkButtonTouch(x, y);
    if (buttonId > 0) {
      // Find button config
      for (int i = 0; i < buttonCount; i++) {
        if (buttons[i].id == buttonId) {
          // Visual feedback
          drawButton(i);
          delay(100);
          tft.fillRect(BUTTON_START_X + (i % BUTTON_COLS) * (BUTTON_WIDTH + BUTTON_SPACING),
                      BUTTON_START_Y + (i / BUTTON_COLS) * (BUTTON_HEIGHT + BUTTON_SPACING),
                      BUTTON_WIDTH, BUTTON_HEIGHT, COLOR_WHITE);
          
          // Trigger script
          String endpoint = "/api/trigger/" + buttons[i].script;
          bool success = httpPost(endpoint.c_str());
          
          Serial.print("Triggered: ");
          Serial.print(buttons[i].script);
          Serial.println(success ? " OK" : " FAILED");
          
          delay(500);
          drawButton(i);
          break;
        }
      }
    }
    delay(100);  // Debounce
  }
  
  delay(50);
}

void fetchData() {
  String response = httpGet("/api/dashboard");
  if (response.length() > 0) {
    parseDashboardData(response);
    drawConnectionStatus(true);
  } else {
    drawConnectionStatus(false);
  }
}

void drawDashboard() {
  drawMetrics();
  drawContainers();
  drawButtons();
  drawStatusMessages();
}
