#include "cpu/instr.h"
#include "device/port_io.h"
make_instr_func(out_port)
{
	// E4-E7 encode an unsigned port byte, EC-EF use DX.
	bool immediate = !(opcode & 8);
	uint16_t port = immediate ? instr_fetch(eip + 1, 1) : cpu.gpr[REG_EDX]._16;
	size_t len = (opcode & 1) ? data_size / 8 : 1;
	pio_write(port, len, cpu.gpr[REG_EAX]._32);
	return immediate ? 2 : 1;
}
