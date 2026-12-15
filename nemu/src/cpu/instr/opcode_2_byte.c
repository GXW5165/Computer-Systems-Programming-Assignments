#include "cpu/instr.h"

extern bool has_prefix;

make_instr_func(opcode_2_byte)
{
	int len;
	bool saved_prefix = has_prefix;
	has_prefix = true;
	uint8_t op = instr_fetch(eip + 1, 1);
	len = opcode_2_byte_entry[op](eip + 1, op);
	has_prefix = saved_prefix;
	return len == 0 ? 0 : 1 + len;
}
