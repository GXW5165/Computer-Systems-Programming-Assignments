#include "nemu.h"
#include "monitor/ui.h"
#include "memory/memory.h"
#include "cpu/cpu.h"
#include "cpu/fpu.h"
#include "device/sdl.h"
#include "device/serial.h"
#include "device/ide.h"
#include "monitor/breakpoint.h"

#include <stdio.h>
#include <stdlib.h>
#include "options.h"

#define INIT_EIP 0x30000
#define LOAD_OFF 0x30000

bool trap_failed;

// load executable files
static void load_exec(const char *image_file, const uint32_t load_off)
{
	int ret;
	FILE *fp = fopen(image_file, "rb");
	assert(fp != 0);

	fseek(fp, 0, SEEK_END);
	size_t file_size = ftell(fp);
	assert(load_off < MEM_SIZE_B && file_size <= MEM_SIZE_B - load_off);

	fseek(fp, 0, SEEK_SET);
	ret = fread(get_mem_addr() + load_off, file_size, 1, fp);
	assert(ret == 1);
	fclose(fp);
}

static void restart(const uint32_t init_eip)
{
	/* Initialize CPU and memory*/
	init_cpu(init_eip);
	init_mem();
	init_bp_list();
	init_regex();
#if defined(HAS_DEVICE_TIMER) || defined(HAS_DEVICE_VGA) || defined(HAS_DEVICE_KEYBOARD)
	/* Initialize SDL for timer displayer audio and keyboard*/
	init_sdl();
#endif
#ifdef HAS_DEVICE_SERIAL
	init_serial();
#endif
}

static void single_run(const char *img_file_path, const char *elf_file_path)
{
	restart(INIT_EIP); // restart the machine, do some initializations
	printf("NEMU load and execute img: \033[1m\033[32m%s\033[0m  elf: \033[1m\033[36m%s\033[0m\n", img_file_path, elf_file_path);
	load_exec(img_file_path, LOAD_OFF); // Load the memory image of executable
#ifdef HAS_DEVICE_IDE
	init_ide(elf_file_path); // Initialize hard drive
#else
	load_exec(elf_file_path, 0);
#endif
	load_elf_tables(elf_file_path);
	nemu_state = NEMU_READY;   // Set the state of the machine to NEMU_READY
	ui_mainloop(flag_autorun); // Enter UI mainloop to accept user commands
}

int main(int argc, char *argv[])
{
	if (!parse_args(argc, argv))
		return 2;
	if (builtin_test_func)
	{
		builtin_test_func();
		return 0;
	}

	single_run(image_path, elf_path);
#if defined(HAS_DEVICE_TIMER) || defined(HAS_DEVICE_VGA) || defined(HAS_DEVICE_KEYBOARD)
	close_sdl();
#endif
	return trap_failed ? 1 : 0;
}
