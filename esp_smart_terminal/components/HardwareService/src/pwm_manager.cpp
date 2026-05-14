#include "pwm_manager.hpp"
#include "esp_log.h"

static const char* TAG = "HW_PWM";

// 静态成员变量初始化
std::unordered_map<int, ledc_channel_t> PwmManager::pin_to_channel_;
ledc_channel_t PwmManager::next_channel_ = LEDC_CHANNEL_0;

void PwmManager::init(gpio_num_t pin, uint32_t freq_hz) {
    // 检查是否已经初始化过该引脚
    if (pin_to_channel_.find(pin) != pin_to_channel_.end()) {
        return; 
    }

    // ESP32-S3 在低速模式下有 8 个通道 (0-7)
    if (next_channel_ > LEDC_CHANNEL_7) {
        ESP_LOGE(TAG, "没有更多的 PWM 通道可用！");
        return;
    }

    ledc_channel_t channel = next_channel_;
    // 通道号递增，分配给下一个引脚
    next_channel_ = static_cast<ledc_channel_t>(next_channel_ + 1);
    pin_to_channel_[pin] = channel;

    // 1. 配置定时器 (全局使用 Timer 0，13位分辨率)
    ledc_timer_config_t timer_conf = {};
    timer_conf.speed_mode       = LEDC_LOW_SPEED_MODE;
    timer_conf.timer_num        = LEDC_TIMER_0;
    timer_conf.duty_resolution  = LEDC_TIMER_13_BIT; // 分辨率 0-8191
    timer_conf.freq_hz          = freq_hz;
    timer_conf.clk_cfg          = LEDC_AUTO_CLK;
    ledc_timer_config(&timer_conf);

    // 2. 配置通道并绑定引脚
    ledc_channel_config_t channel_conf = {};
    channel_conf.gpio_num       = pin;
    channel_conf.speed_mode     = LEDC_LOW_SPEED_MODE;
    channel_conf.channel        = channel;
    channel_conf.intr_type      = LEDC_INTR_DISABLE;
    channel_conf.timer_sel      = LEDC_TIMER_0;
    channel_conf.duty           = 0;
    channel_conf.hpoint         = 0;
    ledc_channel_config(&channel_conf);

    ESP_LOGI(TAG, "引脚 %d 已初始化为 [PWM 模式], 绑定底层通道: %d", pin, channel);
}

void PwmManager::set_duty(gpio_num_t pin, uint8_t duty_percent) {
    // 自动按需初始化
    if (pin_to_channel_.find(pin) == pin_to_channel_.end()) {
        ESP_LOGW(TAG, "引脚 %d 尚未初始化 PWM，正在自动配置...", pin);
        init(pin);
    }

    ledc_channel_t channel = pin_to_channel_[pin];

    // 限制最高 100%，并将 0-100 映射到 13 位的 0-8191
    duty_percent = (duty_percent > 100) ? 100 : duty_percent;
    uint32_t real_duty = (duty_percent * 8191) / 100;

    // 更新底层硬件寄存器
    ledc_set_duty(LEDC_LOW_SPEED_MODE, channel, real_duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, channel);

    ESP_LOGI(TAG, "执行动作 -> 引脚 %d 占空比设置为 %d%% (底层精度值: %lu)", pin, duty_percent, real_duty);
}