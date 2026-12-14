/* 实验 06B · 按键 + 外部中断（PA10 版本，免焊 PB12）
 *
 * 为什么有这一版：PB12 那个孔没焊排针，插不了杜邦线；
 * 而 PA10 已经焊了、且是 USART1_RX —— 本实验只需要"打印"，不需要"接收"，
 * 所以把串口配成只发不收（TX only），PA10 就腾出来当按键输入。
 *
 * ⚠️ 接线前必须拔掉 CH340 的 TXD 那根（CH340 TXD → PA10）。
 *    不拔的话 CH340 空闲时把 PA10 拉高、按键按下对地短路，会打架。
 *
 * 接线：PA10 ── 按键一脚；按键对角脚 ── GND（内部上拉，按下 = 低电平）
 * 现象：按一下 PC13 灯翻一次，串口打印 KEY:n；按住不动不跳数。
 */
#include "stm32f1xx_hal.h"
#include <stdio.h>

static volatile uint8_t g_key_hit = 0;

void Key10_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* LED：PC13 推挽输出，低电平点亮 */
    gpio.Pin   = GPIO_PIN_13;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &gpio);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);   /* 先灭 */

    /* 按键：PA10 上拉输入 + 下降沿中断 */
    gpio.Pin  = GPIO_PIN_10;
    gpio.Mode = GPIO_MODE_IT_FALLING;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &gpio);

    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/* 中断里只置标志——中断里调 HAL_Delay/printf 会把系统卡死 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_10) {
        g_key_hit = 1;
    }
}

/* PA10 属于 EXTI10–15 这一组，向量名仍是 EXTI15_10_IRQHandler */
void EXTI15_10_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_10);
}

void Key10_Loop(uint32_t *counter)
{
    if (g_key_hit) {
        g_key_hit = 0;
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
        (*counter)++;
        printf("KEY:%lu\r\n", (unsigned long)(*counter));
    }
    HAL_Delay(10);
}
