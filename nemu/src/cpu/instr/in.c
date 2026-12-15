#include "cpu/instr.h"
#include "device/port_io.h"
make_instr_func(in_port)
{
	// E4-E7 encode an unsigned port byte, EC-EF use DX.
	bool immediate = !(opcode & 8);
	uint16_t port = immediate ? instr_fetch(eip + 1, 1) : cpu.gpr[REG_EDX]._16;
	size_t len = (opcode & 1) ? data_size / 8 : 1;
	uint32_t value = pio_read(port, len);
	if (len == 1) cpu.gpr[REG_EAX]._8[0] = value;
	else if (len == 2) cpu.gpr[REG_EAX]._16 = value;
	else cpu.gpr[REG_EAX]._32 = value;
	return immediate ? 2 : 1;
}
