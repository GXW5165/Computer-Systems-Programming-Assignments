#include "cpu/cpu.h"
#include "memory/memory.h"

#ifdef IA32_PAGE
paddr_t page_walk(laddr_t laddr)
{
	uint32_t dir_index = laddr >> 22;
	uint32_t table_index = (laddr >> 12) & (NR_PTE - 1);
	paddr_t dir_base = cpu.cr3.val & ~PAGE_MASK;

	PDE pde = {.val = paddr_read(dir_base + dir_index * sizeof(PDE), sizeof(PDE))};
	assert(pde.present && "page directory entry is not present");

	paddr_t table_base = pde.val & ~PAGE_MASK;
	PTE pte = {.val = paddr_read(table_base + table_index * sizeof(PTE), sizeof(PTE))};
	assert(pte.present && "page table entry is not present");
	return pte.val;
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
