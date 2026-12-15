#include <Arduino.h>
#include <WiFi.h>
#include <DHT.h>
#include <esp_now.h>


#define DHTPIN 26
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

//uint8_t receiverAddress[] = {
  //  0x94, 0xE6, 0x86, 0xA8, 0x60, 0x0C
//};

uint8_t receiverAddress[] = {
    0x94, 0xE6, 0x86, 0xA8, 0x60, 0x30
};
struct sensorData {
    float temperatura;
    float vlaznost;
};


sensorData podaci;
bool espReady = 0;

void setup() {
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);
    dht.begin();

    delay(1000);
    
    //Serial.println("DHT senzor pokrenut!");

    Serial.print("MAC adress: ");
    Serial.print(WiFi.macAddress());

    if (esp_now_init() != ESP_OK) 
    {
        Serial.println("ESP-NOW init failed!");
        return;
    }

    esp_now_peer_info_t peerInfo = {};

    memcpy(peerInfo.peer_addr,receiverAddress,6);
    peerInfo.channel = 0;
    peerInfo.ifidx = WIFI_IF_STA;
    peerInfo.encrypt = 0;



    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        Serial.println("Failed to add peer!");
        return;
    }

    espReady = 1;
    Serial.println("Sender ready!");
}

void loop() {

    if (!espReady) 
    {
        delay(2000);
        return;
    }

    podaci.temperatura = dht.readTemperature();
    podaci.vlaznost = dht.readHumidity();

    if (isnan(podaci.temperatura) || isnan(podaci.vlaznost)) {
        Serial.println("Sensor error!");
        delay(2000);
        return;
    }

    esp_err_t result = esp_now_send(
        receiverAddress,
        (uint8_t*)&podaci,
        sizeof(podaci)
    );

    if (result == ESP_OK) 
    {
        Serial.println("Data queued for sending!");
    } 
    else 
    {
        Serial.println("Send error!");
    }

    delay(2000);
}