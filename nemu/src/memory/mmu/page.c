#include "cpu/cpu.h"
#include "memory/memory.h"

#ifdef IA32_PAGE
bool try_page_walk(laddr_t laddr, uint32_t *entry)
{
	uint32_t dir_index = laddr >> 22;
	uint32_t table_index = (laddr >> 12) & (NR_PTE - 1);
	paddr_t dir_base = cpu.cr3.val & ~PAGE_MASK;

	if (dir_base >= MEM_SIZE_B) return false;
	PDE pde = {.val = paddr_read(dir_base + dir_index * sizeof(PDE), sizeof(PDE))};
	if (!pde.present) return false;

	paddr_t table_base = pde.val & ~PAGE_MASK;
	if (table_base >= MEM_SIZE_B) return false;
	PTE pte = {.val = paddr_read(table_base + table_index * sizeof(PTE), sizeof(PTE))};
	if (!pte.present || (pte.val & ~PAGE_MASK) >= MEM_SIZE_B) return false;
	*entry = pte.val;
	return true;
}

paddr_t page_walk(laddr_t laddr)
{
	uint32_t entry;
	bool mapped = try_page_walk(laddr, &entry);
	assert(mapped && "unmapped guest address");
	return entry;
}

// Translate a linear address to a physical address, preserving its page offset.
paddr_t page_translate(laddr_t laddr)
{
#ifndef TLB_ENABLED
	paddr_t page_base = page_walk(laddr) & ~PAGE_MASK;
#else
	paddr_t page_base = tlb_read(laddr);
#endif
	return page_base | (laddr & PAGE_MASK);
}
#endif
