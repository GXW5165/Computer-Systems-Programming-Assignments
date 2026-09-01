#include "cpu/cpu.h"

static uint32_t data_mask(size_t data_size)
{
	assert(data_size == 8 || data_size == 16 || data_size == 32);
	return data_size == 32 ? 0xffffffffu : ((1u << data_size) - 1);
}

static uint32_t low_data(uint32_t value, size_t data_size)
{
	return value & data_mask(data_size);
}

static void set_PSZ(uint32_t result, size_t data_size)
{
	uint32_t value = low_data(result, data_size);
	uint8_t low_byte = value & 0xff;
	int ones = 0;
	int i;

	for (i = 0; i < 8; i++) {
		ones += (low_byte >> i) & 1;
	}
	cpu.eflags.PF = (ones % 2 == 0);
	cpu.eflags.ZF = (value == 0);
	cpu.eflags.SF = (value >> (data_size - 1)) & 1;
}

static uint32_t add_with_carry(uint32_t src, uint32_t dest, uint32_t carry,
				       size_t data_size)
{
	uint32_t mask = data_mask(data_size);
	uint32_t a = dest & mask;
	uint32_t b = src & mask;
	uint64_t sum = (uint64_t)a + b + carry;
	uint32_t result = sum & mask;
	uint32_t sign_bit = 1u << (data_size - 1);

	cpu.eflags.CF = (sum >> data_size) & 1;
	set_PSZ(result, data_size);
	cpu.eflags.OF = ((~(a ^ b) & (a ^ result) & sign_bit) != 0);
	return result;
}

static uint32_t sub_with_borrow(uint32_t src, uint32_t dest, uint32_t borrow,
					 size_t data_size)
{
	uint32_t mask = data_mask(data_size);
	uint32_t a = dest & mask;
	uint32_t b = src & mask;
	uint64_t subtrahend = (uint64_t)b + borrow;
	uint32_t result = (a - subtrahend) & mask;
	uint32_t sign_bit = 1u << (data_size - 1);

	cpu.eflags.CF = ((uint64_t)a < subtrahend);
	set_PSZ(result, data_size);
	cpu.eflags.OF = (((a ^ b) & (a ^ result) & sign_bit) != 0);
	return result;
}

uint32_t alu_add(uint32_t src, uint32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_add(src, dest, data_size);
#else
	return add_with_carry(src, dest, 0, data_size);
#endif
}

uint32_t alu_adc(uint32_t src, uint32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_adc(src, dest, data_size);
#else
	return add_with_carry(src, dest, cpu.eflags.CF, data_size);
#endif
}

uint32_t alu_sub(uint32_t src, uint32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_sub(src, dest, data_size);
#else
	return sub_with_borrow(src, dest, 0, data_size);
#endif
}

uint32_t alu_sbb(uint32_t src, uint32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_sbb(src, dest, data_size);
#else
	return sub_with_borrow(src, dest, cpu.eflags.CF, data_size);
#endif
}

uint64_t alu_mul(uint32_t src, uint32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_mul(src, dest, data_size);
#else
	uint64_t product = (uint64_t)low_data(src, data_size) * low_data(dest, data_size);
	cpu.eflags.CF = cpu.eflags.OF = (product >> data_size) != 0;
	return product;
#endif
}

int64_t alu_imul(int32_t src, int32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_imul(src, dest, data_size);
#else
	int64_t a = (int32_t)sign_ext((uint32_t)src, data_size);
	int64_t b = (int32_t)sign_ext((uint32_t)dest, data_size);
	return a * b;
#endif
}

// need to implement alu_mod before testing
uint32_t alu_div(uint64_t src, uint64_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_div(src, dest, data_size);
#else
	uint64_t divisor = low_data(src, data_size);
	assert(divisor != 0);
	return dest / divisor;
#endif
}

// need to implement alu_imod before testing
int32_t alu_idiv(int64_t src, int64_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_idiv(src, dest, data_size);
#else
	int64_t divisor = (int32_t)sign_ext((uint32_t)src, data_size);
	assert(divisor != 0);
	return dest / divisor;
#endif
}

uint32_t alu_mod(uint64_t src, uint64_t dest)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_mod(src, dest);
#else
	assert(src != 0);
	return dest % src;
#endif
}

int32_t alu_imod(int64_t src, int64_t dest)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_imod(src, dest);
#else
	assert(src != 0);
	return dest % src;
#endif
}

uint32_t alu_and(uint32_t src, uint32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_and(src, dest, data_size);
#else
	uint32_t result = low_data(src, data_size) & low_data(dest, data_size);
	cpu.eflags.CF = cpu.eflags.OF = 0;
	set_PSZ(result, data_size);
	return result;
#endif
}

uint32_t alu_xor(uint32_t src, uint32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_xor(src, dest, data_size);
#else
	uint32_t result = low_data(src, data_size) ^ low_data(dest, data_size);
	cpu.eflags.CF = cpu.eflags.OF = 0;
	set_PSZ(result, data_size);
	return result;
#endif
}

uint32_t alu_or(uint32_t src, uint32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_or(src, dest, data_size);
#else
	uint32_t result = low_data(src, data_size) | low_data(dest, data_size);
	cpu.eflags.CF = cpu.eflags.OF = 0;
	set_PSZ(result, data_size);
	return result;
#endif
}

uint32_t alu_shl(uint32_t src, uint32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_shl(src, dest, data_size);
#else
	uint32_t count = src & 0x1f;
	uint32_t value = low_data(dest, data_size);
	uint32_t result;
	if (count == 0) return value;
	if (count <= data_size) {
		cpu.eflags.CF = (value >> (data_size - count)) & 1;
		result = (value << count) & data_mask(data_size);
	} else {
		cpu.eflags.CF = 0;
		result = 0;
	}
	set_PSZ(result, data_size);
	return result;
#endif
}

uint32_t alu_shr(uint32_t src, uint32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_shr(src, dest, data_size);
#else
	uint32_t count = src & 0x1f;
	uint32_t value = low_data(dest, data_size);
	uint32_t result;
	if (count == 0) return value;
	if (count <= data_size) {
		cpu.eflags.CF = (value >> (count - 1)) & 1;
		result = value >> count;
	} else {
		cpu.eflags.CF = 0;
		result = 0;
	}
	set_PSZ(result, data_size);
	return result;
#endif
}

uint32_t alu_sar(uint32_t src, uint32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_sar(src, dest, data_size);
#else
	uint32_t count = src & 0x1f;
	uint32_t value = low_data(dest, data_size);
	uint32_t result;
	if (count == 0) return value;
	if (count <= data_size) {
		cpu.eflags.CF = (value >> (count - 1)) & 1;
		result = (uint32_t)((int32_t)sign_ext(value, data_size) >> count) & data_mask(data_size);
	} else {
		cpu.eflags.CF = 0;
		result = (value & (1u << (data_size - 1))) ? data_mask(data_size) : 0;
	}
	set_PSZ(result, data_size);
	return result;
#endif
}

uint32_t alu_sal(uint32_t src, uint32_t dest, size_t data_size)
{
#ifdef NEMU_REF_ALU
	return __ref_alu_sal(src, dest, data_size);
#else
	return alu_shl(src, dest, data_size);
#endif
}
