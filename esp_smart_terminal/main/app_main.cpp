#include "app_config.hpp"
#include "wifi_sta.hpp"
#include <string_view>
#include "mqtt_client.hpp"
#include <nvs_flash.h>
#include "gpio_manager.hpp"
#include "pwm_manager.hpp"
#include "adc_manager.hpp"
#include <cJSON.h>
#include <esp_log.h>

static const char *TAG = "app_main";

namespace app {
    MqttClient mqtt = MqttClient();
}

extern "C" void app_main(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        // NVS 分区损坏或版本不匹配，尝试擦除并重新初始化
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    auto& wifi = Network::WifiSTA::getInstance();
    wifi.setCallback([](Network::WifiState wifiState, std::string_view ip) {
        // WIFI连接成功
        if (wifiState == Network::WifiState::Connected) {
            app::mqtt.init(app::config::kBrokerURL, app::config::kBrokerPort, app::config::kDeviceId, app::config::kDeviceSecret);
            app::mqtt.start();
        }
    });

    app::mqtt.set_on_message_callback([](std::string_view topic, std::string_view payload) {
        std::string json_str(payload.data(), payload.length());
        // 1. 解析 JSON
        cJSON *root = cJSON_Parse(json_str.c_str());
        if (root == nullptr) {
            ESP_LOGD(TAG,"XXX JSON 解析失败，格式错误！\n");
            return;
        }
        // 2. 提取 "action" 字段
        cJSON *action = cJSON_GetObjectItem(root, "action");
        if (action && cJSON_IsString(action)) {
            std::string act_str = action->valuestring;
            
            // 3. 路由到对应的硬件控制器
            if (act_str == "gpio") {
                cJSON *pin = cJSON_GetObjectItem(root, "pin");
                cJSON *state = cJSON_GetObjectItem(root, "state");
                
                // 确保大模型没有漏发参数
                if (pin && state && cJSON_IsNumber(pin) && cJSON_IsNumber(state)) {
                    gpio_num_t target_pin = static_cast<gpio_num_t>(pin->valueint);
                    uint32_t target_level = static_cast<uint32_t>(state->valueint);
                    
                    // 调用我们封装的 C++ 硬件类
                    GpioManager::init_output(target_pin); // 动态初始化模式
                    GpioManager::write(target_pin, target_level); // 执行控制
                }
            } 
            else if (act_str == "read_gpio") {
                cJSON *pin = cJSON_GetObjectItem(root, "pin");
                cJSON *req_id = cJSON_GetObjectItem(root, "req_id");
                
                if (pin && cJSON_IsNumber(pin) && req_id && cJSON_IsString(req_id)) {
                    gpio_num_t target_pin = static_cast<gpio_num_t>(pin->valueint);
                    
                    // 1. 初始化为输入并读取电平
                    GpioManager::init_input(target_pin, true); // 默认开启上拉
                    int current_state = GpioManager::read(target_pin);
                    
                    // 2. 组装响应 JSON 
                    // 实际开发中建议用 cJSON API 动态生成，这里为了直观用 snprintf 演示
                    char resp_payload[128];
                    snprintf(resp_payload, sizeof(resp_payload), 
                            "{\"action\":\"read_gpio_resp\",\"pin\":%d,\"state\":%d,\"req_id\":\"%s\"}", 
                            target_pin, current_state, req_id->valuestring);
                            
                    // 3. 发布回新的数据主题
                    app::mqtt.publish("mcp/data/esp32_s3_terminal", resp_payload, 0, 0);
                    ESP_LOGI(TAG, "已将引脚 %d 的状态 (%d) 回传给网关！\n", target_pin, current_state);
                }
            }
            else if (act_str == "pwm") {
                // 等我们封装好 PwmManager 后在这里调用
                cJSON *action = cJSON_GetObjectItem(root, "action");
                if (action && cJSON_IsString(action)) {
                    std::string act_str = action->valuestring;
                    
                    if (act_str == "gpio") {
                        // ... (之前写的 GPIO 逻辑) ...
                    } 
                    else if (act_str == "read_gpio") {
                        // ... (之前写的 读取引脚 逻辑) ...
                    }
                    else if (act_str == "pwm") {
                        cJSON *pin = cJSON_GetObjectItem(root, "pin");
                        cJSON *duty = cJSON_GetObjectItem(root, "duty");
                        
                        // 确保大模型下发的参数齐全且类型正确
                        if (pin && duty && cJSON_IsNumber(pin) && cJSON_IsNumber(duty)) {
                            gpio_num_t target_pin = static_cast<gpio_num_t>(pin->valueint);
                            uint8_t target_duty = static_cast<uint8_t>(duty->valueint);
                            
                            // 调用我们封装好的 PWM 驱动类
                            PwmManager::set_duty(target_pin, target_duty);
                        }
                    }
                }
            }
            else if (act_str == "read_adc") {
                cJSON *pin = cJSON_GetObjectItem(root, "pin");
                cJSON *req_id = cJSON_GetObjectItem(root, "req_id");
                
                if (pin && cJSON_IsNumber(pin) && req_id && cJSON_IsString(req_id)) {
                    gpio_num_t target_pin = static_cast<gpio_num_t>(pin->valueint);
                    
                    // 1. 调用 AdcManager 读取真实电压
                    int voltage_mv = AdcManager::read_voltage(target_pin);
                    
                    // 2. 组装回传数据的 JSON (注意 action 变成了 read_adc_resp)
                    char resp_payload[128];
                    snprintf(resp_payload, sizeof(resp_payload), 
                            "{\"action\":\"read_adc_resp\",\"pin\":%d,\"voltage\":%d,\"req_id\":\"%s\"}", 
                            target_pin, voltage_mv, req_id->valuestring);
                            
                    // 3. 发布到数据专用频道 
                    app::mqtt.publish("mcp/data/esp32_s3_terminal", resp_payload, 0, 0);
                }
            }
        }
        // 4. 【极其重要】释放内存！防止单片机内存泄漏崩溃！
        cJSON_Delete(root);
    });

    wifi.connect(app::config::kWifiSsid, app::config::kWifiPassword);

    while(1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}


