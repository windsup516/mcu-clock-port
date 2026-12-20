# 计时器回卷时，30 毫秒的确认信号会提前吗？

一个从旧工程提取计时功能、在新工程接入另一种时钟，再用原始行为验收的例子。所有 C 文件和测试都是为这个例子编写的，使用 OpenAI Codex 辅助。输入是合成信号，未使用任何产品或用户的固件。

旧工程读 32 位毫秒时钟。新工程的计数器只有 16 位，每 10 毫秒加一。要求连续观测到高电平满 30 毫秒后发一个脉冲，按住不重复，恢复低电平后重新计时。下表中每次采样都读到高电平。

| 计数值 | 经过时间 | 正确输出 | 忘记乘 10 | 先把负差转成 32 位无符号数 |
|---:|---:|---|---|---|
| 65534 | 0 ms | 等待 | 等待 | 等待 |
| 65535 | 10 ms | 等待 | 等待 | 等待 |
| 0 | 20 ms | 等待 | 等待 | 提前触发 |
| 1 | 30 ms | 触发 | 仍在等待 | 已经触发过 |

## 运行并查看两种失败

有 C99 编译器和 Python 3 的 macOS 或 Linux 环境下，从仓库根目录运行。程序先测试正确版本，再在临时目录逐项引入上表的错误，两种错误都必须被测试发现。源文件保持原样。

```sh
python3 assets/tests/check_migrations.py
```

这条命令对全部 65,536 个初始计数值分别回放 13 个样本，核对 851,968 个输出，再比对 100,000 个间隔变化的样本。每个采样点都比较事件有没有发生，提前发一次和按时发一次的总数虽然相同，也会在第一次分歧时被识别。

## 从旧例程提取可移植模块

1. [旧工程参考函数 old_poll](assets/tests/replay.c)用第一次高电平的绝对毫秒值判断超时。测试刻意使旧时钟也回卷，独立核对手算的预期事件。移植自己的项目时保留旧函数或旧板采样，先确认时钟、输入信号和复位约定。
2. [计时核心](assets/core/hold.c)只接收时间增量和采样值。高电平首次出现时启动，不把上一次采样前的时间算进去。每路信号由调用方单独保存状态。
3. [目标适配器](assets/adapter/timer16.c)先按原计数宽度求差，再换算毫秒。这个做法要求计数器单调递增、满 65536 回卷，相邻两次读数间实际经过的时间严格小于 655.36 秒。整圈计数无法从两次读数恢复。休眠导致停表或计数器复位时，例子会放弃本次等待，重新初始化。中途没有采样的电平跳变无法被检测。
4. [迁移说明](SKILL.md)可直接用于另一个模块。这里的时钟参数和超时规则只属于这个例子。换硬件时要重新量出一格多长、计数范围和最长采样间隔。

## 建立新工程并接入

```sh
cmake -S assets -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

使用已有 CMake 工程时，将 assets 目录放在工程中，通过 `add_subdirectory(assets)` 引入静态库 `mcu_hold`。以下函数由工程的轮询任务调用，传入同一时刻读到的计数值和电平。

```c
#include "timer16.h"

static Timer16 channel;

void input_start(uint16_t tick) {
    timer16_reset(&channel, tick);
}

bool input_poll(uint16_t tick, bool high) {
    return timer16_sample(&channel, tick, high);
}
```

## 目标平台编译

下面的命令只生成目标文件，不连接或启动硬件。

```sh
mkdir -p build-arm
for chip in cortex-m0 cortex-m4 cortex-m7; do
    for part in core/hold adapter/timer16; do
        clang --target=arm-none-eabi -mcpu="$chip" -mthumb -ffreestanding -Os \
            -std=c99 -Wall -Wextra -Werror -Iassets/core -Iassets/adapter \
            -c "assets/$part.c" -o "build-arm/$(basename "$part")-$chip.o"
    done
done
```

本次在 Apple Clang 21 上验证了主机端三个优化级别、地址与未定义行为检查和 CTest。六个 ARM 目标文件均生成，尚未链接具体板级工程或测量真实信号。上板时应核对实际时间单位、定时中断、休眠和唤醒行为，并对照逻辑分析仪或板端日志的事件时刻。
