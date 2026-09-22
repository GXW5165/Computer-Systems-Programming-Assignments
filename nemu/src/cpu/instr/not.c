#include "cpu/instr.h"

static void instr_execute_1op(void)
{
    operand_read(&opr_src);
    opr_src.val = ~opr_src.val; /* NOT does not change flags. */
    operand_write(&opr_src);
}

make_instr_impl_1op(not, rm, b)
make_instr_impl_1op(not, rm, v)
