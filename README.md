# esp_iot

[English](README_EN.md)

> LLM 驱动的 ESP32-S3 智能终端项目

esp_iot 是一个由大语言模型（LLM）驱动的嵌入式物联网项目。大语言模型通过 MCP（模型上下文协议）调用 Python Skill，Skill 再通过 MQTT 5.0 与 ESP32-S3 通信，从而实现对硬件外设的远程控制。同时支持通过钉钉机器人推送执行状态和告警通知。

---
github链接 ：https://github.com/yezedada/esp_iot

# 示例

![](https://raw.githubusercontent.com/yezedada/Image/master/20260514155938789.png)

![](https://raw.githubusercontent.com/yezedada/Image/master/20260514155716450.png)



## 核心特性

- **自然语言控制** — 用自然语言下达硬件控制指令，LLM 将其转换为精确的 MQTT 指令。
- **双向通信** — 下行指令与上行传感器数据使用独立主题，通过 `req_id` 实现请求-响应关联。
- **硬件抽象** — 统一的 GPIO、PWM、ADC 接口，无需操作底层寄存器。
- **钉钉集成** — 通过 Webhook 加签认证向钉钉群推送执行状态与告警通知。

---

## 系统架构

```mermaid
flowchart LR
    subgraph Cloud["云端 / 局域网"]
        LLM["大语言模型 / Claude"]
        MCP["MCP 客户端"]
        Skill1["esp-iot-skill"]
        Skill2["dingding-robot-skill"]
        DD["钉钉 API"]
        Broker["MQTT 代理<br/>(Mosquitto)"]
    end

    subgraph Device["ESP32-S3 设备"]
        FW["ESP-IDF 固件"]
        GPIO["GPIO 管理器"]
        PWM["PWM 管理器"]
        ADC["ADC 管理器"]
    end

    LLM -->|MCP 协议| MCP
    MCP -->|调用| Skill1
    MCP -->|调用| Skill2
    Skill1 <-->|MQTT 5.0<br/>mcp/cmd/esp32_s3_terminal<br/>mcp/data/esp32_s3_terminal| Broker
    Skill2 -->|Webhook + HMAC-SHA256| DD
    Broker <-->|Wi-Fi STA| FW
    FW --> GPIO
    FW --> PWM
    FW --> ADC
```

**数据流说明：**

1. 用户向大语言模型发送自然语言指令。
2. MCP 客户端调用 `esp-iot-skill` 或 `dingding-robot-skill`。
3. `esp-iot-skill` 将 JSON 指令发布到 `mcp/cmd/esp32_s3_terminal`。
4. ESP32-S3 固件接收、路由并执行指令。
5. 执行结果或传感器数据发布回 `mcp/data/esp32_s3_terminal`。
6. `esp-iot-skill` 通过 `req_id` 关联响应并返回给 LLM。
7. `dingding-robot-skill` 可在任意阶段向钉钉群推送告警。

---

## 快速开始

### 前置依赖

- [ESP-IDF v5.x](https://docs.espressif.com/projects/esp-idf/) — 乐鑫 IoT 开发框架
- [Python 3.10+](https://www.python.org/) — 运行 MCP Skill
- [Mosquitto](https://mosquitto.org/) — MQTT 5.0 代理
- [Git](https://git-scm.com/)

### 克隆仓库

```bash
git clone https://github.com/YOUR_ORG/esp_iot.git
cd esp_iot
```

---

## Mosquitto 安装与配置

### Ubuntu / Debian

```bash
sudo apt update
sudo apt install mosquitto mosquitto-clients
```

### macOS

```bash
brew install mosquitto
```

### 配置

编辑 `/etc/mosquitto/mosquitto.conf`（macOS 上为 `/opt/homebrew/etc/mosquitto/mosquitto.conf`）：

```text
listener 1883
allow_anonymous true
```

> **注意：** 生产环境中应将 `allow_anonymous true` 替换为密码或 TLS 认证。

### 启动与验证

```bash
# 启动服务
sudo systemctl restart mosquitto   # Linux
brew services restart mosquitto    # macOS

# 使用 CLI 工具验证
mosquitto_sub -t "test" &
mosquitto_pub -t "test" -m "hello"
```

---

## ESP32 固件

### 1. 配置

编辑 `esp_smart_terminal/main/app_config.hpp`：

```cpp
constexpr char kWifiSsid[]     = "YOUR_WIFI_SSID";
constexpr char kWifiPassword[] = "YOUR_WIFI_PASSWORD";
constexpr char kBrokerURL[]    = "mqtt://YOUR_MQTT_BROKER_IP";
constexpr uint32_t kBrokerPort = 1883;
```

### 2. 编译

```bash
cd esp_smart_terminal
idf.py set-target esp32s3
idf.py build
```

### 3. 烧录

```bash
idf.py -p /dev/ttyUSB0 flash monitor
```

> 详细的 ESP-IDF 环境搭建请参考[官方文档](https://docs.espressif.com/projects/esp-idf/)。

---

## MCP Skill 配置

### esp-iot-skill

文件：`skills/esp-iot-skill/scripts/config.json`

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

文件：`skills/dingding-robot-skill/scripts/config.json`

```json
{
  "access_token": "YOUR_DINGTALK_ACCESS_TOKEN",
  "secret": "YOUR_DINGTALK_SECRET"
}
```

---

## 钉钉机器人设置

1. **创建自定义机器人**
   - 在钉钉群聊中，点击群设置 -> 智能群助手 -> 添加机器人 -> 自定义。

2. **启用加签认证**
   - 安全设置选择"加签"，记录下 `secret`。

3. **复制 Webhook 地址中的 Token**
   - Webhook 地址形如 `https://oapi.dingtalk.com/robot/send?access_token=xxxxx`，复制 `access_token` 部分。

4. **填写配置**
   - 将 `access_token` 和 `secret` 填入 `skills/dingding-robot-skill/scripts/config.json`。

### 限流说明

每个机器人每分钟最多发送 **20 条**消息，超限后会限流 10 分钟。高频告警场景建议合并为 Markdown 摘要发送。

---

## MCP 协议数据格式

### 下行指令

发布到主题：`mcp/cmd/esp32_s3_terminal`

#### GPIO 控制

```json
{
  "action": "gpio",
  "pin": 2,
  "state": 1
}
```

#### 读取 GPIO 状态

```json
{
  "action": "read_gpio",
  "pin": 4,
  "req_id": "req_xxxx"
}
```

#### PWM 控制

```json
{
  "action": "pwm",
  "pin": 5,
  "duty": 60
}
```

> `duty` 必须在 0 到 100 之间。

#### 读取 ADC 电压

```json
{
  "action": "read_adc",
  "pin": 3,
  "req_id": "req_xxxx"
}
```

### 上行数据

发布到主题：`mcp/data/esp32_s3_terminal`

#### GPIO 响应

```json
{
  "action": "read_gpio_resp",
  "pin": 4,
  "state": 1,
  "req_id": "req_xxxx"
}
```

#### ADC 响应

```json
{
  "action": "read_adc_resp",
  "pin": 3,
  "voltage": 2100,
  "req_id": "req_xxxx"
}
```

### 请求-响应机制

Python Skill 生成 `req_id` 并发布指令后阻塞等待（`Event.wait(timeout=5.0)`），ESP32 处理完成后将 `req_id` 原样带回，确保指令与结果一一对应。

---

## 项目结构

```text
esp_iot/
├── esp_smart_terminal/          # ESP32-S3 固件（ESP-IDF C++）
│   ├── main/
│   │   ├── app_main.cpp           # 主入口：WiFi -> MQTT 订阅 -> 指令路由
│   │   └── app_config.hpp         # WiFi / MQTT / 设备配置
│   ├── components/
│   │   ├── HardwareService/       # 硬件抽象层
│   │   │   ├── include/
│   │   │   │   ├── gpio_manager.hpp
│   │   │   │   ├── pwm_manager.hpp
│   │   │   │   └── adc_manager.hpp
│   │   │   └── src/
│   │   └── NetworkService/        # 网络服务层
│   │       ├── include/
│   │       │   ├── mqtt_client.hpp
│   │       │   └── wifi_sta.hpp
│   │       └── src/
│   ├── CMakeLists.txt
│   └── partitions.csv
├── skills/
│   ├── esp-iot-skill/             # MCP 服务：硬件控制
│   │   ├── SKILL.md
│   │   └── scripts/
│   │       ├── script.py          # FastMCP 服务，4 个工具
│   │       └── config.json
│   └── dingding-robot-skill/      # MCP 服务：钉钉推送
│       ├── SKILL.md
│       └── scripts/
│           ├── script.py          # FastMCP 服务，1 个工具
│           └── config.json
└── README.md
```

---

## 相关链接

- [Mosquitto](https://mosquitto.org/)
- [ESP-IDF 文档](https://docs.espressif.com/projects/esp-idf/)
- [FastMCP](https://github.com/jlowin/fastmcp)
- [钉钉自定义机器人](https://open.dingtalk.com/document/robots/custom-robot-access)

---

## 许可证

MIT 许可证 — 版权所有 (c) 2025 esp_iot 贡献者。

详见 [LICENSE](LICENSE)。

---

*本 README 由 esp_iot 项目团队维护。如有问题或贡献，请提交 GitHub Issue 或 Pull Request。*
