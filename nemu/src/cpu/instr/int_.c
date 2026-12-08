#include "cpu/intr.h"
#include "cpu/instr.h"

make_instr_func(int_)
{
#ifdef IA32_INTR
	OPERAND vector = {.type = OPR_IMM, .addr = eip + 1, .data_size = 8};
	operand_read(&vector);
	print_asm_1("int", "", 2, &vector);
	// Use the opcode address so any prefixes count towards the return EIP.
	cpu.eip = eip;
	raise_sw_intr(vector.val);
	return 0;
#else
	return inv(eip, opcode);
#endif
}
