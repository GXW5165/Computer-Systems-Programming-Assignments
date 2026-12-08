#include "cpu/instr.h"

uint32_t stack_pop(size_t width)
{
    uint32_t value = vaddr_read(cpu.esp, SREG_SS, width);
    cpu.esp += width;
    return value;
}

static void instr_execute_1op(void)
{
    opr_src.val = stack_pop(data_size / 8);
    /* Write last so POP ESP keeps the value popped from the stack. */
    operand_write(&opr_src);
}

make_instr_impl_1op(pop, r, v)

make_instr_func(pop_rm_v)
{
    uint32_t value = stack_pop(data_size / 8);
    /* A memory destination using ESP is decoded after the stack increment. */
    OPERAND dest;
    dest.data_size = data_size;
    int len = 1 + modrm_rm(eip + 1, &dest);
    print_asm_1("pop", "", len, &dest);
    dest.val = value;
    operand_write(&dest);
    return len;
}

make_instr_func(popa)
{
    print_asm_0("popa", data_size == 16 ? "w" : "l", 1);
    const size_t width = data_size / 8;
    OPERAND dest = {.type = OPR_REG, .data_size = data_size};
    for (int reg = REG_EDI; reg >= REG_EAX; --reg) {
        if (reg == REG_ESP) {
            cpu.esp += width;
        } else {
            dest.addr = reg;
            dest.val = stack_pop(width);
            operand_write(&dest);
        }
    }
    return 1;
}
