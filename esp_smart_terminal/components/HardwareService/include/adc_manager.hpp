#pragma once

#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include <unordered_map>

class AdcManager {
public:
    AdcManager() = delete;

    /**
     * @brief 读取指定引脚的 ADC 电压值 (单位: 毫伏 mV)
     * @param pin 硬件引脚号 (注意：只能是支持 ADC 的引脚，通常为 GPIO 1-10)
     * @return int 电压值(mV)，如果引脚不支持ADC则返回 -1
     */
    static int read_voltage(gpio_num_t pin);

private:
    // 保存 ADC 单元句柄，防止重复初始化
    static adc_oneshot_unit_handle_t adc1_handle_;
    static adc_oneshot_unit_handle_t adc2_handle_;
    
    // 保存通道的校准句柄
    static std::unordered_map<int, adc_cali_handle_t> cali_handles_;
    
    // 内部初始化函数
    static bool init_pin(gpio_num_t pin, adc_unit_t& out_unit, adc_channel_t& out_channel);
};