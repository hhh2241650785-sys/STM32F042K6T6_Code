# ST7735 驱动：HAL 版 → 标准库移植版说明

原版：ST7735_SPI_STM32_HAL（作者 Andriy Honcharenko），基于 HAL 库 + CubeMX。
本文件夹是把它移植到 **STM32F042K6T6 + 标准外设库 + Keil5** 之后的版本。

## 为什么原版不能直接用于标准库

原版底层调用的全是 HAL 接口，标准库工程里不存在，直接编译会报一堆未定义：

| 原版（HAL） | 移植后（标准库） |
|---|---|
| `HAL_SPI_Transmit(&hspi1, ...)` | 循环调用 `SPI_SendData8(SPI1, ...)` |
| `HAL_GPIO_WritePin(port, pin, ...)` | `GPIO_SetBits()` / `GPIO_ResetBits()` |
| `HAL_Delay(ms)` | 驱动内部的 `ST7735_DelayMs()`（粗略延时） |
| `SPI_HandleTypeDef hspi1`、cfg 里 include `main.h` | 删除；cfg 改 include `stm32f0xx.h` |
| SPI/GPIO 初始化靠 CubeMX 生成 | 已补进 `ST7735_GPIO_Init()`，`ST7735_Init()` 内部自动调用 |
| 默认引脚 GPIOB 的 PB12~PB15 | F042K6（LQFP32）没有这些脚，改为 GPIOA：RES=PA2、DC=PA3、CS=PA4、BL=PA1 |

DMA 选项（USE_SPI_DMA）已去掉，全部走查询发送，功能不受影响。

**没动的部分**：初始化命令表、全部绘图函数（画点/线/圆/三角/圆角矩形等）、
文字显示和 fonts.c 字库，与原版完全一致。

## 接线

| 屏幕 | STM32F042K6T6 |
|---|---|
| GND | GND |
| VCC | 3.3V |
| SCL | PA5 |
| SDA | PA7 |
| RST | PA2 |
| DC  | PA3 |
| CS  | PA4 |
| BLK | PA1 |

## 使用

把 5 个文件（st7735.c/h、st7735_cfg.h、fonts.c/h）加入 Keil 工程即可：

```c
#include "st7735.h"

int main(void)
{
    ST7735_Init();                                  /* 内部已含 GPIO + SPI1 初始化，并自动打开背光 */
    ST7735_FillScreen(ST7735_COLOR565(255, 0, 0));  /* 整屏红色验证 */
    ST7735_DrawString(10, 10, "Hello!", Font_11x18, 0xFFFF, 0x0000);

    while (1)
    {
    }
}
```

注意两点和我之前那份 lcd_st7735s 驱动的区别：
- 本驱动的 `ST7735_DrawImage()` 吃的是 **uint16_t 数组**（一个元素一个像素），
  转图时选 “RGB565, uint16_t 输出”；之前那份吃的是 uint8_t 字节数组。
- 本驱动 cfg 里选的是 WaveShare ST7735S 方向（X 偏移 2、Y 偏移 1、RGB 顺序）。
  若你的屏出现红蓝互换，把 st7735.h 中 ST7735S_1_8 段的
  `ST7735_MADCTL_RGB` 改成 `ST7735_MADCTL_BGR`；若有白边/错位，调 XSTART/YSTART。

状态：已完成代码移植与逐处核对（无 HAL 残留），未在真机上验证。

## 2026-11-21 完善记录（通读全包后逐项修掉的问题）

1. **COLOR565 宏不可用**：原版把 `ST7735_COLOR565` 只定义在 st7735.c 里，
   main.c 看不到。已补进 st7735.h（参数是 0~255 的 RGB888）。
2. **屏幕全黑**：Init 从不开背光（BL 引脚初始化后默认低电平）。
   已在 `ST7735_Init()` 末尾补 `ST7735_Backlight_On()`。
3. **DrawImage 颜色字节序反了（原版固有 bug）**：原写法把 uint16_t 数组
   强转成字节指针直接发送，STM32 是小端序、低字节在前，发到屏上正好反了
   （红色 0xF800 会发成 0x00,0xF8）。已改为统一走 `ST7735_WritePixels()`：
   高字节先发、分块流式发送。数组元素仍是标准 RGB565 值，转图照旧选
   “RGB565, uint16_t 输出”。
4. **DrawTouchGFX 整图压栈（原版固有 bug）**：原写法在栈上开
   `uint8_t colorBytes[w*h][2]` 变长数组，整屏图要 40 KB 栈，
   而 F042 总共只有 6 KB SRAM，必然爆栈。已改走同一个流式发送函数。
5. **SPI 改单线发送**：屏幕只写不读，原来的全双工模式下接收 FIFO 会
   积压溢出（OVR）。已改为 `SPI_Direction_1Line_Tx`，PA6(MISO) 不用接；
   FRXTH 配置保留（切回双线模式时仍需要）。
6. **FillRectangle 提速**：原写法逐像素发 2 字节并等一次 BSY，
   整屏填充要等两万多次。已改为 128 字节分块发送。
7. **DrawPixel 窗口**：原写法把地址窗开成 (x+1, y+1) 的 2×2，
   已改为精确的 1×1。
8. **WriteChar 防越界**：字库只有 ASCII 32~126，原写法遇到换行、
   中文等范围外字符会读越界。已改为范围外一律按空格处理。
9. **延时改 SysTick**：原来的空循环计数延时受编译优化等级影响很大，
   延时不足会违反初始化序列的最小等待时间。已改用 SysTick 计时，
   只取决于 SystemCoreClock。注意：若你自己的工程也用 SysTick 做
   系统节拍，初始化期间会被临时占用，初始化完成后可自行重配。
