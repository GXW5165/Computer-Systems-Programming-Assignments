#include "cpu/intr.h"
#include "cpu/instr.h"

enum {
	INTERRUPT_GATE_32 = 0xE,
	TRAP_GATE_32 = 0xF,
};

void raise_intr(uint8_t intr_no)
{
#ifdef IA32_INTR
	// Both supported gates use a 32-bit frame on the current stack.
	stack_push(cpu.eflags.val, 4);
	stack_push(cpu.cs.val, 4);
	stack_push(cpu.eip, 4);

	GateDesc gate;
	uint32_t offset = intr_no * sizeof(gate);
	assert(offset + sizeof(gate) - 1 <= cpu.idtr.limit);
	laddr_t addr = cpu.idtr.base + offset;
	gate.val[0] = laddr_read(addr, 4);
	gate.val[1] = laddr_read(addr + 4, 4);
	assert(gate.present && gate.system == 0);
	assert(gate.type == INTERRUPT_GATE_32 || gate.type == TRAP_GATE_32);

	if (gate.type == INTERRUPT_GATE_32)
		cpu.eflags.IF = 0;

	cpu.cs.val = gate.selector;
	load_sreg(SREG_CS);
	cpu.eip = ((uint32_t)gate.offset_31_16 << 16) | gate.offset_15_0;
#endif
}

void raise_sw_intr(uint8_t intr_no)
{
	// return address is the next instruction
	cpu.eip += 2;
	raise_intr(intr_no);
}
