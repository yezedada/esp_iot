#pragma once

#include "driver/gpio.h"

class GpioManager {
public:
    // 删除构造函数，纯静态工具类
    GpioManager() = delete;

    /**
     * @brief 初始化引脚为输出模式
     */
    static void init_output(gpio_num_t pin);

    /**
     * @brief 初始化引脚为输入模式 (常用于按键、传感器读取)
     * @param pull_up true开启上拉电阻，false开启下拉电阻
     */
    static void init_input(gpio_num_t pin, bool pull_up = true);

    /**
     * @brief 设置输出引脚的高低电平
     */
    static void write(gpio_num_t pin, uint32_t level);

    /**
     * @brief 读取输入引脚的电平状态
     */
    static int read(gpio_num_t pin);
};