#include "common.h"
#include "memory.h"
#include "string.h"

#include <elf.h>

#ifdef HAS_DEVICE_IDE
#define ELF_OFFSET_IN_DISK 0
#endif

#define STACK_SIZE (1 << 20)

void ide_read(uint8_t *, uint32_t, uint32_t);
void create_video_mapping();
uint32_t get_ucr3();

uint32_t loader()
{
	Elf32_Ehdr *elf;
	Elf32_Phdr *ph;

#ifdef HAS_DEVICE_IDE
	Elf32_Ehdr header;
	Elf32_Phdr segment;
	ide_read((uint8_t *)&header, ELF_OFFSET_IN_DISK, sizeof(header));
	elf = &header;
	Log("ELF loading from hard disk.");
#else
	elf = (void *)0x0;
	Log("ELF loading from ram disk.");
#endif

	assert(elf->e_ident[0] == ELFMAG0 && elf->e_ident[1] == ELFMAG1 &&
		   elf->e_ident[2] == ELFMAG2 && elf->e_ident[3] == ELFMAG3);
	assert(elf->e_phentsize == sizeof(Elf32_Phdr));
	/* Load each program segment */
	for (int i = 0; i < elf->e_phnum; i++)
	{
		uint32_t offset = elf->e_phoff + i * elf->e_phentsize;
#ifdef HAS_DEVICE_IDE
		ide_read((uint8_t *)&segment, ELF_OFFSET_IN_DISK + offset, sizeof(segment));
		ph = &segment;
#else
		ph = (void *)elf + offset;
#endif
		if (ph->p_type == PT_LOAD && ph->p_memsz != 0)
		{
			assert(ph->p_filesz <= ph->p_memsz);
			uint8_t *dest = (void *)ph->p_vaddr;
#ifdef IA32_PAGE
			/* Use the kernel mapping until the user page directory is active. */
			dest = pa_to_va(mm_malloc(ph->p_vaddr, ph->p_memsz));

			/* Record the program break for future use */
			extern uint32_t brk;
			uint32_t new_brk = ph->p_vaddr + ph->p_memsz;
			if (brk < new_brk)
			{
				brk = new_brk;
			}
#endif
#ifdef HAS_DEVICE_IDE
			ide_read(dest, ELF_OFFSET_IN_DISK + ph->p_offset, ph->p_filesz);
#else
			memcpy(dest, (uint8_t *)elf + ph->p_offset, ph->p_filesz);
#endif
			/* The remaining memory (including .bss) has no bytes in the file. */
			memset(dest + ph->p_filesz, 0, ph->p_memsz - ph->p_filesz);
		}
	}

	volatile uint32_t entry = elf->e_entry;

#ifdef IA32_PAGE
	mm_malloc(KOFFSET - STACK_SIZE, STACK_SIZE);
#ifdef HAS_DEVICE_VGA
	create_video_mapping();
#endif
	write_cr3(get_ucr3());
#endif
	return entry;
}
