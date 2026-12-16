#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include"secrets.h"

#define DHTPIN 26
#define DHTTYPE DHT22

DHT dht(DHTPIN,DHTTYPE);

const char* mqtt_server = "192.168.18.68";
const char* topic = "rus/sensor/data";

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

struct SensorData {
    uint32_t sequence;
    float temperatura;
    float vlaznost;
};

SensorData podaci;

void setup() 
{
    Serial.begin(115200);

    dht.begin();

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid,password);

    Serial.print("Connecing to WiFi");


    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.print("\n Wifi connected!");
    Serial.println(WiFi.localIP());

    mqttClient.setServer(mqtt_server,1883);

}

void loop() {

    if(!mqttClient.connected())
    {
        if(!mqttClient.connect("ESP32-Publisher"))
        {
            Serial.print("MQTT connection failed: ");
            Serial.println(mqttClient.state());
            delay(2000);
            return;
        }
    }
      Serial.println("MQTT connected!");

          mqttClient.loop();

    podaci.temperatura = dht.readTemperature();
    podaci.vlaznost = dht.readHumidity();

    if (isnan(podaci.temperatura) ||
        isnan(podaci.vlaznost))
    {
        Serial.println("Sensor error!");
        delay(2000);
        return;
    }

    podaci.sequence++;

    bool result = mqttClient.publish(
        topic,
        (uint8_t*)&podaci,
        sizeof(podaci)
    );

    if (result)
    {
        Serial.print("Data published: ");
        Serial.println(podaci.sequence);
    }
    else
    {
        Serial.println("Publish error!");
    }

    delay(2000);
}