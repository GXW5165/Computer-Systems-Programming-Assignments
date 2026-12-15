#include "options.h"
#include "test/reg_alu_fpu_test.h"

char image_path[512], elf_path[512];
bool flag_autorun;
void (*builtin_test_func)(void);

typedef struct {
	const char *name;
	void (*run)(void);
} Test;

#define ALU(op) {#op, alu_test_##op}
#define FPU_TEST(op) {#op, fpu_test_##op}
static const Test alu[] = {
	ALU(add), ALU(adc), ALU(sub), ALU(sbb), ALU(and), ALU(or), ALU(xor),
	ALU(shl), ALU(shr), ALU(sal), ALU(sar), ALU(mul), ALU(div), ALU(imul), ALU(idiv)
};
static const Test fpu_tests[] = {
	FPU_TEST(add), FPU_TEST(sub), FPU_TEST(mul), FPU_TEST(div)
};

static bool usage(void)
{
	fprintf(stderr, "Usage: nemu --testcase NAME [--kernel] [--autorun]\n"
	                "       nemu --test-game --kernel [--autorun]\n"
	                "       nemu --test-reg | --test-alu OP | --test-fpu OP\n");
	return false;
}

bool parse_args(int argc, char **argv)
{
	bool kernel = false, game = false;
	const char *name = NULL;
	for (int i = 1; i < argc; i++) {
		const char *arg = argv[i];
		if (!strcmp(arg, "--kernel")) { kernel = true; continue; }
		if (!strcmp(arg, "--autorun")) { flag_autorun = true; continue; }
		if (name || game || builtin_test_func) return usage();
		if (!strcmp(arg, "--test-game")) {
			game = true;
		} else if (!strcmp(arg, "--test-reg")) {
			builtin_test_func = reg_test;
		} else if (!strcmp(arg, "--testcase")) {
			if (++i >= argc || !argv[i][0] || argv[i][0] == '-' ||
			    strlen(argv[i]) > 255 || strchr(argv[i], '/')) return usage();
			name = argv[i];
		} else if (!strcmp(arg, "--test-alu") || !strcmp(arg, "--test-fpu")) {
			if (++i >= argc) return usage();
			bool fp = !strcmp(arg, "--test-fpu");
			const Test *tests = fp ? fpu_tests : alu;
			size_t count = fp ? sizeof(fpu_tests)/sizeof(Test) : sizeof(alu)/sizeof(Test);
			for (size_t j = 0; j < count; j++)
				if (!strcmp(argv[i], tests[j].name)) builtin_test_func = tests[j].run;
			if (!builtin_test_func) return usage();
			if (fp) init_fpu_test();
		} else return usage();
	}
	if (builtin_test_func) return kernel ? usage() : true;
	if ((!game && !name) || (game && !kernel)) return usage();
	if (game) strcpy(elf_path, "./game/game");
	else snprintf(elf_path, sizeof(elf_path), "./testcase/bin/%s%s", name, kernel ? "" : ".flat");
	if (kernel) strcpy(image_path, "./kernel/kernel.img");
	else snprintf(image_path, sizeof(image_path), "./testcase/bin/%s.img", name);
	return true;
}
