#include "common.h"
#include "memory.h"
#include <string.h>

#define VMEM_ADDR 0xa0000
#define SCR_SIZE (320 * 200)

PDE *get_updir();

void create_video_mapping()
{
	static PTE video_pt[NR_PTE] align_to_page;
	PDE *dir = &get_updir()[VMEM_ADDR / PT_SIZE];
	if (!(dir->val & 1))
		dir->val = make_pde(va_to_pa(video_pt));
	PTE *table = pa_to_va(dir->val & ~PAGE_MASK);
	for (uint32_t addr = VMEM_ADDR; addr < VMEM_ADDR + SCR_SIZE; addr += PAGE_SIZE)
		table[(addr / PAGE_SIZE) % NR_PTE].val = make_pte(addr);
}

void video_mapping_write_test()
{
	int i;
	uint32_t *buf = (void *)VMEM_ADDR;
	for (i = 0; i < SCR_SIZE / 4; i++)
	{
		buf[i] = i;
	}
}

void video_mapping_read_test()
{
	int i;
	uint32_t *buf = (void *)VMEM_ADDR;
	for (i = 0; i < SCR_SIZE / 4; i++)
	{
		assert(buf[i] == i);
	}
}

void video_mapping_clear()
{
	memset((void *)VMEM_ADDR, 0, SCR_SIZE);
}
