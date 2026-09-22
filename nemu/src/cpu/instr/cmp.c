#include "cpu/instr.h"

static void instr_execute_2op(void)
{
    operand_read(&opr_src);
    operand_read(&opr_dest);
    /* Group 1 imm8 is sign-extended to the destination width. */
    uint32_t src = sign_ext(opr_src.val, opr_src.data_size);
    alu_sub(src, opr_dest.val, opr_dest.data_size);
}

make_instr_impl_2op(cmp, r, rm, b)
make_instr_impl_2op(cmp, r, rm, v)
make_instr_impl_2op(cmp, i, a, b)
make_instr_impl_2op(cmp, i, a, v)
make_instr_impl_2op(cmp, i, rm, b)
make_instr_impl_2op(cmp, i, rm, v)
make_instr_impl_2op(cmp, rm, r, b)
make_instr_impl_2op(cmp, rm, r, v)
make_instr_impl_2op(cmp, i, rm, bv)
