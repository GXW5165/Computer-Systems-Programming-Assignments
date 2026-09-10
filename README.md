# ICS 本地实验

本仓库用于理解计算机系统原理、实现 NEMU 并在本机调试。目前完成 PA1 的寄存器、整数 ALU 和单精度软浮点运算。FPU 使用整数与位操作实现对阶、GRS 舍入和规格化。

## 本地构建

在项目根目录运行：

```bash
make -j2           # 构建 NEMU、测试程序和内核
make test_pa-1     # 运行寄存器、15 项 ALU 和 4 项 FPU 测试
make clean        # 清理生成文件
```

仅学习 PA1 时，也可以直接执行 `make test`，它等同于 `make test_pa-1`，只构建 NEMU。单项测试示例：

```bash
./nemu/nemu --test-reg
./nemu/nemu --test-alu adc
./nemu/nemu --test-fpu add
./nemu/nemu --test-fpu sub
./nemu/nemu --test-fpu mul
./nemu/nemu --test-fpu div
```

依赖 GNU Make、GCC 的 32 位开发环境、binutils，以及 32 位 readline 和 SDL 1.2 开发库。编译固定使用 GNU C11；NEMU 的汇编测试和参考库要求 i386，因此编译、链接使用 `-m32`，并关闭 PIE。保留 `-Wall -Werror`，不通过关闭编译检查掩盖代码问题。

`libs/nemu-ref/lib-nemu-ref.a`、`libs/newlib/libc.a` 和 `kernel/src/memory/mm_malloc.o` 是课程框架提供的预编译依赖；最后一个文件没有配套源文件，需保留，不属于可清理的普通构建产物。

## 后续阶段

保留 `make run`、`make run-kernel`、`make debug`、`make game` 以及 PA2 至 PA4 的本地测试入口。相应实验实现和设备配置尚需在对应阶段完成，PA1 测试通过不代表这些阶段已经实现。游戏运行还需要课程提供的游戏数据。

## 与在线实验平台的区别

本地已移除自动 Git 提交记录和所有 `submit_pa-*` 目标，也不保留在线提交程序。运行 `make` 不会提交 Git、打包作业或上传网站。`Makefile.git` 仅保留全零公开占位值供仓库的隐私检查使用，不再被构建系统引用，也不含自动记录逻辑。

本地关闭 `PA_ONLINE`，后续启用声音设备时使用本机 SDL 路径。框架参考库及其测试接口仍保留，便于理解和调试；普通 PA1 测试使用自己的实现与框架黄金版本比较。

本仓库的本地构建配置无需同步到课程网站。平台代码提交及报告上传应在平台提供的原始环境中操作。本地代码使用普通 Git 提交和推送。

## 验证记录

2026 年 9 月 10 日：本机完成清理后的全量构建，`make test_pa-1` 的寄存器、15 项 ALU 和 4 项 FPU 测试全部通过。用户提供的平台测试与代码打包记录也已通过。
