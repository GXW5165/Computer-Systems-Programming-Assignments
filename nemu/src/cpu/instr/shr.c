#include "cpu/instr.h"

static uint32_t instr_shr(uint32_t count, uint32_t value, size_t width)
{
    uint32_t result = alu_shr(count, value, width);
    /* OF is defined for a count of one; zero leaves all flags unchanged. */
    if ((count & 0x1f) == 1) cpu.eflags.OF = (value >> (width - 1)) & 1;
    return result;
}

static void instr_execute_2op() 
{
	operand_read(&opr_src);
	operand_read(&opr_dest);
	opr_dest.val = instr_shr(opr_src.val, opr_dest.val, opr_dest.data_size);
	operand_write(&opr_dest);
}

make_instr_impl_2op(shr, i, rm, b)
make_instr_impl_2op(shr, i, rm, bv)
make_instr_impl_2op(shr, c, rm, b)
make_instr_impl_2op(shr, c, rm, bv)

static void instr_execute_1op() 
{
	operand_read(&opr_src);
	opr_src.val = instr_shr(1, opr_src.val, opr_src.data_size);
	operand_write(&opr_src);
}

make_instr_impl_1op(shr, rm, b)
make_instr_impl_1op(shr, rm, v)
