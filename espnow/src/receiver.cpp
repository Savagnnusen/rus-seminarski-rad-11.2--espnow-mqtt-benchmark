#include <Arduino.h>
#include<WiFI.h>
#include<esp_now.h>

void setup() {
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);

    delay(1000);

    Serial.print("Reciever MAC: ");
    Serial.println(WiFi.macAddress());

    if(esp_now_init() != ESP_OK)
    {
        Serial.println("ESP-NOW init failed");
        return;
    }

    Serial.println("ESP-Now initialized");
}

void loop() {

}