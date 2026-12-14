#include <Arduino.h>
#include <WiFi.h>
#include <DHT.h>



#define DHTPIN 26
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

void setup() {
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);
    dht.begin();

    delay(1000);
    Serial.println("DHT senzor pokrenut!");

    Serial.print("MAC adress: ");
    Serial.print(WiFi.macAddress());

}

void loop() {
    float temperatura = dht.readTemperature();
    float vlaznost = dht.readHumidity();

    if (isnan(temperatura) || isnan(vlaznost)) {
        Serial.println("Greska pri ocitavanju senzora!");
        delay(2000);
        return;
    }

    Serial.print("Temperatura: ");
    Serial.print(temperatura);
    Serial.print(" C");

    Serial.print(" | Vlaznost: ");
    Serial.print(vlaznost);
    Serial.println(" %");

    delay(2000);
}