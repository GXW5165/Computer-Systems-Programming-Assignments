#include "cpu/instr.h"

static void instr_execute_1op(void)
{
    operand_read(&opr_src);
    uint32_t carry = cpu.eflags.CF;
    opr_src.val = alu_add(1, opr_src.val, opr_src.data_size);
    cpu.eflags.CF = carry; /* INC/DEC preserve the carry flag. */
    operand_write(&opr_src);
}

make_instr_impl_1op(inc, rm, b)
make_instr_impl_1op(inc, rm, v)
make_instr_impl_1op(inc, r, v)
