#include "mqtt_client.hpp"
#include <esp_log.h>

static const char* TAG = "MQTT_CPP";

MqttClient::MqttClient() : client_(nullptr) {

}

MqttClient::~MqttClient() {
    if (client_) {
        esp_mqtt_client_destroy(client_);
    }
}

void MqttClient::init(const std::string& broker_uri, const uint32_t broker_port, const std::string& user_name, const std::string& password) {
    ESP_LOGI(TAG, ">>> 开始初始化 MQTT,目标地址: %s", broker_uri.c_str());

    // 必须初始化为空，防止随机内存导致配置解析错误
    esp_mqtt_client_config_t mqtt_cfg = {}; 
    
    // 1. Broker 地址配置
    mqtt_cfg.broker.address.uri = broker_uri.c_str();
    mqtt_cfg.broker.address.port = broker_port;
    // 2. 认证配置 
    mqtt_cfg.credentials.username = user_name.c_str();
    mqtt_cfg.credentials.authentication.password = password.c_str();
    // 3. 会话配置：强制指定使用 MQTT 5.0 协议
    mqtt_cfg.session.protocol_ver = MQTT_PROTOCOL_V_5;

    // 初始化客户端并注册事件
    client_ = esp_mqtt_client_init(&mqtt_cfg);

    if (client_ == nullptr) {
        ESP_LOGE(TAG, "XXX 严重错误: MQTT 底层初始化失败！请检查 URI 是否包含了 mqtt:// 前缀！");
        return;
    }

    esp_mqtt_client_register_event(client_, MQTT_EVENT_ANY, mqtt_event_handler, this);
}

void MqttClient::start() {
    if (client_) {
        ESP_LOGI(TAG, ">>> Wi-Fi 连上了！正在向 Broker 发起 TCP 连接...");
        esp_mqtt_client_start(client_);
    } else {
        ESP_LOGE(TAG, "XXX 致命错误：试图执行 start()，但 client_ 为空！");
        ESP_LOGE(TAG, "XXX 你是不是在 app_main() 里面忘了调用 app::mqtt.init() ???");
    }
}

void MqttClient::subscribe(const std::string& topic, int qos) {
    esp_mqtt_client_subscribe(client_, topic.c_str(), qos);
}

void MqttClient::publish(const std::string& topic, const std::string& data, int qos, int retain) {
    esp_mqtt_client_publish(client_, topic.c_str(), data.c_str(), data.length(), qos, retain);
}

void MqttClient::set_on_message_callback(MessageCallback cb) {
    on_message_cb_ = std::move(cb);
}

// 静态回调函数：负责将 C 语言世界的调用桥接到 C++ 实例上
void MqttClient::mqtt_event_handler(void* handler_args, esp_event_base_t base, int32_t event_id, void* event_data) {
    // 将传入的 this 指针还原为实例对象
    MqttClient* instance = static_cast<MqttClient*>(handler_args);
    if (instance) {
        instance->process_event(static_cast<esp_mqtt_event_handle_t>(event_data));
    }
}

// 真正的业务逻辑在这里处理
void MqttClient::process_event(esp_mqtt_event_handle_t event) {
    switch (event->event_id) {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "1. [网络] 成功连上邮局 Broker! 准备发送订阅请求...");
            // 发起订阅，QoS 设为 0
            esp_mqtt_client_subscribe(client_, "mcp/cmd/esp32_s3_terminal", 0);
            break;
            
        case MQTT_EVENT_SUBSCRIBED:
            // 【关键】只有看到这条日志，才说明订阅真正生效了！
            ESP_LOGI(TAG, "2. [网络] 邮局已确认订阅！当前正在监听中...");
            break;
            
        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGE(TAG, "X. [网络] MQTT 连接意外断开！");
            break;
            
        case MQTT_EVENT_ERROR:
            ESP_LOGE(TAG, "X. [网络] MQTT 底层发生严重错误！");
            break;
            
        case MQTT_EVENT_DATA: {
            std::string_view topic(event->topic, event->topic_len);
            std::string_view payload(event->data, event->data_len);
            ESP_LOGI(TAG, "3. [数据] 雷达捕获到消息！Topic: %.*s, payload: %.*s", 
                event->topic_len, event->topic, event->data_len, event->data);
            
            if (on_message_cb_) {
                on_message_cb_(topic, payload);
            }
            break;
        }
        default:
            ESP_LOGW(TAG, "?. [底层状态] 触发了其他事件, Event ID: %d", event->event_id);
            break;
    }
}