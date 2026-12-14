/* 实验 05 · ADC 读电位器（ADC1_IN1 = PA1），串口打印 0–4095
 * 接线：电位器三只脚 = 3V3 / PA1（中间抽头） / GND
 * 现象：串口每秒打印一行，数值 0–4095，旋转旋钮跟着变，两个方向都能到两端。
 */
#include "stm32f1xx_hal.h"
#include <stdio.h>

static ADC_HandleTypeDef hadc1_pot;

void Pot_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    ADC_ChannelConfTypeDef ch = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();

    gpio.Pin  = GPIO_PIN_1;
    gpio.Mode = GPIO_MODE_ANALOG;         /* 模拟输入：不上下拉、不数字缓冲 */
    HAL_GPIO_Init(GPIOA, &gpio);

    hadc1_pot.Instance                   = ADC1;
    hadc1_pot.Init.ScanConvMode          = ADC_SCAN_DISABLE;
    hadc1_pot.Init.ContinuousConvMode    = DISABLE;
    hadc1_pot.Init.DiscontinuousConvMode = DISABLE;
    hadc1_pot.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    hadc1_pot.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1_pot.Init.NbrOfConversion       = 1;
    HAL_ADC_Init(&hadc1_pot);

    /* F1 的 ADC 时钟上限 14 MHz：72 MHz / 6 = 12 MHz，必须自己配 */
    {
        RCC_PeriphCLKInitTypeDef pclk = {0};
        pclk.PeriphClockSelection = RCC_PERIPHCLK_ADC;
        pclk.AdcClockSelection    = RCC_ADCPCLK2_DIV6;
        HAL_RCCEx_PeriphCLKConfig(&pclk);
    }

    HAL_ADCEx_Calibration_Start(&hadc1_pot);   /* 不校准，零点会漂 */

    ch.Channel      = ADC_CHANNEL_1;
    ch.Rank         = ADC_REGULAR_RANK_1;
    ch.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
    HAL_ADC_ConfigChannel(&hadc1_pot, &ch);
}

/* 返回 0–4095；读失败返回 0xFFFF 便于区分"读到 0"和"没读到" */
uint32_t Pot_ReadOnce(void)
{
    uint32_t v;

    if (HAL_ADC_Start(&hadc1_pot) != HAL_OK)         return 0xFFFFu;
    if (HAL_ADC_PollForConversion(&hadc1_pot, 10) != HAL_OK) {
        HAL_ADC_Stop(&hadc1_pot);
        return 0xFFFFu;
    }
    v = HAL_ADC_GetValue(&hadc1_pot);
    HAL_ADC_Stop(&hadc1_pot);
    return v;
}

/* 主循环里每秒调一次；printf 走实验 03 的 USART1 重定向 */
void Pot_Loop(void)
{
    uint32_t v = Pot_ReadOnce();
    if (v == 0xFFFFu) {
        printf("POT:ERR\r\n");
    } else {
        printf("POT:%lu\r\n", (unsigned long)v);
    }
    HAL_Delay(1000);
}
