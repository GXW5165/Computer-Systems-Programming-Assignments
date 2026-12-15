#include "nemu.h"
#include "monitor/ui.h"
#include "monitor/breakpoint.h"
#include "cpu/cpu.h"
#include "memory/memory.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>

/* We use the `readline' library to provide more flexibility to read from stdin. */
char *rl_gets()
{
	static char *line_read = NULL;
	if (line_read)
	{
		free(line_read);
		line_read = NULL;
	}
	do
	{
		line_read = readline("(nemu) ");
	} while (line_read && !*line_read);
	if (!line_read) return NULL;
	add_history(line_read);
	return line_read;
}

#define cmd_handler(cmd) static int cmd(char *args)

cmd_handler(cmd_c)
{
	// execute the program
	exec(-1);
	return 0;
}

cmd_handler(cmd_q)
{
	// terminate
	return -1;
}

cmd_handler(cmd_si)
{
	if (args == NULL)
	{
		exec(1);
		return 0;
	}
	char *steps = strtok(NULL, " ");
	if (steps == NULL)
	{
		exec(1);
	}
	else
	{
		int n = 1;
		if (sscanf(steps, "%d", &n) == 1 && n > 0)
		{
			exec(n);
		}
		else
		{
			printf("Bad number: \e[0;31m%s\e[0m\n", steps);
		}
	}
	return 0;
}

cmd_handler(cmd_info)
{
	char *arg = strtok(NULL, " ");
	if (arg == NULL)
	{
		printf("undefined info args\n");
		return 0;
	}
	if (strcmp(arg, "r") == 0)
	{
		print_reg();
	}
	else if (strcmp(arg, "w") == 0)
	{
		list_breakpoint();
	}
	else
	{
		printf("undefined info args\n");
	}
	return 0;
}

// static void cmd_p(char *e, char *cmd_end) {
cmd_handler(cmd_p)
{
	if (args == NULL)
	{
		goto p_error;
	}
	//if(args + strspn(args, " ") >= cmd_end) { goto p_error; }

	bool success;
	uint32_t val = expr(args, &success);
	if (!success)
	{
		printf("invalid expression: '%s'\n", args);
	}
	else
	{
		printf("%u (0x%08x)\n", val, val);
	}
	return 0;

p_error:
	puts("Command format: \"p EXPR\"");
	return 0;
}

cmd_handler(cmd_x)
{
	char *end;
	if (!args || !isdigit((unsigned char)*args)) goto x_error;
	errno = 0;
	unsigned long count = strtoul(args, &end, 10);
	if (errno || count == 0 || !isspace((unsigned char)*end)) goto x_error;
	while (isspace((unsigned char)*end)) end++;
	if (!*end) goto x_error;
	bool success;
	uint32_t addr = expr(end, &success);
	if (!success) {
		printf("invalid expression: '%s'\n", end);
		return 0;
	}
	/* Check the entire range before printing or reading any word. */
	uint64_t limit = MEM_SIZE_B;
#ifdef IA32_PAGE
	if (cpu.cr0.pe && cpu.cr0.pg) limit = UINT64_C(1) << 32;
#endif
	if (addr >= limit || count > (limit - addr) / 4) {
		puts("Memory scan out of range");
		return 0;
	}
	for (unsigned long i = 0; i < count; i++, addr += 4) {
		uint32_t word;
		if (!monitor_read_word(addr, &word)) {
			printf("Unmapped address: 0x%08x\n", addr);
			break;
		}
		printf("0x%08x: 0x%08x\n", addr, word);
	}
	return 0;
x_error:
	puts("Command format: \"x N EXPR\" (N must be positive)");
	return 0;
}

//static void cmd_b(char *e, char *cmd_end) {
cmd_handler(cmd_b)
{
	vaddr_t addr;
	bool success;
	if (args == NULL)
	{
		goto b_error;
	}

	args += strspn(args, " ");
	if (*args == '*')
		args++;
	addr = expr(args, &success);
	if (!success) {
		printf("invalid expression: '%s'\n", args);
		return 0;
	}
#ifndef IA32_PAGE
	if (addr >= MEM_SIZE_B) {
		puts("Breakpoint address out of range");
		return 0;
	}
#endif
	int NO = set_breakpoint(addr);
	if (NO < 0) {
		puts("No free breakpoint slots");
		return 0;
	}
	printf("set breakpoint %d at address 0x%08x\n", NO, addr);
	return 0;
b_error:
	puts("Command format: \"b EXPR\" or \"b *ADDR\"");
	return 0;
}

//static void cmd_w(char *e, char *cmd_end) {
cmd_handler(cmd_w)
{
	if (args == NULL)
	{
		puts("Command format: \"w EXPR\"");
		return 0;
	}

	args += strspn(args, " ");
	int NO = set_watchpoint(args);
	if (NO == -1)
	{
		printf("invalid expression: '%s'\n", args);
		return 0;
	}

	printf("set watchpoint %d\n", NO);
	return 0;
}

//static void cmd_d() {
cmd_handler(cmd_d)
{
	char *p = strtok(NULL, " ");
	if (p == NULL)
	{
		char c;
		while (1)
		{
			printf("Delete all breakpoints? (y or n)");
			if (scanf(" %c", &c) != 1)
				return 0;
			switch (c)
			{
			case 'y':
				delete_all_breakpoint();
			case 'n':
				return 0;
			default:
				puts("Please answer y or n.");
			}
		}
	}

	int NO;
	for (; p != NULL; p = strtok(NULL, " "))
	{
		if (sscanf(p, "%d", &NO) != 1)
		{
			printf("Bad breakpoint number: '%s'\n", p);
			return 0;
		}
		delete_breakpoint(NO);
	}
	return 0;
}

cmd_handler(cmd_help);

static struct
{
	char *name;
	char *description;
	int (*handler)(char *);
} cmd_table[] = {
	{"help", "Display informations about all supported commands", cmd_help},
	{"c", "Continue the execution of the program", cmd_c},
	{"q", "Exit NEMU", cmd_q},
	{"p", "Evaluate an expression", cmd_p},
	{"x", "Scan N four-byte words: x N EXPR", cmd_x},
	{"b", "Set breakpoint", cmd_b},
	{"w", "Set watchpoint", cmd_w},
	{"d", "Delete breakpoint(s).", cmd_d},
	{"exit", "Exit NEMU", cmd_q},

	{"si", "Single Step Execution", cmd_si},
	{"info", "Print register and watch point info", cmd_info},

};

#define NR_CMD (sizeof(cmd_table) / sizeof(cmd_table[0]))

cmd_handler(cmd_help)
{
	/* extract the first argument */
	char *arg = strtok(NULL, " ");
	int i;

	if (arg == NULL)
	{
		/* no argument given */
		for (i = 0; i < NR_CMD; i++)
		{
			printf("%s\t-\t%s\n", cmd_table[i].name, cmd_table[i].description);
		}
	}
	else
	{
		for (i = 0; i < NR_CMD; i++)
		{
			if (strcmp(arg, cmd_table[i].name) == 0)
			{
				printf("%s\t-\t%s\n", cmd_table[i].name, cmd_table[i].description);
				return 0;
			}
		}
		printf("Unknown command \e[0;31m%s\e[0m\n", arg);
	}
	return 0;
}

// the main loop of accepting user commands
void ui_mainloop(bool autorun)
{

	if (autorun)
	{
		cmd_c("");
		if (nemu_state == NEMU_STOP)
		{
			return;
		}
	}

	while (true)
	{
		// read user command
		char *user_cmd = rl_gets();
		if (!user_cmd) return;
		char *user_cmd_end = user_cmd + strlen(user_cmd);
		// parse the command
		char *cmd = strtok(user_cmd, " ");
		if (cmd == NULL)
		{
			// empty command, should not happen
			continue;
		}

		// the remaining part of user_cmd is considered as arguments
		char *args = cmd + strlen(cmd);
		if (args < user_cmd_end) args++;
		args += strspn(args, " ");
		if (args >= user_cmd_end)
		{
			// there is no argument
			args = NULL;
		}

		// execute the command by calling corresponding function
		int i;
		for (i = 0; i < NR_CMD; i++)
		{
			if (strcmp(cmd, cmd_table[i].name) == 0)
			{
				if (cmd_table[i].handler(args) < 0)
				{
					// quit the ui mainloop
					return;
				}
				// stop searching for cmd and wait for the next user_cmd
				break;
			}
		}

		if (i == NR_CMD)
		{
			printf("Unknown user command \e[0;31m%s\e[0m\n", user_cmd);
		}

		if (nemu_state == NEMU_STOP)
		{
			break;
		}
	}
}
