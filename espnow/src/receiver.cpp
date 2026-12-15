#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>

struct SensorData {
    float temperatura;
    float vlaznost;
};

SensorData podaci;



// Funkcija koja se poziva kada stignu podaci
void onDataRecv(const esp_now_recv_info_t *info,
                const uint8_t *data, int len) {

    if (len != sizeof(podaci)) {
        return;
    }

    memcpy(&podaci, data, sizeof(podaci));

    Serial.print("Temperatura: ");
    Serial.print(podaci.temperatura);
    Serial.print(" C");

    Serial.print(" | Vlaznost: ");
    Serial.print(podaci.vlaznost);
    Serial.println(" %");
}

void setup() {
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);

    delay(1000);

    Serial.print("Receiver MAC: ");
    Serial.println(WiFi.macAddress());

    if (esp_now_init() != ESP_OK) {
        Serial.println("ESP-NOW init failed!");
        return;
    }

    esp_now_register_recv_cb(onDataRecv);

    Serial.println("Receiver ready!");
}

void loop() {
}