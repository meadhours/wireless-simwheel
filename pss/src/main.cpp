#include <Arduino.h>
#include "USB.h"
#include "USBHIDGamepad.h"
#include "esp_now.h"
#include "WiFi.h"

USBHIDGamepad Gamepad;

// Structure for button matrix data
struct ButtonData {
    uint16_t buttons;  // 16 bits for 16 buttons
};

// ESP-NOW peer info
esp_now_peer_info_t peerInfo;

// Callback function when data is received
void OnDataRecv(const uint8_t *mac, const uint8_t *data, int len) {
    if (len == sizeof(ButtonData)) {
        // Handle button matrix data
        ButtonData *buttonData = (ButtonData *)data;
        
        // Map button states to gamepad buttons
        // First 8 buttons map directly to gamepad butt
        // Send gamepad state
        // Parameters: x, y, z, rz, rx, ry, hat, buttons
        Gamepad.send(0, 0, 0, 0, 0, 0, 0, buttonData->buttons);

        
        // Debug output
        Serial.printf("Received Button Matrix - State: 0x%04X\n", buttonData->buttons);
        
        // Print individual button states
        for (int i = 0; i < 16; i++) {
            if (buttonData->buttons & (1 << i)) {
                Serial.printf("Button %d is pressed\n", i);
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(500); // Give serial time to start
    
    // Initialize USB
    if (!USB.begin()) {
        Serial.println("USB initialization failed!");
        while(1);
    }
    
    // Wait for USB to stabilize
    delay(1000);
    
    // Initialize Gamepad HID
    Gamepad.begin();
    Serial.println("USB Gamepad initialized");
    
    // Initialize WiFi in station mode
    WiFi.mode(WIFI_STA);
    
    // Initialize ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("Error initializing ESP-NOW");
        return;
    }

    // Register callback function
    esp_now_register_recv_cb(OnDataRecv);
    
    // Add peer
    uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}; // Will be replaced with actual MAC
    memcpy(peerInfo.peer_addr, broadcastAddress, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;
    
    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        Serial.println("Failed to add peer");
        return;
    }

    Serial.println("ESP32-S3 Gamepad initialized");
    Serial.println("Waiting for ESP-NOW data...");
    Serial.print("MAC Address: ");
    Serial.println(WiFi.macAddress());
}

void loop() {
    // Optional: Can add a small pulse to keep USB active if needed
    static unsigned long lastPulseTime = 0;
    unsigned long currentTime = millis();
    
    // Send a neutral gamepad state every 5 seconds to keep USB connection active
    if (currentTime - lastPulseTime > 5000) {
        Gamepad.send(0, 0, 0, 0, 0, 0, 0, 0); // All buttons released
        lastPulseTime = currentTime;
    }
    
    delay(10);
}