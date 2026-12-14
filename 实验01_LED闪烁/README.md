# 实验记录 01 · LED 闪烁（PC13）

> 阶段 1 第 1 课 ｜ 2026-11-18 ｜ 板子未到（先跑通编译链）

## 1. 目标
让蓝板板载 LED（**PC13**，低电平点亮）以 1 Hz 闪烁。

## 2. 环境与参数
| 项 | 值 |
|---|---|
| 芯片 | STM32F103C8T6（LQFP48） |
| 固件包 | STM32CubeMX FW_F1 **V1.8.7** |
| 工具 | CubeMX 6.18.1 + CubeIDE 2.2.0（workspace `E:\MCU\workspace_2.2.0`） |
| 工程 | `E:\MCU\projects\F103_LED` |
| 时钟 | **64 MHz**（HSI 8M÷2×16；上 72 需切 HSE 8M×9，板子验证后再改） |
| Debug | SYS → **Serial Wire**（必须，否则 ST-Link 只能烧一次） |
| 引脚 | **PC13 = GPIO_Output**（推挽、低速、无上下拉） |

## 3. 关键代码位置
- `Core/Src/main.c:159` — `HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);`
- 初始化链：`HAL_Init()` → `SystemClock_Config()`（64 MHz）→ `MX_GPIO_Init()` → `while(1)`

## 4. 现象（2026-11-22 10:55 实测 ✅）

**PC13 绿色 LED 以 1Hz 闪烁（亮 0.5s / 灭 0.5s）——阶段 1 第 1 课完成。**

实测参数（CubeIDE Console 原文）：

| 项 | 值 |
|---|---|
| ST-LINK SN | 920080000900463241423836 |
| ST-LINK FW | V2J29S7（**兼容版，拒绝升级**） |
| 目标电压 | **3.29 V**（供电正常） |
| Device ID | 0x410 = STM32F101/F102/F103 Medium-density |
| NVM | **64 KBytes**（C8T6 正确识别） |
| SWD 频率 | 4000 KHz |
| 首次下载 | 4.42 KB → LED 常亮（程序已跑，但 while(1) 为空） |
| 加 Toggle 后 | **4.56 KB**（+140 字节）→ LED 闪烁 |
| 下载耗时 | 0.36 s｜校验 0.03 s |

**代码（while(1) 内，USER CODE BEGIN 3 之后）**：
```c
HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
HAL_Delay(500);
```

**判据链（为什么"常亮"也是好消息）**：常亮 = PC13 被拉低 = 程序真的在芯片里跑 → 下载、时钟、GPIO 三项一次性验证通过；加 Toggle 才变闪。
## 5. 踩的坑
1. **列表里没有 `STM32F103C8Tx`** —— 那是手册里的泛指写法，实际选 **`STM32F103C8T6`**（T6 = -40–85℃；TR 只是编带包装；T7 是 105℃版）
2. **HCLK 输 72 自动算出 64** —— 因为 PLL 源默认是 **HSI**（8M÷2=4M，×16 最多 64M）。要 72 必须把 PLL Source 切到 **HSE** 并把 PLLMul 设 **X9**

## 6. 下一步
- [ ] 板子到货：先只插 ST-Link USB，确认设备管理器出现 `STLink dongle` 无感叹号
- [ ] 再接板子 → CubeIDE 点 Run（绿灯三角）→ 灯应 1 Hz 闪
- [ ] 读代码三处：`MX_GPIO_Init()`、`while(1)`、`SystemClock_Config()`
- [ ] 想练手：在 `while(1)` 里加 `HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13); HAL_Delay(500);`
