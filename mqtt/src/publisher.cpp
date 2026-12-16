#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

const char* ssid = "Sava-centrala";
const char* password = "Volimmlatit";

void setup() {
    Serial.begin(115200);

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid,password);

    Serial.print("Connecing to WiFi");


    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.print("\n Wifi connected!");
    Serial.println(WiFi.localIP());

}

void loop() {

}