#include "cpu/instr.h"

void stack_push(uint32_t value, size_t width)
{
    cpu.esp -= width;
    vaddr_write(cpu.esp, SREG_SS, width, value);
}

static void instr_execute_1op(void)
{
    /* Read before decrementing ESP: PUSH ESP and PUSH [ESP] use the old ESP. */
    operand_read(&opr_src);
    uint32_t value = sign_ext(opr_src.val, opr_src.data_size);
    stack_push(value, data_size / 8);
}

make_instr_impl_1op(push, r, v)
make_instr_impl_1op(push, rm, v)
make_instr_impl_1op(push, i, v)
make_instr_impl_1op(push, i, b)

make_instr_func(pusha)
{
    print_asm_0("pusha", data_size == 16 ? "w" : "l", 1);
    const size_t width = data_size / 8;
    const uint32_t original_esp = cpu.esp;
    for (int reg = REG_EAX; reg <= REG_EDI; ++reg) {
        uint32_t value = reg == REG_ESP ? original_esp : cpu.gpr[reg]._32;
        stack_push(value, width);
    }
    return 1;
}
