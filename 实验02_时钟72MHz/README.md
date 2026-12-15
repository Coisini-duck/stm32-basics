# 实验记录 02 · 时钟切到 72MHz（HSE ×9）验证

> 承接 `实验记录_01_LED闪烁.md`
> 2026-12-05 ｜ 配置验证 ✅ ｜ **运行时实测 ✅（录像逐帧：周期 3.213 s → 72.3 MHz）**

---

## 1. 要验的事

实验 01 跑的是 **64 MHz**（HSI 8M ÷2 ×16 = 64，这是 HSI 的天花板）。
要上 **72 MHz** 必须换 PLL 源：**HSE 8M × 9 = 72**。

**要确认的就是一件事：板子真的在 72 MHz 上跑，而不是"代码写对了但晶振没起振"。**

---

## 2. 配置证据（静态，已核）

### `.ioc`（`E:\MCU\projects\F103_LED\F103_LED.ioc`）

| 项 | 值 |
|---|---|
| PD0/PD1 | HSE-External-Oscillator |
| PLL 源 | `RCC_PLLSOURCE_HSE` |
| PLLMUL | `RCC_PLL_MUL9` |
| SYSCLK 源 | `RCC_SYSCLKSOURCE_PLLCLK` |
| **HCLKFreq_Value** | **72 000 000** |
| APB1 | `/2` = 36 MHz（F103 的 APB1 上限就是 36） |
| APB2 | `/1` = 72 MHz |
| ADC | 36 MHz（上限 14MHz 超了？见下方注意） |

### 生成代码（`Core/Src/main.c` → `SystemClock_Config()`）

```c
RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
RCC_OscInitStruct.PLL.PLLMUL     = RCC_PLL_MUL9;

RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
```

### 配套常量

```c
// Core/Inc/stm32f1xx_hal_conf.h:87
#define HSE_VALUE  8000000U
```

**三处自洽**：HSE_VALUE 8M × PLLMUL 9 = 72M，AHB /1 → HCLK 72M，
Flash 等待 2 个周期（48 < SYSCLK ≤ 72 时必需，写错会跑飞）。

---

## 2.5 接线

与实验 01 相同（SWD 四线：3V3 / SWDIO / SWCLK / GND）。**HSE 8 MHz 晶振板载在蓝板上，PD0/PD1 已在板内连好，不用外接任何线**。

## 3. 运行时判据（不用示波器）

`HAL_Delay()` 走 SysTick，SysTick 由 HCLK 分频。**时钟错了，延时就按比例错。**

当前闪灯代码（`while(1)` 内）：

```c
for (int i = 0; i < 3; i++) {
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    HAL_Delay(200);
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    HAL_Delay(200);
}
HAL_Delay(2000);
```

**一个循环 = 3 × 400 + 2000 = 3200 ms（3.2 秒）**

| 实测一个循环 | 结论 |
|---|---|
| **≈ 3.2 s** | ✅ HCLK 真是 72 MHz |
| ≈ 28.8 s | ❌ 实际 8 MHz（HSE 没起振，退回了 HSI） |
| ≈ 3.6 s | ⚠️ HCLK ≈ 64 MHz（还在 HSI×16） |

**操作**：手机秒表 → 按下的一刻正好是一个循环的起点 → 数 **3 个完整循环** → 应该 **9.6 秒**。

### 旁证：Error_Handler 没被触发

```c
if (HAL_RCC_ClockConfig(...) != HAL_OK) { Error_Handler(); }
```

HSE 起振失败会直接卡进 `Error_Handler()` 死循环（灯不再闪）。
**灯还在闪** = 这一步返回 HAL_OK = 晶振已被认可。

---

## 4. 一个要注意的点（不影响点灯，影响以后）

`.ioc` 里 `ADCFreqValue = 36000000`（36 MHz），但 F103 的 **ADC 时钟上限是 14 MHz**。
现在没用 ADC 所以无感；**以后做温控采样时必须把 ADC 预分频改成 /6 或 /8**，否则采样值会飘。
这条先记着，别等采温度不准了才回头查。

---

## 5. 结论

| 层面 | 状态 |
|---|---|
| `.ioc` 配置 | ✅ 72 MHz |
| 生成代码 | ✅ 与 .ioc 一致 |
| HSE_VALUE | ✅ 8 000 000 |
| Flash 等待周期 | ✅ LATENCY_2 |
| **板上实测（2026-12-05 16:50 录像）** | ✅ **72 MHz 确认** |

### 实测数据（手机录像逐帧分析）

视频：1920×1080 @30fps，609 帧，20.30 秒。

| 量 | 实测 | 代码预期 | 偏差 |
|---|---|---|---|
| 单次翻转间隔 | **6 帧 = 0.200 s** | `HAL_Delay(200)` = 0.200 | 0% |
| 一个完整周期 | **96.4 帧 = 3.213 s** | 3×(200+200)+2000 = 3.200 | **+0.42%** |
| 反推 HCLK | **72.3 MHz** | 72.0 | 0.4%（视频计时误差内） |

6 个完整周期起点间隔：97 / 96 / 96 / 97 / 96 帧 → 3.233 / 3.200 / 3.200 / 3.233 / 3.200 秒。

**判读：若为 64 MHz，周期会是 3.6 秒；若为 8 MHz，周期会是 28.8 秒。实测 3.21 秒 → 确认 72 MHz。**

> 方法本身可复用：不用示波器，录 20 秒视频、逐帧算亮度、量周期。误差来自手机 VFR 与帧率标称值，0.4% 以内。

---

## 6. 下一步

- [x] **板上实测**：录像逐帧分析 → 周期 3.213 s → **72 MHz 确认**（2026-12-05）
- [ ] 串口通了之后，在 `main()` 加一行彻底闭环：
      `printf("HCLK=%lu\r\n", (unsigned long)SystemCoreClock);` → 应输出 **72000000**
- [ ] 进入阶段 1 下一个实验（GPIO 输入 / 按键 / 串口）
