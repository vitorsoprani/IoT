import os
from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field
import paho.mqtt.publish as publish

app = FastAPI()

# Libera requisições feitas pelo navegador dentro do Grafana (porta 3000)
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)

BROKER_HOST = os.getenv("MQTT_BROKER", "mosquitto")
BROKER_PORT = int(os.getenv("MQTT_PORT", 1883))

class ComandoPID(BaseModel):
    kp: float | None = Field(default=None, ge=0.0, le=9.95)
    ki: float | None = Field(default=None, ge=0.0, le=9.99)
    kd: float | None = Field(default=None, ge=0.0, le=9.95)

@app.post("/comando")
def enviar_comando(cmd: ComandoPID):
    enviados = {}

    # Publica cada ganho preenchido em "planta/esp/kp/set", "planta/esp/ki/set" e "planta/esp/kd/set"
    for campo, valor in cmd.model_dump(exclude_none=True).items():
        valor_formatado = f"{float(valor):.2f}"
        topico = f"planta/esp/{campo}/set"

        publish.single(
            topic=topico,
            payload=valor_formatado,
            hostname=BROKER_HOST,
            port=BROKER_PORT,
            retain=False,
        )
        enviados[topico] = valor_formatado

    return {"status": "enviado", "publicado": enviados}
