# 实验记录 03 · 串口打印（USART1 + CH340）

> 承接 `实验记录_02_时钟72MHz验证_20261205.md`
> 2026-12-05 ｜ 目标：打通串口，以后所有实验都能打印数字
> **状态：✅ 已上板（PA9/PA10 已焊排针并焊好；主 README 进度表：03 上板实测 ✅）**

---

## 进度快照（恢复时先看这里）

| 步骤 | 状态 |
|---|---|
| CH340 识别 | ✅ COM7 |
| CubeMX 配 USART1 | ✅ 115200 8N1，PA9/PA10 |
| 代码：printf 重定向 + 打印 | ✅ main.c 已改 |
| 编译 | ✅ ELF 741348 B，text 10264 / data 104 / bss 1976 |
| 烧录 | ✅ 已下载并校验通过，MCU 已复位 |
| **接线** | ✅ PA9→CH340 RXD、PA10←CH340 TXD、GND 共地（已焊排针） |
| 串口验证 | ✅ 每秒一行 `HCLK=72000000 MHz=72` |

> **恢复方式：焊 A9、A10 两针（GND 复用已焊那根）→ 接线 → 我直接读 COM7，不用重新编译也不用重新烧录。**

---

## 为什么先做这个

前面验时钟靠"录像数帧"，能用但笨。
**串口一通，`SystemCoreClock`、ADC 采样值、PID 输出全都能直接打印**——一次投入，后面每个实验都省事。

---

## 0. 硬件确认

| 器材 | 状态 |
|---|---|
| CH340 USB-TTL 模块 | ✅ 已购（¥12.43，静电袋装） |
| 杜邦线 | ✅ 120 根 |
| ST-Link V2 | ✅ 在用 |

**当前系统只认出 4 个蓝牙串口（COM3–COM6），CH340 尚未插入或驱动未装。**

---

## 1. 插 CH340，确认端口

1. 把 CH340 模块插进电脑 USB
2. 设备管理器 → **端口(COM 和 LPT)**
3. 应出现 `USB-SERIAL CH340 (COMx)`

| 现象 | 处理 |
|---|---|
| 出现 COM 口 | ✅ 记下编号 |
| 出现带黄色感叹号的"USB2.0-Serial" | 装驱动：WCH 官网 `CH341SER.EXE` |
| 什么都没有 | 换 USB 口 / 换线（有些线只供电不传数据） |

> 模块上的电平跳线（如果有）**选 3.3V**。F103 是 3.3V 逻辑，5V 会打坏引脚。

---

## 2. CubeMX 配 USART1

打开 `E:\MCU\projects\F103_LED\F103_LED.ioc`：

| 位置 | 设置 |
|---|---|
| Connectivity → **USART1** | Mode: **Asynchronous** |
| 引脚 | PA9 = USART1_TX，PA10 = USART1_RX（自动分配） |
| Baud Rate | **115200** |
| Word Length | 8 Bits |
| Parity | None |
| Stop Bits | 1 |
| NVIC | 不用开（只发送不接收中断） |

然后 **Project Manager → GENERATE CODE**。

**注意**：PA9/PA10 之前没被占用（`.ioc` 里只用了 PA13/PA14 做 SWD），不会冲突。

---

## 3. 接线

| STM32 蓝板 | CH340 模块 |
|---|---|
| **PA9**（TX） | **RXD** |
| **PA10**（RX） | **TXD** |
| **GND** | **GND** |
| 3.3V | **不要接**（板子已由 ST-Link 供电） |

**TX 接 RX、RX 接 TX —— 交叉接，不是同名对接。** 这是最常错的点。

---

## 4. 加 printf 重定向

CubeMX 生成后，打开 `Core/Src/main.c`，在 `/* USER CODE BEGIN 0 */` 里加：

```c
#include <stdio.h>

#ifdef __GNUC__
int __io_putchar(int ch)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 0xFFFF);
    return ch;
}
#endif
```

> `__io_putchar` 是 STM32CubeIDE（GCC）的 printf 底层钩子。
> 放在 `USER CODE BEGIN 0` 里，CubeMX 重新生成代码时不会被冲掉。

---

## 5. 主循环打印

在 `while(1)` 的 `/* USER CODE BEGIN 3 */` 里：

```c
printf("HCLK=%lu MHz=%lu\r\n",
       (unsigned long)SystemCoreClock,
       (unsigned long)(SystemCoreClock / 1000000));
HAL_Delay(1000);
```

保留原来的闪灯代码更好——**灯闪 + 串口出字，两个独立证据同时存在**。

---

## 6. 验收标准

串口助手 / Python 脚本收到：

```
HCLK=72000000 MHz=72
```

每秒一行 → **时钟、串口、SysTick 三件事一次全部证实**。

---

## 7. 常见故障对照

| 现象 | 原因 |
|---|---|
| 完全没数据 | TX/RX 接反了（最常见）；或 GND 没接 |
| 乱码 | 波特率不对（两边都设 115200）；或 CH340 电平跳线是 5V |
| 只有第一次能发 | 模块和板子共地问题 / 供电不稳 |
| 收到但不对 | 检查 `SystemCoreClock` 是否被正确更新（HAL_RCC_ClockConfig 会更新它） |

---

## 8. 完成后

- [x] 串口能出 `HCLK=72000000`
- [x] 现象已回填到进度快照（见上）
- [ ] 进入下一个实验：GPIO 输入 / 按键
