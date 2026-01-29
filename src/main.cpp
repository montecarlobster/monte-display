/**
 * Monte Display - WiFi-connected notification display
 * For LILYGO T-Display ESP32
 * 
 * HTTP API:
 *   POST /text   - Display text message
 *   POST /clear  - Clear display
 *   GET  /status - Get device status
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <TFT_eSPI.h>
#include "credentials.h"

// Display
TFT_eSPI tft = TFT_eSPI();

// Web server on port 80
WebServer server(80);

// Display state
String currentText = "";
unsigned long displayUntil = 0;
bool hasMessage = false;

// Colors
#define BG_COLOR TFT_BLACK
#define TEXT_COLOR TFT_WHITE
#define ACCENT_COLOR 0x07E0  // Green

// Button pins on T-Display
#define BUTTON_1 0
#define BUTTON_2 35

void showStartupScreen() {
    tft.fillScreen(BG_COLOR);
    tft.setTextColor(ACCENT_COLOR);
    tft.setTextSize(2);
    tft.setCursor(20, 50);
    tft.println("Monte");
    tft.setTextColor(TEXT_COLOR);
    tft.setTextSize(1);
    tft.setCursor(20, 90);
    tft.println("Connecting to WiFi...");
}

void showReadyScreen() {
    tft.fillScreen(BG_COLOR);
    tft.setTextColor(ACCENT_COLOR);
    tft.setTextSize(2);
    tft.setCursor(20, 30);
    tft.println("Monte");
    tft.setTextColor(TEXT_COLOR);
    tft.setTextSize(1);
    tft.setCursor(20, 70);
    tft.println("Ready");
    tft.setCursor(20, 90);
    tft.setTextColor(0x7BEF);  // Gray
    tft.print("IP: ");
    tft.println(WiFi.localIP());
}

void showMessage(String text, int durationSec = 0) {
    tft.fillScreen(BG_COLOR);
    tft.setTextColor(TEXT_COLOR);
    tft.setTextSize(2);
    tft.setTextWrap(true);
    
    // Calculate text positioning
    int16_t x = 10;
    int16_t y = 20;
    
    // Word wrap manually for better control
    String line = "";
    int maxCharsPerLine = 10;  // Approximate for size 2
    
    tft.setCursor(x, y);
    
    for (int i = 0; i < text.length(); i++) {
        char c = text.charAt(i);
        if (c == '\n' || line.length() >= maxCharsPerLine) {
            tft.println(line);
            line = "";
            if (c != '\n') {
                line += c;
            }
        } else {
            line += c;
        }
    }
    if (line.length() > 0) {
        tft.println(line);
    }
    
    currentText = text;
    hasMessage = true;
    
    if (durationSec > 0) {
        displayUntil = millis() + (durationSec * 1000);
    } else {
        displayUntil = 0;  // Display indefinitely
    }
}

void handleRoot() {
    String html = "<html><head><title>Monte Display</title>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
    html += "<style>body{font-family:sans-serif;padding:20px;max-width:400px;margin:0 auto;}";
    html += "input,textarea,button{width:100%;padding:10px;margin:5px 0;box-sizing:border-box;}";
    html += "button{background:#4CAF50;color:white;border:none;cursor:pointer;}</style></head>";
    html += "<body><h2>Monte Display</h2>";
    html += "<form action='/text' method='post'>";
    html += "<textarea name='text' rows='4' placeholder='Enter message...'></textarea>";
    html += "<input type='number' name='duration' placeholder='Duration (seconds, 0=forever)' value='10'>";
    html += "<button type='submit'>Send</button></form>";
    html += "<form action='/clear' method='post'><button type='submit'>Clear</button></form>";
    html += "</body></html>";
    server.send(200, "text/html", html);
}

void handleText() {
    String text = "";
    int duration = 10;
    
    // Handle JSON POST
    if (server.hasHeader("Content-Type") && 
        server.header("Content-Type").indexOf("application/json") >= 0) {
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, server.arg("plain"));
        if (!error) {
            text = doc["text"].as<String>();
            duration = doc["duration"] | 10;
        }
    } 
    // Handle form POST
    else if (server.hasArg("text")) {
        text = server.arg("text");
        if (server.hasArg("duration")) {
            duration = server.arg("duration").toInt();
        }
    }
    
    if (text.length() > 0) {
        showMessage(text, duration);
        
        // Return JSON response
        JsonDocument response;
        response["success"] = true;
        response["text"] = text;
        response["duration"] = duration;
        
        String jsonStr;
        serializeJson(response, jsonStr);
        server.send(200, "application/json", jsonStr);
    } else {
        server.send(400, "application/json", "{\"error\":\"No text provided\"}");
    }
}

void handleClear() {
    hasMessage = false;
    currentText = "";
    displayUntil = 0;
    showReadyScreen();
    server.send(200, "application/json", "{\"success\":true}");
}

void handleStatus() {
    JsonDocument doc;
    doc["ip"] = WiFi.localIP().toString();
    doc["rssi"] = WiFi.RSSI();
    doc["uptime"] = millis() / 1000;
    doc["hasMessage"] = hasMessage;
    doc["currentText"] = currentText;
    
    String jsonStr;
    serializeJson(doc, jsonStr);
    server.send(200, "application/json", jsonStr);
}

void handleNotFound() {
    server.send(404, "application/json", "{\"error\":\"Not found\"}");
}

void setup() {
    Serial.begin(115200);
    Serial.println("\nMonte Display starting...");
    
    // Initialize display
    tft.init();
    tft.setRotation(1);  // Landscape
    tft.fillScreen(BG_COLOR);
    
    // Initialize buttons
    pinMode(BUTTON_1, INPUT_PULLUP);
    pinMode(BUTTON_2, INPUT_PULLUP);
    
    // Turn on backlight
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);
    
    showStartupScreen();
    
    // Connect to WiFi
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting to WiFi");
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nConnected!");
        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\nWiFi connection failed!");
        tft.fillScreen(TFT_RED);
        tft.setTextColor(TFT_WHITE);
        tft.setCursor(10, 50);
        tft.println("WiFi Failed!");
        while(1) delay(1000);
    }
    
    // Setup web server routes
    server.on("/", HTTP_GET, handleRoot);
    server.on("/text", HTTP_POST, handleText);
    server.on("/text", HTTP_GET, handleRoot);  // Redirect to form
    server.on("/clear", HTTP_POST, handleClear);
    server.on("/status", HTTP_GET, handleStatus);
    server.onNotFound(handleNotFound);
    
    // Enable CORS for API calls
    server.enableCORS(true);
    
    server.begin();
    Serial.println("HTTP server started");
    
    showReadyScreen();
}

void loop() {
    server.handleClient();
    
    // Check if timed message should be cleared
    if (hasMessage && displayUntil > 0 && millis() > displayUntil) {
        hasMessage = false;
        showReadyScreen();
    }
    
    // Button 1: Clear display
    if (digitalRead(BUTTON_1) == LOW) {
        delay(50);  // Debounce
        if (digitalRead(BUTTON_1) == LOW) {
            hasMessage = false;
            showReadyScreen();
            while(digitalRead(BUTTON_1) == LOW) delay(10);
        }
    }
    
    delay(10);
}
