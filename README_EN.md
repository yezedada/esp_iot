# esp_iot

[中文](README.md)

> LLM-Driven ESP32-S3 Smart Terminal Project

esp_iot is an LLM-driven embedded IoT project. Large language models (such as Claude) invoke Python Skills via the Model Context Protocol (MCP), which then communicate with the ESP32-S3 over MQTT 5.0 to achieve remote control of hardware peripherals. It also supports pushing execution status and alert notifications through DingTalk robots.

---

## Features

- **Natural Language Control** — Issue hardware control commands in plain language. The LLM translates them into precise MQTT instructions.
- **Bidirectional Communication** — Downstream commands and upstream sensor data share independent Topics with request-response correlation via `req_id`.
- **Hardware Abstraction** — Unified APIs for GPIO, PWM, and ADC. No need to touch low-level registers.
- **DingTalk Integration** — Push execution status and alert notifications to DingTalk groups via Webhook with signature authentication.

---

# Examples

![](https://raw.githubusercontent.com/yezedada/Image/master/20260514155938789.png)

![](https://raw.githubusercontent.com/yezedada/Image/master/20260514155716450.png)



## System Architecture

```mermaid
flowchart LR
    subgraph Cloud["Cloud / Local Network"]
        LLM["LLM / Claude"]
        MCP["MCP Client"]
        Skill1["esp-iot-skill"]
        Skill2["dingding-robot-skill"]
        DD["DingTalk API"]
        Broker["MQTT Broker<br/>(Mosquitto)"]
    end

    subgraph Device["ESP32-S3 Device"]
        FW["ESP-IDF Firmware"]
        GPIO["GPIO Manager"]
        PWM["PWM Manager"]
        ADC["ADC Manager"]
    end

    LLM -->|MCP Protocol| MCP
    MCP -->|invoke| Skill1
    MCP -->|invoke| Skill2
    Skill1 <-->|MQTT 5.0<br/>mcp/cmd/esp32_s3_terminal<br/>mcp/data/esp32_s3_terminal| Broker
    Skill2 -->|Webhook + HMAC-SHA256| DD
    Broker <-->|Wi-Fi STA| FW
    FW --> GPIO
    FW --> PWM
    FW --> ADC
```

**Data Flow Description:**

1. The user sends a natural language command to the LLM.
2. The MCP Client invokes `esp-iot-skill` or `dingding-robot-skill`.
3. `esp-iot-skill` publishes JSON commands to `mcp/cmd/esp32_s3_terminal`.
4. The ESP32-S3 firmware receives, routes, and executes the command.
5. Execution results or sensor data are published back to `mcp/data/esp32_s3_terminal`.
6. `esp-iot-skill` correlates the response via `req_id` and returns it to the LLM.
7. `dingding-robot-skill` can push alerts to DingTalk groups at any stage.

---

## Quick Start

### Prerequisites

- [ESP-IDF v5.x](https://docs.espressif.com/projects/esp-idf/) — Espressif IoT Development Framework
- [Python 3.10+](https://www.python.org/) — For running MCP Skills
- [Mosquitto](https://mosquitto.org/) — MQTT 5.0 Broker
- [Git](https://git-scm.com/)

### Clone

```bash
git clone https://github.com/YOUR_ORG/esp_iot.git
cd esp_iot
```

---

## Mosquitto Installation & Configuration

### Ubuntu / Debian

```bash
sudo apt update
sudo apt install mosquitto mosquitto-clients
```

### macOS

```bash
brew install mosquitto
```

### Configuration

Edit `/etc/mosquitto/mosquitto.conf` (or `/opt/homebrew/etc/mosquitto/mosquitto.conf` on macOS):

```text
listener 1883
allow_anonymous true
```

> **Note:** In production, replace `allow_anonymous true` with proper password or TLS authentication.

### Start & Verify

```bash
# Start service
sudo systemctl restart mosquitto   # Linux
brew services restart mosquitto    # macOS

# Verify with CLI tools
mosquitto_sub -t "test" &
mosquitto_pub -t "test" -m "hello"
```

---

## ESP32 Firmware

### 1. Configure

Edit `esp_smart_terminal/main/app_config.hpp`:

```cpp
constexpr char kWifiSsid[]     = "YOUR_WIFI_SSID";
constexpr char kWifiPassword[] = "YOUR_WIFI_PASSWORD";
constexpr char kBrokerURL[]    = "mqtt://YOUR_MQTT_BROKER_IP";
constexpr uint32_t kBrokerPort = 1883;
```

### 2. Build

```bash
cd esp_smart_terminal
idf.py set-target esp32s3
idf.py build
```

### 3. Flash

```bash
idf.py -p /dev/ttyUSB0 flash monitor
```

> For detailed ESP-IDF setup, refer to the [official documentation](https://docs.espressif.com/projects/esp-idf/).

---

## MCP Skill Configuration

### esp-iot-skill

File: `skills/esp-iot-skill/scripts/config.json`

```json
{
  "mqtt_broker": "YOUR_MQTT_BROKER_IP",
  "mqtt_port": 1883,
  "mqtt_username": "YOUR_MQTT_USERNAME",
  "mqtt_password": "YOUR_MQTT_PASSWORD",
  "command_topic": "mcp/cmd/esp32_s3_terminal",
  "data_topic": "mcp/data/esp32_s3_terminal"
}
```

### dingding-robot-skill

File: `skills/dingding-robot-skill/scripts/config.json`

```json
{
  "access_token": "YOUR_DINGTALK_ACCESS_TOKEN",
  "secret": "YOUR_DINGTALK_SECRET"
}
```

---

## DingTalk Robot Setup

1. **Create a Custom Robot**
   - Open a DingTalk group, go to Group Settings -> Smart Assistant -> Add Robot -> Custom.

2. **Enable Signature Authentication**
   - Select "Add Signature" in security settings. Save the `secret`.

3. **Copy Webhook Access Token**
   - The webhook URL looks like: `https://oapi.dingtalk.com/robot/send?access_token=xxxxx`. Copy the token part.

4. **Fill in config.json**
   - Paste the `access_token` and `secret` into `skills/dingding-robot-skill/scripts/config.json`.

### Rate Limiting

Each robot can send at most **20 messages per minute**. Exceeding this limit triggers a 10-minute throttle. For high-frequency alerts, batch them into a single markdown summary.

---

## MCP Protocol Data Format

### Downstream Commands

Published to Topic: `mcp/cmd/esp32_s3_terminal`

#### GPIO Control

```json
{
  "action": "gpio",
  "pin": 2,
  "state": 1
}
```

#### Read GPIO

```json
{
  "action": "read_gpio",
  "pin": 4,
  "req_id": "req_xxxx"
}
```

#### PWM Control

```json
{
  "action": "pwm",
  "pin": 5,
  "duty": 60
}
```

> `duty` must be between 0 and 100.

#### Read ADC

```json
{
  "action": "read_adc",
  "pin": 3,
  "req_id": "req_xxxx"
}
```

### Upstream Data

Published to Topic: `mcp/data/esp32_s3_terminal`

#### GPIO Response

```json
{
  "action": "read_gpio_resp",
  "pin": 4,
  "state": 1,
  "req_id": "req_xxxx"
}
```

#### ADC Response

```json
{
  "action": "read_adc_resp",
  "pin": 3,
  "voltage": 2100,
  "req_id": "req_xxxx"
}
```

### Request-Response Mechanism

The Python Skill generates a `req_id`, publishes the command, and blocks waiting (`Event.wait(timeout=5.0)`). The ESP32 processes the command and returns the same `req_id` in the response. This ensures reliable command-result pairing.

---

## Project Structure

```text
esp_iot/
├── esp_smart_terminal/          # ESP32-S3 firmware (ESP-IDF C++)
│   ├── main/
│   │   ├── app_main.cpp           # Main entry: WiFi -> MQTT subscribe -> command router
│   │   └── app_config.hpp         # WiFi / MQTT / device config
│   ├── components/
│   │   ├── HardwareService/       # Hardware abstraction layer
│   │   │   ├── include/
│   │   │   │   ├── gpio_manager.hpp
│   │   │   │   ├── pwm_manager.hpp
│   │   │   │   └── adc_manager.hpp
│   │   │   └── src/
│   │   └── NetworkService/        # Network services
│   │       ├── include/
│   │       │   ├── mqtt_client.hpp
│   │       │   └── wifi_sta.hpp
│   │       └── src/
│   ├── CMakeLists.txt
│   └── partitions.csv
├── skills/
│   ├── esp-iot-skill/             # MCP Server: hardware control
│   │   ├── SKILL.md
│   │   └── scripts/
│   │       ├── script.py          # FastMCP Server, 4 tools
│   │       └── config.json
│   └── dingding-robot-skill/      # MCP Server: DingTalk push
│       ├── SKILL.md
│       └── scripts/
│           ├── script.py          # FastMCP Server, 1 tool
│           └── config.json
└── README.md
```

---

## References

- [Mosquitto](https://mosquitto.org/)
- [ESP-IDF Documentation](https://docs.espressif.com/projects/esp-idf/)
- [FastMCP](https://github.com/jlowin/fastmcp)
- [DingTalk Custom Robot](https://open.dingtalk.com/document/robots/custom-robot-access)

---

## License

MIT License — Copyright (c) 2025 esp_iot contributors.

See [LICENSE](LICENSE) for details.

---

*This README is maintained by the esp_iot project team. For issues or contributions, please open a GitHub issue or pull request.*
