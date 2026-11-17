#include "cpu/cpu.h"
#include "memory/memory.h"

// return the linear address from the virtual address and segment selector
uint32_t segment_translate(uint32_t offset, uint8_t sreg)
{
#ifdef IA32_SEG
	assert(sreg < 6);
	return cpu.segReg[sreg].base + offset;
#else
	return offset;
#endif
}

// load the invisible part of a segment register
void load_sreg(uint8_t sreg)
{
#ifdef IA32_SEG
	assert(sreg < 6);
	SegReg *reg = &cpu.segReg[sreg];
	assert(reg->ti == 0); // Only the GDT is supported in this PA.
	assert(reg->index != 0);
	uint32_t entry_offset = reg->index * 8;
	assert(entry_offset + 7 <= cpu.gdtr.limit);

	// GDTR.base is linear: do not recursively apply segmentation here.
	SegDesc desc;
	desc.val[0] = laddr_read(cpu.gdtr.base + entry_offset, 4);
	desc.val[1] = laddr_read(cpu.gdtr.base + entry_offset + 4, 4);
	assert(desc.present && desc.segment_type);
	uint32_t base = desc.base_15_0 | (desc.base_23_16 << 16) |
	                ((uint32_t)desc.base_31_24 << 24);
	uint32_t limit = desc.limit_15_0 | (desc.limit_19_16 << 16);
	// The kernel supplies flat, 4 KiB-granularity segments.
	assert(base == 0 && limit == 0xfffff && desc.granularity == 1);
	reg->base = base;
	reg->limit = (limit << 12) | 0xfff;
	reg->type = desc.type | (desc.segment_type << 4);
	reg->privilege_level = desc.privilege_level;
	reg->soft_use = desc.soft_use;
#endif
}
