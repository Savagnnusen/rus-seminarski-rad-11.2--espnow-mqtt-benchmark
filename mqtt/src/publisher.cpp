#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include"secrets.h"
#include <esp_timer.h>
#include <esp_sleep.h>

#define DHTPIN 26
#define DHTTYPE DHT22

DHT dht(DHTPIN,DHTTYPE);

const char* mqtt_server = "192.168.18.68";
const char* topic = "rus/sensor/data";

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

int64_t startTime;
int64_t endTime;
int64_t rtt;

struct SensorData {
    uint32_t sequence;
    float temperatura;
    float vlaznost;
};

SensorData podaci;

const char* ackTopic = "rus/sensor/ack";


bool waitingForAck = false;
bool ackReceived = false;

const unsigned long ACK_TIMEOUT = 500000;


RTC_DATA_ATTR uint32_t sequenceCounter = 0; //locates data in RTC memory
RTC_DATA_ATTR uint32_t ackCounter = 0;


void onAckRecv(char* topic, byte* payload, unsigned int length)
{
    if (strcmp(topic, ackTopic) != 0 ||
        length != sizeof(uint32_t))
    {
        return;
    }

    uint32_t ack;
    memcpy(&ack, payload, sizeof(ack));

    if (waitingForAck && ack == podaci.sequence &&
        esp_timer_get_time() - startTime < ACK_TIMEOUT)
    {
        endTime = esp_timer_get_time();
        rtt = endTime - startTime;

        waitingForAck = false;
        ackReceived = true;
        ackCounter++;

        Serial.print("ACK confirmed: ");
        Serial.println(ack);
        

        Serial.print("RTT: ");
        Serial.print(rtt);
        Serial.println(" us");

        Serial.print("Wake-up delivery time: ");
        Serial.print(endTime);
        Serial.println(" us");
    }
}

void goToSleep()
{
    mqttClient.disconnect();

    Serial.println("Entering deep sleep...");
    Serial.flush();

    esp_sleep_enable_timer_wakeup(10000000ULL);
    esp_deep_sleep_start();
}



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
    mqttClient.setCallback(onAckRecv);
}

void printCSV(bool result, int32_t rssi)
{
    Serial.print("CSV,MQTT,");
    Serial.print(podaci.sequence);
    Serial.print(",");

    Serial.print(!result ? "PUBLISH_ERROR" : ackReceived ? "ACK" : "TIMEOUT");

    Serial.print(",");

    if (ackReceived)
        Serial.print(rtt);

    Serial.print(",");

    if (ackReceived)
        Serial.print(endTime);

    Serial.print(",");
    Serial.println(rssi);
}

int32_t rssi;
void loop()
{
    if (!mqttClient.connected())
    {
        if (!mqttClient.connect("ESP32-Publisher"))
        {
            Serial.print("MQTT connection failed: ");
            Serial.println(mqttClient.state());
            delay(2000);
            return;
        }

        Serial.println("MQTT connected!");

        if (!mqttClient.subscribe(ackTopic))
        {
            Serial.println("Subscription failed!");
            mqttClient.disconnect();
            delay(2000);
            return;
        }
    }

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

    podaci.sequence = ++sequenceCounter;

    waitingForAck = true; 
    ackReceived = false;

    startTime = esp_timer_get_time();

    bool result = mqttClient.publish(topic, (uint8_t*)&podaci, sizeof(podaci) );

    if (result)
    {
        

        Serial.print("Data published: ");
        Serial.println(podaci.sequence);
    }
    else
    {
        Serial.println("Publish error!");
        waitingForAck = false;
    }

    // Cekanje ACK-a
    while (waitingForAck)
    {
        mqttClient.loop();

        if (waitingForAck && esp_timer_get_time() - startTime >= ACK_TIMEOUT)
        {
            Serial.println("ACK timeout!");
            waitingForAck = false;
        }
    

        delay(1);
    }

    float ackLoss = 100.0f *
    (sequenceCounter - ackCounter) / sequenceCounter;

    Serial.print("Sent: ");
    Serial.println(sequenceCounter);

    Serial.print("Confirmed: ");
    Serial.println(ackCounter);

    Serial.print("ACK loss: ");
    Serial.print(ackLoss);
    Serial.println(" %");

    rssi = WiFi.RSSI();

    Serial.print("RSSI: ");
    Serial.print(rssi);
    Serial.println(" dBm");

    printCSV(result, rssi);
    goToSleep();
}