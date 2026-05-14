#include "adc_manager.hpp"
#include "esp_log.h"

static const char* TAG = "HW_ADC";

// 静态成员初始化
adc_oneshot_unit_handle_t AdcManager::adc1_handle_ = nullptr;
adc_oneshot_unit_handle_t AdcManager::adc2_handle_ = nullptr;
std::unordered_map<int, adc_cali_handle_t> AdcManager::cali_handles_;

bool AdcManager::init_pin(gpio_num_t pin, adc_unit_t& out_unit, adc_channel_t& out_channel) {
    // 1. 将 GPIO 映射到对应的 ADC 单元和通道
    esp_err_t err = adc_oneshot_io_to_channel(pin, &out_unit, &out_channel);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "引脚 %d 不支持 ADC 功能！", pin);
        return false;
    }

    // 2. 按需初始化 ADC 单元 (ADC1 或 ADC2)
    adc_oneshot_unit_handle_t* handle_ptr = (out_unit == ADC_UNIT_1) ? &adc1_handle_ : &adc2_handle_;
    
    if (*handle_ptr == nullptr) {
        adc_oneshot_unit_init_cfg_t init_config = {
            .unit_id = out_unit,
            .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
            .ulp_mode = ADC_ULP_MODE_DISABLE,
        };
        adc_oneshot_new_unit(&init_config, handle_ptr);
        ESP_LOGI(TAG, "ADC 单元 %d 已初始化", out_unit);
    }

    // 3. 配置通道参数 (12位分辨率，衰减11dB以支持 0~3.3V 测量)
    adc_oneshot_chan_cfg_t config = {
        .atten = ADC_ATTEN_DB_12, // IDF 5.x 推荐的 11dB 衰减宏名称
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    adc_oneshot_config_channel(*handle_ptr, out_channel, &config);

    // 4. 配置电压校准 (ESP32-S3 推荐使用 Curve Fitting 校准方案)
    if (cali_handles_.find(pin) == cali_handles_.end()) {
        adc_cali_curve_fitting_config_t cali_config = {
            .unit_id = out_unit,
            .chan = out_channel,
            .atten = ADC_ATTEN_DB_12,
            .bitwidth = ADC_BITWIDTH_DEFAULT,
        };
        adc_cali_handle_t cali_handle = nullptr;
        if (adc_cali_create_scheme_curve_fitting(&cali_config, &cali_handle) == ESP_OK) {
            cali_handles_[pin] = cali_handle;
            ESP_LOGI(TAG, "引脚 %d ADC 校准配置成功", pin);
        } else {
            ESP_LOGW(TAG, "引脚 %d ADC 校准失败，将返回原始数据", pin);
            cali_handles_[pin] = nullptr;
        }
    }
    return true;
}

int AdcManager::read_voltage(gpio_num_t pin) {
    adc_unit_t unit;
    adc_channel_t channel;
    
    // 自动按需初始化
    if (!init_pin(pin, unit, channel)) {
        return -1;
    }

    adc_oneshot_unit_handle_t handle = (unit == ADC_UNIT_1) ? adc1_handle_ : adc2_handle_;
    
    // 读取原始值
    int raw_val = 0;
    adc_oneshot_read(handle, channel, &raw_val);

    // 转换为真实电压 (毫伏)
    int voltage_mv = raw_val; 
    adc_cali_handle_t cali_handle = cali_handles_[pin];
    if (cali_handle != nullptr) {
        adc_cali_raw_to_voltage(cali_handle, raw_val, &voltage_mv);
    }

    ESP_LOGI(TAG, "读取动作 -> 引脚 %d, 原始值: %d, 转换电压: %d mV", pin, raw_val, voltage_mv);
    return voltage_mv;
}