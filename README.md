# Sistema de Monitoramento de Temperatura com MQTT

Projeto de Internet das Coisas usando ESP32, sensor DHT22, modulo rele e ThingsBoard Cloud via MQTT.

## Funcionamento

O ESP32 conecta-se ao Wi-Fi, le temperatura e umidade pelo DHT22 e publica a telemetria no ThingsBoard usando MQTT. Quando a temperatura ultrapassa o limite configurado, o rele e acionado para ligar um ventilador ou outro dispositivo de refrigeracao. O rele tambem pode receber comandos remotos pela plataforma.

## Hardware

| Componente | Funcao |
| --- | --- |
| ESP32 | Microcontrolador com Wi-Fi |
| DHT22 | Sensor de temperatura e umidade |
| Modulo rele 5 V | Atuador para carga externa |
| ThingsBoard Cloud | Broker MQTT e dashboard |

## Ligacoes

| Modulo | Pino | ESP32 |
| --- | --- | --- |
| DHT22 | VCC | 3V3 |
| DHT22 | GND | GND |
| DHT22 | DATA | GPIO 4 |
| Rele | VCC | 5V/VIN |
| Rele | GND | GND |
| Rele | IN | GPIO 5 |

O diagrama de montagem esta em `assets/Diagrama de montagem do rele.png`.

## MQTT

Servidor:

```text
mqtt.thingsboard.cloud
```

Porta:

```text
1883
```

Topico de telemetria:

```text
v1/devices/me/telemetry
```

No ThingsBoard, o token do dispositivo deve ser usado como usuario MQTT.

## Como usar

1. Instale as bibliotecas `PubSubClient` e `DHT sensor library` na IDE Arduino.
2. Abra `firmware/esp32_temperature_mqtt/esp32_temperature_mqtt.ino`.
3. Configure `WIFI_SSID`, `WIFI_PASSWORD` e `THINGSBOARD_TOKEN`.
4. Envie o codigo para o ESP32.
5. Abra o monitor serial em 115200 bps.
6. Confira os dados chegando no dashboard do ThingsBoard.

## Simulador MQTT

Caso queira testar no ThingsBoard Cloud sem o ESP32, use o simulador em Node.js:

```powershell
cd simulator
npm install
npm start
```

O token do dispositivo deve ficar em `simulator/.env`, que nao deve ser enviado ao GitHub. O simulador publica `temperature`, `humidity`, `relay` e `source` no topico MQTT `v1/devices/me/telemetry`. Ele tambem escuta comandos RPC em `v1/devices/me/rpc/request/+` para alterar o estado simulado do rele.

## Dashboard ThingsBoard

O dashboard exportado do ThingsBoard Cloud esta em:

```text
thingsboard/sensor_de_temperatura_dashboard.json
```

Para usar, acesse `Painéis de controle` no ThingsBoard Cloud, escolha a opcao de importar dashboard e selecione esse arquivo JSON. Se o dashboard for importado em outra conta ou outro dispositivo, ajuste o alias do dispositivo dentro do painel.

## Publicacao no Vercel

Este projeto possui uma pagina estatica em `index.html`, pronta para publicar no Vercel.

Passos:

1. Suba o projeto para um repositorio no GitHub.
2. Acesse `https://vercel.com/`.
3. Clique em `Add New...` e depois em `Project`.
4. Importe o repositorio do GitHub.
5. Mantenha o framework como `Other`.
6. Deixe o diretorio raiz como a pasta principal do projeto.
7. Clique em `Deploy`.

O dashboard interativo continua no ThingsBoard Cloud. A pagina no Vercel serve como apresentacao publica do projeto, com imagens, resultados, montagem e explicacao do MQTT.
