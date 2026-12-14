/* 实验 04 · PWM 呼吸灯（TIM2_CH1 = PA0）
 * 用途：贴进 CubeMX 工程的 USER CODE 块，或直接用这份自己初始化。
 * 接线：PA0 → 1K 电阻 → LED 正极 → LED 负极 → GND
 * 现象：LED 由暗到亮再回到暗，周期约 2 秒，看不到跳变。
 * 参数：72 MHz / (PSC+1=72) = 1 MHz 计数；ARR=999 → 1 kHz PWM
 */
#include "stm32f1xx_hal.h"
#include <stdio.h>

static TIM_HandleTypeDef htim2_breath;

void Breath_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    TIM_OC_InitTypeDef oc = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM2_CLK_ENABLE();          /* 少这一行 = PWM 无输出，踩过 */

    gpio.Pin   = GPIO_PIN_0;
    gpio.Mode  = GPIO_MODE_AF_PP;         /* 复用推挽：由定时器驱动 */
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &gpio);

    htim2_breath.Instance               = TIM2;
    htim2_breath.Init.Prescaler         = 71;   /* 72 MHz / 72 = 1 MHz */
    htim2_breath.Init.Period            = 999;  /* 1 MHz / 1000 = 1 kHz */
    htim2_breath.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim2_breath.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim2_breath.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    HAL_TIM_PWM_Init(&htim2_breath);

    oc.OCMode     = TIM_OCMODE_PWM1;
    oc.Pulse      = 0;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    HAL_TIM_PWM_ConfigChannel(&htim2_breath, &oc, TIM_CHANNEL_1);

    HAL_TIM_PWM_Start(&htim2_breath, TIM_CHANNEL_1);
}

/* 主循环里每 20 ms 调一次：亮度阶梯 0→1000→0，步长 10 约 2 秒一轮 */
void Breath_Loop(void)
{
    static uint16_t duty = 0;
    static uint8_t  up   = 1;

    __HAL_TIM_SET_COMPARE(&htim2_breath, TIM_CHANNEL_1, duty);

    if (up) {
        duty = (uint16_t)(duty + 10);
        if (duty >= 1000) { duty = 1000; up = 0; }
    } else {
        duty = (uint16_t)(duty - 10);
        if (duty <= 10)   { duty = 0;    up = 1; }
    }
    HAL_Delay(20);
}

/* 验收用：报 PSC / ARR / CCR 实值，证明"配置真的写进寄存器" */
void Breath_Report(char *buf, int len)
{
    snprintf(buf, (size_t)len, "PWM:PSC=%lu ARR=%lu CCR=%lu\r\n",
             (unsigned long)(htim2_breath.Instance->PSC),
             (unsigned long)__HAL_TIM_GET_AUTORELOAD(&htim2_breath),
             (unsigned long)__HAL_TIM_GET_COMPARE(&htim2_breath, TIM_CHANNEL_1));
}
