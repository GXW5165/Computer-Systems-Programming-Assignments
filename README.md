# ICS-PA · 从 IA-32 指令到交互式程序

这是南京大学《计算机系统基础》课程 Programming Assignment 的个人实现。项目用 C 构建一台简化的 32 位计算机，包含指令解释器、内存管理单元、模拟外设、可交互调试器和一个运行在模拟器内的教学内核。

最短的观察路径是运行 `hello-inline`。屏幕上的一行 `Hello, world!` 要经过 ELF 装载、虚拟地址转换、系统调用、端口写入，最后由宿主机输出。换成 `echo`，同一条输出路径前面又多了键盘扫描码、中断分发和回调。项目的主要价值在于这些层次都有可跟踪的代码，可以从一个可见结果逐层追到指令和内存访问。

[快速运行](#快速运行) · [系统结构](#系统结构) · [处理器](#处理器与指令执行) · [内存](#地址转换与内存管理) · [中断和设备](#中断系统调用与设备) · [调试器](#用调试器观察执行) · [测试](#验证方法与结果) · [限制](#范围与限制)

## 快速运行

验证环境为 x86-64 Ubuntu。宿主程序也使用 `-m32` 编译，需要系统能够执行 i386 程序。构建工具包括 GNU Make、GCC、binutils，宿主侧使用 32 位 Readline 和 SDL 1.2，回归脚本使用 Python 3 标准库。

在提供 i386 软件包的 Ubuntu 上，可按以下方式安装依赖：

```sh
sudo dpkg --add-architecture i386
sudo apt update
sudo apt install build-essential gcc-multilib libreadline-dev:i386 libsdl1.2-dev:i386 python3
```

从仓库根目录执行：

```sh
make -j4
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./nemu/nemu --autorun --testcase hello-inline --kernel
make check
```

第二条命令使用虚拟显示和音频设备，适合 SSH 终端。重点看以下三行：

```text
{kernel} ELF loading from hard disk.
Hello, world!
nemu: HIT GOOD TRAP at eip = ...
```

`make check` 会自动为非交互程序设置虚拟设备。切换到桌面做键盘、图形测试时，不要沿用 `SDL_VIDEODRIVER=dummy`。没有可用声音设备时，可只设置 `SDL_AUDIODRIVER=dummy`。

## 系统结构

同一个工程里有两种执行环境。宿主机直接运行 `nemu/nemu`，内核、测试程序和游戏则被编译成 IA-32 机器码，由 NEMU 解释执行。两侧通过指令、端口号、内存地址和中断向量约定接口。

```mermaid
flowchart TB
    subgraph Guest[模拟机内的软件]
        App[测试程序 / 游戏] -->|int 0x80| K[教学内核]
        K -->|装载 ELF 并切换页表| App
    end
    subgraph Host[宿主机上的 NEMU]
        CPU[取指、译码、执行] --> MMU[分段与分页]
        MMU --> Bus{物理地址分发}
        Bus --> RAM[可选 Cache 与 128 MiB RAM]
        Bus --> VGA[VGA 显存]
        CPU -->|in / out| IO[端口映射设备]
        PIC[中断控制器] --> CPU
        IO --> PIC
        Timer[100 Hz 时钟] --> PIC
    end
    Guest -->|机器指令| CPU
    IO --> Disk[宿主文件构成的磁盘镜像]
    IO --> Terminal[终端标准输出]
    VGA --> SDL[SDL 窗口]
    SDL -->|键盘事件| IO
```

| 目录 | 责任 | 推荐阅读入口 |
| --- | --- | --- |
| `nemu/` | 处理器状态、指令执行、内存访问、设备模拟、调试器 | [启动顺序](nemu/src/main.c)、[执行循环](nemu/src/cpu/cpu.c) |
| `kernel/` | 建立运行环境、装载 ELF、处理中断和系统调用 | [启动汇编](kernel/start/start.S)、[内核初始化](kernel/src/main.c) |
| `testcase/` | 独立的汇编和 C 程序，覆盖寻址、控制流和算法 | [构建规则](testcase/Makefile)、[用例目录](testcase/src/) |
| `game/` | 应用层、系统调用封装、游戏硬件抽象层 | [游戏入口](game/src/common/main.c)、[系统调用封装](game/src/common/lib/syscall.c) |
| `include/` | 编译开关和测试程序结束约定 | [配置](include/config.h)、[陷阱宏](include/trap.h) |
| `libs/newlib/` | 供模拟机内程序使用的 C 运行库和头文件 | [头文件](libs/newlib/include/) |
| `scripts/` | 在独立进程中运行回归并判定输出 | [check.py](scripts/check.py) |

### 两种启动路径

| | 裸机执行 | 通过内核执行 |
| --- | --- | --- |
| 命令 | `./nemu/nemu --testcase movsx --autorun` | `./nemu/nemu --testcase movsx --kernel --autorun` |
| 最先执行的代码 | 用例自身的启动指令 | 内核启动汇编 |
| 起始物理地址 | `0x30000` | `0x30000` |
| 镜像和符号 | `.img` 提供机器码，`.flat` 保留对应符号 | `kernel.img` 启动内核，用户 ELF 作为 IDE 镜像 |
| 地址空间 | 直接使用模拟物理内存 | 内核按 ELF 程序头建立用户页表 |

这里有一个容易被简单用例掩盖的问题。相对跳转在代码整体移动后仍可能正确执行，而绝对地址不会随之改变。以 [movsx](testcase/src/movsx.c) 为例，原先把高地址 ELF 直接转成裸机镜像，首次写全局变量就可能访问 `0x0804b000`，超过 128 MiB RAM 的上界 `0x08000000`。现在同一份目标文件分别链接，裸机版本使用 `-Ttext=0x30000`，分页版本保留用户虚拟地址。以下命令可对照检查：

```sh
readelf -l testcase/bin/movsx
readelf -l testcase/bin/movsx.flat
objdump -d testcase/bin/movsx.flat | head -30
```

## 处理器与指令执行

### PA1 · 数据表示、ALU 与浮点运算

[寄存器结构](nemu/include/cpu/reg.h) 用联合体共享通用寄存器的不同宽度视图。例如写 AL 只改变 EAX 的低 8 位，写 AH 改变第 8 至 15 位。寄存器编号还要和指令编码一致，否则单独读取寄存器可能正确，经过 ModR/M 译码却会选错目标。

[整数运算单元](nemu/src/cpu/alu.c) 先按 8、16 或 32 位截取输入，再用更宽的中间结果保留进位。CF 表示无符号进位或借位，OF 判断有符号结果是否溢出。例如 8 位的 `0x7f + 1` 得到 `0x80`，OF 为 1 而 CF 为 0；`0xff + 1` 得到 0，CF 和 ZF 为 1。PF 只统计结果低字节的奇偶性。

[浮点实现](nemu/src/cpu/fpu.c) 拆分符号、指数和有效数，处理零、非规格化数、无穷和 NaN。对阶右移时把被丢弃的非零位汇入 sticky 位，规格化后结合 guard、round、sticky 位决定舍入。内置测试同时检查特殊值组合和随机输入，对比结果的位模式。

### PA2 · 解释执行与控制流

[执行循环](nemu/src/cpu/cpu.c) 从 EIP 取操作码，经[分发表](nemu/src/cpu/decode/opcode.c)选择指令实现。寻址需要时继续解析 ModR/M、SIB、位移和立即数。操作数层统一读写寄存器、内存或控制寄存器，指令层负责运算和状态变化。

普通指令返回指令长度，执行循环据此增加 EIP。已经直接写入目标 EIP 的指令需要遵循对应的返回长度约定。例如 [iret](nemu/src/cpu/instr/iret.c) 恢复 EIP、CS 和 EFLAGS 后返回 0，避免再跳过返回点的第一条指令。若遇到分支偏移错误，应同时检查指令实现和外层 EIP 更新。

## 地址转换与内存管理

### PA3 · 从虚拟地址到设备或 RAM

默认配置启用保护模式、分页和中断，关闭 Cache 与 TLB。修改 [config.h](include/config.h) 后，执行 `make clean` 再构建。不同 PA 目标选择不同测试集，不自动切换硬件配置。

1. [分段](nemu/src/memory/mmu/segment.c) 从 GDT 读取描述符并缓存。当前内核使用基址为 0 的平坦段。
2. [两级分页](nemu/src/memory/mmu/page.c) 将线性地址拆成 10 位页目录索引、10 位页表索引和 12 位页内偏移。CR3 指向物理页目录，页表项给出 4 KiB 页框。
3. [物理内存层](nemu/src/memory/memory.c) 先识别 MMIO。显存访问直接进入设备回调，普通 RAM 才使用缓存或后备存储。
4. [可选 Cache](nemu/src/memory/mmu/cache.c) 有 128 组，每组 8 路，每行 64 字节，共 64 KiB。读缺失时装入整行，写命中同步更新 RAM，写缺失不分配。可选的 [TLB](nemu/src/memory/mmu/tlb.c) 缓存 64 个页翻译结果，重新写入 CR3 时失效。

例如从页内偏移 `0xffe` 读取 4 字节，前两字节和后两字节可能位于不相邻的物理页。实现先翻译两页，再按小端顺序组装结果。跨缓存行则在物理地址层处理，两个边界可以同时出现。

### 内核如何建立用户地址空间

[内核页表](kernel/src/memory/kvm.c) 同时建立启动期恒等映射和以 `0xc0000000` 为基址的高地址映射。[ELF 加载器](kernel/src/elf/elf.c) 读取程序头，为每个非空 `PT_LOAD` 段分配页框，从磁盘复制 `p_filesz` 字节，再将剩余空间清零，保证 BSS 的初始值正确。

[页分配器](kernel/src/memory/mm.c) 从物理地址 16 MiB 起向上分配用户页框，页表从预留启动栈下方向下分配。用户栈占用内核地址边界以下的 1 MiB 虚拟空间。加载器通过内核高地址映射填写内容，最后切换 CR3 并转到 ELF 入口。

`mov` 和 `mov-cmp` 直接使用低地址作为寻址练习区。[专用链接脚本](testcase/mov-scratch.ld) 只为这两个 ELF 声明不占文件内容的临时段。显存映射复用已有页表，避免覆盖同一页目录项内的其他映射。

## 中断、系统调用与设备

### PA4 · 从一次按键追踪到终端输出

运行 `make test_pa-4-2` 后，等待最后的 `echo` 启动。点击 SDL 窗口使其获得键盘焦点，依次按下并松开 `a1pz`，启动 NEMU 的终端应显示 `APZ`。窗口保持黑色是正常现象。以下路径解释了为什么数字键和松键都没有回显。

```mermaid
sequenceDiagram
    participant E as echo
    participant K as 内核
    participant D as NEMU 键盘与 PIC
    participant S as NEMU 串口
    E->>K: int 0x80，登记 IRQ1 的回调地址
    E->>E: hlt 等待中断
    D->>K: IRQ1，经向量 0x21 进入内核
    K->>E: 调用 keyboard_event_handler
    E->>D: in 读取端口 0x60
    D-->>E: 扫描码 0x1e
    E->>K: SYS_write，fd 为 1，长度为 1
    K->>S: out 写入端口 0x3f8
    S-->>S: 输出 A 并刷新终端
```

[echo](testcase/src/echo.c) 先把系统调用号 0、IRQ 编号 1 和回调地址放进 EAX、EBX、ECX。[系统调用分发](kernel/src/syscall/do_syscall.c) 将回调登记在 IRQ1 链表中。模拟 CPU 响应外部中断时保存返回状态，从 IDT 取门描述符并切换执行位置。[内核中断入口](kernel/src/irq/do_irq.S) 将 IRQ1 标成 1001，[分发函数](kernel/src/irq/irq_handle.c) 减去 1000 后调用对应链表中的处理函数。

键盘设备为字母 a 产生按下码 `0x1e` 和松开码 `0x9e`。程序只匹配 26 个字母的按下码，将表中下标加上 `0x41` 得到大写 ASCII。输出时，内核先检查串口状态寄存器 `0x3fd` 的第 5 位，再写数据端口。整个过程可以分别在 [键盘设备](nemu/src/device/dev/keyboard.c)、[串口驱动](kernel/src/lib/serial.c) 和 [串口设备](nemu/src/device/dev/serial.c) 中观察。

### 两种 I/O 路径

| 设备 | 访问方式 | 可观察的行为 |
| --- | --- | --- |
| 时钟 | 100 Hz，IRQ0 | 唤醒等待中的 CPU，更新游戏计时 |
| 键盘 | 端口 `0x60`，IRQ1 | 读取按下和松开的扫描码 |
| 串口 | 端口 `0x3f8–0x3ff` | 内核日志和用户标准输出到达宿主终端 |
| IDE | 端口 `0x1f0–0x1f7`，IRQ14 | 每次传输一个 512 字节扇区 |
| VGA | 从 `0xa0000` 开始的 MMIO | 320 × 200 个索引色像素，以 640 × 400 展示 |
| 音频 | 端口 `0xc0`、`0xc1`，IRQ2 | 请求新的 PCM 缓冲区，由 SDL 播放 |

[端口分发器](nemu/src/device/io/port_io.c) 根据端口号调用设备处理函数。显存则使用普通访存指令。[显存测试](kernel/src/memory/vmem.c) 在切换地址空间前写入 16,000 个 32 位数，切换后逐个读回并清屏。这个测试同时覆盖页表、MMIO 分发和读写一致性。

[音频设备](nemu/src/device/dev/audio.c) 使用两个缓冲区。SDL 回调只消费已发布的数据，缺少数据时补静音；模拟 CPU 线程负责读取客体内存、发布下一块数据和触发补充请求。这样 SDL 回调无需等待客体完成磁盘读取，也不并发修改模拟 CPU 的地址转换状态。

### 文件系统和应用

[文件系统](kernel/src/fs/fs.c) 将文件名映射为镜像内的固定偏移和大小。文件表第 k 项使用描述符 k + 3，前三个描述符保留给标准流。读写会截断到文件末尾；越界定位返回错误且保留原位置。每个文件只有一个打开状态和偏移，重复打开会重置偏移。

游戏镜像的前 1 MiB 留给程序，之后按[资源清单](game/Makefile)追加文件，末尾补齐到扇区边界。固定顺序避免不同系统的排序规则改变资源偏移。游戏运行时改写的是生成的镜像，重新打包会覆盖镜像中的改动。

| 命令 | 额外数据 | 验收动作 |
| --- | --- | --- |
| `make typing` | 无 | 等待字母下落，在 SDL 窗口中按对应字母 |
| `make credits` | `game/data/credits/credits_bgm.wav` | 查看名单和背景音，出现 `END` 后关闭窗口 |
| `make pal` | `game/data/nemu-pal/` 内的配套数据 | 等待片头，按 Enter 或空格，从“新的故事”进入房间并推进对话 |

本私有仓库的游戏资源位于 `game/data/`，构建时由 Makefile 按文件表顺序打包。保留的 `make test_pa-4-3` 默认运行 credits，也可传入 `GAME=typing` 或 `GAME=nemu-pal`。图形程序会等待输入，窗口打开时命令不一定自动结束。

## 用调试器观察执行

`make run` 启动裸机 `mov`，`make run-kernel` 启动内核并装载 `add`。不带 `--autorun` 时进入内建监视器。下面是在一次新的 `make run` 会话中可以依次输入的命令：

```text
p 2+3*4
x 1 $eip
b 0x30000
c
w $eip
si
info w
d 0 1
c
```

第一行应返回 14。随后读取入口处的 4 字节，设置断点并继续执行。断点在指令执行前停止；观察点在单步执行后报告 EIP 的旧值和新值。删除两者再继续，应看到 `GOOD TRAP`。本例编号从 0 开始，其他会话请以 `info w` 为准。

| 命令 | 操作 |
| --- | --- |
| `help`、`q` | 查看命令、退出 |
| `si N`、`c` | 单步执行 N 条、继续运行 |
| `info r`、`info w` | 查看寄存器、断点及观察点 |
| `p EXPR`、`x N EXPR` | 表达式求值、连续读取 N 个四字节字 |
| `b EXPR`、`w EXPR`、`d N` | 设置地址断点、监视表达式变化、按编号删除 |

[表达式求值器](nemu/src/monitor/expr.c) 支持十进制、十六进制、寄存器、ELF 符号、算术、比较和逻辑运算。单目 `*` 表示读取内存。逻辑运算会短路，例如 `p 0 && (1/0)` 返回 0。监视器访问未映射地址会报告错误，便于继续调试。

要调试 NEMU 自身可使用 `make debug`，需要额外安装 GDB。GDB 中的 C 调用栈属于宿主进程，监视器中的 EIP 和寄存器属于被模拟的机器。

## 验证方法与结果

在 x86-64 Ubuntu 上，从仅含公开项目文件的干净副本构建，执行 `make -j3 check`。该命令不依赖课程平台、网络服务、图形桌面或额外游戏数据。完整列表见 [Makefile](Makefile)。

| 自动检查 | 数量 | 本次结果 |
| --- | ---: | --- |
| 寄存器、ALU、FPU | 20 | 1 组寄存器、15 组整数、4 组浮点通过 |
| 裸机程序 | 31 | 30 个 GOOD，1 个预期 BAD |
| 内核程序与串口 | 32 | 31 个 GOOD，1 个预期 BAD |
| 监视器脚本 | 1 | 求值、短路、非法地址、内存扫描、断点和观察点通过 |

这 84 项按运行次数计，同一程序在两种启动方式下分别验证。另在独立副本同时开启 Cache 和 TLB，执行 `make check-kernel`，32 项结果与默认配置一致。

**为什么保留两个 BAD？** 两者都来自 [test-float.c](testcase/src/test-float.c)。单精度中保存的 1.2 减去 1 后约为 0.2000000477，不能通过与 0.2 的精确比较。回归脚本要求进程返回 1，捕获 BAD TRAP 的 EIP，再用 `addr2line` 核对它对应最后一次减法比较。更早的运算失败、崩溃、超时或缺少预期输出都会使测试失败。

**交互验证另计。** 在带本地资源的虚拟机中，通过 SDL 虚拟设备和模拟按键检查了 `echo` 的 `APZ` 回显、打字画面、credits 结束页和非零音频数据、NEMU-PAL 的主菜单及首段对话。这些检查没有覆盖扬声器听感、所有游戏场景或完整通关。

### 添加一个回归用例

1. 在 `testcase/src/` 新建 C 或汇编文件，参照 [movsx.c](testcase/src/movsx.c) 使用 `nemu_assert` 和 `HIT_GOOD_TRAP`。
2. 执行 `make`，分别运行 `python3 scripts/check.py 用例名` 和 `python3 scripts/check.py --kernel 用例名`。需要系统调用的程序只在内核模式下运行。
3. 将程序名加入根 Makefile 对应的测试列表。修改地址转换逻辑时，建议对照启用和关闭 Cache、TLB 的结果。

## 范围与限制

- CPU 面向课程用例覆盖的 IA-32 指令子集。段模型、异常、浮点精度与现代通用虚拟机存在差异。未实现指令或客体缺页可能触发断言。
- 内核运行单个用户地址空间，按需增加页框，没有进程调度、换页或完整的权限隔离。文件系统不支持动态创建文件或独立的多次打开状态。
- 解释执行速度取决于宿主机。游戏 FPS 表示画面更新频率，无法直接用来推断模拟 CPU 的主频。
- 项目基于南京大学 ICS 教学框架。模拟器和页分配器从源码构建；客体 C 程序仍链接随框架提供的 i386 Newlib 静态库。NEMU-PAL 的作者和授权见 [SDLPAL 说明](game/src/nemu-pal/README.txt) 与 [GPL 文本](game/src/nemu-pal/gpl.txt)。这些说明各自适用于对应组件。
