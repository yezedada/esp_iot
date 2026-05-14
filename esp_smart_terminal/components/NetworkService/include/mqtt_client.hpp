#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <functional>
#include <mqtt_client.h>

class MqttClient {
public:
    // 定义一个现代化的回调类型，用于抛出接收到的 Topic 和 Payload
    using MessageCallback = std::function<void(std::string_view topic, std::string_view payload)>;

    // 构造函数：传入 Broker 地址进行初始化
    explicit MqttClient();
    
    // 析构函数：自动释放资源
    ~MqttClient();

    // 初始化客户端
    void init(const std::string& broker_uri, const uint32_t broker_port = 1883, const std::string& user_name="", const std::string& password="");

    // 启动客户端
    void start();
    
    // 订阅主题
    void subscribe(const std::string& topic, int qos = 0);
    
    // 发布消息
    void publish(const std::string& topic, const std::string& data, int qos = 0, int retain = 0);

    // 设置收到消息时的自定义回调函数
    void set_on_message_callback(MessageCallback cb);

private:
    esp_mqtt_client_handle_t client_;
    MessageCallback on_message_cb_;

    // 静态函数作为 C API 的回调入口
    static void mqtt_event_handler(void* handler_args, esp_event_base_t base, int32_t event_id, void* event_data);
    
    // 具体的实例处理函数
    void process_event(esp_mqtt_event_handle_t event);
};