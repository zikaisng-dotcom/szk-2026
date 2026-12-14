# 2026 实验室技术考核 E1 —— Cortex-M3 裸机固件（QEMU mps2-an385）

## 项目简介

在 QEMU 的 `mps2-an385` 机器（Arm Cortex-M3）上实现一个小型裸机固件：

- 自行编写**链接脚本**、**异常向量表**和**复位启动代码**，不使用厂商 SDK、HAL、IDE 或 RTOS；
- 通过板载 **CMSDK APB UART0**（`0x40004000`）输出信息，**不使用半主机**；
- 使用**两种相互独立的检查**判断当前运行在模拟器（QEMU）还是真实芯片上，并打印判断结果和读取到的原始数值。

目标运行环境：`qemu-system-arm -M mps2-an385 -cpu cortex-m3 -nographic -kernel fw.elf`

## 目录结构

```
e1-baremetal/
├── linker.ld     链接脚本（向量表/代码/数据布局，4 MB SSRAM @ 0x00000000）
├── startup.c     异常向量表、Default_Handler、Reset_Handler（.data 拷贝 / .bss 清零）
├── main.c        UART 驱动、两项检测、结果打印
├── Makefile      make 构建；make run 构建并运行
├── fw.elf        构建产物（ELF）
├── fw.bin        构建产物（原始二进制）
├── demo.gif      实际运行演示（嵌入下方）
└── README.md
```

## 运行方法

环境要求：

- Arm GNU Toolchain（`arm-none-eabi-gcc`）12.2，已加入 `PATH`；
- QEMU 11.1（`qemu-system-arm`），已加入 `PATH`；
- GNU make（Windows 下为 MinGW 的 `make.exe`/`mingw32-make.exe`）；
- 无需实体硬件。

```bash
make          # 构建 fw.elf / fw.bin
make run      # 构建并启动 QEMU 运行（程序会一直循环，Ctrl+C 结束）
```

实际运行演示：

![运行演示](demo.gif)

## 实际输出（QEMU mps2-an385）

```
E1 bare-metal firmware on Cortex-M3 (mps2-an385)
----------------------------------------------
Check 1: LAN ID_REV @ 0x40200050
  raw value      : 0x01180001
  real MPS2 AN385: LAN9220 -> 0x9220xxxx
  QEMU           : LAN9118 -> 0x01180001
  verdict        : EMULATOR (LAN9118)

Check 2: DWT_CTRL @ 0xE0001000
  raw value      : 0x00000000
  NUMCOMP        : 0x00000000
  real Cortex-M3 : NUMCOMP = 4 (DWT implemented)
  QEMU           : 0x00000000 (DWT not modelled)
  verdict        : EMULATOR (no DWT)

Reference: CPUID @ 0xE000ED00
  raw value      : 0x410FC231
  note           : matches real Cortex-M3 r1p1 -> not usable

==============================================
FINAL VERDICT  : EMULATOR (QEMU mps2-an385)
==============================================
```

## 启动过程说明

1. **复位取向量**：Cortex-M3 复位后从向量表偏移 `0x00` 取出初始 MSP，从偏移 `0x04` 取出复位处理函数地址（此时 `VTOR` 复位值为 0）。`linker.ld` 把 `.isr_vector` 放在 `0x00000000` 起始处，`g_vectors[0]` 为栈顶 `_estack`（`0x00400000`），`g_vectors[1]` 为 `Reset_Handler`。
2. **Reset_Handler**（`startup.c`）：
   - 拷贝 `.data`（本工程的链接布局中 LMA = VMA，`_sidata == _sdata`，这段拷贝保留以适配真实硬件把 `.data` 放到 Flash 的情形）；
   - 清零 `.bss`（`_sbss` 到 `_ebss`）；
   - 调用 `main()`；返回后进入死循环。
3. **main**：
   - `uart_init()`：配置 CMSDK APB UART0，写 `BAUDDIV`，写 `CTRL` 的 TXEN 位（`0x1`）；
   - `uart_putc()`：轮询 `STATE` 的 TXFULL 位（bit 0），TX FIFO 不满时写 `DATA`；
   - 打印两项检查的原始值和判据，最后打印总判断；
   - 进入 `for (;;)` 死循环（裸机程序不返回）。
4. **不用半主机**：全部输出都通过 UART0 内存映射寄存器完成，没有使用 `bkpt`/半主机调用，也没有链接任何库（`-nostdlib`、`-ffreestanding`）。

## 检查 1：以太网控制器 ID（LAN9118 vs LAN9220）

- **检查内容**：读取 `0x40200050`（SMSC LAN9118/LAN9220 的 `ID_REV` 寄存器，统一使用偏移 `0x50`）的 32 位值，取其高 16 位（Chip ID）。
- **QEMU 实测值**：`0x01180001`（高 16 位 `0x0118`，即 LAN9118）。
- **真实 MPS2 AN385 期望值**：板载芯片为 SMSC **LAN9220**，`ID_REV[31:16] = 0x9220`，即期望读到 `0x9220xxxx`。
- **判据**：`(value & 0xFFFF0000) == 0x92200000` → 真实硬件；否则 → 模拟器。
- **依据**：
  - QEMU 文档：QEMU 的 mps2 模型 "provides a LAN9118 ethernet rather than LAN9220"（<https://www.qemu.org/docs/master/system/arm/mps2.html>）；
  - QEMU 源码 `hw/net/lan9118.c`：`CSR_ID_REV`（偏移 `0x50`）固定返回 `0x01180001`（<https://gitlab.com/qemu-project/qemu/-/blob/master/hw/net/lan9118.c>）；
  - Microchip 应用笔记 AN 18.3（LAN9210/9211 迁移到 LAN9220/9221）：LAN9220 的 `ID_REV`（偏移 50h）高 16 位为 `9220h`（<https://ww1.microchip.com/downloads/en/Appnotes/en562745.pdf>）。
- **攻击者如何绕过**：修改 QEMU 源码中 `lan9118.c` 的 `CSR_ID_REV` 返回值，或用寄存器读写 hook/补丁把 `0x40200050` 伪造成 `0x9220xxxx`；也可在检测完成后对固件打补丁跳过判断。这类检查依赖模拟器对硬件身份的还原程度，纯软件检测都可能被改模拟器绕过。

## 检查 2：DWT 比较器数量

- **检查内容**：读取 `0xE0001000`（`DWT_CTRL` 控制寄存器）的 `NUMCOMP` 字段（bits 31:28），即 Data Watchpoint and Trace 单元实现的比较器数量。
- **QEMU 实测值**：`0x00000000`（`NUMCOMP = 0`）——QEMU 的 Cortex-M3 模型没有实现 DWT。
- **真实 Cortex-M3 期望值**：完整的 DWT 含 **4 个比较器**，因此 `DWT_CTRL.NUMCOMP = 4`，`DWT_CTRL` 高 4 位应为 `0x4`（即 `0x4xxxxxxx`）。
- **判据**：`NUMCOMP != 0` → 真实芯片（DWT 存在）；`NUMCOMP == 0` → 模拟器（DWT 未建模）。
- **依据**：Arm Cortex-M3 Technical Reference Manual（r2p0 / r2p1），DWT functional description："A full DWT contains four comparators"（<https://support.arm.com/documentation/ddi0337/h/data-watchpoint-and-trace-unit/dwt-functional-description>，<https://support.arm.com/documentation/100165/0201/Data-Watchpoint-and-Trace-Unit/DWT-functional-description>）。
- **攻击者如何绕过**：在 QEMU 中为 DWT 寄存器添加返回 `0x40000000` 的 hook（或给模拟器打补丁），或换成实现了 DWT 的 CPU 模型；在检测后修改固件/内存，同样能骗过检查。

## 失败 / 未采用的检查

1. **CPUID**（`0xE000ED00`）：读数为 `0x410FC231`。QEMU 的 Cortex-M3 模型将 `midr` 设为 `0x410fc231`，与真实 Cortex-M3 r1p1 的值一致，无法区分模拟器和真实芯片——**检查失败**。
2. **MPU_TYPE**（`0xE000ED90`）：读数为 `0x00000800`（8 个区域），这与 Cortex-M3 的常见配置一致，同样没有区分力。
3. **SYST_CALIB**（`0xE000E01C`）：读数为 `0x0000270F`（TENMS = 9999，对应 QEMU 假设的 1 MHz 参考时钟）。MPS2 AN385 的 Application Note 未说明 SysTick 参考时钟如何配置，无法给出可靠的真实芯片期望值，因此放弃把它作为判据。
4. **低 16 KB 重映射（SCC CFG0 bit0）**：QEMU 文档明确说明 AN385 的低 16 KB 在 ZBT SSRAM1 与 block RAM 之间的重映射未实现（`zbt_boot_ctrl` 恒为 0），这本来是一个很好的差异点；但本固件运行在 `0x00000000`，一旦在真实硬件上执行重映射，取指区域会被切换走，程序无法安全地继续打印判断结果。为了不让固件在真实芯片上崩溃，最终没有采用这个检查，只作为尝试记录。

## 使用的工具与 AI

- **工具**：Arm GNU Toolchain 12.2（`arm-none-eabi-gcc`/`objcopy`）、GNU make（MinGW）、QEMU 11.1.0（`qemu-system-arm`）、Git、VS Code、Pillow（生成演示 GIF）。
- **AI（DeepSeek Harness）**：用于环境安装/构建命令、链接脚本与启动代码草稿、寄存器地址与判据的核对、本 README 的初稿。
- **我自己核对过的内容**：
  - 实际编译并在 QEMU 中运行，逐一核对输出（`0x01180001`、`0x00000000`、`0x410FC231`）；
  - 对照 QEMU 官方文档和 QEMU 源码（`hw/arm/mps2.c`、`hw/misc/mps2-scc.c`、`hw/net/lan9118.c`）确认差异；
  - 对照 Arm Cortex-M3 TRM 确认 DWT 比较器数量；
  - 对照 Microchip AN 18.3 确认 LAN9220 的 `ID_REV` 高 16 位。

## AI 交流截图（最后一部分）

> 以下为本次考核中与 AI 的真实交流截图，体现本人的思路、判断与改进方案。

![AI 截图 1](ai1.png)

图 1：我判断 LAN ID 与 DWT 两项检查相互独立（一个查外设、一个查 CPU 调试单元），AI 回复并补充了“独立性体现在检查对象上，但不代表两项同时可靠”。

![AI 截图 2](ai2.png)

图 2：我判断 CPUID 不能作为判据，因为 QEMU 会把 Cortex-M3 的 CPUID 模拟成真实值；AI 回复确认并说明这类检查应归入“失败的尝试”。

![AI 截图 3](ai3.png)

图 3：我判断 SYST_CALIB 不可靠，因为文档没有给出参考时钟；AI 补充了 NOREF/TENMS 的前提以及无法获得真实期望值的问题。
