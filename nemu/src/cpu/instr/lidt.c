#include "cpu/instr.h"

make_instr_func(lidt)
{
#ifdef IA32_INTR
	OPERAND src = {.data_size = 16};
	int len = 1 + modrm_rm(eip + 1, &src);
	assert(src.type == OPR_MEM);
	print_asm_1("lidt", "", len, &src);
	cpu.idtr.limit = vaddr_read(src.addr, src.sreg, 2);
	cpu.idtr.base = vaddr_read(src.addr + 2, src.sreg, 4);
	if (data_size == 16)
		cpu.idtr.base &= 0x00ffffff;
	return len;
#else
	return inv(eip, opcode);
#endif
}
