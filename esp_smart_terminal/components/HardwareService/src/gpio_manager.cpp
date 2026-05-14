#include "gpio_manager.hpp"
#include "esp_log.h"

static const char* TAG = "HW_GPIO";

void GpioManager::init_output(gpio_num_t pin) {
    // 1. 重置引脚（防止它之前被用作其他外设接口，如 I2C/SPI）
    gpio_reset_pin(pin);
    // 2. 设置为输出模式
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    ESP_LOGI(TAG, "引脚 %d 已初始化为 [输出模式]", pin);
}

void GpioManager::init_input(gpio_num_t pin, bool pull_up) {
    gpio_reset_pin(pin);
    gpio_set_direction(pin, GPIO_MODE_INPUT);
    
    // 配置内部上下拉电阻
    if (pull_up) {
        gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);
    } else {
        gpio_set_pull_mode(pin, GPIO_PULLDOWN_ONLY);
    }
    ESP_LOGI(TAG, "引脚 %d 已初始化为 [输入模式]", pin);
}

void GpioManager::write(gpio_num_t pin, uint32_t level) {
    gpio_set_level(pin, level);
    ESP_LOGI(TAG, "执行动作 -> 引脚 %d 设置为电平: %lu", pin, level);
}

int GpioManager::read(gpio_num_t pin) {
    int level = gpio_get_level(pin);
    ESP_LOGD(TAG, "读取动作 -> 引脚 %d 当前电平: %d", pin, level);
    return level;
}