#include "cpu/instr.h"

make_instr_func(lgdt)
{
#ifdef IA32_SEG
	OPERAND src;
	src.data_size = 16;
	int len = 1 + modrm_rm(eip + 1, &src);
	assert(src.type == OPR_MEM);
	print_asm_1("lgdt", "", len, &src);
	cpu.gdtr.limit = vaddr_read(src.addr, src.sreg, 2);
	cpu.gdtr.base = vaddr_read(src.addr + 2, src.sreg, 4);
	if (data_size == 16) cpu.gdtr.base &= 0x00ffffff;
	return len;
#else
	return inv(eip, opcode);
#endif
}
