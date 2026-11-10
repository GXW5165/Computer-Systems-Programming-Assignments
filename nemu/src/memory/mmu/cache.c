#include "memory/mmu/cache.h"

#ifdef CACHE_ENABLED
#include "memory/memory.h"
#include <stdlib.h>

/* 128 sets * 8 ways * 64 bytes = 64 KiB of cached data. */
static CacheLine cache[CACHE_SETS][CACHE_WAYS];

static CacheLine *find_line(paddr_t paddr)
{
	unsigned set = (paddr >> 6) & (CACHE_SETS - 1);
	uint32_t tag = paddr >> 13;
	for (unsigned way = 0; way < CACHE_WAYS; way++) {
		CacheLine *line = &cache[set][way];
		if (line->valid && line->tag == tag) return line;
	}
	return NULL;
}

static CacheLine *fill_line(paddr_t paddr)
{
	unsigned set = (paddr >> 6) & (CACHE_SETS - 1);
	CacheLine *line = NULL;
	for (unsigned way = 0; way < CACHE_WAYS; way++) {
		if (!cache[set][way].valid) {
			line = &cache[set][way];
			break;
		}
	}
	if (!line) line = &cache[set][rand() % CACHE_WAYS];
	paddr_t base = paddr & ~(paddr_t)(CACHE_BLOCK_SIZE - 1);
	for (unsigned i = 0; i < CACHE_BLOCK_SIZE; i++)
		line->data[i] = hw_mem_read(base + i, 1);
	line->tag = paddr >> 13;
	line->valid = true;
	return line;
}

void init_cache()
{
	for (unsigned set = 0; set < CACHE_SETS; set++)
		for (unsigned way = 0; way < CACHE_WAYS; way++)
			cache[set][way].valid = false;
}

void cache_write(paddr_t paddr, size_t len, uint32_t data)
{
	assert(len == 1 || len == 2 || len == 4);
	assert((uint64_t)paddr + len <= MEM_SIZE_B);
	/* Always write RAM, even on a miss. A write miss never allocates a line. */
	hw_mem_write(paddr, len, data);
	for (size_t done = 0; done < len;) {
		paddr_t addr = paddr + done;
		unsigned offset = addr & (CACHE_BLOCK_SIZE - 1);
		size_t part = CACHE_BLOCK_SIZE - offset;
		if (part > len - done) part = len - done;
		CacheLine *line = find_line(addr);
		if (line) {
			for (size_t i = 0; i < part; i++)
				line->data[offset + i] = data >> (8 * (done + i));
		}
		done += part;
	}
}

uint32_t cache_read(paddr_t paddr, size_t len)
{
	assert(len == 1 || len == 2 || len == 4);
	assert((uint64_t)paddr + len <= MEM_SIZE_B);
	uint32_t data = 0;
	/* Split at block boundaries and assemble the result in IA-32 byte order. */
	for (size_t done = 0; done < len;) {
		paddr_t addr = paddr + done;
		unsigned offset = addr & (CACHE_BLOCK_SIZE - 1);
		size_t part = CACHE_BLOCK_SIZE - offset;
		if (part > len - done) part = len - done;
		CacheLine *line = find_line(addr);
		if (!line) line = fill_line(addr);
		for (size_t i = 0; i < part; i++)
			data |= (uint32_t)line->data[offset + i] << (8 * (done + i));
		done += part;
	}
	return data;
}
#endif

