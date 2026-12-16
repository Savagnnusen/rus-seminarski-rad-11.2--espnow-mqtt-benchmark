#include <Arduino.h>
#include <WiFi.h>
#include <DHT.h>
#include <esp_now.h>
#include <atomic>
#include <esp_timer.h>
#include <esp_sleep.h>

#define DHTPIN 26
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

uint8_t receiverAddress[] = {
    0x94, 0xE6, 0x86, 0xA8, 0x60, 0x30
};

struct sensorData {
    uint32_t sequence;
    float temperatura;
    float vlaznost;
};

sensorData podaci;
bool ackReceived = false;

bool espReady = false;
bool waitingForAck = false;


std::atomic<uint32_t> lastAck{0};
std::atomic<int32_t> rssi{0};

RTC_DATA_ATTR uint32_t sequenceCounter = 0;
RTC_DATA_ATTR uint32_t ackCounter = 0;

int64_t startTime;
int64_t endTime;
int64_t rtt;

const unsigned long ACK_TIMEOUT = 500000;


void onAckRecv(const esp_now_recv_info_t *info,
               const uint8_t *data, int len)
{
    if (len != sizeof(uint32_t))
    {
        return;
    }

    uint32_t ack;
    memcpy(&ack, data, sizeof(ack));

    rssi.store(info->rx_ctrl->rssi);
    lastAck.store(ack);
}

void goToSleep()
{
    Serial.println("Entering deep sleep...");
    Serial.flush();

    esp_sleep_enable_timer_wakeup(10000000ULL);
    esp_deep_sleep_start();
}

void setup()
{
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);
    dht.begin();

    delay(1000);

    Serial.print("MAC address: ");
    Serial.println(WiFi.macAddress());

    if (esp_now_init() != ESP_OK)
    {
        Serial.println("ESP-NOW init failed!");
        return;
    }

    esp_now_peer_info_t peerInfo = {};

    memcpy(peerInfo.peer_addr, receiverAddress, 6);
    peerInfo.channel = 0;
    peerInfo.ifidx = WIFI_IF_STA;
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK)
    {
        Serial.println("Failed to add peer!");
        return;
    }

    esp_now_register_recv_cb(onAckRecv);

    espReady = true;

    Serial.println("Sender ready!");
}

void printCSV(esp_err_t result)
{
    Serial.print("CSV,ESP-NOW,");
    Serial.print(podaci.sequence);
    Serial.print(",");

    Serial.print(result != ESP_OK ? "SEND_ERROR" :
                 ackReceived ? "ACK" : "TIMEOUT");

    Serial.print(",");

    if (ackReceived)
        Serial.print(rtt);

    Serial.print(",");

    if (ackReceived)
        Serial.print(endTime);

    Serial.print(",");

    if (ackReceived)
        Serial.print(rssi.load());

    Serial.println();
}

void loop()
{
    if (!espReady)
    {
        delay(2000);
        return;
    }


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

    esp_err_t result = esp_now_send(
        receiverAddress,
        (uint8_t*)&podaci,
        sizeof(podaci)
    );

    if (result == ESP_OK)
    {
        Serial.print("Data queued for sending: ");
        Serial.println(podaci.sequence);
    }
    else
    {
        Serial.println("Send error!");
        waitingForAck = false;
    }

    while (waitingForAck)
    {
        if (esp_timer_get_time() - startTime >= ACK_TIMEOUT)
        {
            Serial.println("ACK timeout!");
            waitingForAck = false;
        }
        else if (lastAck.load() == podaci.sequence)
        {
            endTime = esp_timer_get_time();
            rtt = endTime - startTime;
            ackReceived = 1;

            ackCounter++;

            Serial.print("ACK confirmed: ");
            Serial.println(podaci.sequence);

            Serial.print("RTT: ");
            Serial.print(rtt);
            Serial.println(" us");

            Serial.print("Wake-up delivery time: ");
            Serial.print(endTime);
            Serial.println(" us");

            Serial.print("RSSI: ");
            Serial.print(rssi.load());
            Serial.println(" dBm");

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

    printCSV(result);
    goToSleep();
}