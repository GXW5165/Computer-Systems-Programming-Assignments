#include "cpu/instr.h"

static void instr_execute_1op(void)
{
    opr_src.val = vaddr_read(cpu.esp, SREG_SS, data_size / 8);
    cpu.esp += data_size / 8;
    /* Write last so POP ESP keeps the value popped from the stack. */
    operand_write(&opr_src);
}

make_instr_impl_1op(pop, r, v)

make_instr_func(pop_rm_v)
{
    uint32_t value = vaddr_read(cpu.esp, SREG_SS, data_size / 8);
    cpu.esp += data_size / 8;
    /* A memory destination using ESP is decoded after the stack increment. */
    OPERAND dest;
    dest.data_size = data_size;
    int len = 1 + modrm_rm(eip + 1, &dest);
    print_asm_1("pop", "", len, &dest);
    dest.val = value;
    operand_write(&dest);
    return len;
}
