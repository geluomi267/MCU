# 基于 STM32H503CBT6 的双 74HC573 八位数码管万年历（Keil MDK 工程）

STM32Cube 光电工程实训课程设计 —— 可直接在 **Keil MDK5** 里打开、编译、下载的完整工程。

| 项目 | 内容 |
|---|---|
| 主控 | STM32H503CBT6（Cortex-M33，LQFP48，128 KB Flash / 32 KB RAM） |
| 显示 | 4 位共阴数码管 ×2（8 位）+ 74HC573 锁存器 ×2（段选 / 位选分离） |
| 计时 | TIM6 1 ms 中断 + 纯软件日历（不使用 RTC / 外部时钟芯片） |
| 交互 | 4 个独立按键 + 2 个 LED（状态灯 / 闹钟灯） |
| 工具链 | Keil MDK-ARM V5.37 + **Arm Compiler 6（AC6，V6.18）** |
| 器件包 | `Keil.STM32H5xx_DFP`（本机已装 2.3.1） |

---

## 一、怎么打开、编译、下载

1. 双击 `MDK-ARM\STM32H503_Calendar.uvprojx`（Keil uVision5 打开）。
2. **Project → Rebuild all target files**（F7）。
   正常结果：`0 Error(s), 0 Warning(s)`，`Program Size: Code≈8.9 KB`。
3. 下载：**Flash → Download**（F8）。
   调试器已设为 **ST-Link Debugger**，下载算法已设为
   `STM32H503_128k_0800`（Flash 0x08000000，128 KB），无需再手动配置。
4. 输出文件：
   - `MDK-ARM\Objects\STM32H503_Calendar.axf`（调试用）
   - `MDK-ARM\Objects\STM32H503_Calendar.hex`（可直接烧写 / 交作业）

> 编译器必须是 **AC6**。工程里 `<uAC6>1</uAC6>` 已设好；AC5 不支持 Cortex-M33。

---

## 二、目录结构

```
STM32H503_Calendar\
├─ MDK-ARM\
│   ├─ STM32H503_Calendar.uvprojx    Keil 工程文件（双击打开）
│   ├─ STM32H503_Calendar.uvoptx     调试/下载配置（ST-Link + Flash 算法）
│   ├─ startup_stm32h503xx.s         启动文件（ST 官方，中断向量表）
│   ├─ Objects\                      编译输出（.axf / .hex / .o）
│   └─ Listings\                     .map 等列表文件
├─ Core\
│   ├─ Inc\
│   │   ├─ board.h                    ★ 引脚映射、时间参数（改硬件只改这里）
│   │   ├─ seg_font.h                 共阴数码管段码表
│   │   ├─ app.h / app_calendar.h / app_display.h / app_key.h
│   │   ├─ stm32h5xx_hal_conf.h       HAL 配置（ST 官方模板）
│   │   └─ stm32h5xx_it.h
│   └─ Src\
│       ├─ main.c                     ★ 时钟 / GPIO / TIM6 初始化 + 中断入口
│       ├─ app.c                      页面状态机、按键处理、闹钟、LED
│       ├─ app_calendar.c             闰年 / 大小月 / 进位 / 星期（Sakamoto）
│       ├─ app_display.c              8 位动态扫描（消隐→位码→段码）
│       ├─ app_key.c                  20 ms 消抖 + 短按 / 长按 / 连发
│       ├─ stm32h5xx_it.c             SysTick 等内核异常（TIM6 在 main.c）
│       ├─ stm32h5xx_hal_msp.c        HAL MSP（本工程留空）
│       └─ system_stm32h5xx.c         系统时钟初始化（ST 官方）
└─ Drivers\
    ├─ CMSIS\                         内核头文件 + STM32H503 器件头文件
    └─ STM32H5xx_HAL_Driver\          HAL 驱动（只编译用到的 13 个模块）
```

**工程中实际参与编译的 HAL 模块**：`hal / cortex / dma / dma_ex / flash / flash_ex /
gpio / pwr / pwr_ex / rcc / rcc_ex / tim / tim_ex`，其余模块虽然头文件齐全但不参与编译，
链接器会自动丢弃未引用的代码（所以 Code 只有 8.9 KB）。

---

## 三、引脚映射（与 `Core/Inc/board.h` 一致）

| 功能 | MCU 引脚 | 说明 |
|---|---|---|
| 段选总线 D0~D7 | **PB2 / PA1~PA7** | D0=PB2（a），D1~D7=PA1~PA7（b~g、dp） |
| 位选总线 D0~D7 | **PA8~PA12 / PB13 / PB14 / PB12** | D0~D3 = PA8~PA11（前片 DIGIT1~4）；D4 = PA12、D5 = PB13、D6 = PB14、D7 = PB12（后片 DIGIT1~4） |
| 段选 573 的 LE | PB0 | 锁存脉冲 |
| 位选 573 的 LE | PB1 | 锁存脉冲 |
| K1 | PB6 | 页面切换 / 退出编辑 |
| K2 | PB7 | 进入编辑 / 切换设置项 |
| K3 | PB8 | 参数 +1（长按连发）/ 闹钟开关 |
| K4 | **PB5** | 参数 −1 / 长按退出编辑（原 PB9 是 VCAP1，不可用） |
| 状态灯 LED | PB10 | 编辑模式常亮，正常运行熄灭 |
| 闹钟灯 LED | **PB15** | 闹钟触发时 500 ms 闪烁（原 PB11 是 VCAP2，不可用） |

> ⛔ **PB9、PB11 不要用**：H503 的 LQFP48 里这两个位置是 VCAP1/VCAP2，板上各挂了 1µF
> 电容，丝印 B9/B11 只是沿用 F103 的叫法。本工程已把 K4 改到 PB5、闹钟灯改到 PB15，
> 一根都不碰。画 PCB 时 PB9 / PB11 只能当电源测试点。
>
> ⚠️ **PA0 也不用了**：模块上 PA0 接着 WKUP 按键（按下直接上 3V3、没有串联电阻），
> 做段选输出时按一下就是短路。段选 D0 已改到 **PB2**（PB2 只有 R4 的 10K 下拉，
> 推挽输出不受影响），PA0 在程序里配成下拉输入，按键随便按都不会出事。

> ✅ **PA13 / PA14 / PA15（SWDIO / SWCLK / JTDI）全部空出来了**，程序不配置、不占用，
> 下载调试随便用，不会"烧一次就连不上"。
>
> 位选总线因此不是连续 8 位：D0~D4 在 PA8~PA12，D5~D7 在 PB13 / PB14 / PB12。
> 写位码时由 `app_display.c` 的 `dig_bus_write()` 逐根 IO 输出
> （每次换位多写 6 次 BSRR，1 ms 周期内可忽略）。
> **映射只写在 `board.h` 的 `DIG_LINES` 一张表里**，以后改板只改这张表 +
> 同步改注释里的引脚表即可。

### 模块 DIP40 物理脚号对照（画底板 PCB 用）

| 网络 | 模块脚号（丝印 1~40） | 网络 | 模块脚号 |
|---|---|---|---|
| SEG_D0 (PB2) | 17 | K1 (PB6) | 6 |
| SEG_D1~D3 (PA1~PA3) | 10 / 4 / 3 | K2 (PB7) | 7 |
| SEG_D4~D7 (PA4~PA7) | 11 / 12 / 13 / 14 | K3 (PB8) | 22 |
| DIG_D0~D2 (PA8~PA10) | 30 / 31 / 32 | K4 (PB5) | 5 |
| DIG_D3~D4 (PA11/PA12) | 33 / 34 | LED_STATUS (PB10) | 24 |
| DIG_D5 (PB13) | 27 | LED_ALARM (PB15) | 29 |
| DIG_D6 (PB14) | 28 | 5V / VBAT | 1 / 18 |
| DIG_D7 (PB12) | 26 | GND | 2 / 19 / 40 |
| LE_SEG (PB0) | 15 | 3V3 | 20 / 21 |
| LE_DIG (PB1) | 16 | | |

> 不接的脚：**23 (B9)、25 (B11)** —— VCAP，只能当电源测试点；
> 35 (A13)、36 (A14) 留给 SWD；其余空闲：8 (C13)、9 (A0/WKUP)、37 (A15)、38 (B3)、39 (B4)。

---

## 四、功能与操作

| 页面 | 显示 | 说明 |
|---|---|---|
| 页 1 | `25.01.01` | 年月日 YY.MM.DD |
| 页 2 | `08.00.00` | 时分秒 HH.MM.SS |
| 页 3 | `07.30 on` / `07.30 oFF` | 闹钟时间 + 开关（拓展 4） |
| 页 4 | `dAy     3` | 星期 1~7（Sakamoto 公式，拓展 1） |

| 操作 | 效果 |
|---|---|
| K1 短按 | 切换页面（编辑中先退出编辑） |
| K2 短按 | 进入编辑；再按轮换设置项（年→月→日 / 时→分→秒 / 时→分） |
| K3 短按 | 当前项 +1；按住 1.2 s 后每 120 ms 连发 |
| K4 短按 | 当前项 −1 |
| K4 长按 1.2 s | 退出编辑 |
| 闹钟页非编辑时按 K3 | 开启 / 关闭闹钟 |
| 闹钟响时按任意键 | 关闭闹钟 |

其他行为：编辑项 2 Hz 闪烁；**10 s 无按键自动退出编辑**（拓展 2）；
**闹钟响 60 s 自动停止**（拓展 3）；用 HSI 内部 RC，未用外部晶振。

---

## 五、时序要点

- TIM6 每 **1 ms** 中断一次，中断里做两件事：`s_ms++`（满 1000 → 进位 1 秒）和扫描 **1 位**数码管；
- 8 位一帧 = 8 ms，刷新率 **125 Hz**，无可见闪烁；
- 每一位顺序：**段码清零 → 锁存 → 送位码 → 锁存 → 送段码 → 锁存**，
  先消隐再换位，不会出现重影；
- TIM6 预分频按 `HAL_RCC_GetPCLK1Freq()` 自动计算，换 PLL/晶振配置也不用改代码。

---

## 六、调试顺序建议

1. 先只测 LED：PB10 / PB15 亮灭 → 确认下载通路和 GPIO 正常。
2. 再看数码管：应显示 `25.01.01`。不亮时依次量：573 的 `OE`（应为 0 V）、
   `LE`（应有脉冲）、段码限流电阻两端电压。
3. 显示错位/乱码：位选或段选接线顺序与 `board.h` 不符 ——
   位选改 `DIG_LINES` 表里的 `{port, pin}`，段选改 `SEG_BUS_SHIFT` 或段码表。
4. 后片那几位（第 6~8 位）不亮：先量 PB13/PB14/PB12 有没有输出，
   再确认 PCB 上这三根线确实从 573 的 D5/D6/D7 接过来（不再是 PA13/PA14/PA15）。
5. 时间不准：HSI 内部 RC 有 ±1% 误差，一天可能差十几分钟；
   要准就接外部晶振 + PLL，并在 `SystemClock_Config()` 里改，TIM6 预分频会自动适配。
6. 下载连不上：现在 PA13/PA14/PA15 全部留给调试口，正常不会出现；
   若仍连不上，用 `Connect under Reset` 或降低 SWD 速率（Options → Debug → Settings）。

---

## 七、常见问题

| 现象 | 原因 |
|---|---|
| 数码管全灭 | LE 引脚不对 / `OE` 没接地 / 位选极性反了（把 `DIGIT_ACTIVE_LOW` 改 0 试试） |
| 显示重影 | 573 的 LE 一直为高且换位顺序错；本程序已先消隐，多数是硬件问题 |
| 编译报 `Device not found` | 没装 `Keil.STM32H5xx_DFP`：Pack Installer 里安装，或离线导入 `.pack` |
| 编译报 `cannot open source input file` | 工程被单独拷走，缺少 `Drivers\` 目录；请整目录拷贝 |
| 链接报重复符号 `TIM6_IRQHandler` | 有人把 `stm32h5xx_it.c` 里也加了一份；全工程只能有一处 |
| 下载提示 "cannot access target" | 器件包没装好导致没有 STM32H503 的 Flash 算法；确认 Pack 里是 `Keil.STM32H5xx_DFP` |

---

## 八、版本记录

| 日期 | 改动 |
|---|---|
| v1.0 | 首次搭建 Keil 工程：AC6 编译 0 error / 0 warning，Code 8880 B |
| v1.1 | 位选总线 D5/D6 由 PA13/PA14 改到 **PB13/PB14**（腾出 SWD 调试口），位选改为按 `DIG_LINES` 表逐根 IO 输出；Code 9004 B |
| v1.2 | 位选 D7 由 PA15 改到 **PB12**，PA13/PA14/PA15 三根调试脚全部空出（SWD + JTAG 都不受影响） |
| v1.3 | K4 由 **PB9** 改到 **PB5**、闹钟灯由 **PB11** 改到 **PB15**（H503 上 PB9/PB11 是 VCAP1/VCAP2，不能作 IO） |
| v1.4 | 段选 D0 由 **PA0** 改到 **PB2**（PA0 是模块 WKUP 按键，作输出有短路风险）；PA0 改为下拉输入；`seg_bus_write()` 拆成 PA1~PA7 + PB2 两次写 |
