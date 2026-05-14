import os
import json
import uuid
import threading
import paho.mqtt.client as mqtt
from mcp.server.fastmcp import FastMCP

# ==========================================
# 1. 配置加载 (绝对路径动态绑定)
# ==========================================
# 获取当前 script.py 文件所在的真实绝对路径目录
current_dir = os.path.dirname(os.path.abspath(__file__))
# 拼接出 config.json 的绝对路径
config_path = os.path.join(current_dir, 'config.json')

try:
    with open(config_path, 'r', encoding='utf-8') as f:
        config = json.load(f)
except FileNotFoundError:
    raise RuntimeError(f"🚨 致命错误：无法找到配置文件！系统正在寻找: {config_path}")

MQTT_BROKER = config.get("mqtt_broker", "127.0.0.1")
MQTT_PORT = config.get("mqtt_port", 1883)
MQTT_USERNAME = config.get("mqtt_username", "")
MQTT_PASSWORD = config.get("mqtt_password", "")
CMD_TOPIC = config.get("command_topic", "mcp/cmd/esp32_s3_terminal")
DATA_TOPIC = config.get("data_topic", "mcp/data/esp32_s3_terminal")

# ==========================================
# 2. 全局状态 (用于处理大模型的双向感知与阻塞等待)
# ==========================================
response_events = {}
response_data = {}

# ==========================================
# 3. MQTT 5.0 客户端初始化与回调
# ==========================================
# 明确指定 protocol=mqtt.MQTTv5 以享受新特性
mqtt_client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, protocol=mqtt.MQTTv5)

if MQTT_USERNAME and MQTT_PASSWORD:
    mqtt_client.username_pw_set(MQTT_USERNAME, MQTT_PASSWORD)

def on_connect(client, userdata, flags, reason_code, properties):
    if reason_code == 0:
        # 连接成功后，立刻订阅数据上报频道，等待 ESP32 的回传数据
        client.subscribe(DATA_TOPIC)
    else:
        print(f"MQTT 5 连接失败，状态码: {reason_code}")

def on_message(client, userdata, msg):
    """
    拦截 ESP32 回传的数据，并唤醒正在挂起等待的大模型工具流
    """
    try:
        payload = json.loads(msg.payload.decode('utf-8'))
        action = payload.get("action")
        req_id = payload.get("req_id")

        # 匹配响应动作 (read_gpio_resp 或 read_adc_resp)
        if action in ["read_gpio_resp", "read_adc_resp"] and req_id in response_events:
            response_data[req_id] = payload
            response_events[req_id].set()  # 唤醒对应 req_id 的阻塞线程
    except json.JSONDecodeError:
        pass

mqtt_client.on_connect = on_connect
mqtt_client.on_message = on_message

# 启动 MQTT 后台线程
mqtt_client.connect(MQTT_BROKER, MQTT_PORT, 60)
mqtt_client.loop_start()

# ==========================================
# 4. MCP Server 实例化与工具定义
# ==========================================
mcp = FastMCP("ESP32_Edge_Gateway")

@mcp.tool()
def set_pwm(pin: int, duty: int) -> str:
    """
    调整 ESP32 设备的 PWM 占空比。可用于调节灯光亮度、控制电机速度或舵机。
    - pin: 硬件引脚号
    - duty: 占空比 0-100 (0为全关，100为全开)
    """
    duty = max(0, min(100, duty))
    payload = {"action": "pwm", "pin": pin, "duty": duty}
    mqtt_client.publish(CMD_TOPIC, json.dumps(payload))
    return f"执行成功：已向硬件网关发送 PWM 指令 (引脚 {pin}, 占空比 {duty}%)"

@mcp.tool()
def set_gpio(pin: int, state: bool) -> str:
    """
    控制 ESP32 设备的数字引脚高低电平。可用于控制继电器、LED开关等。
    - pin: 硬件引脚号
    - state: true为高电平(开)，false为低电平(关)
    """
    payload = {"action": "gpio", "pin": pin, "state": 1 if state else 0}
    mqtt_client.publish(CMD_TOPIC, json.dumps(payload))
    return f"执行成功：已{'打开' if state else '关闭'}引脚 {pin} 的设备"

@mcp.tool()
def read_gpio(pin: int) -> str:
    """
    读取 ESP32 特定引脚的数字电平状态。用于感知外部开关或传感器状态。
    - pin: 硬件引脚号
    """
    req_id = f"req_{uuid.uuid4().hex[:8]}"
    event = threading.Event()
    response_events[req_id] = event

    # 发布包含 req_id 的查询指令
    payload = {"action": "read_gpio", "pin": pin, "req_id": req_id}
    mqtt_client.publish(CMD_TOPIC, json.dumps(payload))

    # 挂起大模型工具流，最多等待 5 秒
    if event.wait(timeout=5.0):
        data = response_data.get(req_id, {})
        state = data.get("state")
        status_str = "高电平 (开)" if state == 1 else "低电平 (关)"
        
        # 清理内存
        del response_events[req_id]
        del response_data[req_id]
        return f"查询成功：硬件反馈引脚 {pin} 当前状态为 {status_str}"
    else:
        if req_id in response_events: del response_events[req_id]
        return f"查询超时：未收到单片机引脚 {pin} 的状态回传数据"

@mcp.tool()
def read_adc(pin: int) -> str:
    """
    读取 ESP32 模拟引脚 (ADC) 的真实电压值 (毫伏)。用于读取光敏、热敏等模拟传感器。
    - pin: 硬件引脚号
    """
    req_id = f"req_{uuid.uuid4().hex[:8]}"
    event = threading.Event()
    response_events[req_id] = event

    payload = {"action": "read_adc", "pin": pin, "req_id": req_id}
    mqtt_client.publish(CMD_TOPIC, json.dumps(payload))

    if event.wait(timeout=5.0):
        data = response_data.get(req_id, {})
        voltage = data.get("voltage", 0)
        
        del response_events[req_id]
        del response_data[req_id]
        return f"查询成功：硬件反馈引脚 {pin} 当前 ADC 测量电压为 {voltage} mV"
    else:
        if req_id in response_events: del response_events[req_id]
        return f"查询超时：未收到单片机引脚 {pin} 的 ADC 回传数据"

# ==========================================
# 5. 启动服务 (基于 stdio)
# ==========================================
if __name__ == "__main__":
    mcp.run()