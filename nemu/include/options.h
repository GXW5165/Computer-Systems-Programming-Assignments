#ifndef NEMU_OPTIONS_H
#define NEMU_OPTIONS_H
#include "nemu.h"

extern char image_path[512], elf_path[512];
extern bool flag_autorun;
extern void (*builtin_test_func)(void);
bool parse_args(int argc, char **argv);
#endif
