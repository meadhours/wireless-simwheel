#include <Arduino.h>
#include "esp_now.h"
#include "WiFi.h"

// Button matrix pin definitions - color coded
// Row pins
const int ROW_PINS[4] = {21, 22, 32, 33};  // Green, White, Yellow, Black

// Column pins
const int COL_PINS[4] = {25, 26, 27, 14};  // Red, Orange, Blue, Purple

// Structure for button matrix data
struct ButtonData {
    uint16_t buttons;  // 16 bits for 16 buttons
};

// ESP-NOW peer info
esp_now_peer_info_t peerInfo;

// Callback function when data is sent
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
    static uint32_t successCount = 0;
    static uint32_t failCount = 0;
    
    if (status == ESP_NOW_SEND_SUCCESS) {
        successCount++;
    } else {
        failCount++;
    }
    
    // Print statistics every 10 packets
    if ((successCount + failCount) % 10 == 0) {
        Serial.printf("ESP-NOW Stats - Success: %d, Fail: %d, Success Rate: %.1f%%\n", 
                     successCount, failCount, 
                     (float)successCount / (successCount + failCount) * 100);
    }
}

// Callback function when data is received
void OnDataRecv(const uint8_t *mac, const uint8_t *data, int len) {
    Serial.print("Received from MAC: ");
    for(int i = 0; i < 6; i++) {
        Serial.printf("%02X", mac[i]);
        if(i < 5) Serial.print(":");
    }
    Serial.println();
}

// Function to read button matrix
uint16_t readButtonMatrix() {
    uint16_t buttonState = 0;
    
    // Scan each row
    for (int row = 0; row < 4; row++) {
        // Set current row LOW
        digitalWrite(ROW_PINS[row], LOW);
        delayMicroseconds(100); // Increased delay for stability
        
        // Check each column
        for (int col = 0; col < 4; col++) {
            int colState = digitalRead(COL_PINS[col]);
            if (colState == LOW) {
                // Button is pressed, set corresponding bit
                buttonState |= (1 << (row * 4 + col));
            }
        }
        
        // Set row back to HIGH
        digitalWrite(ROW_PINS[row], HIGH);
    }
    
    return buttonState;
}

void setup() {
    Serial.begin(115200);
    delay(2000);
    
    // Initialize button matrix pins
    for (int i = 0; i < 4; i++) {
        pinMode(ROW_PINS[i], OUTPUT);
        pinMode(COL_PINS[i], INPUT_PULLUP); // Enable internal pull-up
        digitalWrite(ROW_PINS[i], HIGH);
    }
    
    // Initialize WiFi in station mode
    WiFi.mode(WIFI_STA);
    
    // Set WiFi channel to 1
    WiFi.channel(1);
    
    // Print our MAC address
    Serial.print("VROOM MAC Address: ");
    Serial.println(WiFi.macAddress());
    
    // Initialize ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("Error initializing ESP-NOW");
        return;
    }
    
    // Register send callback
    esp_now_register_send_cb(OnDataSent);
    
    // Add peer (ESP32-S3)
    uint8_t s3Address[] = {0x94, 0xA9, 0x90, 0x14, 0x01, 0x1C}; // ESP32-S3's MAC address
    memcpy(peerInfo.peer_addr, s3Address, 6);
    peerInfo.channel = 1;  // Set channel to 1
    peerInfo.encrypt = false;
    
    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        Serial.println("Failed to add peer");
        return;
    }
    
    // Set WiFi power to maximum
    WiFi.setTxPower(WIFI_POWER_19_5dBm); // Maximum power (~20dBm)
    
    Serial.println("ESP32-VROOM Button Matrix initialized");
    Serial.println("Target MAC: 94:A9:90:14:01:1C");
}

void loop() {
    // Read button matrix
    ButtonData buttonData;
    buttonData.buttons = readButtonMatrix();
    
    // Only send if button state changed
    static uint16_t lastButtonState = 0;
    if (buttonData.buttons != lastButtonState) {
        // Send data via ESP-NOW
        esp_err_t result = esp_now_send(peerInfo.peer_addr, (uint8_t *) &buttonData, sizeof(buttonData));
        
        if (result == ESP_OK) {
            // Debug output
            Serial.printf("Button Matrix State: 0x%04X\n", buttonData.buttons);
            
            // Print individual button states
            for (int i = 0; i < 16; i++) {
                if (buttonData.buttons & (1 << i)) {
                    Serial.printf("Button %d is pressed\n", i);
                }
            }
        } else {
            Serial.println("Error sending data");
        }
        
        lastButtonState = buttonData.buttons;
    }
    
    delay(20); // Reduced delay for better responsiveness
}