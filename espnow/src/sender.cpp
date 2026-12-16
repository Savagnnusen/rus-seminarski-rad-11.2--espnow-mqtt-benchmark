#include <Arduino.h>
#include <WiFi.h>
#include <DHT.h>
#include <esp_now.h>
#include <atomic>
#include <esp_timer.h>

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
    uint32_t sequence ;
    float temperatura;
    float vlaznost;
};

unsigned int sequence = 0;

sensorData podaci;
bool espReady = 0;

std::atomic<uint32_t> lastAck{0};
void onAckRecv(const esp_now_recv_info_t *info,
               const uint8_t *data, int len) {

    if (len != sizeof(uint32_t)) {
        return;
    }

    uint32_t ack;
    memcpy(&ack, data, sizeof(ack));

    lastAck.store(ack);

    Serial.print("ACK received: ");
    Serial.println(ack);
}

int64_t startTime;
int64_t endTime;
int64_t rtt;

unsigned long sendTime = 0;
const unsigned long ACK_TIMEOUT = 500000;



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

    esp_now_register_recv_cb(onAckRecv);
    espReady = 1;
    Serial.println("Sender ready!");
}

bool waitingForAck;
void loop() 
{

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
    podaci.sequence++;
    waitingForAck = 1;

    startTime = esp_timer_get_time();
   // sendTime = milis();
    esp_err_t result = esp_now_send( receiverAddress, (uint8_t*)&podaci, sizeof(podaci));

    if (result == ESP_OK) 
    {
        Serial.println("Data queued for sending!");
    } 
    else 
    {
        Serial.println("Send error!");
        waitingForAck = 0;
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

            Serial.println("ACK confirmed!");

            Serial.print("RTT: ");
            Serial.print(rtt);
            Serial.println(" us");
            waitingForAck = false;
        }

        delay(1);
    }
   
    delay(2000);
}