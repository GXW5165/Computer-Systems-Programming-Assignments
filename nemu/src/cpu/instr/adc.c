#include "cpu/instr.h"

static void instr_execute_2op(void)
{
    operand_read(&opr_src);
    operand_read(&opr_dest);
    /* Group 1 imm8 is sign-extended to the destination width. */
    uint32_t src = sign_ext(opr_src.val, opr_src.data_size);
    opr_dest.val = alu_adc(src, opr_dest.val, opr_dest.data_size);
    operand_write(&opr_dest);
}

make_instr_impl_2op(adc, r, rm, b)
make_instr_impl_2op(adc, r, rm, v)
make_instr_impl_2op(adc, i, a, b)
make_instr_impl_2op(adc, i, a, v)
make_instr_impl_2op(adc, i, rm, b)
make_instr_impl_2op(adc, i, rm, v)
make_instr_impl_2op(adc, rm, r, b)
make_instr_impl_2op(adc, rm, r, v)
make_instr_impl_2op(adc, i, rm, bv)
