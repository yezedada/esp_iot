#pragma once

#include "driver/ledc.h"
#include <unordered_map>

class PwmManager {
public:
    PwmManager() = delete;

    /**
     * @brief 初始化引脚为 PWM 模式
     * @param pin 硬件引脚号
     * @param freq_hz PWM 频率，默认 5000Hz (适合 LED，若驱动舵机一般改为 50Hz)
     */
    static void init(gpio_num_t pin, uint32_t freq_hz = 5000);

    /**
     * @brief 设置 PWM 占空比
     * @param pin 硬件引脚号
     * @param duty_percent 占空比百分比 (0 - 100)
     */
    static void set_duty(gpio_num_t pin, uint8_t duty_percent);

private:
    // 内部维护一个 引脚号 -> LEDC 通道 的映射表
    static std::unordered_map<int, ledc_channel_t> pin_to_channel_;
    static ledc_channel_t next_channel_;
};