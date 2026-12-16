#include <Arduino.h>
#include <SoftwareSerial.h>
#include "EspMQTTClient.h"

// RX = D5 (GPIO 14), TX = D6 (GPIO 12)
SoftwareSerial uartArduino(D5, D6);

EspMQTTClient client(
    "IOT_SOLAR",        // SSID do Access Point
    "camilo123",        // Senha do Wi-Fi
    "10.42.0.1",        // IP do servidor (broker)
    "ESP8266_Solar_01", // Client ID na rede MQTT
    1883
);

String bufferSerial = "";

void onConnectionEstablished() {
    Serial.println("Conectado ao Wi-Fi e ao Mosquitto!");
    client.publish("planta/esp/status", "online", true);
}

void processarLinhaArduino(const String &linha) {
    if (!client.isConnected()) return;

    // telemetria periódica: T:ev,eh,ldr_top,ldr_bot,ldr_side
    if (linha.startsWith("T:")) {
        int ev, eh, top, bot, side;
        if (sscanf(linha.c_str() + 2, "%d,%d,%d,%d,%d", &ev, &eh, &top, &bot, &side) == 5) {
            client.publish("planta/telemetria/erro_vertical", String(ev));
            client.publish("planta/telemetria/erro_horizontal", String(eh));
            client.publish("planta/telemetria/ldr_top", String(top));
            client.publish("planta/telemetria/ldr_bottom", String(bot));
            client.publish("planta/telemetria/ldr_side", String(side));
        }
    }
    // parametros PID (sob demanda via encoder): P:kp,ki,kd
    else if (linha.startsWith("P:")) {
        float kp, ki, kd;
        if (sscanf(linha.c_str() + 2, "%f,%f,%f", &kp, &ki, &kd) == 3) {
            // retain = true garante que o último PID fique salvo no broker
            client.publish("planta/telemetria/kp", String(kp, 2), true);
            client.publish("planta/telemetria/ki", String(ki, 2), true);
            client.publish("planta/telemetria/kd", String(kd, 2), true);
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println("\n[ESP8266] Setup iniciado em 115200 bps!");

    uartArduino.begin(9600);
    bufferSerial.reserve(64);

    client.enableDebuggingMessages();
    client.enableLastWillMessage("planta/esp/status", "offline", true);
}

void loop() {
    client.loop();

    while (uartArduino.available()) {
        char c = (char)uartArduino.read();
        if (c == '\n') {
            bufferSerial.trim();
            if (bufferSerial.length() > 0) {
                Serial.println("[UART RX] " + bufferSerial);
                processarLinhaArduino(bufferSerial);
            }
            bufferSerial = "";
        } else {
            bufferSerial += c;
        }
    }
}
