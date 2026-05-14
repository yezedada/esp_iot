#pragma once
//#include <cstdint>

// 应用配置命名空间，集中管理所有硬件与网络参数
#include <cstdint>
namespace app::config {

// ==================== Wi-Fi 网络配置 ====================
// 烧录前请根据实际环境更新
constexpr char kWifiSsid[] = "Panckoo_Guest";      // Wi-Fi 热点名称
constexpr char kWifiPassword[] = "1357924680";        // Wi-Fi 密码

// ==================== MQTT 配置 ====================
constexpr char kBrokerURL[] = "mqtt://172.27.99.173"; // MQTT 服务器
constexpr uint32_t kBrokerPort = 1883;      // MQTT 服务器

// ==================== 设备配置 ====================
constexpr char kDeviceName[] = "esp32";                 // 设备名称
constexpr char kDeviceId[] = "esp_user";                // 设备 ID
constexpr char kDeviceSecret[] = "esp";                 // 设备密钥
constexpr char kDeviceTopic[] = "esp32/001";          // 设备主题
constexpr char kDeviceGroup[] = "esp32";              // 设备分组
constexpr char kDeviceModel[] = "esp32";              // 设备型号
constexpr char kDeviceManufacturer[] = "Panckoo";     // 设备厂商
constexpr char kDeviceVersion[] = "1.0";              // 设备版本
constexpr char kDeviceDescription[] = "ESP32 MQTT Client"; // 设备描述


}