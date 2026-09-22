#include "cpu/instr.h"

static uint32_t instr_sar(uint32_t count, uint32_t value, size_t width)
{
    uint32_t result = alu_sar(count, value, width);
    /* OF is defined for a count of one; zero leaves all flags unchanged. */
    if ((count & 0x1f) == 1) cpu.eflags.OF = 0;
    return result;
}

static void instr_execute_2op() 
{
	operand_read(&opr_src);
	operand_read(&opr_dest);
	opr_dest.val = instr_sar(opr_src.val, opr_dest.val, opr_dest.data_size);
	operand_write(&opr_dest);
}

make_instr_impl_2op(sar, i, rm, b)
make_instr_impl_2op(sar, i, rm, bv)
make_instr_impl_2op(sar, c, rm, b)
make_instr_impl_2op(sar, c, rm, bv)

static void instr_execute_1op() 
{
	operand_read(&opr_src);
	opr_src.val = instr_sar(1, opr_src.val, opr_src.data_size);
	operand_write(&opr_src);
}

make_instr_impl_1op(sar, rm, b)
make_instr_impl_1op(sar, rm, v)
