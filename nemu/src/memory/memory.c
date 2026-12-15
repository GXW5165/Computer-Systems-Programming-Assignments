#include "nemu.h"
#include "cpu/cpu.h"
#include "memory/memory.h"
#include "device/mm_io.h"
#include <memory.h>
#include <stdio.h>

uint8_t hw_mem[MEM_SIZE_B];

uint32_t hw_mem_read(paddr_t paddr, size_t len)
{
	uint32_t ret = 0;
	assert(len <= sizeof(ret) && paddr <= MEM_SIZE_B - len);
	memcpy(&ret, hw_mem + paddr, len);
	return ret;
}

void hw_mem_write(paddr_t paddr, size_t len, uint32_t data)
{
	assert(len <= sizeof(data) && paddr <= MEM_SIZE_B - len);
	memcpy(hw_mem + paddr, &data, len);
}

uint32_t paddr_read(paddr_t paddr, size_t len)
{
	int map = is_mmio(paddr);
	if (map >= 0) return mmio_read(paddr, len, map);

	uint32_t ret = 0;
#ifdef CACHE_ENABLED
	ret = cache_read(paddr, len);
#else
	ret = hw_mem_read(paddr, len);
#endif
	return ret;
}

void paddr_write(paddr_t paddr, size_t len, uint32_t data)
{
	int map = is_mmio(paddr);
	if (map >= 0) {
		mmio_write(paddr, len, data, map);
		return;
	}
#ifdef CACHE_ENABLED
	cache_write(paddr, len, data);
#else
	hw_mem_write(paddr, len, data);
#endif
}

uint32_t laddr_read(laddr_t laddr, size_t len)
{
	assert(len == 1 || len == 2 || len == 4);
#ifdef IA32_PAGE
	if (cpu.cr0.pe && cpu.cr0.pg) {
		paddr_t first = page_translate(laddr);
		size_t first_len = PAGE_SIZE - (laddr & PAGE_MASK);
		if (len <= first_len) return paddr_read(first, len);

		// The next linear page can map to an unrelated physical frame.
		paddr_t second = page_translate(laddr + first_len);
		uint32_t data = 0;
		for (size_t i = 0; i < len; i++) {
			paddr_t addr = i < first_len ? first + i : second + (i - first_len);
			data |= paddr_read(addr, 1) << (8 * i);
		}
		return data;
	}
#endif
	return paddr_read(laddr, len);
}

void laddr_write(laddr_t laddr, size_t len, uint32_t data)
{
	assert(len == 1 || len == 2 || len == 4);
#ifdef IA32_PAGE
	if (cpu.cr0.pe && cpu.cr0.pg) {
		paddr_t first = page_translate(laddr);
		size_t first_len = PAGE_SIZE - (laddr & PAGE_MASK);
		if (len <= first_len) {
			paddr_write(first, len, data);
			return;
		}

		paddr_t second = page_translate(laddr + first_len);
		for (size_t i = 0; i < len; i++) {
			paddr_t addr = i < first_len ? first + i : second + (i - first_len);
			paddr_write(addr, 1, data >> (8 * i));
		}
		return;
	}
#endif
	paddr_write(laddr, len, data);
}

// A bad debugger expression must not terminate the running guest.
bool monitor_read_word(vaddr_t addr, uint32_t *value)
{
	if (addr > UINT32_MAX - 3) return false;
#ifdef IA32_SEG
	if (cpu.cr0.pe) addr = segment_translate(addr, SREG_DS);
#endif
	if (addr > UINT32_MAX - 3) return false;
#ifdef IA32_PAGE
	if (cpu.cr0.pe && cpu.cr0.pg) {
		uint32_t entry;
		if (!try_page_walk(addr, &entry) || !try_page_walk(addr + 3, &entry))
			return false;
	} else
#endif
	if (addr > MEM_SIZE_B - 4) return false;
	*value = laddr_read(addr, 4);
	return true;
}

uint32_t vaddr_read(vaddr_t vaddr, uint8_t sreg, size_t len)
{
	assert(len == 1 || len == 2 || len == 4);
#ifdef IA32_SEG
	assert(sreg < 6);
	if (cpu.cr0.pe) vaddr = segment_translate(vaddr, sreg);
#endif
	return laddr_read(vaddr, len);
}

void vaddr_write(vaddr_t vaddr, uint8_t sreg, size_t len, uint32_t data)
{
	assert(len == 1 || len == 2 || len == 4);
#ifdef IA32_SEG
	assert(sreg < 6);
	if (cpu.cr0.pe) vaddr = segment_translate(vaddr, sreg);
#endif
	laddr_write(vaddr, len, data);
}

void init_mem()
{
	// clear the memory on initiation
	memset(hw_mem, 0, MEM_SIZE_B);

#ifdef CACHE_ENABLED
	init_cache();
#endif

#ifdef TLB_ENABLED
	make_all_tlb();
	init_all_tlb();
#endif
}

uint32_t instr_fetch(vaddr_t vaddr, size_t len)
{
	assert(len == 1 || len == 2 || len == 4);
	return vaddr_read(vaddr, SREG_CS, len);
}

uint8_t *get_mem_addr()
{
	return hw_mem;
}
