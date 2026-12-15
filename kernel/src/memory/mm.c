#include "common.h"
#include "memory.h"
#include <string.h>

PDE updir[NR_PDE] align_to_page;
CR3 ucr3;

PDE *get_updir() { return updir; }
uint32_t get_ucr3() { return ucr3.val; }

PDE *get_kpdir();

uint32_t brk = 0;

/* Single address space: grow user frames upward and page tables downward.
 * Leave the highest MiB for the bootstrap stack. RAM starts zeroed. */
static uint32_t next_frame = KMEM;
static uint32_t next_table = PHY_MEM - (1 << 20);

uint32_t mm_malloc(uint32_t va, int len)
{
	assert(len > 0 && va < KOFFSET && (uint32_t)len <= KOFFSET - va);
	uint32_t first = 0;
	for (uint32_t page = va & ~(PAGE_SIZE - 1); page < va + len; page += PAGE_SIZE)
	{
		PDE *dir = &updir[page / PT_SIZE];
		if (!(dir->val & 1))
		{
			assert(next_frame < next_table);
			next_table -= PAGE_SIZE;
			memset(pa_to_va(next_table), 0, PAGE_SIZE);
			dir->val = make_pde(next_table);
		}
		PTE *table = pa_to_va(dir->val & ~(PAGE_SIZE - 1));
		PTE *entry = &table[(page / PAGE_SIZE) % NR_PTE];
		if (!(entry->val & 1))
		{
			assert(next_frame < next_table);
			entry->val = make_pte(next_frame);
			next_frame += PAGE_SIZE;
		}
		if (!first) first = entry->val & ~(PAGE_SIZE - 1);
	}
	return first + va % PAGE_SIZE;
}

/* The brk() system call handler. */
void mm_brk(uint32_t new_brk)
{
	if (new_brk > brk)
	{
		mm_malloc(brk, new_brk - brk);
	}
	brk = new_brk;
}

void init_mm()
{
	PDE *kpdir = get_kpdir();

	/* make all PDE invalid */
	memset(updir, 0, NR_PDE * sizeof(PDE));

	/* create the same mapping above 0xc0000000 as the kernel mapping does */
	memcpy(&updir[KOFFSET / PT_SIZE], &kpdir[KOFFSET / PT_SIZE],
		   (PHY_MEM / PT_SIZE) * sizeof(PDE));

	ucr3.val = (uint32_t)va_to_pa((uint32_t)updir) & ~0x3ff;
}
