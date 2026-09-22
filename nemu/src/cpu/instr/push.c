#include "cpu/instr.h"

static void instr_execute_1op(void)
{
    /* Read before decrementing ESP: PUSH ESP and PUSH [ESP] use the old ESP. */
    operand_read(&opr_src);
    uint32_t value = sign_ext(opr_src.val, opr_src.data_size);
    cpu.esp -= data_size / 8;
    vaddr_write(cpu.esp, SREG_SS, data_size / 8, value);
}

make_instr_impl_1op(push, r, v)
make_instr_impl_1op(push, rm, v)
make_instr_impl_1op(push, i, v)
make_instr_impl_1op(push, i, b)
