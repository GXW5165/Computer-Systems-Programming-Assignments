#include "cpu/instr.h"

static void instr_execute_1op(void)
{
    operand_read(&opr_src);
    uint32_t carry = cpu.eflags.CF;
    opr_src.val = alu_sub(1, opr_src.val, opr_src.data_size);
    cpu.eflags.CF = carry; /* INC/DEC preserve the carry flag. */
    operand_write(&opr_src);
}

make_instr_impl_1op(dec, rm, b)
make_instr_impl_1op(dec, rm, v)
make_instr_impl_1op(dec, r, v)
