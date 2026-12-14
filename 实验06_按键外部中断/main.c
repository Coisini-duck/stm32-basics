/* 实验 06 · 按键 + 外部中断（PB12 → EXTI12 → 翻转 PC13）
 * 为什么补这个：原计划 W13 就是"按键 + 外部中断"，实际那周做成了时钟验证，这一格空着。
 * 接线：12×12 按键一端 PB12，另一端 GND；内部上拉，按下 = 低电平。
 * 现象：按一下灯翻一次；不按不动（不是"按住一直闪"）。
 */
#include "stm32f1xx_hal.h"
#include <stdio.h>

static volatile uint8_t g_key_hit = 0;

void Key_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* LED：PC13 推挽输出，低电平点亮 */
    gpio.Pin   = GPIO_PIN_13;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &gpio);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);   /* 先灭 */

    /* 按键：PB12 上拉输入 + 下降沿中断 */
    gpio.Pin  = GPIO_PIN_12;
    gpio.Mode = GPIO_MODE_IT_FALLING;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &gpio);

    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/* 中断里只置标志，不做打印/延时——中断里调 HAL_Delay 会卡死整个系统 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_12) {
        g_key_hit = 1;
    }
}

/* PB12 属于 EXTI10–15 这一组，向量名就是 EXTI15_10_IRQHandler */
void EXTI15_10_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_12);
}

/* 主循环里调：有按键就翻转一次灯，并打印计数值 */
void Key_Loop(uint32_t *counter)
{
    if (g_key_hit) {
        g_key_hit = 0;
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
        (*counter)++;
        printf("KEY:%lu\r\n", (unsigned long)(*counter));
    }
    HAL_Delay(10);
}
