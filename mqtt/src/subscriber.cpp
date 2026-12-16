#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "secrets.h"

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
const char* ackTopic = "rus/sensor/ack";


void onDataRecv(char* topic, byte* payload, unsigned int length)
{
    if (length != sizeof(podaci))
    {
        return;
    }

    memcpy(&podaci, payload, sizeof(podaci));
    
    uint32_t ack = podaci.sequence;

bool ackSent = mqttClient.publish(
    ackTopic,
    (uint8_t*)&ack,
    sizeof(ack)
);

if (!ackSent)
{
    Serial.println("ACK publish failed!");
}

    if (!ackSent)
        Serial.println("ACK publish failed!");

    Serial.print("RX,MQTT,");
    Serial.print(podaci.sequence);
    Serial.print(",");
    Serial.println(ackSent ? "ACK_SENT" : "ACK_ERROR");

    Serial.print("Sequence: ");
    Serial.print(podaci.sequence);

    Serial.print(" | Temperatura: ");
    Serial.print(podaci.temperatura);

    Serial.print(" C | Vlaznost: ");
    Serial.print(podaci.vlaznost);
    Serial.println(" %");

  
}


void setup() 
{
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }

     Serial.println("\nWiFi connected!");
    Serial.println(WiFi.localIP());

    mqttClient.setServer(mqtt_server, 1883);
    mqttClient.setCallback(onDataRecv);
}

void loop() 
{
    if (!mqttClient.connected())
        {
            if (!mqttClient.connect("ESP32-Subscriber"))
            {
                Serial.print("MQTT connection failed: ");
                Serial.println(mqttClient.state());
                delay(2000);
                return;
            }

            if (!mqttClient.subscribe(topic))
            {
                Serial.println("Subscription error!");
                mqttClient.disconnect();
                delay(2000);
                return;
            }

            Serial.println("Subscriber ready!");
        }

        mqttClient.loop();
        delay(5);
    }