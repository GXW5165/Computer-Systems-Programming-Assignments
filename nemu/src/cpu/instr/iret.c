#include "cpu/instr.h"

make_instr_func(iret)
{
#ifdef IA32_INTR
	print_asm_0("iret", data_size == 16 ? "w" : "l", 1);
	const size_t width = data_size / 8;
	uint32_t return_eip = stack_pop(width);
	uint16_t return_cs = stack_pop(width);
	uint32_t return_flags = stack_pop(width);
	if (data_size == 16)
		return_flags |= cpu.eflags.val & 0xffff0000;

	cpu.cs.val = return_cs;
	load_sreg(SREG_CS);
	cpu.eip = return_eip;
	cpu.eflags.val = return_flags;
	return 0;
#else
	return inv(eip, opcode);
#endif
}
