#include <Arduino.h>
#include <DHT.h>

#include "EspMQTTClient.h"

#define PINO_DHT D2
#define TIPO_DHT DHT11

DHT dht(PINO_DHT, TIPO_DHT);

EspMQTTClient client(
  "IOT_SOLAR",             // SSID do Access Point
  "camilo123",		   // Senha do Wi-Fi
  "10.42.0.1",             // IP da maquina principal (server)
  "ESP32_Cliente_01",      // Client ID na rede MQTT
  1883                     // Porta do broker
);

unsigned long ultimoEnvio = 0;
const long INTERVALO_TELEMETRIA = 5000; // Envia dados a cada 5 segundos

void onConnectionEstablished() {
  Serial.println("Conectado ao Wi-Fi e ao Mosquitto!");
  client.publish("planta/esp/status", "online", true);

  client.subscribe("planta/esp/led/set", [](const String & payload) {
    if (payload == "ON") {
      digitalWrite(LED_BUILTIN, LOW);
      client.publish("planta/esp/led/state", "ON", true);
    }
    else if (payload == "OFF") {
      digitalWrite(LED_BUILTIN, HIGH);
      client.publish("planta/esp/led/state", "OFF", true);
    }
  });
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);

  dht.begin();

  client.enableDebuggingMessages();
  client.enableLastWillMessage("dispositivo/esp32/status", "offline", true);
}

void loop() {
  client.loop();

  unsigned long agora = millis();
  if (agora - ultimoEnvio >= INTERVALO_TELEMETRIA) {
    ultimoEnvio = agora;

    float umidade = dht.readHumidity();
    float temperatura = dht.readTemperature();

    // Só tenta publicar se estiver realmente conectado
    if (client.isConnected()) {
      client.publish("planta/telemetria/temperatura", String(temperatura, 1));
      client.publish("planta/telemetria/umidade", String(umidade, 1));
    }
  }
}
