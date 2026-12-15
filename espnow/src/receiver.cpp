#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>

struct SensorData {
    uint32_t sequence = 0;
    float temperatura;
    float vlaznost;
};

SensorData podaci;


//uint32_t sequence = 0;


uint8_t senderAddress[] = 
{
    0x94, 0xE6, 0x86, 0xA8, 0x60, 0x0C
};

void onDataRecv(const esp_now_recv_info_t *info,
                const uint8_t *data, int len) {

    if (len != sizeof(podaci)) 
    {
        return;
    }

    memcpy(&podaci, data, sizeof(podaci));

    Serial.print("Temperatura: ");
    Serial.print(podaci.temperatura);
    Serial.print(" C");

    Serial.print(" | Vlaznost: ");
    Serial.print(podaci.vlaznost);
    Serial.println(" %");


    //esp_now_send();

    uint32_t ack = podaci.sequence;
    esp_now_send(
    senderAddress,
    (uint8_t*)&ack,
    sizeof(ack)
);
}



void setup() 
{
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);

    delay(1000);


    Serial.print("Receiver MAC: ");
    Serial.println(WiFi.macAddress());

        if (esp_now_init() != ESP_OK) 
        {
            Serial.println("ESP-NOW init failed!");
            return;
        }

    esp_now_peer_info_t peerInfo = {};

    memcpy(peerInfo.peer_addr, senderAddress, 6);
    peerInfo.channel = 0;
    peerInfo.ifidx = WIFI_IF_STA;
    peerInfo.encrypt = 0;

    if (esp_now_add_peer(&peerInfo) != ESP_OK) 
    {
        Serial.println("Failed to add sender!");
        return; 
    }



    esp_now_register_recv_cb(onDataRecv);

    Serial.println("Receiver ready!");
}

void loop() {

}